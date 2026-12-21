// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

namespace recording {

// GT-S7580 camera.hawaii.so, 32-bit only. handleVideoFrame (0x15bac)
// supplies two words: CameraMemory* and the driver's buffer token. The
// preview copier (0x1276c) uses width, height, pixels and fourcc at offsets
// 24, 28, 32 and 36. Its YU12 path copies tightly packed planar YUV420.
struct Descriptor {
    const uint8_t* frame;
    uint32_t token;
};

struct Image {
    uint32_t width, height;
    const uint8_t* pixels;
    uint32_t format;
};

#ifdef __ANDROID__
static_assert(sizeof(Descriptor) == 8 && sizeof(Image) == 16, "Hawaii HAL ABI");
#endif

// Keep vendor pointers private, never in the heap mapped by the encoder.
// A slot lives from enableVideoRecording to disableVideoRecording. Each
// camera buffer stays pinned until Pie returns its matching image.
struct Slot {
    camera_device_t* dev;
    camera_memory_t vendor{};
    Descriptor desc{};
    camera_memory_t* image = nullptr;
    bool outstanding = false;
    ~Slot() {
        if (image) image->release(image);
    }
};

static std::mutex lock;
static std::vector<std::shared_ptr<Slot>> slots;
// The HAL allocates all recording descriptors synchronously in start_recording.
static thread_local camera_device_t* starting = nullptr;

static void retire(camera_memory_t* mem) {
    std::shared_ptr<Slot> hold;
    std::lock_guard<std::mutex> guard(lock);
    for (auto it = slots.begin(); it != slots.end(); ++it) {
        if (&(*it)->vendor == mem) {
            hold = *it;
            slots.erase(it);
            return;
        }
    }
}

static camera_memory_t* allocate(camera_device_t* dev) {
    auto slot = std::make_shared<Slot>();
    slot->dev = dev;
    slot->vendor.data = &slot->desc;
    slot->vendor.size = sizeof(Descriptor);
    slot->vendor.release = retire;
    std::lock_guard<std::mutex> guard(lock);
    slots.push_back(slot);
    return &slot->vendor;
}

static std::shared_ptr<Slot> find(const camera_memory_t* mem) {
    std::lock_guard<std::mutex> guard(lock);
    for (const auto& slot : slots)
        if (&slot->vendor == mem) return slot;
    return nullptr;
}

static camera_memory_t* copyFrame(Slot& slot, camera_request_memory alloc, void* user) {
    if (!alloc || !slot.desc.frame) return nullptr;
    // The pinned CameraMemory must still point back to this slot.
    const camera_memory_t* owner;
    memcpy(&owner, slot.desc.frame + 8, sizeof(owner));
    if (owner != &slot.vendor) {
        ALOGE("Unexpected Hawaii recording descriptor owner");
        return nullptr;
    }
    Image src;
    memcpy(&src, slot.desc.frame + 24, sizeof(src));
    constexpr uint32_t yu12 = 0x32315559;
    constexpr uint32_t nv21 = 0x3132564e;
    if ((src.format != yu12 && src.format != nv21) || !src.pixels || !src.width || !src.height ||
        ((src.width | src.height) & 1) || src.width > 1280 || src.height > 960) {
        ALOGE("Unexpected recording frame %ux%u format %#x", src.width, src.height, src.format);
        return nullptr;
    }
    const size_t bytes = src.width * src.height * 3 / 2;
    if (!slot.image) {
        slot.image = alloc(-1, bytes, 1, user);
        if (slot.image) ALOGI("Recording YU12 %ux%u, %zu bytes", src.width, src.height, bytes);
    }
    if (!slot.image || !slot.image->data || slot.image->size != bytes) return nullptr;
    if (src.format == yu12) {
        memcpy(slot.image->data, src.pixels, bytes);
    } else {
        // Hawaii reports video-frame-format=yuv420p even when the descriptor
        // contains NV21. Keep Y and split interleaved VU into planar U then V.
        const size_t ySize = src.width * src.height;
        auto* dst = static_cast<uint8_t*>(slot.image->data);
        memcpy(dst, src.pixels, ySize);
        const auto* vu = src.pixels + ySize;
        auto* u = dst + ySize;
        auto* v = u + ySize / 4;
        for (size_t i = 0; i < ySize / 4; ++i) {
            v[i] = vu[2 * i];
            u[i] = vu[2 * i + 1];
        }
    }
    return slot.image;
}

static void publish(Slot& slot) {
    std::lock_guard<std::mutex> guard(lock);
    slot.outstanding = true;
}

static std::shared_ptr<Slot> take(camera_device_t* dev, const void* opaque) {
    std::lock_guard<std::mutex> guard(lock);
    for (const auto& slot : slots) {
        if (slot->dev == dev && slot->outstanding && slot->image->data == opaque) {
            slot->outstanding = false;
            return slot;
        }
    }
    return nullptr;
}
}  // namespace recording
