#include "openshd/app.hpp"
#include "party_lab.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

using namespace openshd;

#define CHECK(condition) do { \
    if (!(condition)) { \
        std::cerr << __FILE__ << ':' << __LINE__ << ": " << #condition << '\n'; \
        std::exit(EXIT_FAILURE); \
    } \
} while (false)

namespace {

struct Devices : Audio, Speech, Battery, Haptics, Accessory {
    std::vector<Playback> clips;
    unsigned listening{};
    unsigned pulses{};
    std::optional<BatteryState> battery{BatteryState{100, false}};
    bool attached{};

    Ports ports() { return {this, this, this, this, this, nullptr}; }
    void play(const Playback& request) override { clips.push_back(request); }
    void listen() override { ++listening; }
    void pulse() override { ++pulses; }
    std::optional<BatteryState> read() const override { return battery; }
    bool present() const override { return attached; }
};

struct Radio : Transport {
    std::vector<App*> listeners;
    std::vector<Packet> sent;
    bool available{true};

    bool send(const Packet& packet) override {
        if (!available) return false;
        sent.push_back(packet);
        const auto decoded = decode_packet(encode_packet(packet));
        CHECK(decoded);
        for (auto* listener : listeners) listener->receive(*decoded);
        return true;
    }
};

void dispatch() {
    Devices devices;
    Radio radio;
    auto ports = devices.ports();
    ports.radio = &radio;
    App app("alpha", ports);
    app.start();
    CHECK(devices.clips.back().cue == Cue::ready);
    app.isac();
    CHECK(devices.listening == 1);
    CHECK(app.dispatch("   PuLsE\t") == Result::ok);
    CHECK(devices.clips.back().cue == Cue::pulse && devices.pulses == 1);
    CHECK(app.dispatch("volume 75") == Result::ok);
    CHECK(app.dispatch("status") == Result::ok && devices.clips.back().volume == 75);
    CHECK(app.dispatch("volume 101") == Result::invalid && app.volume() == 75);
    CHECK(app.dispatch("volume 12x") == Result::invalid);
    CHECK(app.dispatch("volume -1") == Result::invalid);
    CHECK(app.dispatch("pulse unexpected") == Result::invalid);
    CHECK(app.dispatch("unknown") == Result::invalid);
    CHECK(app.dispatch("battery") == Result::ok && devices.clips.back().cue == Cue::battery);
    CHECK(devices.clips.back().message == "Battery at 100 percent.");
    devices.battery = BatteryState{10, false};
    app.battery_changed();
    app.battery_changed();
    CHECK(devices.clips.back().cue == Cue::low_battery);
    CHECK(devices.clips.back().message == "Battery low. 10 percent remaining.");
    CHECK(devices.clips.back().priority == Priority::alert && devices.pulses == 2);
    devices.battery = BatteryState{10, true};
    app.battery_changed();
    CHECK(devices.pulses == 2);
    devices.battery = BatteryState{10, false};
    app.battery_changed();
    CHECK(devices.pulses == 3);
    devices.attached = true;
    app.accessory_changed();
    CHECK(app.dispatch("accessory") == Result::ok && devices.clips.back().cue == Cue::accessory);
    devices.attached = false;
    app.accessory_changed();
    CHECK(app.dispatch("accessory") == Result::unavailable);
    CHECK(radio.sent.empty());
}

void menus() {
    Devices devices;
    App app("alpha", devices.ports());
    CHECK(app.menu() == Menu::home && app.channel() == Channel::party);
    app.rotate(-1);
    CHECK(app.channel() == Channel::party && app.led_effect() == LedEffect::party);
    app.click();
    CHECK(app.menu() == Menu::actions && app.menu_text() == "Channels");
    app.isac_button(true);
    CHECK(devices.clips.back().cue == Cue::menu && devices.clips.back().message == "Channels");
    app.rotate(1);
    CHECK(devices.clips.back().message == "Party" && devices.listening == 0);
    app.rotate(-1);
    app.isac_button(false);
    app.click();
    CHECK(app.menu_text() == "Select channel");
    app.click();
    CHECK(app.menu() == Menu::channels);
    app.rotate(1);
    CHECK(app.channel() == Channel::party);
    app.rotate(0);
    CHECK(app.channel() == Channel::party);
    app.click();
    CHECK(app.menu_text() == "Select channel");
    app.menu_button(true);
    app.tick(599);
    CHECK(app.menu_text() == "Select channel");
    app.tick(600);
    CHECK(app.menu_text() == "Channels");
    app.menu_button(false);
    CHECK(app.menu_text() == "Channels");
    for (int i = 0; i < 5; ++i) app.rotate(1);
    CHECK(app.menu_text() == "Device");
    app.click();
    app.click();
    CHECK(app.menu() == Menu::volume);
    CHECK(app.dispatch("volume 99") == Result::ok);
    app.rotate(1);
    app.rotate(1);
    CHECK(app.volume() == 100);
    CHECK(app.dispatch("volume 2") == Result::ok);
    app.rotate(-1);
    app.rotate(-1);
    CHECK(app.volume() == 0 && app.channel() == Channel::party);
    app.back();
    app.back();
    app.rotate(1);
    app.rotate(1);
    CHECK(app.menu_text() == "Demos");
    app.click();
    app.rotate(-1);
    CHECK(app.menu_text() == "Demo loop");
    app.click();
    CHECK(app.demo_playing() && app.led_effect() == LedEffect::party);
    CHECK(demo_mode_name(app.demo_mode()) == "demo.loop");
    app.tick(2599);
    CHECK(app.led_effect() == LedEffect::party);
    app.tick(2600);
    CHECK(app.led_effect() == LedEffect::squad);
    app.click();
    CHECK(!app.demo_playing() && app.menu_text() == "Paused loop");
    app.tick(14000);
    CHECK(app.led_effect() == LedEffect::party);
    app.click();
    CHECK(app.demo_playing() && app.led_effect() == LedEffect::squad);
    app.menu_button(true);
    app.tick(14600);
    CHECK(app.menu() == Menu::actions && app.menu_text() == "Navigation");
    app.menu_button(false);
    app.click();
    app.rotate(1);
    CHECK(app.menu_text() == "Squad");
    app.click();
    app.tick(20000);
    CHECK(app.demo_playing() && app.led_effect() == LedEffect::squad);
    CHECK(app.dispatch("join squad S8456") == Result::ok && app.menu() == Menu::home);
    CHECK(app.dispatch("channel party ops") == Result::ok);
    CHECK(app.dispatch("demo.jammer") == Result::ok && app.demo_playing());
    app.rotate(1);
    CHECK(app.menu() == Menu::home && app.channel() == Channel::squad);
    CHECK(app.dispatch("leave squad") == Result::ok);
    CHECK(app.dispatch("channel party open") == Result::ok);
    CHECK(app.dispatch("demo.lowbattery") == Result::ok);
    CHECK(app.dispatch("demo.invalid") == Result::invalid);
    CHECK(app.dispatch("demo.loop extra") == Result::invalid);
    app.tick(30000);
    CHECK(app.led_effect() == LedEffect::low_battery && app.volume() == 0 && app.channel() == Channel::party);
    CHECK(app.receive({Ptt::begin, Channel::party, "open", "bravo", 1}));
    CHECK(app.led_effect() == LedEffect::receive && app.demo_effect() == LedEffect::low_battery);
    CHECK(app.receive({Ptt::end, Channel::party, "open", "bravo", 1}));
    CHECK(app.led_effect() == LedEffect::low_battery);
    CHECK(app.dispatch("demo.loop") == Result::ok);
    CHECK(app.led_effect() == LedEffect::party);
    CHECK(app.dispatch("demo.stop") == Result::ok);
    CHECK(app.menu() == Menu::home);
    CHECK(app.led_effect() == LedEffect::party && app.volume() == 0);
    app.isac_button(true);
    app.isac_button(false);
    CHECK(devices.listening == 1);
    constexpr uint32_t wheel_at = 36000;
    app.tick(wheel_at);
    CHECK(app.dispatch("channel private bravo") == Result::ok);
    app.rotate(1);
    CHECK(app.channel() == Channel::direct && app.led_effect() == LedEffect::channel_preview);
    led::Engine ring;
    led::Pixels frame;
    ring.render(app.led_effect(), 0, app.led_inputs(app.led_effect()), frame);
    CHECK(frame[0].b > 0 && frame[0] == frame[8]);
    CHECK(app.dispatch("channel squad blue") == Result::ok);
    app.rotate(-1);
    CHECK(app.channel() == Channel::direct && app.destination() == "bravo");
    ring.render(app.led_effect(), 0, app.led_inputs(app.led_effect()), frame);
    CHECK(frame[0].g > 0 && frame[8].g == 0);
    app.tick(wheel_at + 200);
    ring.render(app.led_effect(), 0, app.led_inputs(app.led_effect()), frame);
    CHECK(frame[0].r > 0 && frame[0].g == 0 && frame[8].g > 0);
    const auto bright = frame;
    app.tick(wheel_at + 300);
    ring.render(app.led_effect(), 0, app.led_inputs(app.led_effect()), frame);
    CHECK(frame[0].r < bright[0].r && frame[8] == bright[8]);
    app.tick(wheel_at + 800);
    ring.render(app.led_effect(), 0, app.led_inputs(app.led_effect()), frame);
    CHECK(frame == bright);
    app.tick(wheel_at + 1600);
    CHECK(app.led_effect() == LedEffect::direct);
    CHECK(app.dispatch("channel party ops") == Result::ok);
    app.rotate(1);
    CHECK(app.channel() == Channel::squad);
    app.rotate(1);
    CHECK(app.channel() == Channel::direct && app.destination() == "bravo");
    app.rotate(1);
    CHECK(app.channel() == Channel::party && app.destination() == "ops");

    lab::Simulation sim(217);
    CHECK(sim.command(0, "create party channel 0217"));
    sim.advance(1300);
    auto& leader = sim.app(0);
    CHECK(sim.command(0, "channel squad blue"));
    leader.rotate(1);
    CHECK(leader.channel() == Channel::party && leader.destination() == leader.coordination().state().instance);
    leader.rotate(-1);
    CHECK(leader.channel() == Channel::squad);
    CHECK(sim.command(0, "leave party"));
    leader.rotate(1);
    CHECK(leader.channel() == Channel::squad && leader.destination() == "blue");
}

void animations() {
    using namespace led;
    Config config;
    config.pixels = 8;
    config.offset = 2;
    config.clockwise = false;
    config.ceiling = 200;
    Engine engine(config);
    Pixels pixels, start, other;
    Inputs input;
    input.wheel.colors = {Color::standby, Color::banshee, Color::dark_zone};
    input.wheel.count = 3;
    input.level = 25;
    engine.render(LedEffect::volume, 0, input, pixels);
    CHECK(pixels[2].b == 200 && pixels[1].b == 200);
    CHECK(pixels[0].b == 0 && pixels[3].b == 0 && pixels[8].b == 0);
    input.brightness = 50;
    engine.render(LedEffect::volume, 0, input, pixels);
    CHECK(pixels[2].b == 100);

    engine.render(LedEffect::low_battery, 0, input, start);
    engine.render(LedEffect::low_battery, 500, input, pixels);
    engine.render(LedEffect::low_battery, 1000, input, other);
    CHECK(pixels[0].r > start[0].r && start == other);

    constexpr Step scene[]{
        {Primitive::solid, 100, Color::rogue},
        {Primitive::fade, 201, Color::jammer, Color::off}
    };
    engine.render({scene, 2}, 99, true, input, pixels);
    CHECK(pixels[0].r == 100 && pixels[0].b == 0);
    engine.render({scene, 2}, 100, true, input, pixels);
    CHECK(pixels[0].b == 100);
    engine.render({scene, 2}, 301, false, input, pixels);
    CHECK(pixels[0].b == 0);
    engine.render({scene, 2}, 301, true, input, pixels);
    CHECK(pixels[0].r == 100);

    const auto lit = [](const Pixels& frame) {
        return std::count_if(frame.begin(), frame.end(), [](Rgb pixel) { return !(pixel == Rgb{}); });
    };
    input.level = 100;
    engine.render(LedEffect::pulse, 220, input, start);
    engine.render(LedEffect::pulse, 500, input, pixels);
    CHECK(lit(start) > 0 && lit(pixels) == engine.pixel_count() && lit(start) < lit(pixels));
    engine.render(LedEffect::pulse, 1199, input, pixels);
    CHECK(lit(pixels) == 0);
    engine.render(LedEffect::dark_zone, 0, input, start);
    engine.render(LedEffect::dark_zone, 500, input, pixels);
    CHECK(!(start == pixels) && lit(start) == lit(pixels));
    CHECK(std::all_of(pixels.begin(), pixels.end(), [](Rgb value) { return value.g == 0 && value.r == value.b; }));

    const Engine demo_ring;
    App navigation("nav");
    navigation.click();
    CHECK(navigation.menu_remaining_ms() == 3000 && navigation.led_effect() == LedEffect::menu_preview);
    demo_ring.render(navigation.led_effect(), 0, navigation.led_inputs(navigation.led_effect()), start);
    CHECK(start[0].r > start[0].b);
    navigation.tick(2999);
    CHECK(navigation.menu_remaining_ms() == 1);
    navigation.rotate(1);
    CHECK(navigation.menu_text() == "Party" && navigation.menu_remaining_ms() == 3000);
    navigation.tick(3099);
    demo_ring.render(navigation.led_effect(), 0, navigation.led_inputs(navigation.led_effect()), pixels);
    CHECK(pixels[0].b > pixels[0].r && pixels[0].b > pixels[2].b);
    navigation.rotate(-1);
    CHECK(navigation.menu_text() == "Channels");
    navigation.tick(6098);
    CHECK(navigation.menu_remaining_ms() == 1);
    navigation.tick(6099);
    CHECK(navigation.menu() == Menu::home && navigation.menu_remaining_ms() == 0);

    demo_ring.render(LedEffect::accessory_scan, 0, input, start);
    CHECK(start[8].g > 0 && start[0].g == 0);
    demo_ring.render(LedEffect::accessory_scan, 212, input, pixels);
    CHECK(pixels[4].g > 0 && pixels[4] == pixels[12] && pixels[0].g == 0 && pixels[8].g == 0);
    demo_ring.render(LedEffect::accessory_scan, 424, input, pixels);
    CHECK(pixels[0].g > 0 && pixels[8].g == 0);
    demo_ring.render(LedEffect::accessory_scan, 425, input, other);
    CHECK(other == pixels);
    demo_ring.render(LedEffect::accessory_scan, 637, input, pixels);
    CHECK(pixels[4].g > 0 && pixels[4] == pixels[12] && pixels[0].g == 0 && pixels[8].g == 0);
    demo_ring.render(LedEffect::accessory_scan, 849, input, pixels);
    CHECK(pixels == start);
    demo_ring.render(LedEffect::accessory_scan, 850, input, pixels);
    CHECK(pixels == start);

    demo_ring.render(LedEffect::transmit, 0, input, start);
    CHECK(start[8].r > 0 && start[0].r == 0);
    demo_ring.render(LedEffect::transmit, 410, input, pixels);
    CHECK(pixels[12].r > 0 && lit(pixels) > 1);
    CHECK(std::all_of(pixels.begin() + 1, pixels.begin() + 8, [](Rgb p) { return p == Rgb{}; }));
    demo_ring.render(LedEffect::transmit, 819, input, pixels);
    CHECK(pixels[0].r > 0 && pixels[8].r == 0);
    demo_ring.render(LedEffect::transmit, 820, input, pixels);
    CHECK(pixels == start);

    demo_ring.render(LedEffect::receive, 0, input, start);
    CHECK(start[0].g > 0 && start[8].g == 0);
    demo_ring.render(LedEffect::receive, 410, input, pixels);
    CHECK(pixels[4].g > 0 && lit(pixels) > 1);
    CHECK(std::all_of(pixels.begin() + 9, pixels.end(), [](Rgb p) { return p == Rgb{}; }));
    demo_ring.render(LedEffect::receive, 819, input, pixels);
    CHECK(pixels[8].g > 0 && pixels[0].g == 0);
    demo_ring.render(LedEffect::receive, 820, input, pixels);
    CHECK(pixels == start);

    constexpr Step sparkle[]{ {Primitive::sparkle, 1000, Color::white} };
    engine.render({sparkle, 1}, 391, true, input, pixels);
    engine.render({sparkle, 1}, 391, true, input, other);
    CHECK(pixels == other);
    bool varies = false;
    for (uint32_t t = 0; t < 1000; t += 90) {
        engine.render({sparkle, 1}, t, true, input, other);
        varies = varies || !(pixels == other);
    }
    CHECK(varies);

    PcmEnvelope envelope;
    constexpr int16_t full_scale[] = {-32768, 32767};
    envelope.submit(full_scale, 2);
    envelope.advance(100);
    CHECK(envelope.level() > 250);
    input.envelope = envelope.level();
    engine.render(LedEffect::speaking, 110, input, pixels);
    envelope.advance(280);
    CHECK(envelope.level() == 0);
    input.envelope = envelope.level();
    engine.render(LedEffect::speaking, 110, input, other);
    CHECK(pixels[0].r > other[0].r);

    input.north_on_ring_deg = 0.f;
    input.readiness = {Color::green, Color::rogue, Color::amber, Color::green};
    input.readiness_count = 4;
    for (int i = 0; i < static_cast<int>(LedEffect::count); ++i) {
        const auto effect = static_cast<LedEffect>(i);
        bool visible = false;
        for (uint32_t t = 0; t < duration_ms(effect); t += 25) {
            engine.render(effect, t, input, pixels);
            visible = visible || std::any_of(pixels.begin(), pixels.end(), [](Rgb color) {
                return !(color == Rgb{});
            });
        }
        CHECK(visible && demo_mode_name(effect).substr(0, 5) == "demo.");
    }

    Radio radio;
    Ports ports{};
    ports.radio = &radio;
    App app("alpha", ports);
    app.start();
    CHECK(app.led_effect() == LedEffect::startup);
    CHECK(app.dispatch("effect jammer") == Result::ok && app.led_effect() == LedEffect::jammer);
    CHECK(app.ptt(true) == Result::ok && app.led_effect() == LedEffect::transmit);
    app.tick(350);
    CHECK(radio.sent.size() == 2);
    CHECK(app.ptt(false) == Result::ok && app.led_effect() == LedEffect::jammer);
    CHECK(app.receive({Ptt::begin, Channel::party, "open", "bravo", 5}));
    CHECK(app.led_effect() == LedEffect::receive);
    CHECK(app.receive({Ptt::end, Channel::party, "open", "bravo", 5}));
    app.tick(1600);
    CHECK(app.led_effect() == LedEffect::party);
    CHECK(app.dispatch("accessory scan") == Result::ok);
    CHECK(app.led_effect() == LedEffect::accessory_scan);
    CHECK(!app.battery() && !app.accessory_present());
}

void voice_pack() {
    constexpr auto metadata = "version=1\r\nlanguage=en-US\r\ncodec=pcm_s16le\r\nsample_rate=16000\r\n";
    VoicePack pack;
    CHECK(pack.resolve(Cue::ready).source == AssetSource::flash);
    CHECK(pack.resolve(Cue::accessory).source == AssetSource::generic);
    CHECK(pack.load(std::string(metadata) + "ready=hello.raw\naccessory=accessory.raw\npulse=missing.raw\n"));
    const auto readable = [](std::string_view path) { return path == "hello.raw" || path == "accessory.raw"; };
    const auto ready = pack.resolve(Cue::ready, readable);
    CHECK(ready.source == AssetSource::sd && ready.asset == "hello.raw");
    CHECK(pack.resolve(Cue::accessory, readable).source == AssetSource::sd);
    CHECK(pack.resolve(Cue::pulse, readable).source == AssetSource::flash);
    CHECK(pack.resolve(Cue::accessory).source == AssetSource::generic);
    CHECK(!pack.load(std::string(metadata) + "ready=../escape.raw"));
    CHECK(!pack.load(std::string(metadata) + "ready=a.raw\nready=b.raw\n"));
    CHECK(!pack.load("version=2\n"));
    CHECK(!pack.load(std::string(manifest_limit + 1, 'x')));
    CHECK(pack.resolve(Cue::ready, readable).asset == "hello.raw");
    Devices devices;
    App app("alpha", devices.ports());
    app.set_voice_pack(pack, readable);
    app.start();
    CHECK(devices.clips.back().clip.source == AssetSource::sd);
    CHECK(pack.load(std::string(metadata) + "ready=replacement.raw\n"));
    CHECK(pack.resolve(Cue::accessory, readable).source == AssetSource::generic);
}

void channels() {
    Radio radio;
    Devices bravo_devices;
    auto bravo_ports = bravo_devices.ports();
    bravo_ports.radio = &radio;
    Ports ports{};
    ports.radio = &radio;
    App alpha("alpha", ports);
    App bravo("bravo", bravo_ports);
    App charlie("charlie", ports);
    radio.listeners = {&alpha, &bravo, &charlie};
    CHECK(bravo.channel_id(Channel::party) == "P0000" && bravo.channel_id(Channel::squad) == "S0000");
    CHECK(bravo.channel_id(Channel::direct).empty());
    CHECK(bravo.dispatch("create party channel P0000") == Result::invalid);
    CHECK(charlie.dispatch("channel squad red") == Result::ok);
    CHECK(alpha.ptt(true) == Result::ok && alpha.transmitting());
    CHECK(!alpha.receiving() && bravo.receiving() && !charlie.receiving());
    CHECK(bravo.receiving()->sender == "alpha");
    CHECK(bravo.ptt(true) == Result::busy);
    CHECK(alpha.dispatch("channel squad") == Result::busy);
    CHECK(!bravo.receive({Ptt::end, Channel::party, "open", "alpha", 9}));
    CHECK(!bravo.receive({Ptt::end, Channel::party, "open", "charlie", 1}));
    alpha.tick(299);
    CHECK(radio.sent.size() == 1);
    bravo.tick(300);
    alpha.tick(300);
    CHECK(radio.sent.size() == 2 && bravo_devices.clips.size() == 1);
    CHECK(alpha.ptt(false) == Result::ok && !bravo.receiving());
    CHECK(alpha.dispatch("channel squad blue") == Result::ok);
    CHECK(alpha.ptt(true) == Result::ok && !charlie.receiving());
    CHECK(charlie.dispatch("channel squad blue") == Result::ok);
    alpha.tick(600);
    CHECK(charlie.receiving() && !bravo.receiving());
    CHECK(alpha.ptt(false) == Result::ok);
    CHECK(alpha.dispatch("channel private") == Result::unavailable);
    CHECK(alpha.dispatch("channel private alpha") == Result::invalid);
    CHECK(alpha.dispatch("channel private bravo") == Result::ok);
    CHECK(bravo.dispatch("channel private alpha") == Result::ok);
    CHECK(charlie.dispatch("channel private alpha") == Result::ok);
    CHECK(alpha.ptt(true) == Result::ok);
    CHECK(bravo.receiving() && !charlie.receiving());
    radio.available = false;
    CHECK(alpha.ptt(false) == Result::unavailable && !alpha.transmitting());
    bravo.tick(1499);
    CHECK(bravo.receiving());
    bravo.tick(1500);
    CHECK(!bravo.receiving());
    CHECK(alpha.ptt(true) == Result::unavailable && !alpha.transmitting());

    CHECK(bravo.dispatch("channel squad S8456") == Result::ok && bravo.destination() == "8456");
    CHECK(bravo.active_channel_id() == "S8456" && bravo_devices.clips.back().message == "Channel set to squad 8456.");
    CHECK(bravo.dispatch("channel squad S0000") == Result::ok && bravo.destination() == "open");
    CHECK(bravo_devices.clips.back().message == "Channel set to squad open.");
    CHECK(bravo.dispatch("channel party P0000") == Result::ok && bravo.destination() == "open");
    CHECK(bravo_devices.clips.back().message == "Channel set to party open.");
    CHECK(bravo.dispatch("channel private alpha Acharlie") == Result::invalid);
    CHECK(bravo.dispatch("channel private alpha Abravo") == Result::ok && bravo.destination() == "alpha");
    CHECK(bravo.active_channel_id() == "Aalpha" && alpha.active_channel_id() == "Abravo");
    CHECK(bravo.dispatch("change agent id scout") == Result::ok);
    CHECK(bravo.agent() == "bravo" && bravo.agent_display_id() == "scout");
    CHECK(bravo.dispatch("block agent alpha") == Result::ok);
    CHECK(bravo.ptt(true) == Result::unavailable);
    CHECK(!bravo.receive({Ptt::begin, Channel::direct, "bravo", "alpha", 10}));
    CHECK(bravo.dispatch("unblock agent alpha") == Result::ok);
    CHECK(bravo.receive({Ptt::begin, Channel::direct, "bravo", "alpha", 11}));

    lab::Simulation sim(217);
    CHECK(sim.command(0, "create squad S8456"));
    CHECK(sim.command(1, "join squad S8456"));
    CHECK(sim.command(1, "change agent id scout"));
    sim.advance(100);
    CHECK(!sim.command(0, "change agent id scout"));
    CHECK(sim.command(2, "list squads"));
    CHECK(sim.events()[sim.events().size() - 2].detail == "Nearby squads. Squad 8456.");
    CHECK(sim.command(0, "channel private scout") && sim.app(0).destination() == "8121");
    CHECK(sim.command(0, "leave squad") && sim.app(0).channel() == Channel::direct);
    CHECK(sim.app(0).channel_id(Channel::squad) == "S0000");
}

void optional_hardware() {
    App app("alpha");
    app.start();
    app.isac();
    CHECK(app.dispatch("pulse") == Result::ok);
    CHECK(app.dispatch("battery") == Result::unavailable && !app.battery());
    CHECK(app.dispatch("accessory") == Result::unavailable && !app.accessory_present());
    CHECK(app.dispatch("channel squad") == Result::ok);
    CHECK(app.ptt(true) == Result::unavailable);
    Radio radio;
    Ports ports{};
    ports.radio = &radio;
    App with_radio("bravo", ports);
    CHECK(with_radio.ptt(true) == Result::ok);
    CHECK(with_radio.ptt(false) == Result::ok);
    CHECK(radio.sent.size() == 2);
}

void orientation() {
    using namespace motion;
    Service service;
    Sample sample{10, {0,0,1}, {}, {-35,0,-28}, true, true, true};
    CHECK(!service.update(sample));
    const auto east = service.read(10);
    CHECK(east.attitude_valid && east.magnetic_heading_deg && std::abs(*east.magnetic_heading_deg - 90) < .1);
    CHECK(east.north_on_ring_deg && std::abs(*east.north_on_ring_deg - 270) < .1 && !east.down_on_ring_deg);
    CHECK(!service.read(300).attitude_valid && !service.read(300).sample.magnetic_valid);

    sample.time_ms = 35;
    sample.magnetic_ut = {0,170,0};
    service.update(sample);
    CHECK(service.read(35).attitude_valid && !service.read(35).magnetic_heading_deg);
    sample.time_ms = 60;
    sample.magnetic_ut = {35,0,-28};
    service.update(sample);
    CHECK(!service.read(60).magnetic_heading_deg);
    sample.time_ms = 85;
    sample.magnetic_ut = {-35,0,-28};
    service.update(sample);
    CHECK(service.read(85).magnetic_heading_deg);
    sample.time_ms = 110;
    sample.magnetic_calibrated = false;
    service.update(sample);
    CHECK(service.read(110).attitude_valid && !service.read(110).magnetic_heading_deg);
    sample.time_ms = 135;
    sample.inertial_valid = false;
    service.update(sample);
    CHECK(!service.read(135).attitude_valid);

    Service tilted;
    sample = {20, {0,.707107f,.707107f}, {}, {}, true, false, false};
    tilted.update(sample);
    auto view = tilted.read(20);
    CHECK(std::abs(view.pitch_deg - 45) < .1 && !view.magnetic_heading_deg);
    CHECK(view.down_on_ring_deg && std::abs(*view.down_on_ring_deg - 180) < .1);

    Service gestures;
    sample = {0, {0,0,1}, {}, {}, true, false, false};
    gestures.update(sample);
    const auto at = [&](uint32_t time, float g) {
        sample.time_ms = time;
        sample.acceleration_g.z = g;
        return gestures.update(sample);
    };
    CHECK(!at(50, 3) && !at(80, 1) && !at(100, 3) && !at(125, 1));
    CHECK(at(250, 3) == Gesture::double_tap);
    CHECK(!at(275, 1) && !at(350, 3) && !at(400, 1) && !at(500, 3));
    CHECK(!at(700, 1) && !at(900, 1.9) && !at(925, 1));
    CHECK(at(1060, 1.9) == Gesture::shake);
    for (uint32_t time = 1085; time <= 1800; time += 25) at(time, 1);
    sample.acceleration_g = {0,.866025f,.5f};
    std::optional<Gesture> tilt;
    for (uint32_t time = 1825; time <= 2600; time += 25) {
        sample.time_ms = time;
        if (const auto event = gestures.update(sample)) tilt = event;
    }
    CHECK(tilt == Gesture::tilt);

    led::Engine engine;
    led::Inputs inputs;
    led::Pixels pixels;
    inputs.north_on_ring_deg = 348.75f;
    engine.render(LedEffect::compass, 0, inputs, pixels);
    CHECK(pixels[15].r > 0 && std::abs(pixels[15].r - pixels[0].r) <= 1 && pixels[1] == led::Rgb{});
    inputs.north_on_ring_deg = 360.f;
    engine.render(LedEffect::compass, 0, inputs, pixels);
    CHECK(pixels[0].r == 36 && pixels[15] == led::Rgb{});
    inputs.down_on_ring_deg = 90.f;
    engine.render(LedEffect::accessory_scan, 0, inputs, pixels);
    CHECK(pixels[4].g > pixels[8].g && pixels[12] == led::Rgb{});

    Devices devices;
    Radio radio;
    auto ports = devices.ports();
    ports.radio = &radio;
    App app("alpha", ports);
    CHECK(app.dispatch("compass on") == Result::unavailable);
    app.tick(50);
    app.submit_motion({50, {0,0,1}, {}, {-35,0,-28}, true, true, true});
    CHECK(app.dispatch("compass on") == Result::ok && app.led_effect() == LedEffect::compass);
    CHECK(devices.clips.back().cue == Cue::compass);
    CHECK(app.ptt(true) == Result::ok && app.led_effect() == LedEffect::transmit);
    app.motion_gesture(Gesture::shake);
    CHECK(devices.pulses == 0 && app.ptt(false) == Result::ok);
    app.set_audio_playing(true);
    app.motion_gesture(Gesture::shake);
    CHECK(devices.pulses == 0);
    app.set_audio_playing(false);
    app.motion_gesture(Gesture::double_tap);
    CHECK(devices.pulses == 1 && devices.clips.back().cue == Cue::gesture);
    app.tick(1000);
    CHECK(app.led_effect() != LedEffect::compass);
}

void ready_ring() {
    lab::Simulation sim;
    CHECK(sim.command(0, "create party channel 0217"));
    sim.advance(200);
    for (size_t n = 1; n < 4; ++n) CHECK(sim.command(n, "join party channel 0217"));
    sim.advance(1200);
    CHECK(sim.command(0, "switch to party channel"));
    CHECK(sim.command(2, "channel squad S8456"));
    CHECK(sim.command(0, "initiate ready check"));
    sim.advance(200);
    auto& first = sim.app(1);
    CHECK(first.ready_choice() == "Ready");
    first.rotate(-1);
    CHECK(first.ready_choice() == "Not ready");
    CHECK(sim.app(0).coordination().state().members[1].ready == 0);
    first.menu_button(true);
    sim.advance(100);
    first.menu_button(false);
    sim.app(3).click();
    auto& second = sim.app(2);
    second.rotate(1);
    CHECK(second.ready_choice() == "Not ready" && second.channel() == Channel::squad);
    CHECK(second.dispatch("switch to party channel") == Result::busy);
    second.rotate(-1);
    CHECK(second.ready_choice() == "Ready" && second.channel() == Channel::squad);
    sim.advance(300);

    led::Engine ring;
    led::Pixels reference, output;
    const auto& leader = sim.app(0);
    CHECK(leader.led_effect() == LedEffect::ready_check);
    const auto inputs = leader.led_inputs(leader.led_effect());
    CHECK(inputs.readiness_count == 4);
    ring.render(leader.led_effect(), 0, inputs, reference);
    CHECK(reference[15].g > reference[15].r && reference[13].r > 0 && reference[13].g == 0);
    CHECK(reference[11].r > reference[11].g && reference[11].g > 0 && reference[9].g > reference[9].r);
    CHECK(reference[14] == reference[15]);
    CHECK(reference[8].g > reference[9].g && reference[10].r > reference[11].r && reference[12].r > reference[13].r);
    CHECK(reference[2].g > reference[2].r && reference[6].r > reference[6].g);
    for (size_t n = 1; n < 4; ++n) {
        const auto& member = sim.app(n);
        CHECK(member.led_effect() == LedEffect::ready_check);
        ring.render(member.led_effect(), 200, member.led_inputs(member.led_effect()), output);
        CHECK(std::equal(reference.begin() + 8, reference.begin() + 16, output.begin() + 8));
        if (n == 1) CHECK(output[2].r > output[2].g && output[6].g > output[6].r);
        else CHECK(output == reference);
    }
    auto two_members = inputs;
    two_members.readiness_count = 2;
    ring.render(LedEffect::ready_check, 0, two_members, output);
    CHECK(std::all_of(output.begin() + 8, output.begin() + 12, [](auto pixel) { return pixel == led::Rgb{}; }));
    CHECK(std::equal(reference.begin() + 12, reference.begin() + 16, output.begin() + 12));
    CHECK(sim.app(0).ptt(true) == Result::ok);
    sim.advance(150);
    CHECK(sim.app(0).led_effect() == LedEffect::transmit && sim.app(1).led_effect() == LedEffect::receive);
    CHECK(sim.app(0).ptt(false) == Result::ok);
    sim.advance(150);
    CHECK(sim.app(1).led_effect() == LedEffect::ready_check);
    first.rotate(1);
    first.click();
    second.click();
    sim.advance(300);
    CHECK(!second.coordination().ready_check_active() && second.ready_choice().empty());
    second.rotate(1);
    CHECK(second.channel() == Channel::party);
}

void party() {
    lab::Simulation sim;
    sim.network.duplicate_percent = 100;
    sim.network.jitter_ms = 25;
    const auto state = [&](size_t who) -> const PartyState& { return sim.app(who).coordination().state(); };
    const auto heard = [&](std::string_view id, std::string_view words) {
        return std::count_if(sim.events().begin(), sim.events().end(), [&](const auto& event) {
            return event.kind == "speech" && event.recipient == id && event.detail.find(words) != std::string::npos;
        });
    };
    CHECK(sim.command(0, "Create party channel 0217"));
    sim.advance(1300);
    CHECK(state(0).code == "0217" && state(0).members.size() == 1);
    CHECK(heard("2462", "zero two one seven created") == 1);
    CHECK(heard("6408", "New party channel created. Zero two one seven.") == 1);
    CHECK(state(3).members.empty() && !sim.command(3, "ready"));
    CHECK(sim.command(1, "join party channel 0217"));
    CHECK(sim.command(2, "join party channel 0217"));
    sim.advance(2800);
    CHECK(state(0).members.size() == 3 && state(1).members.size() == 3 && state(2).members.size() == 3);
    CHECK(heard("2462", "Agent 8121 has joined the channel.") == 1);
    CHECK(heard("8121", "Connected to party channel zero two one seven.") == 1);
    CHECK(sim.command(0, "find nearby parties") && sim.command(1, "find nearby parties"));
    sim.advance(2400);
    CHECK(heard("2462", "1 nearby party detected.") == 1 && heard("8121", "1 nearby party detected.") == 1);
    CHECK(heard("2462", "Current party channel zero two one seven.") == 1);
    CHECK(heard("8121", "Current party channel zero two one seven.") == 1);
    CHECK(state(3).members.empty() && !sim.command(3, "switch to party channel"));
    CHECK(sim.command(0, "switch to party channel"));
    CHECK(sim.app(0).ptt(true) == Result::ok);
    sim.advance(300);
    CHECK(sim.app(1).led_effect() == LedEffect::receive && sim.app(2).led_effect() == LedEffect::receive);
    CHECK(!sim.app(3).receiving());
    CHECK(sim.app(0).ptt(false) == Result::ok);
    sim.advance(300);
    CHECK(!sim.app(1).receiving());

    CHECK(!sim.command(1, "initiate ready check"));
    CHECK(sim.command(0, "initiate ready check"));
    sim.advance(1500);
    CHECK(sim.command(1, "ready"));
    CHECK(sim.command(2, "not ready"));
    sim.advance(1800);
    CHECK(sim.app(0).coordination().ready_check_active());
    CHECK(heard("2462", "Agent 8121 is ready.") == 1);
    CHECK(heard("2462", "Agent 3904 is not ready.") == 1);
    sim.gesture(2, motion::Gesture::double_tap);
    sim.advance(2500);
    CHECK(!sim.app(0).coordination().ready_check_active() && !sim.app(2).coordination().ready_check_active());
    CHECK(heard("3904", "Ready status confirmed.") == 1);
    CHECK(heard("8121", "Ready check complete. All agents ready.") == 1);
    CHECK(heard("6408", "ready check") == 0);
    CHECK(!sim.command(1, "ready"));

    const auto start = sim.now();
    CHECK(sim.command(0, "start ten-minute party timer"));
    CHECK(!sim.command(0, "start ten-minute party timer"));
    CHECK(!sim.command(2, "cancel party timer"));
    sim.advance(400);
    const auto left = [&](size_t i) { return sim.app(i).coordination().remaining_ms(); };
    CHECK(left(0) == 599600 && std::abs(static_cast<int>(left(0) - left(2))) < 100);
    sim.connected(2, false);
    sim.advance(start + 541500 - sim.now());
    CHECK(heard("3904", "One minute remaining.") == 1);
    CHECK(heard("6408", "One minute remaining.") == 0);
    sim.advance(start + 601500 - sim.now());
    CHECK(heard("2462", "Party timer complete.") == 1);
    CHECK(heard("8121", "Party timer complete.") == 1);
    CHECK(heard("3904", "Party timer complete.") == 1);
    CHECK(heard("6408", "Party timer complete.") == 0);
    CHECK(std::any_of(sim.events().begin(), sim.events().end(), [&](const auto& event) {
        return event.kind == "haptic" && event.recipient == "3904" && event.time >= start + 599900;
    }));
    sim.connected(2, true);
    sim.advance(6000);
    CHECK(heard("3904", "Party timer complete.") == 1);

    CHECK(sim.command(0, "start ten-minute party timer"));
    sim.advance(200);
    CHECK(sim.command(0, "pause party timer"));
    sim.advance(1800);
    CHECK(left(0) == left(1));
    CHECK(sim.command(0, "add two minutes"));
    sim.advance(200);
    CHECK(left(1) > 710000);
    CHECK(sim.command(0, "resume party timer"));
    sim.advance(200);
    CHECK(sim.command(0, "cancel party timer"));
    sim.advance(1500);
    CHECK(left(1) == 0);
    const auto instance = state(1).instance;
    CHECK(sim.command(1, "leave party"));
    sim.advance(3500);
    CHECK(state(1).members.empty() && state(0).members.size() == 2);
    CHECK(!sim.app(0).receive(PartyMessage{PartyOp::join, "8121", "2462", instance, 1, 0, {}}));
    CHECK(heard("2462", "Agent 8121 has left the channel.") == 1);
    CHECK(!sim.app(0).receive(PartyMessage{PartyOp::state, "6408", "2462", instance, 8, 0, "malformed"}));

    lab::Simulation late;
    CHECK(late.command(0, "create party channel 0217"));
    late.advance(100);
    CHECK(late.command(1, "join party channel 0217"));
    late.advance(500);
    CHECK(late.command(0, "initiate ready check"));
    CHECK(late.command(0, "start ten-minute party timer"));
    late.advance(350);
    CHECK(late.command(2, "join party channel 0217"));
    late.advance(1500);
    CHECK(late.app(2).coordination().remaining_ms() > 590000);
    CHECK(!late.command(2, "ready"));
    CHECK(late.command(1, "ready"));
    late.advance(3500);
    CHECK(!late.app(0).coordination().ready_check_active());
    CHECK(std::none_of(late.events().begin(), late.events().end(), [](const auto& event) {
        return event.kind == "speech" && event.recipient == "3904" &&
               event.detail == "Ready check complete. All agents ready.";
    }));

    lab::Simulation collision;
    CHECK(collision.command(0, "create party channel 0217"));
    CHECK(collision.command(1, "create party channel 0217"));
    collision.advance(300);
    CHECK(collision.app(0).coordination().state().instance != collision.app(1).coordination().state().instance);
    CHECK(!collision.command(2, "join party channel 0217"));
    CHECK(collision.app(2).coordination().state().members.empty());
}

void protocol() {
    const auto frame = encode_packet({Ptt::begin, Channel::direct, "bravo", "alpha", 4294967295U});
    CHECK(frame == "OS1 begin private bravo alpha 4294967295");
    const auto decoded = decode_packet(frame);
    CHECK(decoded && decoded->session == 4294967295U);
    CHECK(!decode_packet("OS2 begin party open alpha 1"));
    CHECK(!decode_packet("OS1 begin party open alpha 4294967296"));
    CHECK(!decode_packet("OS1 begin radio open alpha 1"));
    CHECK(!decode_packet("OS1 begin party open alpha 1 audio"));
    CHECK(!decode_packet("OS1 begin party open alpha"));
    CHECK(!decode_packet("OS1 begin party open /alpha 1"));
    CHECK(!decode_packet(std::string(packet_limit + 1, 'x')));
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) return EXIT_FAILURE;
    const std::string_view name = argv[1];
    if (name == "dispatch") dispatch();
    else if (name == "menus") menus();
    else if (name == "animations") animations();
    else if (name == "voice_pack") voice_pack();
    else if (name == "channels") channels();
    else if (name == "optional_hardware") optional_hardware();
    else if (name == "orientation") orientation();
    else if (name == "ready_ring") ready_ring();
    else if (name == "party") party();
    else if (name == "protocol") protocol();
    else return EXIT_FAILURE;
}
