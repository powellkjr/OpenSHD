#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace openshd {

enum class LedEffect {
    party, squad, direct, channel_preview, volume, low_battery, transmit, receive,
    startup, standby, rogue, recovery, pulse, dark_zone, banshee, jammer,
    listening, processing, speaking, battery, charging, brightness, accessory_scan,
    confirmation, compass, ready_check, menu_preview, error, count
};

const char* led_effect_name(LedEffect effect);
std::string_view demo_mode_name(LedEffect mode);

namespace led {

constexpr size_t max_pixels = 64;

struct Rgb {
    uint8_t r{}, g{}, b{};
    constexpr bool operator==(Rgb other) const { return r == other.r && g == other.g && b == other.b; }
};

enum class Color {
    off, standby, shd, classic, rogue, dark_zone, banshee, jammer_charge, jammer,
    teal, green, amber, white, count
};

using Palette = std::array<Rgb, static_cast<size_t>(Color::count)>;

inline constexpr Palette default_palette{{
    {0, 0, 0}, {255, 42, 0}, {255, 76, 0}, {255, 109, 16}, {255, 0, 0},
    {229, 0, 229}, {105, 170, 255}, {48, 48, 255}, {80, 85, 255},
    {0, 218, 192}, {20, 255, 74}, {255, 152, 12}, {255, 255, 255}
}};

struct Config {
    unsigned pixels{16};
    unsigned offset{};
    bool clockwise{true};
    unsigned ceiling{36};
    unsigned speed_percent{100};
    uint32_t seed{0x4f534844};
    Palette palette{default_palette};
};

struct Inputs {
    unsigned level{60};
    unsigned brightness{100};
    uint8_t envelope{};
    struct {
        // Clockwise order, starting with the selected channel.
        std::array<Color, 8> colors{};
        unsigned count{};
        uint32_t age_ms{};
        int direction{};
        bool changed{};
        bool selected{true};
    } wheel;
    std::optional<float> north_on_ring_deg;
    std::optional<float> down_on_ring_deg;
    std::array<Color, 6> readiness{};
    unsigned readiness_count{};
    std::optional<bool> ready_selected;
};

enum class Primitive {
    solid, breathing, comet, sweep, sparkle, fill, audio, arc, flash, fade, rise, fall, rise_left, fall_right
};

struct Step {
    Primitive primitive;
    uint16_t duration_ms;
    Color color;
    Color secondary{Color::off};
    uint8_t width{25};  // Percentage of ring for moving arcs and trails.
};

struct Sequence {
    const Step* steps;
    size_t size;
};

using Pixels = std::array<Rgb, max_pixels>;

uint32_t duration_ms(LedEffect effect);

class Engine {
public:
    explicit Engine(Config config = {});
    unsigned pixel_count() const { return config_.pixels; }
    void render(LedEffect effect, uint32_t elapsed_ms, const Inputs& inputs, Pixels& pixels) const;
    void render(Sequence sequence, uint32_t elapsed_ms, bool repeat, const Inputs& inputs, Pixels& pixels) const;

private:
    Config config_;
};

// The decoder publishes signed 16-bit PCM blocks, and the app task consumes their envelope.
class PcmEnvelope {
public:
    void submit(const int16_t* samples, size_t count);
    void advance(uint32_t now_ms);
    uint8_t level() const { return level_; }

private:
    std::atomic<unsigned> pending_{};
    uint32_t sampled_at_{};
    uint8_t peak_{};
    uint8_t level_{};
};

}  // namespace led
}  // namespace openshd
