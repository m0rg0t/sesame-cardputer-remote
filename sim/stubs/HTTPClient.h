#pragma once

#include "Arduino.h"
#include "WiFi.h"

#include <functional>

constexpr int HTTP_CODE_OK = 200;

class HTTPClient {
public:
    // The simulator stays offline. Tests can supply responses to the firmware.
    inline static std::function<int(const String&, const String&, String&)> respond;

    void setConnectTimeout(int) {}
    void setTimeout(int) {}
    bool begin(WiFiClient&, const String&, int, const String& path)
    {
        path_ = path;
        return true;
    }
    void collectHeaders(const char* keys[], std::size_t count)
    {
        for (std::size_t i = 0; i < count; ++i) {
            if (String(keys[i]) == "X-Motion-Id") collectMotionId_ = true;
        }
    }
    String header(const char* name) const
    {
        return collectMotionId_ && String(name) == "X-Motion-Id" ? motionId_ : String();
    }
    int GET() { return respond ? respond(path_, {}, motionId_) : 503; }
    int POST(const String& body) { return respond ? respond(path_, body, motionId_) : 503; }
    String getString() const { return {}; }
    void addHeader(const char*, const char*) {}
    void end() { motionId_ = ""; }

private:
    String path_;
    String motionId_;
    bool collectMotionId_ = false;
};
