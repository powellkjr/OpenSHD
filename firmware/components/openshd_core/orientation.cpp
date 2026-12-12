#include "openshd/orientation.hpp"

#include <algorithm>
#include <cmath>

namespace openshd::motion {
namespace {

constexpr float pi = 3.14159265359f;
constexpr Vec3 up{0, 0, 1};
constexpr Vec3 north{0, 1, 0};
constexpr unsigned stale_ms = 250;

float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
Vec3 scale(Vec3 a, float k) { return {a.x*k, a.y*k, a.z*k}; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
float norm(Vec3 a) { return std::sqrt(dot(a, a)); }
Quaternion multiply(Quaternion a, Quaternion b) {
    return {a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z, a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
            a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x, a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w};
}
Quaternion inverse(Quaternion q) { return {q.w, -q.x, -q.y, -q.z}; }
Quaternion unit(Quaternion q) {
    const float length = std::sqrt(q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z);
    return {q.w/length, q.x/length, q.y/length, q.z/length};
}
Quaternion turn(Vec3 axis, float angle) {
    const float length = norm(axis);
    if (length < 1e-6f) return {};
    axis = scale(axis, std::sin(angle / 2) / length);
    return {std::cos(angle / 2), axis.x, axis.y, axis.z};
}
Vec3 rotate(Quaternion q, Vec3 v) {
    const auto r = multiply(multiply(q, {0, v.x, v.y, v.z}), inverse(q));
    return {r.x, r.y, r.z};
}
std::optional<float> bearing(Vec3 direction) {
    if (std::hypot(direction.x, direction.y) < .15f) return {};
    const float angle = std::atan2(direction.x, direction.y) * (180 / pi);
    return angle < 0 ? angle + 360 : angle;
}

}  // namespace

Orientation Service::read(uint32_t now_ms) const {
    auto result = value_;
    if (now_ms - result.sample.time_ms <= stale_ms) return result;
    result.sample.inertial_valid = result.sample.magnetic_valid = result.attitude_valid = false;
    result.magnetic_heading_deg.reset();
    result.north_on_ring_deg.reset();
    result.down_on_ring_deg.reset();
    return result;
}

std::optional<Gesture> Service::update(const Sample& sample) {
    const auto gap = sample.time_ms - value_.sample.time_ms;
    const bool tracking = value_.attitude_valid && gap <= stale_ms;
    if (tracking && gap == 0) return {};
    auto q = tracking ? value_.body_to_world : Quaternion{};
    value_ = {};
    value_.sample = sample;
    const float g = norm(sample.acceleration_g);
    const float rate = norm(sample.gyro_rad_s);
    if (!sample.inertial_valid || !std::isfinite(g) || !std::isfinite(rate)) {
        value_.sample.inertial_valid = false;
        north_acquired_ = false;
        tap_at_.reset(); shake_at_.reset(); tilt_at_.reset();
        tap_high_ = shake_high_ = tilt_latched_ = false;
        return {};
    }
    const float dt = tracking ? gap / 1000.f : 0.f;
    const bool use_gravity = std::abs(g - 1.f) < .18f;
    if (!tracking) {
        north_acquired_ = false;
        if (!use_gravity) return {};
    }
    if (use_gravity && rate < .035f) {
        const float weight = dt * .5f;
        bias_.x += weight * (sample.gyro_rad_s.x - bias_.x);
        bias_.y += weight * (sample.gyro_rad_s.y - bias_.y);
        bias_.z += weight * (sample.gyro_rad_s.z - bias_.z);
    }
    const Vec3 gyro{sample.gyro_rad_s.x-bias_.x, sample.gyro_rad_s.y-bias_.y, sample.gyro_rad_s.z-bias_.z};
    q = multiply(q, turn(gyro, norm(gyro) * dt));
    if (use_gravity) {
        const auto measured_up = rotate(q, scale(sample.acceleration_g, 1 / g));
        auto axis = cross(measured_up, up);
        const float alignment = std::clamp(dot(measured_up, up), -1.f, 1.f);
        if (alignment < -.9999f && norm(axis) < 1e-6f) axis = {1, 0, 0};
        q = multiply(turn(axis, std::acos(alignment) * (tracking ? std::min(dt * 4, 1.f) : 1.f)), q);
    }
    const float field = norm(sample.magnetic_ut);
    const auto world_field = rotate(q, sample.magnetic_ut);
    if (sample.magnetic_valid && sample.magnetic_calibrated && field >= 20 && field <= 75 &&
        std::hypot(world_field.x, world_field.y) >= 8.f) {
        const float error = std::atan2(world_field.x, world_field.y);
        // Reject large heading jumps after north lock. A stale inertial stream resets the lock.
        if (!north_acquired_ || std::abs(error) < pi / 3) {
            q = multiply(turn(up, error * (north_acquired_ ? std::min(dt * 3, 1.f) : 1.f)), q);
            north_acquired_ = true;
            value_.magnetic_heading_deg = bearing(rotate(q, north));
            value_.north_on_ring_deg = bearing(rotate(inverse(q), north));
        }
    }
    value_.body_to_world = unit(q);
    value_.attitude_valid = true;
    const auto body_up = rotate(inverse(value_.body_to_world), up);
    value_.pitch_deg = std::asin(std::clamp(body_up.y, -1.f, 1.f)) * (180 / pi);
    value_.roll_deg = std::atan2(-body_up.x, body_up.z) * (180 / pi);
    value_.down_on_ring_deg = bearing(scale(body_up, -1));
    return detect(g, sample.time_ms);
}

std::optional<Gesture> Service::detect(float g, uint32_t time) {
    std::optional<Gesture> event;
    const bool tap = g >= limits_.tap_g;
    const bool shake = g >= limits_.shake_g && !tap;
    if (tap && !tap_high_) {
        const unsigned gap = tap_at_ ? time - *tap_at_ : limits_.tap_max_ms + 1;
        if (gap >= limits_.tap_min_ms && gap <= limits_.tap_max_ms) {
            event = Gesture::double_tap;
            tap_at_.reset();
        } else if (gap > limits_.tap_max_ms) tap_at_ = time;
    }
    if (shake && !shake_high_) {
        const unsigned gap = shake_at_ ? time - *shake_at_ : 251;
        if (gap >= 45 && gap <= 250) {
            event = Gesture::shake;
            shake_at_.reset();
        } else if (gap > 250) shake_at_ = time;
    }
    tap_high_ = tap;
    shake_high_ = shake;
    const float tilt = std::max(std::abs(value_.pitch_deg), std::abs(value_.roll_deg));
    if (tilt < limits_.tilt_deg * .75f) {
        tilt_at_.reset();
        tilt_latched_ = false;
    } else if (tilt >= limits_.tilt_deg && !tilt_latched_) {
        if (!tilt_at_) tilt_at_ = time;
        if (!event && time - *tilt_at_ >= limits_.tilt_hold_ms) {
            tilt_latched_ = true;
            event = Gesture::tilt;
        }
    } else if (tilt < limits_.tilt_deg) {
        tilt_at_.reset();
    }
    if (!event || (event_at_ && time - *event_at_ < limits_.quiet_ms)) return {};
    event_at_ = time;
    return event;
}

}  // namespace openshd::motion
