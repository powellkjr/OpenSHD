#include "sim_imu.hpp"

#include "esp_timer.h"
#include "freertos/task.h"
#include "sdkconfig.h"

namespace openshd {
namespace {

#ifndef CONFIG_OPENSHD_SIM_MPU6050
constexpr uint8_t lsm_address = 0x6a, qmc_address = 0x1c;
motion::Vec3 vector(const uint8_t* data, float scale) {
    const auto axis = [data, scale](unsigned i) {
        const int word = data[i] + 256 * data[i + 1];
        return (word < 32768 ? word : word - 65536) * scale;
    };
    return {axis(0), axis(2), axis(4)};
}
#endif

}  // namespace

bool SimImu::start(i2c_master_bus_handle_t bus) {
#ifdef CONFIG_OPENSHD_SIM_MPU6050
    const bool devices_added = inertial_.attach(bus, motion::Mpu6050::address);
#else
    const bool devices_added = inertial_.attach(bus, lsm_address) && compass_.attach(bus, qmc_address);
#endif
    if (devices_added) {
        samples_ = xQueueCreate(1, sizeof(motion::Sample));
        if (samples_ && xTaskCreate(worker, "sim_imu", 3072, this, 3, nullptr) == pdPASS) return true;
    }
    if (samples_) vQueueDelete(samples_);
    inertial_.detach();
#ifndef CONFIG_OPENSHD_SIM_MPU6050
    compass_.detach();
#endif
    samples_ = nullptr;
    return false;
}

std::optional<motion::Sample> SimImu::take() {
    motion::Sample sample;
    if (samples_ && xQueueReceive(samples_, &sample, 0) == pdTRUE) return sample;
    return {};
}

void SimImu::worker(void* context) {
    auto& self = *static_cast<SimImu*>(context);
    TickType_t tick = xTaskGetTickCount();
    for (;;) {
        const auto sample = self.read(static_cast<uint32_t>(esp_timer_get_time() / 1000));
        xQueueOverwrite(self.samples_, &sample);
        vTaskDelayUntil(&tick, pdMS_TO_TICKS(25));
    }
}

motion::Sample SimImu::read(uint32_t now) {
#ifdef CONFIG_OPENSHD_SIM_MPU6050
    return mpu_.poll(now, inertial_);
#else
    motion::Sample sample;
    sample.time_ms = now;
    uint8_t id{};
    if (!inertial_ready_ && (last_inertial_probe_ == 0 || now - last_inertial_probe_ >= 1000)) {
        last_inertial_probe_ = now;
        inertial_ready_ = inertial_.read(0x0f, &id, 1) && id == 0x6a &&
                          inertial_.write(0x12, 0x44) && inertial_.write(0x10, 0x48) &&
                          inertial_.write(0x11, 0x40);
    }
    if (!compass_ready_ && (last_compass_probe_ == 0 || now - last_compass_probe_ >= 1000)) {
        last_compass_probe_ = now;
        compass_ready_ = compass_.read(0x00, &id, 1) && id == 0x80 &&
                         compass_.write(0x29, 0x06) && compass_.write(0x0b, 0x08) &&
                         compass_.write(0x0a, 0xc5);
    }
    uint8_t data[12]{};
    if (inertial_ready_) {
        inertial_ready_ = inertial_.read(0x22, data, sizeof(data));
        sample.inertial_valid = inertial_ready_;
        sample.gyro_rad_s = vector(data, .00875f * .0174532925f);
        sample.acceleration_g = vector(data + 6, .000122f);
    }
    if (compass_ready_) {
        uint8_t status{};
        compass_ready_ = compass_.read(0x09, &status, 1);
        if (compass_ready_ && (status & 3) == 1) {
            compass_ready_ = compass_.read(0x01, data, 6);
            sample.magnetic_valid = compass_ready_;
            sample.magnetic_calibrated = compass_ready_;  // Ideal, already-aligned virtual fixture.
            sample.magnetic_ut = vector(data, 1.f / 37.5f);
        }
    }
    return sample;
#endif
}

}  // namespace openshd
