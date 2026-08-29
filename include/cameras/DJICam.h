// ===================================================================
//  DJICam.h — DJI Osmo Action (gen1 / HiSilicon) driver over Wi-Fi.
//
//  Camera AP gateway is 192.168.2.1. Control is the HiMobileCam
//  hisnet CGI (GET /cgi-bin/hisnet/*.cgi), the HTTP plane DJI shipped
//  on the original Osmo Action. NetworkTask joins the AP, then this
//  driver runs the handshake and verbs on Core 0 — no delay(), no
//  Arduino String.
// ===================================================================
#pragma once

#include <cstddef>
#include <cstdint>

#include "ActionCamera.h"

class DJICam final : public ActionCamera {
public:
    DJICam() = default;
    ~DJICam() override = default;

    bool connect() override;
    void disconnect() override;
    bool startRecording() override;
    bool stopRecording() override;
    bool switchMode() override;
    bool powerOff() override;
    bool pollStatus(CamStatus& out) override;

    const char* name() const override { return "DJI"; }
    const char* ssid() const override;
    const char* password() const override;
    CameraModel model() const override { return CameraModel::DJI; }

private:
    // GET `path`; on HTTP 200 copies up to bufLen-1 body bytes into
    // `buf` (always null-terminated). Pass nullptr to discard the body.
    bool fetch(const char* path, char* buf, size_t bufLen);

    // 0 = Video (NORM_REC), 1 = Photo (SING_PHOTO).
    uint8_t m_mode = 0;
};
