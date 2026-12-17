#include "control_log.hpp"

#include <cstdio>

namespace openshd {

const char* result_name(Result result) {
    switch (result) {
        case Result::ok: return "ok";
        case Result::invalid: return "invalid";
        case Result::unavailable: return "unavailable";
        case Result::busy: return "busy";
    }
    return "invalid";
}

const char* menu_name(Menu menu) {
    switch (menu) {
        case Menu::home: return "home";
        case Menu::actions: return "actions";
        case Menu::channels: return "channels";
        case Menu::volume: return "volume";
        case Menu::brightness: return "brightness";
        case Menu::demo: return "demo";
        case Menu::join_party: return "join-party";
    }
    return "home";
}

void log_control(const App& app, const char* input, const char* change, Result result) {
    const auto& rx = app.receiving();
    std::printf("INPUT %s %s result=%s menu=%s channel=%s target=%s volume=%u tx=%s rx=%s led=%s demo=%s menu_ms=%lu\n",
                input, change, result_name(result), menu_name(app.menu()), channel_name(app.channel()).data(),
                app.destination().c_str(), app.volume(), app.transmitting() ? "on" : "off",
                rx ? rx->sender.c_str() : "-", led_effect_name(app.led_effect()),
                app.menu() == Menu::demo ? demo_mode_name(app.demo_mode()).data() : "-",
                static_cast<unsigned long>(app.menu_remaining_ms()));
}

}  // namespace openshd
