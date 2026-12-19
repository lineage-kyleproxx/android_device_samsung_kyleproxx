/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * Wrapper around the stock KitKat audio.primary.hawaii.so.
 *
 * The blob is a legacy AudioHardwareALSA HAL behind the KitKat
 * audio_hw_hal.cpp glue. Its audio_hw_device ends after dump (and possibly
 * the master mute calls), and Pie inserted get_microphones before dump, so
 * Pie's audio service read function pointers past the end of the blob's
 * structs (the glue keeps its C++ object pointer right after them) and
 * audioserver crashed in getMasterMute. The legacy stream structs are a
 * prefix of Pie's, but are followed by the same kind of C++ pointer.
 *
 * This module hands Pie full-size structs. Calls the blob implements are
 * forwarded through a KitKat-layout view of its device and the common prefix
 * of its streams; everything newer is left NULL so the framework treats it
 * as not supported.
 */

#define LOG_TAG "AudioHalWrapper"

#include <dlfcn.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include <hardware/audio.h>
#include "fm_route.h"
#include <hardware/hardware.h>
#include <log/log.h>

#define REAL_MODULE_PATH "/system/vendor/lib/hw/audio.primary.hawaii.so"

/* audio_hw_device as laid out by the KitKat headers the blob was built with. */
struct legacy_audio_hw_device {
    struct hw_device_t common;
    uint32_t (*get_supported_devices)(const struct legacy_audio_hw_device *dev);
    int (*init_check)(const struct legacy_audio_hw_device *dev);
    int (*set_voice_volume)(struct legacy_audio_hw_device *dev, float volume);
    int (*set_master_volume)(struct legacy_audio_hw_device *dev, float volume);
    int (*get_master_volume)(struct legacy_audio_hw_device *dev, float *volume);
    int (*set_mode)(struct legacy_audio_hw_device *dev, audio_mode_t mode);
    int (*set_mic_mute)(struct legacy_audio_hw_device *dev, bool state);
    int (*get_mic_mute)(const struct legacy_audio_hw_device *dev, bool *state);
    int (*set_parameters)(struct legacy_audio_hw_device *dev, const char *kv_pairs);
    char *(*get_parameters)(const struct legacy_audio_hw_device *dev, const char *keys);
    size_t (*get_input_buffer_size)(const struct legacy_audio_hw_device *dev,
                                    const struct audio_config *config);
    int (*open_output_stream)(struct legacy_audio_hw_device *dev, audio_io_handle_t handle,
                              audio_devices_t devices, audio_output_flags_t flags,
                              struct audio_config *config, struct audio_stream_out **stream_out);
    void (*close_output_stream)(struct legacy_audio_hw_device *dev,
                                struct audio_stream_out *stream_out);
    int (*open_input_stream)(struct legacy_audio_hw_device *dev, audio_io_handle_t handle,
                             audio_devices_t devices, struct audio_config *config,
                             struct audio_stream_in **stream_in);
    void (*close_input_stream)(struct legacy_audio_hw_device *dev,
                               struct audio_stream_in *stream_in);
    int (*dump)(const struct legacy_audio_hw_device *dev, int fd);
};

struct wrapped_device {
    struct audio_hw_device device; /* must be first */
    struct legacy_audio_hw_device *real;
};

struct wrapped_stream_out {
    struct audio_stream_out stream; /* must be first */
    struct audio_stream_out *real;  /* only the KitKat prefix is valid */
};

struct wrapped_stream_in {
    struct audio_stream_in stream; /* must be first */
    struct audio_stream_in *real;  /* only the KitKat prefix is valid */
};

static struct hw_module_t *s_real_module;

#define REAL_DEV(d) (((struct wrapped_device *)(d))->real)
#define REAL_OUT(s) (((struct wrapped_stream_out *)(s))->real)
#define REAL_IN(s) (((struct wrapped_stream_in *)(s))->real)

/* ---- common stream calls, shared by output and input ---- */

/* Both wrapped stream types start with their audio_stream, then real. */
static struct audio_stream *real_common(const struct audio_stream *stream, bool out) {
    return out ? &REAL_OUT(stream)->common : &REAL_IN(stream)->common;
}

#define COMMON_FORWARDERS(sfx, OUT)                                                            \
    static uint32_t sfx##_get_sample_rate(const struct audio_stream *s) {                      \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->get_sample_rate(r);                                                          \
    }                                                                                          \
    static int sfx##_set_sample_rate(struct audio_stream *s, uint32_t rate) {                  \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->set_sample_rate(r, rate);                                                    \
    }                                                                                          \
    static size_t sfx##_get_buffer_size(const struct audio_stream *s) {                        \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->get_buffer_size(r);                                                          \
    }                                                                                          \
    static audio_channel_mask_t sfx##_get_channels(const struct audio_stream *s) {             \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->get_channels(r);                                                             \
    }                                                                                          \
    static audio_format_t sfx##_get_format(const struct audio_stream *s) {                     \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->get_format(r);                                                               \
    }                                                                                          \
    static int sfx##_set_format(struct audio_stream *s, audio_format_t format) {               \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->set_format(r, format);                                                       \
    }                                                                                          \
    static int sfx##_standby(struct audio_stream *s) {                                         \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->standby(r);                                                                  \
    }                                                                                          \
    static int sfx##_dump(const struct audio_stream *s, int fd) {                              \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->dump(r, fd);                                                                 \
    }                                                                                          \
    static audio_devices_t sfx##_get_device(const struct audio_stream *s) {                    \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->get_device(r);                                                               \
    }                                                                                          \
    static int sfx##_set_device(struct audio_stream *s, audio_devices_t device) {              \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->set_device(r, device);                                                       \
    }                                                                                          \
    static int sfx##_set_parameters(struct audio_stream *s, const char *kv_pairs) {            \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->set_parameters(r, kv_pairs);                                                 \
    }                                                                                          \
    static char *sfx##_get_parameters(const struct audio_stream *s, const char *keys) {        \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->get_parameters(r, keys);                                                     \
    }                                                                                          \
    static int sfx##_add_audio_effect(const struct audio_stream *s, effect_handle_t effect) {  \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->add_audio_effect(r, effect);                                                 \
    }                                                                                          \
    static int sfx##_remove_audio_effect(const struct audio_stream *s,                         \
                                         effect_handle_t effect) {                             \
        struct audio_stream *r = real_common(s, OUT);                                          \
        return r->remove_audio_effect(r, effect);                                              \
    }                                                                                          \
    static void sfx##_fill_common(struct audio_stream *c) {                                    \
        c->get_sample_rate = sfx##_get_sample_rate;                                            \
        c->set_sample_rate = sfx##_set_sample_rate;                                            \
        c->get_buffer_size = sfx##_get_buffer_size;                                            \
        c->get_channels = sfx##_get_channels;                                                  \
        c->get_format = sfx##_get_format;                                                      \
        c->set_format = sfx##_set_format;                                                      \
        c->standby = sfx##_standby;                                                            \
        c->dump = sfx##_dump;                                                                  \
        c->get_device = sfx##_get_device;                                                      \
        c->set_device = sfx##_set_device;                                                      \
        c->set_parameters = sfx##_set_parameters;                                              \
        c->get_parameters = sfx##_get_parameters;                                              \
        c->add_audio_effect = sfx##_add_audio_effect;                                          \
        c->remove_audio_effect = sfx##_remove_audio_effect;                                    \
    }

COMMON_FORWARDERS(out, true)
COMMON_FORWARDERS(in, false)

/* ---- output stream ---- */

static uint32_t out_get_latency(const struct audio_stream_out *s) {
    return REAL_OUT(s)->get_latency(REAL_OUT(s));
}

static int out_set_volume(struct audio_stream_out *s, float left, float right) {
    return REAL_OUT(s)->set_volume(REAL_OUT(s), left, right);
}

static ssize_t out_write(struct audio_stream_out *s, const void *buffer, size_t bytes) {
    return REAL_OUT(s)->write(REAL_OUT(s), buffer, bytes);
}

static int out_get_render_position(const struct audio_stream_out *s, uint32_t *dsp_frames) {
    return REAL_OUT(s)->get_render_position(REAL_OUT(s), dsp_frames);
}

static int out_get_next_write_timestamp(const struct audio_stream_out *s, int64_t *timestamp) {
    return REAL_OUT(s)->get_next_write_timestamp(REAL_OUT(s), timestamp);
}

/* ---- input stream ---- */

static int in_set_gain(struct audio_stream_in *s, float gain) {
    return REAL_IN(s)->set_gain(REAL_IN(s), gain);
}

static ssize_t in_read(struct audio_stream_in *s, void *buffer, size_t bytes) {
    return REAL_IN(s)->read(REAL_IN(s), buffer, bytes);
}

static uint32_t in_get_input_frames_lost(struct audio_stream_in *s) {
    return REAL_IN(s)->get_input_frames_lost(REAL_IN(s));
}

/* ---- device ---- */

static uint32_t adev_get_supported_devices(const struct audio_hw_device *d) {
    return REAL_DEV(d)->get_supported_devices(REAL_DEV(d));
}

static int adev_init_check(const struct audio_hw_device *d) {
    return REAL_DEV(d)->init_check(REAL_DEV(d));
}

static int adev_set_voice_volume(struct audio_hw_device *d, float volume) {
    return REAL_DEV(d)->set_voice_volume(REAL_DEV(d), volume);
}

static int adev_set_master_volume(struct audio_hw_device *d, float volume) {
    return REAL_DEV(d)->set_master_volume(REAL_DEV(d), volume);
}

static int adev_get_master_volume(struct audio_hw_device *d, float *volume) {
    return REAL_DEV(d)->get_master_volume(REAL_DEV(d), volume);
}

static int adev_set_mode(struct audio_hw_device *d, audio_mode_t mode) {
    return REAL_DEV(d)->set_mode(REAL_DEV(d), mode);
}

static int adev_set_mic_mute(struct audio_hw_device *d, bool state) {
    return REAL_DEV(d)->set_mic_mute(REAL_DEV(d), state);
}

static int adev_get_mic_mute(const struct audio_hw_device *d, bool *state) {
    return REAL_DEV(d)->get_mic_mute(REAL_DEV(d), state);
}

static int adev_set_parameters(struct audio_hw_device *d, const char *kv_pairs) {
    if (!strncmp(kv_pairs, "kyle_fm=", 8)) {
        const char *v = kv_pairs + 8;
        if (!*v || strlen(v) > 2 || strspn(v, "0123456789") != strlen(v)) return -EINVAL;
        return fm_route(atoi(v));
    }
    return REAL_DEV(d)->set_parameters(REAL_DEV(d), kv_pairs);
}

static char *adev_get_parameters(const struct audio_hw_device *d, const char *keys) {
    return REAL_DEV(d)->get_parameters(REAL_DEV(d), keys);
}

static size_t adev_get_input_buffer_size(const struct audio_hw_device *d,
                                         const struct audio_config *config) {
    return REAL_DEV(d)->get_input_buffer_size(REAL_DEV(d), config);
}

static int adev_open_output_stream(struct audio_hw_device *d, audio_io_handle_t handle,
                                   audio_devices_t devices, audio_output_flags_t flags,
                                   struct audio_config *config,
                                   struct audio_stream_out **stream_out,
                                   const char *address __unused) {
    struct wrapped_stream_out *out;
    struct audio_stream_out *real = NULL;
    int ret;

    *stream_out = NULL;
    out = calloc(1, sizeof(*out));
    if (out == NULL) return -ENOMEM;

    ret = REAL_DEV(d)->open_output_stream(REAL_DEV(d), handle, devices, flags, config, &real);
    if (ret != 0 || real == NULL) {
        free(out);
        return ret != 0 ? ret : -EINVAL;
    }

    out->real = real;
    out_fill_common(&out->stream.common);
    out->stream.get_latency = out_get_latency;
    out->stream.set_volume = out_set_volume;
    out->stream.write = out_write;
    out->stream.get_render_position = out_get_render_position;
    out->stream.get_next_write_timestamp =
            real->get_next_write_timestamp ? out_get_next_write_timestamp : NULL;
    /* set_callback ... update_source_metadata stay NULL: not in the blob */

    *stream_out = &out->stream;
    return 0;
}

static void adev_close_output_stream(struct audio_hw_device *d, struct audio_stream_out *s) {
    if (s == NULL) return;
    REAL_DEV(d)->close_output_stream(REAL_DEV(d), REAL_OUT(s));
    free(s);
}

static int adev_open_input_stream(struct audio_hw_device *d, audio_io_handle_t handle,
                                  audio_devices_t devices, struct audio_config *config,
                                  struct audio_stream_in **stream_in,
                                  audio_input_flags_t flags __unused,
                                  const char *address __unused,
                                  audio_source_t source __unused) {
    struct wrapped_stream_in *in;
    struct audio_stream_in *real = NULL;
    int ret;

    *stream_in = NULL;
    in = calloc(1, sizeof(*in));
    if (in == NULL) return -ENOMEM;

    ret = REAL_DEV(d)->open_input_stream(REAL_DEV(d), handle, devices, config, &real);
    if (ret != 0 || real == NULL) {
        free(in);
        return ret != 0 ? ret : -EINVAL;
    }

    in->real = real;
    in_fill_common(&in->stream.common);
    in->stream.set_gain = in_set_gain;
    in->stream.read = in_read;
    in->stream.get_input_frames_lost = in_get_input_frames_lost;
    /* get_capture_position ... update_sink_metadata stay NULL */

    *stream_in = &in->stream;
    return 0;
}

static void adev_close_input_stream(struct audio_hw_device *d, struct audio_stream_in *s) {
    if (s == NULL) return;
    REAL_DEV(d)->close_input_stream(REAL_DEV(d), REAL_IN(s));
    free(s);
}

static int adev_dump(const struct audio_hw_device *d, int fd) {
    return REAL_DEV(d)->dump(REAL_DEV(d), fd);
}

static int adev_close(struct hw_device_t *device) {
    struct wrapped_device *wdev = (struct wrapped_device *)device;
    int ret = wdev->real->common.close(&wdev->real->common);
    free(wdev);
    return ret;
}

static int adev_open(const struct hw_module_t *module, const char *name,
                     struct hw_device_t **device) {
    struct wrapped_device *wdev;
    struct hw_device_t *real = NULL;
    int ret;

    *device = NULL;
    if (strcmp(name, AUDIO_HARDWARE_INTERFACE) != 0) return -EINVAL;

    if (s_real_module == NULL) {
        void *handle = dlopen(REAL_MODULE_PATH, RTLD_NOW);
        if (handle == NULL) {
            ALOGE("dlopen %s failed: %s", REAL_MODULE_PATH, dlerror());
            return -EINVAL;
        }
        s_real_module = (struct hw_module_t *)dlsym(handle, HAL_MODULE_INFO_SYM_AS_STR);
        if (s_real_module == NULL) {
            ALOGE("%s has no %s", REAL_MODULE_PATH, HAL_MODULE_INFO_SYM_AS_STR);
            dlclose(handle);
            return -EINVAL;
        }
    }

    ret = s_real_module->methods->open(s_real_module, name, &real);
    if (ret != 0 || real == NULL) {
        ALOGE("opening the stock audio HAL failed: %d", ret);
        return ret != 0 ? ret : -EINVAL;
    }

    wdev = calloc(1, sizeof(*wdev));
    if (wdev == NULL) {
        real->close(real);
        return -ENOMEM;
    }
    wdev->real = (struct legacy_audio_hw_device *)real;

    wdev->device.common.tag = HARDWARE_DEVICE_TAG;
    /* never claim more than 2.0: no audio patches or ports in the blob */
    wdev->device.common.version = real->version < AUDIO_DEVICE_API_VERSION_2_0
                                          ? real->version
                                          : AUDIO_DEVICE_API_VERSION_2_0;
    wdev->device.common.module = (struct hw_module_t *)module;
    wdev->device.common.close = adev_close;

    wdev->device.get_supported_devices = adev_get_supported_devices;
    wdev->device.init_check = adev_init_check;
    wdev->device.set_voice_volume = adev_set_voice_volume;
    wdev->device.set_master_volume = adev_set_master_volume;
    wdev->device.get_master_volume = adev_get_master_volume;
    wdev->device.set_mode = adev_set_mode;
    wdev->device.set_mic_mute = adev_set_mic_mute;
    wdev->device.get_mic_mute = adev_get_mic_mute;
    wdev->device.set_parameters = adev_set_parameters;
    wdev->device.get_parameters = adev_get_parameters;
    wdev->device.get_input_buffer_size = adev_get_input_buffer_size;
    wdev->device.open_output_stream = adev_open_output_stream;
    wdev->device.close_output_stream = adev_close_output_stream;
    wdev->device.open_input_stream = adev_open_input_stream;
    wdev->device.close_input_stream = adev_close_input_stream;
    wdev->device.dump = adev_dump;
    /* get_microphones, master mute, audio patches and ports stay NULL */

    ALOGI("wrapped %s (device API %#x)", REAL_MODULE_PATH, real->version);
    *device = &wdev->device.common;
    return 0;
}

static struct hw_module_methods_t hal_module_methods = {
    .open = adev_open,
};

struct audio_module HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = AUDIO_MODULE_API_VERSION_0_1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = AUDIO_HARDWARE_MODULE_ID,
        .name = "hawaii audio HAL wrapper",
        .author = "The LineageOS Project",
        .methods = &hal_module_methods,
    },
};
