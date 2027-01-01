/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Asks the DRM service for Widevine: what it is, and whether a session can be opened.
 */
#include <stdio.h>

#include <binder/IServiceManager.h>
#include <binder/ProcessState.h>
#include <media/IDrm.h>
#include <media/IMediaDrmService.h>
#include <media/drm/DrmAPI.h>
#include <media/stagefright/MediaErrors.h>

using namespace android;

static const uint8_t WIDEVINE[16] = { 0xed, 0xef, 0x8b, 0xa9, 0x79, 0xd6, 0x4a, 0xce,
                                      0xa3, 0xc8, 0x27, 0xdc, 0xd5, 0x1d, 0x21, 0xed };

int main()
{
    ProcessState::self()->startThreadPool();
    sp<IMediaDrmService> service = interface_cast<IMediaDrmService>(
            defaultServiceManager()->getService(String16("media.drm")));
    sp<IDrm> drm = service != NULL ? service->makeDrm() : NULL;
    if (drm == NULL) {
        printf("no DRM service\n");
        return 1;
    }
    for (const char *mime : { "", "video/mp4", "video/webm", "audio/mp4" })
        printf("supported %s: %d\n", mime, drm->isCryptoSchemeSupported(WIDEVINE, String8(mime)));
    status_t err = drm->createPlugin(WIDEVINE, String8("widevine_test"));
    printf("createPlugin: %d\n", err);
    if (err)
        return 1;
    for (const char *name : { "vendor", "version", "description", "algorithms", "securityLevel",
                              "systemId", "hdcpLevel", "maxNumberOfSessions" }) {
        String8 value;
        err = drm->getPropertyString(String8(name), value);
        printf("%s: %s (%d)\n", name, value.string(), err);
    }
    Vector<uint8_t> session;
    err = drm->openSession(DrmPlugin::kSecurityLevelMax, session);
    printf("openSession: %d%s, %zu bytes\n", err,
           err == ERROR_DRM_NOT_PROVISIONED ? " (not provisioned yet)" : "", session.size());
    if (!err)
        drm->closeSession(session);
    if (err == ERROR_DRM_NOT_PROVISIONED) {
        Vector<uint8_t> request;
        String8 url;
        err = drm->getProvisionRequest(String8(""), String8(""), request, url);
        printf("getProvisionRequest: %d, %zu bytes\n", err, request.size());
    }
    drm->destroyPlugin();
    return err != OK;
}
