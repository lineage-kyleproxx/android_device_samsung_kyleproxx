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
 * libGLES_hawaii.so was linked against ICU 4.8 (versioned "_48" symbols).
 * Forward those entry points to the ICU in this build.
 */

#include <unicode/ucnv.h>
#include <unicode/ucnv_err.h>

#define SHIM extern "C" __attribute__((visibility("default")))

SHIM UConverter* ucnv_open_48(const char* name, UErrorCode* err) {
    return ucnv_open(name, err);
}

SHIM void ucnv_close_48(UConverter* converter) {
    ucnv_close(converter);
}

SHIM void ucnv_setToUCallBack_48(UConverter* converter, UConverterToUCallback newAction,
                                 const void* newContext, UConverterToUCallback* oldAction,
                                 const void** oldContext, UErrorCode* err) {
    ucnv_setToUCallBack(converter, newAction, newContext, oldAction, oldContext, err);
}

SHIM void ucnv_setFromUCallBack_48(UConverter* converter, UConverterFromUCallback newAction,
                                   const void* newContext, UConverterFromUCallback* oldAction,
                                   const void** oldContext, UErrorCode* err) {
    ucnv_setFromUCallBack(converter, newAction, newContext, oldAction, oldContext, err);
}

SHIM void ucnv_convertEx_48(UConverter* targetCnv, UConverter* sourceCnv, char** target,
                            const char* targetLimit, const char** source,
                            const char* sourceLimit, UChar* pivotStart, UChar** pivotSource,
                            UChar** pivotTarget, const UChar* pivotLimit, UBool reset,
                            UBool flush, UErrorCode* pErrorCode) {
    ucnv_convertEx(targetCnv, sourceCnv, target, targetLimit, source, sourceLimit, pivotStart,
                   pivotSource, pivotTarget, pivotLimit, reset, flush, pErrorCode);
}

SHIM void UCNV_FROM_U_CALLBACK_STOP_48(const void* context, UConverterFromUnicodeArgs* fromUArgs,
                                       const UChar* codeUnits, int32_t length,
                                       UChar32 codePoint, UConverterCallbackReason reason,
                                       UErrorCode* err) {
    UCNV_FROM_U_CALLBACK_STOP(context, fromUArgs, codeUnits, length, codePoint, reason, err);
}

SHIM void UCNV_TO_U_CALLBACK_STOP_48(const void* context, UConverterToUnicodeArgs* toUArgs,
                                     const char* codeUnits, int32_t length,
                                     UConverterCallbackReason reason, UErrorCode* err) {
    UCNV_TO_U_CALLBACK_STOP(context, toUArgs, codeUnits, length, reason, err);
}
