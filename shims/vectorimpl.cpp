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
 * Up to KitKat, VectorImpl and SortedVectorImpl carried eight
 * "reservedVectorImpl" / "reservedSortedVectorImpl" virtual slots each.
 * Blobs built against that layout have vtables like:
 *
 *   [0..1]   ~VectorImpl (complete, deleting)
 *   [2..7]   do_construct ... do_move_backward
 *   [8..15]  reservedVectorImpl1..8
 *   [16]     do_compare            (SortedVectorImpl only)
 *   [17..24] reservedSortedVectorImpl1..8
 *
 * Current libutils expects do_compare in slot 8. When it calls do_compare
 * on a SortedVector created by such a blob, it lands in the blob's
 * reservedVectorImpl1 slot, which resolves to the function below. That
 * function forwards to the blob's real do_compare in slot 16.
 *
 * Objects created by current code never reach this file, so libutils
 * keeps its upstream layout.
 */

#define LOG_TAG "libshim_vectorimpl"

#include <stdint.h>

#include <log/log.h>

namespace {
constexpr int kLegacyDoCompareSlot = 16;
typedef int (*legacy_do_compare_t)(const void* self, const void* lhs, const void* rhs);
}  // namespace

extern "C" {

// VectorImpl::reservedVectorImpl1() == the slot current libutils uses for
// SortedVectorImpl::do_compare(const void*, const void*) const
__attribute__((visibility("default")))
int _ZN7android10VectorImpl19reservedVectorImpl1Ev(const void* self, const void* lhs,
                                                   const void* rhs) {
    void* const* vtable = *reinterpret_cast<void* const* const*>(self);
    legacy_do_compare_t doCompare =
            reinterpret_cast<legacy_do_compare_t>(vtable[kLegacyDoCompareSlot]);
    return doCompare(self, lhs, rhs);
}

#define UNUSED_SLOT(sym)                                                    \
    __attribute__((visibility("default"))) void sym() {                     \
        LOG_ALWAYS_FATAL("unexpected call to legacy vtable slot " #sym);    \
    }

UNUSED_SLOT(_ZN7android10VectorImpl19reservedVectorImpl2Ev)
UNUSED_SLOT(_ZN7android10VectorImpl19reservedVectorImpl3Ev)
UNUSED_SLOT(_ZN7android10VectorImpl19reservedVectorImpl4Ev)
UNUSED_SLOT(_ZN7android10VectorImpl19reservedVectorImpl5Ev)
UNUSED_SLOT(_ZN7android10VectorImpl19reservedVectorImpl6Ev)
UNUSED_SLOT(_ZN7android10VectorImpl19reservedVectorImpl7Ev)
UNUSED_SLOT(_ZN7android10VectorImpl19reservedVectorImpl8Ev)
UNUSED_SLOT(_ZN7android16SortedVectorImpl25reservedSortedVectorImpl1Ev)
UNUSED_SLOT(_ZN7android16SortedVectorImpl25reservedSortedVectorImpl2Ev)
UNUSED_SLOT(_ZN7android16SortedVectorImpl25reservedSortedVectorImpl3Ev)
UNUSED_SLOT(_ZN7android16SortedVectorImpl25reservedSortedVectorImpl4Ev)
UNUSED_SLOT(_ZN7android16SortedVectorImpl25reservedSortedVectorImpl5Ev)
UNUSED_SLOT(_ZN7android16SortedVectorImpl25reservedSortedVectorImpl6Ev)
UNUSED_SLOT(_ZN7android16SortedVectorImpl25reservedSortedVectorImpl7Ev)
UNUSED_SLOT(_ZN7android16SortedVectorImpl25reservedSortedVectorImpl8Ev)

}  // extern "C"
