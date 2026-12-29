#pragma once

// Run the real input and HTTP code with the native simulator's clock and keys.
int testMotion()
{
    std::vector<String> requests;
    String id = "af02";
    int response = 200;
    HTTPClient::respond = [&](const String& path, const String& body, String& header) {
        if (body.length()) header = id;
        requests.push_back(body.length() ? path + " " + body : path);
        return response;
    };
    const auto expect = [&](std::initializer_list<String> expected) {
        if (requests != std::vector<String>(expected)) {
            std::fprintf(stderr, "Unexpected motion requests\nExpected:\n");
            for (const auto& r : expected) std::fprintf(stderr, "  %s\n", r.c_str());
            std::fprintf(stderr, "Received:\n");
            for (const auto& r : requests) std::fprintf(stderr, "  %s\n", r.c_str());
            std::exit(1);
        }
        requests.clear();
    };
    auto& keyboard = M5Cardputer.Keyboard;
    const auto tick = [&](std::uint32_t ms = 0) {
        gSimMillis += ms;
        serviceInput();
        serviceMovement();
        keyboard.changed = false;
        M5Cardputer.BtnA.pressed = false;
    };
    const auto key = [&](char direction = 0, bool fn = false, bool space = false) {
        keyboard.keys = {};
        if (direction) keyboard.keys.word.push_back(direction);
        keyboard.keys.fn = fn;
        keyboard.keys.space = space;
        keyboard.changed = true;
        tick();
    };
    const String start = "/api/command {\"command\":\"forward\"}";
    const String stop = "/api/command {\"command\":\"stop\"}";

    // Hold across both millis() rollover and the robot's 1.2 s deadline.
    gSimMillis = UINT32_MAX - 125;
    key('W');
    tick(299);
    expect({start});
    for (int i = 0; i < 5; ++i) {
        tick(i == 0 ? 1 : 300);
        expect({"/cmd?hold=af02"});
    }
    key();
    tick(500);
    expect({"/cmd?release=af02"});

    id = "0";
    const char* directions[] = {"forward", "left", "backward", "right"};
    for (int i = 0; i < 4; ++i) {
        for (bool fn : {false, true}) {
            key(fn ? ";,./"[i] : "wasd"[i], fn);
            tick(300);
            key();
            expect({String("/api/command {\"command\":\"") + directions[i] + "\"}",
                    "/cmd?hold=0", "/cmd?release=0"});
        }
    }

    // A replacement walk or a dropped refresh must end this hold. A later
    // keyboard change with W still down cannot restart it or stop its owner.
    id = "deadbeef";
    for (int error : {409, -1}) {
        key('w');
        response = error;
        tick(300);
        response = 200;
        key('w');
        tick(600);
        key();
        expect({start, "/cmd?hold=deadbeef"});
    }

    for (bool go : {false, true}) {
        key('w');
        M5Cardputer.BtnA.pressed = go;
        key('w', false, !go);
        key('w');
        tick(300);
        key();
        expect({start, stop});
    }

    // A rejected start must not retry until a fresh press. A stale release
    // must never fall back to the global stop used by older robots.
    response = 409;
    key('w');
    response = 200;
    key('w');
    tick(300);
    key();
    expect({start});
    key('w');
    response = 409;
    key();
    response = 200;
    expect({start, "/cmd?release=deadbeef"});

    key('w');
    WiFi.connected = false;
    tick(300);
    WiFi.connected = true;
    key('w');
    tick(300);
    key();
    expect({start});

    // Legacy firmware has no ID. Even a missed keyboard edge needs one stop.
    id = "";
    key('w');
    tick(1500);
    keyboard.keys.word.clear();
    tick();
    expect({start, stop});

    for (const auto* malformed : {"a&b", "123456789", "abc&stop=1"}) {
        id = malformed;
        key('w');
        tick(300);
        key();
        expect({start});
    }
    HTTPClient::respond = nullptr;
    std::puts("Motion compatibility checks passed");
    return 0;
}
