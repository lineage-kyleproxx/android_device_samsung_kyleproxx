// SPDX-License-Identifier: Apache-2.0
// Standalone host test with Pie HAL1 headers, outside the Android.bp module.
#include <cassert>
#include "../CameraWrapper.cpp"

static camera_memory_t* vendor;
static const camera_memory_t* delivered;
static int releases, allocations, frees;
static int target;
static bool failAlloc;

static camera_memory_t* allocateImage(int fd, size_t size, unsigned count, void* user) {
    assert(fd == -1 && count == 1 && user == &target);
    if (failAlloc) return nullptr;
    ++allocations;
    auto mem = new camera_memory_t{};
    mem->data = new uint8_t[size];
    mem->size = size;
    mem->release = [](camera_memory_t* m) {
        ++frees;
        delete[] static_cast<uint8_t*>(m->data);
        delete m;
    };
    return mem;
}

int main() {
    camera_device_t dev{};
    camera_device_ops_t ops{};
    wrapped_device state{};
    state.real_ops = &ops;
    gDevices[0] = {&dev, &state};
    gCallbacks.user = &target;
    gCallbacks.get_memory = allocateImage;
    gCallbacks.data_timestamp = [](int64_t ts, int32_t type, const camera_memory_t* data,
                                    unsigned index, void* user) {
        assert(ts == 123 && type == CAMERA_MSG_VIDEO_FRAME && index == 0 && user == &target);
        delivered = data;
    };
    ops.store_meta_data_in_buffers = [](camera_device_t*, int enable) {
        return enable ? 0 : ENOSYS;
    };
    ops.start_recording = [](camera_device_t*) {
        vendor = cb_get_memory(-1, sizeof(recording::Descriptor), 1, nullptr);
        return vendor ? 0 : -ENOMEM;
    };
    ops.release_recording_frame = [](camera_device_t*, const void* data) {
        assert(data == vendor->data);
        ++releases;
    };
    assert(wrapper_store_metadata(&dev, 1) == -EINVAL);
    assert(wrapper_store_metadata(&dev, 0) == 0);
    for (unsigned width : {640u, 1280u}) {
        assert(wrapper_start_recording(&dev) == 0);
        unsigned height = width == 640 ? 480 : 720;
        std::vector<uint8_t> pixels(width * height * 3 / 2);
        uint8_t frame[24 + sizeof(recording::Image)]{};
        auto desc = static_cast<recording::Descriptor*>(vendor->data);
        desc->frame = frame;
        memcpy(frame + 8, &vendor, sizeof(vendor));
        auto send = [&](unsigned format) {
            recording::Image src{width, height, pixels.data(), format};
            memcpy(frame + 24, &src, sizeof(src));
            delivered = nullptr;
            cb_data_timestamp(123, CAMERA_MSG_VIDEO_FRAME, vendor, 0, nullptr);
        };
        int before = releases;
        send(0);
        assert(!delivered && releases == before + 1);
        failAlloc = true;
        send(0x32315559);
        assert(!delivered && releases == before + 2);
        failAlloc = false;
        for (int i = 0; i < 10; ++i) {
            memset(pixels.data(), i + 1, pixels.size());
            send(0x32315559);
            assert(delivered && delivered != vendor && delivered->size == pixels.size());
            assert(!memcmp(delivered->data, pixels.data(), pixels.size()));
            assert(releases == before + 2 + i);
            wrapper_release_frame(&dev, delivered->data);
            wrapper_release_frame(&dev, delivered->data);
            assert(releases == before + 3 + i);
        }
        // Reuse the same slot with the NV21 descriptor observed at 720p.
        const size_t ySize = width * height;
        for (size_t i = 0; i < pixels.size(); ++i) pixels[i] = i % 251;
        send(0x3132564e);
        assert(delivered && delivered->size == pixels.size());
        const auto* out = static_cast<const uint8_t*>(delivered->data);
        assert(!memcmp(out, pixels.data(), ySize));
        for (size_t i = 0; i < ySize / 4; ++i) {
            assert(out[ySize + i] == pixels[ySize + 2 * i + 1]);
            assert(out[ySize + ySize / 4 + i] == pixels[ySize + 2 * i]);
        }
        wrapper_release_frame(&dev, delivered->data);
        assert(releases == before + 13);
        vendor->release(vendor);
        assert(recording::slots.empty() && allocations == frees);
    }
    assert(allocations == 2);
}
