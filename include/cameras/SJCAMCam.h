// ===================================================================
//  SJCAMCam.h — SJCAM driver over the Novatek NT96xxx HTTP command
//  protocol (SJ4000/SJ5000/SJ8/SJ10 families and most clones).
//  Camera AP gateway is fixed at 192.168.1.254; commands are GET
//  requests of the form /?custom=1&cmd=NNNN[&par=N] answered with a
//  small XML fragment. Parsed with a fixed buffer — no XML library.
// ===================================================================
#pragma once
#include <cstddef>
#include <cstdint>
#include "ActionCamera.h"

class SJCAMCam final : public ActionCamera {
public:
    SJCAMCam() = default;
    ~SJCAMCam() override = default;

    bool connect() override;
    void disconnect() override;
    bool startRecording() override;
    bool stopRecording() override;
    bool switchMode() override;
    bool powerOff() override;
    bool pollStatus(CamStatus& out) override;

    const char* name() const override { return "SJCAM"; }
    const char* ssid() const override;
    const char* password() const override;
    CameraModel model() const override { return CameraModel::SJCAM; }

private:
    // GET `path`; on HTTP 200 copies up to sizeof(buf)-1 body bytes
    // into `buf` (always null-terminated). Pass nullptr to discard.
    bool fetch(const char* path, char* buf, size_t bufLen);

    // 0 = Photo (cmd=3001&par=0 / shutter cmd=1001)
    // 1 = Video (cmd=3001&par=1 / rec cmd=2001)
    uint8_t m_mode = 1;
};
