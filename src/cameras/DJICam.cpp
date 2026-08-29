#include "cameras/DJICam.h"

#include <HTTPClient.h>
#include <WiFiClient.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "AppConfig.h"

namespace {

// DJI Osmo Action AP gateway.
constexpr char kBase[] = "http://192.168.2.1";

// HiSilicon HiMobileCam / hisnet CGI — original Osmo Action HTTP plane.
constexpr char kPathClient[]     = "/cgi-bin/hisnet/client.cgi";
constexpr char kPathDeviceAttr[] = "/cgi-bin/hisnet/getdeviceattr.cgi";
constexpr char kPathWorkState[]  = "/cgi-bin/hisnet/getworkstate.cgi";
constexpr char kPathBattery[]    = "/cgi-bin/hisnet/getbatterycapacity.cgi";
constexpr char kPathCmdStart[]   = "/cgi-bin/hisnet/workmodecmd.cgi?-cmd=start";
constexpr char kPathCmdStop[]    = "/cgi-bin/hisnet/workmodecmd.cgi?-cmd=stop";
constexpr char kPathClick[]      = "/cgi-bin/hisnet/sendclickkey.cgi";
constexpr char kPathModeVideo[]  = "/cgi-bin/hisnet/setworkmode.cgi?-workmode=NORM_REC";
constexpr char kPathModePhoto[]  = "/cgi-bin/hisnet/setworkmode.cgi?-workmode=SING_PHOTO";
constexpr char kPathSuspend[]    = "/cgi-bin/hisnet/setworkmode.cgi?-workmode=SUSPEND";

// Pull an integer after `key` (hisnet `var capacity="80";` or `capacity=80`).
int parseQuotedInt(const char* body, const char* key) {
    const char* p = strstr(body, key);
    if (p == nullptr) {
        return -1;
    }
    p += strlen(key);
    while (*p == '=' || *p == '"' || *p == ' ' || *p == ':') {
        ++p;
    }
    if (*p < '0' || *p > '9') {
        return -1;
    }
    return atoi(p);
}

bool bodyHas(const char* body, const char* token) {
    return strstr(body, token) != nullptr;
}

}  // namespace

const char* DJICam::ssid() const     { return cfg::cams::kDJI.ssid; }
const char* DJICam::password() const { return cfg::cams::kDJI.pass; }

bool DJICam::fetch(const char* path, char* buf, size_t bufLen) {
    char url[160];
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
        Stream* s = http.getStreamPtr();
        const size_t n = s->readBytes(buf, bufLen - 1);
        buf[n] = '\0';
    } else if (buf != nullptr && bufLen > 0) {
        buf[0] = '\0';
    }
    http.end();
    return ok;
}

bool DJICam::connect() {
    // Optional client register (some firmwares require it; others 200
    // with an empty body). Probe deviceattr, then workstate as fallback.
    (void)fetch(kPathClient, nullptr, 0);

    char body[256];
    if (fetch(kPathDeviceAttr, body, sizeof(body))) {
        m_mode = 0;
        return true;
    }
    return fetch(kPathWorkState, body, sizeof(body));
}

void DJICam::disconnect() {
    m_recording = false;
}

bool DJICam::startRecording() {
    if (m_mode == 1) {
        // Photo: sendclickkey is the shutter; workmodecmd start also
        // captures on SING_PHOTO. Seed m_recording so toggleRecord()
        // flips the cache back to false after the one-shot.
        const bool ok = fetch(kPathClick, nullptr, 0) ||
                        fetch(kPathCmdStart, nullptr, 0);
        if (ok) {
            m_recording = true;
        }
        return ok;
    }
    return fetch(kPathCmdStart, nullptr, 0);
}

bool DJICam::stopRecording() {
    if (m_mode == 1) {
        return true;
    }
    return fetch(kPathCmdStop, nullptr, 0);
}

bool DJICam::switchMode() {
    m_mode = static_cast<uint8_t>(1u - m_mode);
    return fetch(m_mode == 0 ? kPathModeVideo : kPathModePhoto, nullptr, 0);
}

bool DJICam::powerOff() {
    return fetch(kPathSuspend, nullptr, 0);
}

bool DJICam::pollStatus(CamStatus& out) {
    char body[256];
    const bool batOk = fetch(kPathBattery, body, sizeof(body));
    if (batOk) {
        const int cap = parseQuotedInt(body, "capacity");
        out.batteryPct = (cap >= 0 && cap <= 100)
                             ? static_cast<uint8_t>(cap)
                             : CamStatus::kBatteryUnknown;
    } else {
        out.batteryPct = CamStatus::kBatteryUnknown;
    }

    const bool stOk = fetch(kPathWorkState, body, sizeof(body));
    if (stOk) {
        // hisnet: var workstate="IDLE"|"WORKING". Avoid matching
        // "REC" inside workmode names like NORM_REC.
        if (bodyHas(body, "WORKING") || bodyHas(body, "working")) {
            m_recording = true;
        } else if (bodyHas(body, "IDLE") || bodyHas(body, "idle")) {
            m_recording = false;
        }
    }

    out.recording = m_recording;
    out.model     = model();
    snprintf(out.camName, sizeof(out.camName), "%s", name());
    return batOk || stOk;
}
