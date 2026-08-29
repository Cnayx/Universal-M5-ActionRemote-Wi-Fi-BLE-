#include "cameras/GoProWiFiCam.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClient.h>

#include <cstdio>

#include "AppConfig.h"

namespace {

constexpr char kBase[] = "http://10.5.5.9";

constexpr char kPathShutterStart[] = "/gp/gpControl/command/shutter?p=1";
constexpr char kPathShutterStop[]  = "/gp/gpControl/command/shutter?p=0";
constexpr char kPathModeVideo[]    = "/gp/gpControl/command/mode?p=0";
constexpr char kPathModePhoto[]    = "/gp/gpControl/command/mode?p=1";
constexpr char kPathSleep[]        = "/gp/gpControl/command/system/sleep";
constexpr char kPathStatus[]       = "/gp/gpControl/status";

void configureLenient(HTTPClient& http) {
    http.setReuse(false);
    http.setConnectTimeout(static_cast<int32_t>(cfg::net::kHttpTimeoutMs));
    http.setTimeout(static_cast<uint16_t>(cfg::net::kHttpTimeoutMs));
}

void buildUrl(char (&out)[128], const char* path) {
    snprintf(out, sizeof(out), "%s%s", kBase, path);
}

}  // namespace

const char* GoProWiFiCam::ssid() const     { return cfg::cams::kGoPro.ssid; }
const char* GoProWiFiCam::password() const { return cfg::cams::kGoPro.pass; }

bool GoProWiFiCam::sendSimpleCommand(const char* path) {
    char url[128];
    buildUrl(url, path);

    WiFiClient client;
    HTTPClient http;
    configureLenient(http);

    bool ok = false;
    for (uint8_t attempt = 0;
         attempt <= cfg::net::kHttpRetryCount && !ok; ++attempt) {
        if (!http.begin(client, url)) {
            continue;
        }
        ok = (http.GET() == HTTP_CODE_OK);
        http.end();
    }
    return ok;
}

bool GoProWiFiCam::connect() {
    return sendSimpleCommand(kPathStatus);
}

void GoProWiFiCam::disconnect() {
    m_recording = false;
}

bool GoProWiFiCam::startRecording() {
    return sendSimpleCommand(kPathShutterStart);
}

bool GoProWiFiCam::stopRecording() {
    return sendSimpleCommand(kPathShutterStop);
}

bool GoProWiFiCam::switchMode() {
    m_mode = static_cast<uint8_t>(1u - m_mode);
    return sendSimpleCommand(m_mode == 0 ? kPathModeVideo : kPathModePhoto);
}

bool GoProWiFiCam::powerOff() {
    return sendSimpleCommand(kPathSleep);
}

bool GoProWiFiCam::pollStatus(CamStatus& out) {
    char url[128];
    buildUrl(url, kPathStatus);

    WiFiClient client;
    HTTPClient http;
    configureLenient(http);

    if (!http.begin(client, url)) {
        return false;
    }
    if (http.GET() != HTTP_CODE_OK) {
        http.end();
        return false;
    }

    JsonDocument filter;
    filter["status"]["70"] = true;
    filter["status"]["10"] = true;

    JsonDocument doc;
    const DeserializationError err = deserializeJson(
        doc, *http.getStreamPtr(), DeserializationOption::Filter(filter));
    http.end();

    if (err) {
        return false;
    }

    const int battery = doc["status"]["70"] | -1;
    out.batteryPct = (battery >= 0 && battery <= 100)
                         ? static_cast<uint8_t>(battery)
                         : CamStatus::kBatteryUnknown;

    m_recording   = (doc["status"]["10"] | 0) != 0;
    out.recording = m_recording;
    out.model     = model();
    snprintf(out.camName, sizeof(out.camName), "%s", name());
    return true;
}
