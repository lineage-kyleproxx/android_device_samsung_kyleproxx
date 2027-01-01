/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Does what a streaming app does with a protected video: registers the device if that was never
 * done, gets a licence, then decrypts and shows the video. It has no sound.
 *
 *   widevine_playtest video.mp4 [licence server] [seconds]
 *
 * Without a licence server it only registers the device. The network is left to curl.
 */
#include <fcntl.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include <string>
#include <vector>

#include <binder/ProcessState.h>
#include <gui/ISurfaceComposer.h>
#include <gui/Surface.h>
#include <gui/SurfaceComposerClient.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaCrypto.h>
#include <media/NdkMediaDrm.h>
#include <media/NdkMediaExtractor.h>
#include <ui/DisplayInfo.h>

using namespace android;

static const uint8_t WIDEVINE[16] = { 0xed, 0xef, 0x8b, 0xa9, 0x79, 0xd6, 0x4a, 0xce,
                                      0xa3, 0xc8, 0x27, 0xdc, 0xd5, 0x1d, 0x21, 0xed };
static const char REQUEST[] = "/data/local/tmp/wv.request";
static const char ANSWER[] = "/data/local/tmp/wv.answer";

/* Sends the body to the url. The answer and the request are not shown: they identify the device. */
static bool post(const std::string &url, const void *body, size_t size, std::string *answer)
{
    int fd = open(REQUEST, O_CREAT | O_TRUNC | O_WRONLY, 0600);
    if (fd < 0 || write(fd, body, size) != (ssize_t)size)
        return false;
    close(fd);
    unlink(ANSWER);
    pid_t pid = fork();
    if (!pid) {
        execl("/system/bin/curl", "curl", "-sS", "-m", "40", "-A", "widevine_playtest", "-H",
              "Content-Type: application/octet-stream", "--data-binary",
              (std::string("@") + REQUEST).c_str(), "-o", ANSWER, "-w", "HTTP status %{http_code}\n",
              url.c_str(), (char *)NULL);
        _exit(127);
    }
    int status = -1;
    waitpid(pid, &status, 0);
    answer->clear();
    FILE *f = fopen(ANSWER, "re");
    if (f) {
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
            answer->append(buf, n);
        fclose(f);
    }
    unlink(REQUEST);
    unlink(ANSWER);
    return status == 0;
}

/* AMediaDrm_openSession() of Android 7 doesn't tell when it failed */
static bool openSession(AMediaDrm *drm, AMediaDrmSessionId *session)
{
    session->ptr = NULL;
    session->length = 0;
    media_status_t err = AMediaDrm_openSession(drm, session);
    printf("session: %d, %zu bytes\n", err, session->length);
    return !err && session->length;
}

static bool provision(AMediaDrm *drm)
{
    const uint8_t *request;
    size_t size = 1;    /* 0 is refused */
    const char *url;
    media_status_t err = AMediaDrm_getProvisionRequest(drm, &request, &size, &url);
    printf("provision request: %d, %zu bytes\n", err, size);
    if (err)
        return false;
    std::string full = std::string(url) + "&signedRequest=" + std::string((char *)request, size);
    std::string answer;
    if (!post(full, "", 0, &answer))
        return false;
    err = AMediaDrm_provideProvisionResponse(drm, (const uint8_t *)answer.data(), answer.size());
    printf("provision answer: %zu bytes, accepted: %d\n", answer.size(), err);
    if (err && answer.find("\"error\"") != std::string::npos)
        printf("%.600s\n", answer.c_str());
    return !err;
}

static bool license(AMediaDrm *drm, AMediaDrmSessionId session, AMediaExtractor *ex,
                    const char *server)
{
    PsshInfo *pssh = AMediaExtractor_getPsshInfo(ex);
    for (size_t i = 0; pssh && i < pssh->numentries; i++) {
        const PsshEntry &e = pssh->entries[i];
        if (memcmp(e.uuid, WIDEVINE, sizeof(WIDEVINE)))
            continue;
        const uint8_t *request;
        size_t size;
        media_status_t err = AMediaDrm_getKeyRequest(drm, &session, (const uint8_t *)e.data,
                e.datalen, "video/mp4", KEY_TYPE_STREAMING, NULL, 0, &request, &size);
        printf("licence request: %d, %zu bytes\n", err, size);
        std::string answer;
        if (err || !post(server, request, size, &answer))
            return false;
        AMediaDrmKeySetId id;
        err = AMediaDrm_provideKeyResponse(drm, &session, (const uint8_t *)answer.data(),
                                           answer.size(), &id);
        printf("licence: %zu bytes, accepted: %d\n", answer.size(), err);
        return !err;
    }
    printf("the video has no Widevine header\n");
    return false;
}

static int64_t now()
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000LL + t.tv_nsec / 1000;
}

static int play(AMediaExtractor *ex, AMediaFormat *format, const char *mime, AMediaCrypto *crypto,
                int seconds)
{
    int32_t width = 640, height = 480;
    AMediaFormat_getInt32(format, AMEDIAFORMAT_KEY_WIDTH, &width);
    AMediaFormat_getInt32(format, AMEDIAFORMAT_KEY_HEIGHT, &height);

    sp<SurfaceComposerClient> client = new SurfaceComposerClient();
    DisplayInfo info;
    SurfaceComposerClient::getDisplayInfo(
            SurfaceComposerClient::getBuiltInDisplay(ISurfaceComposer::eDisplayIdMain), &info);
    sp<SurfaceControl> control = client->createSurface(String8("widevine_playtest"), info.w,
            info.w * height / width, PIXEL_FORMAT_RGBX_8888, 0);
    if (control == NULL)
        return 1;
    SurfaceComposerClient::Transaction()
            .setLayer(control, 0x7fffffff)
            .setPosition(control, 0, 100)
            .show(control)
            .apply();
    sp<Surface> surface = control->getSurface();

    AMediaCodec *codec = AMediaCodec_createDecoderByType(mime);
    media_status_t err = AMediaCodec_configure(codec, format, surface.get(), crypto, 0);
    if (!err)
        err = AMediaCodec_start(codec);
    printf("decoder for %s %dx%d: %d\n", mime, width, height, err);

    int in = 0, encrypted = 0, out = 0, late = 0;
    bool sent = false, done = false;
    const int64_t end = now() + (seconds + 5) * 1000000LL;
    int64_t start = 0;
    while (!err && !done && now() < end) {
        ssize_t i = sent ? -1 : AMediaCodec_dequeueInputBuffer(codec, 5000);
        if (i >= 0) {
            size_t size;
            uint8_t *buf = AMediaCodec_getInputBuffer(codec, i, &size);
            ssize_t n = AMediaExtractor_readSampleData(ex, buf, size);
            const int64_t pts = AMediaExtractor_getSampleTime(ex);
            AMediaCodecCryptoInfo *ci = n < 0 ? NULL : AMediaExtractor_getSampleCryptoInfo(ex);
            if (n < 0 || pts > seconds * 1000000LL) {
                err = AMediaCodec_queueInputBuffer(codec, i, 0, 0, 0,
                                                   AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM);
                sent = true;
            } else if (ci) {
                err = AMediaCodec_queueSecureInputBuffer(codec, i, 0, ci, pts, 0);
                encrypted++;
            } else {
                err = AMediaCodec_queueInputBuffer(codec, i, 0, n, pts, 0);
            }
            if (ci)
                AMediaCodecCryptoInfo_delete(ci);
            if (err)
                printf("queueing frame %d: %d\n", in, err);
            in++;
            AMediaExtractor_advance(ex);
        }
        AMediaCodecBufferInfo bi;
        ssize_t o = AMediaCodec_dequeueOutputBuffer(codec, &bi, 5000);
        if (o >= 0) {
            done = bi.flags & AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM;
            if (!start)
                start = now() - bi.presentationTimeUs;
            const int64_t wait = start + bi.presentationTimeUs - now();
            if (wait > 0)
                usleep(wait);
            else if (wait < -40000)
                late++;
            if (!done)
                out++;
            AMediaCodec_releaseOutputBuffer(codec, o, !done);
        }
    }
    printf("frames: %d queued, %d of them encrypted, %d shown, %d late\n", in - sent, encrypted,
           out, late);
    AMediaCodec_stop(codec);
    AMediaCodec_delete(codec);
    return err || !out || !done;
}

int main(int argc, char **argv)
{
    ProcessState::self()->startThreadPool();
    AMediaDrm *drm = AMediaDrm_createByUUID(WIDEVINE);
    if (!drm) {
        printf("no Widevine\n");
        return 1;
    }
    AMediaDrmSessionId session;
    if (!openSession(drm, &session) && !(provision(drm) && openSession(drm, &session)))
        return 1;
    if (argc < 3)
        return 0;

    AMediaExtractor *ex = AMediaExtractor_new();
    int fd = open(argv[1], O_RDONLY);
    media_status_t err = AMediaExtractor_setDataSourceFd(ex, fd, 0, lseek64(fd, 0, SEEK_END));
    if (err) {
        printf("can't read %s: %d\n", argv[1], err);
        return 1;
    }
    AMediaFormat *format = AMediaExtractor_getTrackFormat(ex, 0);
    const char *mime = "";
    AMediaFormat_getString(format, AMEDIAFORMAT_KEY_MIME, &mime);
    AMediaExtractor_selectTrack(ex, 0);
    int ret = 1;
    if (license(drm, session, ex, argv[2])) {
        AMediaCrypto *crypto = AMediaCrypto_new(WIDEVINE, session.ptr, session.length);
        printf("crypto: %s\n", crypto ? "yes" : "no");
        if (crypto) {
            ret = play(ex, format, mime, crypto, argc > 3 ? atoi(argv[3]) : 10);
            AMediaCrypto_delete(crypto);
        }
    }
    AMediaExtractor_delete(ex);
    AMediaDrm_closeSession(drm, &session);
    AMediaDrm_release(drm);
    printf(ret ? "FAILED\n" : "played\n");
    return ret;
}
