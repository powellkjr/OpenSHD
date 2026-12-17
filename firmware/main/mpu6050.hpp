#pragma once

#include "openshd/orientation.hpp"

namespace openshd::motion {

class Mpu6050 {
public:
    static constexpr uint8_t address = 0x68;

    template <typename Registers>
    Sample poll(uint32_t now, const Registers& registers) {
        Sample sample{};
        sample.time_ms = now;
        if (!configured_) {
            if (last_attempt_ && now - *last_attempt_ < 1000) return sample;
            last_attempt_ = now;
            uint8_t id{};
            // Wake the sensor and select ±4 g and ±250 degrees/second.
            configured_ = registers.read(0x75, &id, 1) && id == address &&
                          registers.write(0x6b, 0x01) && registers.write(0x1c, 0x08) &&
                          registers.write(0x1b, 0x00);
            return sample;
        }
        if (now - *last_attempt_ < 50) return sample;

        // One burst contains acceleration, temperature, and gyro from the same sample.
        uint8_t data[14]{};
        if (!registers.read(0x3b, data, sizeof(data))) {
            configured_ = false;
            last_attempt_ = now;
            return sample;
        }
        sample.inertial_valid = true;
        sample.acceleration_g = unpack(data, 1.f / 8192.f);
        sample.gyro_rad_s = unpack(data + 8, .0174532925f / 131.f);
        return sample;
    }

private:
    static Vec3 unpack(const uint8_t* bytes, float scale) {
        const auto axis = [bytes, scale](unsigned offset) {
            const int word = 256 * bytes[offset] + bytes[offset + 1];
            return (word < 32768 ? word : word - 65536) * scale;
        };
        return {axis(0), axis(2), axis(4)};
    }

    std::optional<uint32_t> last_attempt_;
    bool configured_{};
};

}  // namespace openshd::motion
