#include "cameras/SJCAMCam.h"

#include <HTTPClient.h>
#include <WiFiClient.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "AppConfig.h"

namespace {

constexpr char kBase[] = "http://192.168.1.254";

// Novatek / SJCAM HTTP command set (GET /?custom=1&cmd=NNNN[&par=N]).
constexpr char kCmdModePhoto[] = "/?custom=1&cmd=3001&par=0";
constexpr char kCmdModeMovie[] = "/?custom=1&cmd=3001&par=1";
constexpr char kCmdPhoto[]     = "/?custom=1&cmd=1001";
constexpr char kCmdRecStart[]  = "/?custom=1&cmd=2001&par=1";
constexpr char kCmdRecStop[]   = "/?custom=1&cmd=2001&par=0";
constexpr char kCmdPowerOff[]  = "/?custom=1&cmd=3007";
constexpr char kCmdBattery[]   = "/?custom=1&cmd=3019";

// Typical reply:
//   <Function><Cmd>3019</Cmd><Status>0</Status><Value>3</Value></Function>
// Extract the integer inside <Value>...</Value>; -1 if absent.
int parseXmlValue(const char* body) {
    const char* v = strstr(body, "<Value>");
    if (v == nullptr) {
        return -1;
    }
    return atoi(v + 7);  // strlen("<Value>")
}

// Battery levels are reported 0..4 (5 = on charger).
uint8_t levelToPercent(int level) {
    switch (level) {
        case 0: return 5;
        case 1: return 25;
        case 2: return 50;
        case 3: return 75;
        case 4: return 100;
        case 5: return 100;  // charging
        default: return CamStatus::kBatteryUnknown;
    }
}

}  // namespace

const char* SJCAMCam::ssid() const     { return cfg::cams::kSJCAM.ssid; }
const char* SJCAMCam::password() const { return cfg::cams::kSJCAM.pass; }

bool SJCAMCam::fetch(const char* path, char* buf, size_t bufLen) {
    char url[128];
    snprintf(url, sizeof(url), "%s%s", kBase, path);

    WiFiClient client;
    HTTPClient http;
    http.setReuse(false);
    http.setConnectTimeout(static_cast<int32_t>(cfg::net::kHttpTimeoutMs));
    http.setTimeout(static_cast<uint16_t>(cfg::net::kHttpTimeoutMs));

    if (!http.begin(client, url)) {
        return false;
    }
    const bool ok = (http.GET() == HTTP_CODE_OK);
    if (ok && buf != nullptr && bufLen > 1) {
        // Bounded stream read into the caller's fixed buffer — the
        // replies are <256 B, and this never allocates.
        Stream* s = http.getStreamPtr();
        const size_t n = s->readBytes(buf, bufLen - 1);
        buf[n] = '\0';
    } else if (buf != nullptr && bufLen > 0) {
        buf[0] = '\0';
    }
    http.end();
    return ok;
}

bool SJCAMCam::connect() {
    // Handshake: force movie mode. Confirms both link and protocol.
    char body[256];
    if (!fetch(kCmdModeMovie, body, sizeof(body))) {
        return false;
    }
    m_mode = 1;
    // Status 0 = accepted. Some firmwares omit the body on success,
    // so an empty 200 reply is also accepted (lenient posture).
    const char* st = strstr(body, "<Status>");
    return (st == nullptr) || (atoi(st + 8) == 0);
}

void SJCAMCam::disconnect() {
    m_recording = false;
}

bool SJCAMCam::startRecording() {
    if (m_mode == 0) {
        // Photo: cmd=1001 is a one-shot capture, not a REC session.
        // Seed m_recording so ActionCamera::toggleRecord()'s flip
        // leaves the cache false after the shutter fires.
        const bool ok = fetch(kCmdPhoto, nullptr, 0);
        if (ok) {
            m_recording = true;
        }
        return ok;
    }
    return fetch(kCmdRecStart, nullptr, 0);
}

bool SJCAMCam::stopRecording() {
    if (m_mode == 0) {
        return true;
    }
    return fetch(kCmdRecStop, nullptr, 0);
}

bool SJCAMCam::switchMode() {
    m_mode = static_cast<uint8_t>(1u - m_mode);
    return fetch(m_mode == 0 ? kCmdModePhoto : kCmdModeMovie, nullptr, 0);
}

bool SJCAMCam::powerOff() {
    return fetch(kCmdPowerOff, nullptr, 0);
}

bool SJCAMCam::pollStatus(CamStatus& out) {
    char body[256];
    if (!fetch(kCmdBattery, body, sizeof(body))) {
        return false;
    }
    out.batteryPct = levelToPercent(parseXmlValue(body));

    // The Novatek protocol has no universal "is recording" query across
    // SJCAM firmwares, so the REC state relies on the toggleRecord()
    // cache (commands are acknowledged, keeping the cache honest).
    out.recording = m_recording;

    out.model = model();
    snprintf(out.camName, sizeof(out.camName), "%s", name());
    return true;
}
