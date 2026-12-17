#include "simulator.hpp"
#include "control_log.hpp"

#include <array>
#include <cstdio>

#include "driver/uart.h"
#include "sdkconfig.h"

namespace openshd {
namespace {

constexpr uart_port_t console = UART_NUM_0;
constexpr size_t line_limit = 128;
constexpr uart_port_t bravo_link = UART_NUM_1;
constexpr int bravo_link_tx = 17;
constexpr int bravo_link_rx = 18;

constexpr uint8_t demo_waveform(LedEffect effect) {
    switch (effect) {
        case LedEffect::party: return 3;
        case LedEffect::squad: return 11;
        case LedEffect::direct: return 2;
        case LedEffect::channel_preview: return 20;
        case LedEffect::menu_preview: return 20;
        case LedEffect::volume: return 6;
        case LedEffect::low_battery: return 15;
        case LedEffect::transmit: return 14;
        case LedEffect::receive: return 29;
        case LedEffect::startup: return 82;
        case LedEffect::standby: return 63;
        case LedEffect::rogue: return 12;
        case LedEffect::recovery: return 94;
        case LedEffect::pulse: return 52;
        case LedEffect::dark_zone: return 53;
        case LedEffect::banshee: return 10;
        case LedEffect::jammer: return 84;
        case LedEffect::listening: return 69;
        case LedEffect::processing: return 30;
        case LedEffect::speaking: return 122;
        case LedEffect::battery: return 62;
        case LedEffect::charging: return 106;
        case LedEffect::brightness: return 25;
        case LedEffect::accessory_scan: return 108;
        case LedEffect::confirmation: return 1;
        case LedEffect::error: return 16;
        case LedEffect::compass: return 2;
        case LedEffect::ready_check: return 3;
        case LedEffect::count: return 0;
    }
    return 0;
}

static_assert([] {
    for (int i = 0; i < static_cast<int>(LedEffect::count); ++i) {
        const auto waveform = demo_waveform(static_cast<LedEffect>(i));
        if (waveform < 1 || waveform > 123 || waveform == 118) return false;
    }
    return true;
}(), "Every LED demo needs a finite DRV2605L waveform");

}  // namespace

Ports Simulator::ports(Transport* radio) {
    return {this, this, this, this, this, radio};
}

bool Simulator::start() {
    uart_ready_ = uart_driver_install(console, 512, 0, 0, nullptr, 0) == ESP_OK;
    i2c_master_bus_config_t config{};
    config.i2c_port = I2C_NUM_0;
    config.sda_io_num = GPIO_NUM_5;
    config.scl_io_num = GPIO_NUM_6;
    config.clk_source = I2C_CLK_SRC_DEFAULT;
    config.glitch_ignore_cnt = 7;
    config.flags.enable_internal_pullup = 1;
    i2c_master_bus_handle_t bus{};
    if (i2c_new_master_bus(&config, &bus) == ESP_OK) {
        if (!haptic_.start(bus)) std::puts("HAPTIC I2C initialization failed");
        if (!imu_.start(bus)) std::puts("IMU I2C initialization failed");
    } else std::puts("Simulator I2C bus initialization failed");
    return uart_ready_;
}

void Simulator::play(const Playback& request) {
    // The simulator generates an original PCM fixture for the decoder-to-envelope interface.
    pending_playback_ms_ = 300 + request.message.size() * 25;
    std::printf("ISAC says: %s\n", request.message.c_str());
    const char* source = "generic";
    if (request.clip.source == AssetSource::sd) source = "sd";
    if (request.clip.source == AssetSource::flash) source = "flash";
    std::printf("AUDIO %s %s %s volume=%u priority=%s\n", cue_name(request.cue).data(),
                source, request.clip.asset.c_str(), request.volume,
                request.priority == Priority::alert ? "alert" : "normal");
}

void Simulator::listen() {
    std::puts("ISAC says: Listening.");
    std::puts("SPEECH listening");
}

void Simulator::pulse() {
    std::puts("HAPTIC pulse");
    haptic_.enqueue(SimHaptic::Operation::play, 1);
}

void Simulator::preview_haptics(const App& app, uint32_t now) {
    using Operation = SimHaptic::Operation;
    const auto effect = demo_haptics_ && app.demo_playing() &&
                        !app.transmitting() && !app.receiving() &&
                        !app.coordination().ready_check_active() ? app.demo_effect() : LedEffect::count;
    if (effect == LedEffect::count) {
        if (haptic_demo_effect_ != LedEffect::count && haptic_.enqueue(Operation::stop, 0, true)) {
            std::printf("HAPTIC demo effect=%s stop queued\n", led_effect_name(haptic_demo_effect_));
            haptic_demo_effect_ = LedEffect::count;
        }
        return;
    }

    const auto revision = app.animation_revision();
    if (effect != haptic_demo_effect_ || revision != haptic_demo_revision_) {
        haptic_demo_effect_ = effect;
        haptic_demo_revision_ = revision;
        haptic_demo_started_ = now;
        haptic_demo_next_cycle_ = 0;
    }
    const auto period = (led::duration_ms(effect) * 100 + CONFIG_OPENSHD_LED_SPEED - 1) /
                        CONFIG_OPENSHD_LED_SPEED;
    const auto cycle = (now - haptic_demo_started_) / period;
    const auto waveform = demo_waveform(effect);
    if (cycle >= haptic_demo_next_cycle_ && haptic_.enqueue(Operation::play, waveform, true)) {
        if (haptic_demo_next_cycle_ == 0) {
            std::printf("HAPTIC demo effect=%s waveform=%u queued\n", led_effect_name(effect), waveform);
        }
        haptic_demo_next_cycle_ = cycle + 1;
    }
}

void print_state(const App& app, bool sd_mounted) {
    const auto battery = app.battery();
    const auto battery_text = battery ? std::to_string(battery->percent) : "absent";
    const auto& rx = app.receiving();
    std::printf("STATE agent=%s menu=%s channel=%s target=%s volume=%u tx=%s rx=%s battery=%s "
                "charging=%s accessory=%s sd=%s led=%s demo=%s\n",
                app.agent().c_str(), menu_name(app.menu()), channel_name(app.channel()).data(),
                app.destination().c_str(), app.volume(), app.transmitting() ? "on" : "off",
                rx ? rx->sender.c_str() : "-", battery_text.c_str(),
                battery && battery->charging ? "on" : "off",
                app.accessory_present() ? "present" : "absent", sd_mounted ? "mounted" : "absent",
                led_effect_name(app.led_effect()),
                app.menu() == Menu::demo ? demo_mode_name(app.demo_mode()).data() : "-");
}

void Simulator::imu_command(App& app, std::string_view line) {
    const auto operation = take_word(line);
    const auto argument = take_word(line);
    if (!take_word(line).empty()) std::puts("RESULT invalid");
    else if (operation == "status" && argument.empty()) {
        const auto view = app.orientation();
        std::printf("IMU time=%lu attitude=%s mag=%s calibrated=%s pitch=%.1f roll=%.1f heading=%.1f"
                    " accel_g=%.3f,%.3f,%.3f gyro_rad_s=%.3f,%.3f,%.3f\n",
                    static_cast<unsigned long>(view.sample.time_ms), view.attitude_valid ? "valid" : "unavailable",
                    view.sample.magnetic_valid ? "valid" : "unavailable",
                    view.sample.magnetic_calibrated ? "yes" : "no",
                    view.pitch_deg, view.roll_deg, view.magnetic_heading_deg.value_or(-1),
                    view.sample.acceleration_g.x, view.sample.acceleration_g.y, view.sample.acceleration_g.z,
                    view.sample.gyro_rad_s.x, view.sample.gyro_rad_s.y, view.sample.gyro_rad_s.z);
    } else if (operation == "calibration" && (argument == "on" || argument == "off")) {
        imu_calibrated_ = argument == "on";
        std::puts("RESULT ok");
    } else if (operation == "gesture" && (argument == "shake" || argument == "double-tap" || argument == "tilt")) {
        app.motion_gesture(argument == "shake" ? motion::Gesture::shake :
                           argument == "double-tap" ? motion::Gesture::double_tap : motion::Gesture::tilt);
        std::puts("RESULT ok");
    } else std::puts("RESULT invalid");
}

void Simulator::haptic_command(std::string_view line) {
    using Operation = SimHaptic::Operation;
    const auto command = take_word(line);
    const auto argument = take_word(line);
    const auto value = parse_unsigned(argument);
    if (!take_word(line).empty()) {
        std::puts("RESULT invalid");
        return;
    }
    bool queued;
    if (command == "demo" && (argument == "on" || argument == "off")) {
        demo_haptics_ = argument == "on";
        std::printf("HAPTIC demo %s\n", demo_haptics_ ? "on" : "off");
        return;
    }
    if (command == "play" && value && *value >= 1 && *value <= 123) {
        queued = haptic_.enqueue(Operation::play, *value);
    } else if (command == "rtp" && value && *value <= 255) {
        queued = haptic_.enqueue(Operation::real_time, *value);
    } else if (argument.empty() && command == "heartbeat") {
        queued = haptic_.enqueue(Operation::heartbeat);
    } else if (argument.empty() && command == "stop") {
        queued = haptic_.enqueue(Operation::stop);
    } else if (argument.empty() && command == "status") {
        queued = haptic_.enqueue(Operation::status);
    } else {
        std::puts("RESULT invalid");
        return;
    }
    if (queued && command != "status") {
        // Manual playback owns the motor until demo haptics are explicitly re-enabled.
        demo_haptics_ = false;
        haptic_demo_effect_ = LedEffect::count;
    }
    std::puts(queued ? "RESULT queued" : "RESULT unavailable");
}

void Simulator::command(App& app, bool sd_mounted, std::string_view line, uint32_t now) {
    const auto command_line = line;
    const auto verb = take_word(line);
    if (verb.empty()) return;
    if (verb == "bravo") {
        if (app.agent() != "240ac4000110" || line.empty() || !send_to_bravo(line)) {
            std::puts("RESULT Bravo relay unavailable");
        }
        return;
    }
    if (verb == "voice") {
        if (recognized_) {
            std::puts("RESULT busy");
            print_state(app, sd_mounted);
            return;
        }
        recognized_.emplace(line);
        recognized_at_ = now;
        app.request_animation(LedEffect::processing, 400);
        std::puts("SPEECH processing");
        return;
    }
    if (verb == "anim.list") {
        for (int i = 0; i <= static_cast<int>(LedEffect::count); ++i) {
            std::puts(demo_mode_name(static_cast<LedEffect>(i)).data());
        }
        return;
    }
    if (verb == "anim.status") {
        const auto effect = app.led_effect();
        const auto inputs = app.led_inputs(effect);
        std::printf("ANIM engine=1 effect=%s envelope=%u brightness=%u\n", led_effect_name(effect),
                    static_cast<unsigned>(inputs.envelope), inputs.brightness);
        return;
    }
    if (verb == "party.status" && take_word(line).empty()) {
        const auto& party = app.coordination();
        const auto& state = party.state();
        std::printf("PARTY code=%s instance=%s leader=%s members=%u ready=%s timer_ms=%lu\n",
                    state.code.empty() ? "-" : state.code.c_str(), state.instance.empty() ? "-" : state.instance.c_str(),
                    state.leader.empty() ? "-" : state.leader.c_str(), static_cast<unsigned>(state.members.size()),
                    party.ready_check_active() ? "on" : "off", static_cast<unsigned long>(party.remaining_ms()));
        return;
    }
    if (verb == "imu") return imu_command(app, line);
    if (verb == "haptic") return haptic_command(line);
    if (verb == "cmd" || verb.substr(0, 5) == "demo.") {
        const auto result = app.dispatch(verb == "cmd" ? line : command_line);
        std::printf("RESULT %s\n", result_name(result));
        print_state(app, sd_mounted);
        return;
    }
    if (verb == "rx") {
        const auto packet = parse_packet(line);
        std::puts(!packet ? "RESULT invalid" :
                  app.receive(*packet) ? "RESULT ok" : "RESULT filtered");
        print_state(app, sd_mounted);
        return;
    }

    const auto argument = take_word(line);
    const auto detail = take_word(line);
    if (!take_word(line).empty() || (verb != "battery" && !detail.empty())) {
        std::puts("RESULT invalid");
        return;
    }
    if (verb == "battery") {
        const auto percent = parse_unsigned(argument);
        if (argument == "absent" && detail.empty()) battery_.reset();
        else if (percent && *percent <= 100 && (detail == "charging" || detail == "discharging")) {
            battery_ = BatteryState{*percent, detail == "charging"};
        } else {
            std::puts("RESULT invalid");
            return;
        }
        app.battery_changed();
    } else if (verb == "accessory" && (argument == "attach" || argument == "detach")) {
        const bool attached = argument == "attach";
        if (accessory_ != attached) {
            accessory_ = attached;
            app.accessory_changed();
        }
    } else if (verb == "ptt" && (argument == "down" || argument == "up")) {
        const auto result = app.ptt(argument == "down");
        log_control(app, "ptt", argument == "down" ? "down" : "up", result);
        std::printf("RESULT %s\n", result_name(result));
        print_state(app, sd_mounted);
        return;
    } else if (verb == "turn" && (argument == "cw" || argument == "ccw")) {
        app.rotate(argument == "cw" ? 1 : -1);
        log_control(app, "encoder", argument == "cw" ? "cw" : "ccw");
    } else if (verb == "click" && argument.empty()) {
        app.click();
        log_control(app, "encoder-click", "tap");
    } else if (verb == "back" && argument.empty()) {
        app.back();
        log_control(app, "encoder-click", "hold");
    } else if (verb == "isac" && (argument.empty() || argument == "down" || argument == "up")) {
        if (argument.empty()) app.isac();
        else app.isac_button(argument == "down");
        log_control(app, "isac", argument.empty() ? "tap" : argument == "down" ? "down" : "up");
    } else if (verb == "status" && argument.empty()) {
        print_state(app, sd_mounted);
        return;
    } else if (verb == "help" && argument.empty()) {
        std::puts("voice <command> | cmd <command> | battery <0..100> <charging|discharging> "
                  "| battery absent | accessory <attach|detach> "
                  "| rx <begin|end> <party|squad|private> <target> <sender> <session> "
                  "| ptt <down|up> | turn <cw|ccw> | click | back | isac | status | anim.list | anim.status | demo.<effect>");
        std::puts("haptic play <1..123> | haptic rtp <0..255> | haptic heartbeat | haptic stop | haptic status | haptic demo <on|off>");
        std::puts("imu status | imu calibration <on|off> | imu gesture <shake|double-tap|tilt> | cmd compass <on|off>");
        return;
    } else {
        std::puts("RESULT invalid");
        return;
    }
    std::puts("RESULT ok");
    print_state(app, sd_mounted);
}

void Simulator::advance_audio(App& app, uint32_t now) {
    if (pending_playback_ms_) {
        playback_ms_ = pending_playback_ms_;
        pending_playback_ms_ = 0;
        playback_started_ = now;
    }
    const bool playing = now - playback_started_ < playback_ms_;
    app.set_audio_playing(playing);
    if ((!playing && app.led_effect() != LedEffect::speaking) || now - last_pcm_ < 10) return;
    last_pcm_ = now;

    // A varying tone and pauses act as synthetic decoded mono PCM at 16 kHz.
    constexpr int amplitudes[]{7000, 17500, 10000, 0, 23500, 12000, 4000, 0};
    const auto index = (now - playback_started_) / 95;
    const int amplitude = amplitudes[index % std::size(amplitudes)];
    std::array<int16_t, 160> pcm;
    for (size_t i = 0; i < pcm.size(); ++i) {
        const int ramp = static_cast<int>((i + now * 16U) % 80);
        const int triangle = ramp < 40 ? ramp - 20 : 60 - ramp;
        pcm[i] = static_cast<int16_t>(amplitude * triangle / 20);
    }
    app.submit_pcm(pcm.data(), pcm.size());
}

void Simulator::poll(App& app, bool sd_mounted, uint32_t now) {
    if (auto sample = imu_.take()) {
        sample->magnetic_calibrated &= imu_calibrated_;
        app.submit_motion(*sample);
    }
    advance_audio(app, now);
    if (recognized_ && now - recognized_at_ >= 250) {
        app.end_processing();
        std::printf("RESULT %s\n", result_name(app.dispatch(*recognized_)));
        recognized_.reset();
        print_state(app, sd_mounted);
    }
    if (!uart_ready_) return;
    poll_bravo();
    uint8_t bytes[64];
    const int count = uart_read_bytes(console, bytes, sizeof(bytes), 0);
    for (int i = 0; i < count; ++i) {
        const char c = static_cast<char>(bytes[i]);
        if (c == '\r' || c == '\n') {
            if (overflow_) std::puts("RESULT invalid line");
            else command(app, sd_mounted, line_, now);
            line_.clear();
            overflow_ = false;
        } else if (line_.size() == line_limit || (c != '\t' && (c < ' ' || c > '~'))) {
            overflow_ = true;
        } else if (!overflow_) {
            line_.push_back(c);
        }
    }
}

bool Simulator::send_to_bravo(std::string_view line) {
    if (!bravo_uart_ready_) {
        // GPIO17 and GPIO18 are used only by this virtual UART in the paired diagram.
        uart_config_t config{};
        config.baud_rate = 115200;
        config.data_bits = UART_DATA_8_BITS;
        config.parity = UART_PARITY_DISABLE;
        config.stop_bits = UART_STOP_BITS_1;
        config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
        config.source_clk = UART_SCLK_DEFAULT;
        if (uart_param_config(bravo_link, &config) != ESP_OK ||
            uart_set_pin(bravo_link, bravo_link_tx, bravo_link_rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK ||
            uart_driver_install(bravo_link, 1024, 512, 0, nullptr, 0) != ESP_OK) return false;
        bravo_uart_ready_ = true;
    }
    std::string command(line);
    command.push_back('\n');
    return uart_write_bytes(bravo_link, command.data(), command.size()) == static_cast<int>(command.size());
}

void Simulator::poll_bravo() {
    if (!bravo_uart_ready_) return;
    char bytes[256];
    const int count = uart_read_bytes(bravo_link, bytes, sizeof(bytes), 0);
    for (int i = 0; i < count; ++i) {
        const char byte = bytes[i];
        if (byte == '\n') {
            if (!bravo_line_.empty()) std::printf("BRAVO %s\n", bravo_line_.c_str());
            bravo_line_.clear();
        } else if (byte != '\r' && byte != '\0' && bravo_line_.size() < 512) {
            bravo_line_.push_back(byte);
        }
    }
}

}  // namespace openshd
