#pragma once

#include <cstdint>
#include <optional>

namespace openshd::motion {

// Body axes viewed from the ring: +X right, +Y top, +Z out of the ring.
struct Vec3 { float x{}, y{}, z{}; };
struct Quaternion { float w{1}, x{}, y{}, z{}; };

struct Sample {
    uint32_t time_ms{};
    Vec3 acceleration_g, gyro_rad_s, magnetic_ut;
    bool inertial_valid{}, magnetic_valid{}, magnetic_calibrated{};
};

struct Orientation {
    Sample sample;
    Quaternion body_to_world;
    bool attitude_valid{};
    float pitch_deg{}, roll_deg{};
    std::optional<float> magnetic_heading_deg;
    std::optional<float> north_on_ring_deg;
    std::optional<float> down_on_ring_deg;
};

enum class Gesture { shake, double_tap, tilt };

struct GestureLimits {
    float shake_g{1.65f}, tap_g{2.4f}, tilt_deg{40.f};
    unsigned quiet_ms{650}, tap_min_ms{70}, tap_max_ms{350}, tilt_hold_ms{180};
};

class Service {
public:
    explicit Service(GestureLimits limits = {}) : limits_(limits) {}
    std::optional<Gesture> update(const Sample& sample);
    Orientation read(uint32_t now_ms) const;

private:
    std::optional<Gesture> detect(float acceleration, uint32_t time);
    Orientation value_;
    GestureLimits limits_;
    Vec3 bias_;
    bool north_acquired_{}, tap_high_{}, shake_high_{}, tilt_latched_{};
    std::optional<uint32_t> tap_at_, shake_at_, tilt_at_, event_at_;
};

}  // namespace openshd::motion
