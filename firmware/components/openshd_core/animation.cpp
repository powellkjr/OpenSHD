#include "openshd/animation.hpp"

#include <algorithm>
#include <cmath>

namespace openshd {
namespace {

constexpr std::array<const char*, static_cast<size_t>(LedEffect::count)> effect_names{
    "party", "squad", "private", "channel-preview", "volume", "low-battery", "transmit", "receive",
    "startup", "standby", "rogue", "recovery", "pulse", "dark-zone", "banshee", "jammer",
    "listening", "processing", "speaking", "battery", "charging", "brightness", "accessory-scan",
    "confirmation", "compass", "ready-check", "menu-preview", "error"
};

constexpr std::array<std::string_view, effect_names.size() + 1> demo_names{
    "demo.party", "demo.squad", "demo.private", "demo.channelpreview", "demo.volume",
    "demo.lowbattery", "demo.transmit", "demo.receive", "demo.startup", "demo.standby",
    "demo.rogue", "demo.recovery", "demo.pulse", "demo.darkzone", "demo.banshee", "demo.jammer",
    "demo.listening", "demo.processing", "demo.speaking", "demo.battery", "demo.charging",
    "demo.brightness", "demo.accessoryscan", "demo.confirmation", "demo.compass", "demo.readycheck",
    "demo.menuwheel", "demo.error", "demo.loop"
};

}  // namespace

const char* led_effect_name(LedEffect effect) {
    const auto index = static_cast<size_t>(effect);
    return index < effect_names.size() ? effect_names[index] : "-";
}

std::string_view demo_mode_name(LedEffect mode) {
    const auto index = static_cast<size_t>(mode);
    return index < demo_names.size() ? demo_names[index] : std::string_view{"-"};
}

namespace led {
namespace {

using P = Primitive;
using C = Color;

// Original OpenSHD timing and choreography. References are credited in firmware/LED-ANIMATIONS.md.
constexpr Step party[]{{P::solid, 1000, C::standby}};
constexpr Step squad[]{{P::solid, 1000, C::banshee}};
constexpr Step direct[]{{P::solid, 1000, C::dark_zone}};
constexpr Step channel[]{{P::arc, 1000, C::standby}};
constexpr Step volume[]{{P::arc, 1000, C::banshee}};
constexpr Step low_battery[]{{P::breathing, 1000, C::amber}};
constexpr Step tx[]{{P::rise_left, 820, C::rogue, C::off, 32}};
constexpr Step rx[]{{P::fall_right, 820, C::green, C::off, 32}};
constexpr Step startup[]{
    {P::comet, 520, C::classic, C::off, 30},
    {P::fill, 620, C::shd},
    {P::fade, 480, C::classic, C::standby}
};
constexpr Step rogue[]{
    {P::fade, 660, C::standby, C::rogue}, {P::flash, 420, C::rogue},
    {P::solid, 460, C::rogue}
};
constexpr Step recovery[]{
    {P::sweep, 560, C::classic, C::rogue, 40}, {P::fade, 690, C::rogue, C::standby}
};
constexpr Step pulse[]{
    {P::fill, 480, C::shd}, {P::solid, 160, C::shd},
    {P::fade, 560, C::shd, C::off}
};
constexpr Step dark_zone[]{
    {P::comet, 1000, C::dark_zone, C::off, 40}
};
constexpr Step banshee[]{
    {P::fill, 450, C::banshee}, {P::flash, 250, C::banshee}, {P::fade, 590, C::banshee, C::off}
};
constexpr Step jammer[]{
    {P::fill, 780, C::jammer_charge}, {P::sweep, 380, C::jammer, C::jammer_charge, 52},
    {P::fade, 420, C::jammer, C::off}
};
constexpr Step listening[]{{P::breathing, 1400, C::teal}};
constexpr Step processing[]{{P::comet, 680, C::classic, C::off, 25}};
constexpr Step speaking[]{{P::audio, 1000, C::shd}};
constexpr Step battery[]{{P::arc, 1000, C::green}};
constexpr Step charging[]{
    {P::fill, 1100, C::green}, {P::arc, 420, C::green}
};
constexpr Step brightness[]{{P::arc, 1000, C::white}};
constexpr Step compass[]{{P::solid, 1000, C::white}};
constexpr Step accessory[]{{P::rise, 425, C::teal, C::off, 24}, {P::fall, 425, C::teal, C::off, 24}};
constexpr Step confirmation[]{
    {P::fill, 280, C::green}, {P::fade, 420, C::green, C::off}
};
constexpr Step error[]{
    {P::flash, 500, C::rogue}, {P::fade, 340, C::rogue, C::off}
};

template<size_t N>
constexpr Sequence sequence(const Step (&steps)[N]) { return {steps, N}; }

constexpr std::array<Sequence, effect_names.size()> presets{
    sequence(party), sequence(squad), sequence(direct), sequence(channel), sequence(volume),
    sequence(low_battery), sequence(tx), sequence(rx), sequence(startup), sequence(party),
    sequence(rogue), sequence(recovery), sequence(pulse), sequence(dark_zone), sequence(banshee),
    sequence(jammer), sequence(listening), sequence(processing), sequence(speaking), sequence(battery),
    sequence(charging), sequence(brightness), sequence(accessory), sequence(confirmation), sequence(compass),
    sequence(party), sequence(channel), sequence(error)
};

constexpr Rgb scale(Rgb color, unsigned level) {
    return {static_cast<uint8_t>(color.r * level / 255),
            static_cast<uint8_t>(color.g * level / 255),
            static_cast<uint8_t>(color.b * level / 255)};
}

Rgb blend(Rgb from, Rgb to, unsigned phase) {
    const auto channel = [phase](unsigned a, unsigned b) {
        return static_cast<uint8_t>((a * (255 - phase) + b * phase) / 255);
    };
    return {channel(from.r, to.r), channel(from.g, to.g), channel(from.b, to.b)};
}

uint32_t hash(uint32_t value) {
    value ^= value >> 16;
    value *= 0x85ebca6bU;
    value ^= value >> 13;
    return value ^ (value << 7);
}

Rgb shade(const Step& step, uint64_t elapsed, unsigned phase, unsigned i, unsigned pixels,
          unsigned level, uint8_t envelope, Rgb primary, Rgb secondary, uint32_t seed) {
    const unsigned lit = (pixels * level + 99) / 100;
    switch (step.primitive) {
        case P::solid: return primary;
        case P::breathing:
            return scale(primary, 51 + 204 * std::min(phase, 255 - phase) / 127);
        case P::comet:
        case P::sweep: {
            const unsigned head = phase * pixels / 256;
            const unsigned distance = (pixels + head - i) % pixels;
            const unsigned width = std::clamp((pixels * step.width + 99) / 100, 1U, pixels);
            if (distance >= width) return secondary;
            if (step.primitive == P::sweep) return primary;
            return blend(primary, secondary, 255 * distance / width);
        }
        case P::sparkle:
            return (hash(seed ^ static_cast<uint32_t>(elapsed / 90) ^ (i * 0x9e3779b9U)) & 7U) < 2
                       ? primary : secondary;
        case P::fill:
            return i < (lit * phase + 254) / 255 ? primary : secondary;
        case P::audio:
            return scale(primary, 24 + 231 * envelope / 255);
        case P::arc: return i < lit ? primary : secondary;
        case P::flash: return (elapsed / 200) % 2 == 0 ? primary : secondary;
        case P::fade: return blend(primary, secondary, phase);
        case P::rise:
        case P::fall:
        case P::rise_left:
        case P::fall_right: {
            // Logical pixels start at twelve o'clock and proceed clockwise.
            // Keep the top and bottom as endpoints for either half-ring sweep.
            if ((step.primitive == P::rise_left && i != 0 && 2 * i < pixels) ||
                (step.primitive == P::fall_right && 2 * i > pixels)) return secondary;
            constexpr double turn = 6.283185307179586;
            const auto height = static_cast<int>(std::lround(127.5 * (1 + std::cos(turn * i / pixels))));
            const bool rising = step.primitive == P::rise || step.primitive == P::rise_left;
            const auto head = static_cast<int>(rising ? phase : 255 - phase);
            const auto distance = static_cast<unsigned>(std::abs(height - head));
            const unsigned width = std::max(1U, 255U * step.width / 100);
            return blend(primary, secondary, 255 * std::min(distance, width) / width);
        }
    }
    return {};
}

}  // namespace

Engine::Engine(Config config) : config_(config) {
    config_.pixels = std::clamp(config_.pixels, 1U, static_cast<unsigned>(max_pixels));
    config_.offset %= config_.pixels;
    config_.ceiling = std::min(config_.ceiling, 255U);
    config_.speed_percent = std::clamp(config_.speed_percent, 25U, 400U);
}

uint32_t duration_ms(LedEffect effect) {
    const auto index = static_cast<size_t>(effect);
    if (index >= presets.size()) return 0;
    const auto sequence = presets[index];
    uint32_t duration = 0;
    for (size_t i = 0; i < sequence.size; ++i) duration += sequence.steps[i].duration_ms;
    return duration;
}

void Engine::render(LedEffect effect, uint32_t elapsed_ms, const Inputs& inputs, Pixels& pixels) const {
    const auto index = static_cast<size_t>(effect);
    if (index >= presets.size()) {
        pixels.fill({});
        return;
    }
    if (effect == LedEffect::ready_check) {
        pixels.fill({});
        const auto count = std::min<unsigned>(inputs.readiness_count, inputs.readiness.size());
        const auto slots = std::max(4U, count);
        const auto right = (config_.pixels + 1) / 2;
        const auto left = config_.pixels - right;
        const auto brightness = config_.ceiling * std::min(inputs.brightness, 100U) / 100;
        for (unsigned i = 0; i < config_.pixels; ++i) {
            const unsigned mapped = (config_.offset + (config_.clockwise ? i : config_.pixels - i)) % config_.pixels;
            if (i < right) {
                if (!inputs.ready_selected) continue;
                const bool upper = i * 2 < right;
                const auto color = upper == *inputs.ready_selected ? Color::green : Color::amber;
                pixels[mapped] = scale(config_.palette[static_cast<size_t>(color)], upper ? brightness : brightness * 3 / 5);
            } else {
                // Party slots run from the top-left down to the bottom-left.
                const unsigned from_top = config_.pixels - 1 - i;
                const unsigned slot = from_top * slots / left;
                if (slot < count) {
                    const bool boundary = from_top > 0 && slot != (from_top - 1) * slots / left &&
                                          (from_top + 1) * slots / left == slot;
                    pixels[mapped] = scale(config_.palette[static_cast<size_t>(inputs.readiness[slot])],
                                           boundary ? brightness * 3 / 5 : brightness);
                }
            }
        }
        return;
    }
    if (effect == LedEffect::channel_preview || effect == LedEffect::menu_preview) {
        pixels.fill({});
        const auto& wheel = inputs.wheel;
        const auto count = static_cast<int>(std::min<unsigned>(wheel.count, wheel.colors.size()));
        if (!count) return;
        constexpr uint32_t turn_ms = 90;
        const auto turn_elapsed = wheel.direction ? std::min(wheel.age_ms, turn_ms) : turn_ms;
        const auto shift = wheel.direction * static_cast<int>(turn_ms - turn_elapsed);
        const auto highlight = (count - (shift ? wheel.direction : 0)) % count;
        const auto flash_age = wheel.age_ms - (wheel.direction ? turn_elapsed : 0);
        const bool flash_dim = wheel.changed && !shift && flash_age < 600 && (flash_age / 150) % 2;
        const auto brightness = config_.ceiling * std::min(inputs.brightness, 100U) / 100;
        for (unsigned i = 0; i < config_.pixels; ++i) {
            // Logical pixel zero is twelve o'clock. Round to the nearest sector center.
            const auto position = static_cast<int>(i) * count * static_cast<int>(turn_ms);
            const auto sector_width = static_cast<int>(config_.pixels * turn_ms);
            const auto slot = ((position + sector_width / 2 - shift * static_cast<int>(config_.pixels) +
                                count * sector_width) / sector_width) % count;
            const auto level = wheel.selected && slot == highlight ? (flash_dim ? brightness / 5 : brightness) :
                                                                    brightness * 2 / 5;
            const auto mapped = (config_.offset + (config_.clockwise ? i : config_.pixels - i)) % config_.pixels;
            pixels[mapped] = scale(config_.palette[static_cast<size_t>(wheel.colors[slot])], level);
        }
        return;
    }
    if (effect == LedEffect::compass) {
        pixels.fill({});
        if (!inputs.north_on_ring_deg || !std::isfinite(*inputs.north_on_ring_deg)) return;
        float angle = std::fmod(*inputs.north_on_ring_deg, 360.f);
        if (angle < 0) angle += 360;
        const float position = angle / 360 * config_.pixels;
        const auto first = static_cast<unsigned>(position);
        const auto right = static_cast<unsigned>((position - first) * 255 + .5f);
        const auto color = scale(config_.palette[static_cast<size_t>(Color::white)],
                                 config_.ceiling * std::min(inputs.brightness, 100U) / 100);
        const auto map = [this](unsigned i) {
            return (config_.offset + (config_.clockwise ? i : config_.pixels - i % config_.pixels)) % config_.pixels;
        };
        pixels[map(first)] = scale(color, 255 - right);
        if (config_.pixels > 1) pixels[map(first + 1)] = scale(color, right);
        return;
    }
    if (effect == LedEffect::accessory_scan && inputs.down_on_ring_deg && std::isfinite(*inputs.down_on_ring_deg)) {
        render(presets[index], elapsed_ms, true, inputs, pixels);
        const float delta = (*inputs.down_on_ring_deg - 180.f) * config_.pixels / 360.f;
        int shift = static_cast<int>(std::lround(delta)) * (config_.clockwise ? 1 : -1);
        const int count = static_cast<int>(config_.pixels);
        shift = (shift % count + count) % count;
        std::rotate(pixels.begin(), pixels.begin() + (count - shift), pixels.begin() + count);
        return;
    }
    render(presets[index], elapsed_ms, true, inputs, pixels);
}

void Engine::render(Sequence sequence, uint32_t elapsed_ms, bool repeat, const Inputs& inputs, Pixels& pixels) const {
    pixels.fill({});
    if (!sequence.steps || sequence.size == 0) return;

    uint64_t duration = 0;
    for (size_t i = 0; i < sequence.size; ++i) duration += std::max<unsigned>(sequence.steps[i].duration_ms, 1);
    auto elapsed = static_cast<uint64_t>(elapsed_ms) * config_.speed_percent / 100;
    elapsed = repeat ? elapsed % duration : std::min(elapsed, duration - 1);
    const Step* step = sequence.steps;
    while (elapsed >= std::max<unsigned>(step->duration_ms, 1)) {
        elapsed -= std::max<unsigned>(step->duration_ms, 1);
        ++step;
    }

    const unsigned phase = static_cast<unsigned>(elapsed * 255 / std::max<int>(step->duration_ms - 1, 1));
    const unsigned brightness = config_.ceiling * std::min(inputs.brightness, 100U) / 100;
    const auto lookup = [this](Color color) {
        const auto index = static_cast<size_t>(color);
        return index < config_.palette.size() ? config_.palette[index] : Rgb{};
    };
    const auto primary = lookup(step->color);
    const auto secondary = lookup(step->secondary);
    const auto seed = config_.seed ^ hash(static_cast<uint32_t>(step - sequence.steps));
    for (unsigned i = 0; i < config_.pixels; ++i) {
        const unsigned mapped = (config_.offset + (config_.clockwise ? i : config_.pixels - i)) % config_.pixels;
        pixels[mapped] = scale(shade(*step, elapsed, phase, i, config_.pixels, std::min(inputs.level, 100U),
                                     inputs.envelope, primary, secondary, seed), brightness);
    }
}

void PcmEnvelope::submit(const int16_t* samples, size_t count) {
    if (!samples || count == 0) return;
    uint64_t sum = 0;
    for (size_t i = 0; i < count; ++i) {
        const int32_t sample = samples[i];
        sum += sample < 0 ? -sample : sample;
    }
    pending_.store(1 + (sum / count) * 255 / 32768, std::memory_order_relaxed);
}

void PcmEnvelope::advance(uint32_t now_ms) {
    if (const auto sample = pending_.exchange(0, std::memory_order_relaxed)) {
        peak_ = static_cast<uint8_t>(sample - 1);
        sampled_at_ = now_ms;
    }
    const auto age = std::min<uint32_t>(now_ms - sampled_at_, 180);
    level_ = static_cast<uint8_t>(peak_ * (180 - age) / 180);
}

}  // namespace led
}  // namespace openshd
