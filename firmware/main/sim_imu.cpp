#include "sim_imu.hpp"

#include "esp_timer.h"
#include "freertos/task.h"

namespace openshd {
namespace {

constexpr uint8_t lsm_address = 0x6a, qmc_address = 0x1c;
constexpr int io_timeout_ms = 8;

bool read_reg(i2c_master_dev_handle_t device, uint8_t reg, uint8_t* data, size_t size) {
    return device && i2c_master_transmit_receive(device, &reg, 1, data, size, io_timeout_ms) == ESP_OK;
}
bool write_reg(i2c_master_dev_handle_t device, uint8_t reg, uint8_t value) {
    const uint8_t bytes[]{reg, value};
    return i2c_master_transmit(device, bytes, sizeof(bytes), io_timeout_ms) == ESP_OK;
}
motion::Vec3 vector(const uint8_t* data, float scale) {
    const auto axis = [data, scale](unsigned i) {
        const int word = data[i] + 256 * data[i + 1];
        return (word < 32768 ? word : word - 65536) * scale;
    };
    return {axis(0), axis(2), axis(4)};
}

}  // namespace

bool SimImu::start(i2c_master_bus_handle_t bus) {
    const auto add = [bus](uint16_t address, i2c_master_dev_handle_t* device) {
        i2c_device_config_t config{};
        config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        config.device_address = address;
        config.scl_speed_hz = 100000;
        return i2c_master_bus_add_device(bus, &config, device) == ESP_OK;
    };
    if (add(lsm_address, &inertial_) && add(qmc_address, &compass_)) {
        samples_ = xQueueCreate(1, sizeof(motion::Sample));
        if (samples_ && xTaskCreate(worker, "sim_imu", 3072, this, 3, nullptr) == pdPASS) return true;
    }
    if (samples_) vQueueDelete(samples_);
    if (inertial_) i2c_master_bus_rm_device(inertial_);
    if (compass_) i2c_master_bus_rm_device(compass_);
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
    motion::Sample sample;
    sample.time_ms = now;
    uint8_t id{};
    if (!inertial_ready_ && (last_inertial_probe_ == 0 || now - last_inertial_probe_ >= 1000)) {
        last_inertial_probe_ = now;
        inertial_ready_ = read_reg(inertial_, 0x0f, &id, 1) && id == 0x6a &&
                          write_reg(inertial_, 0x12, 0x44) && write_reg(inertial_, 0x10, 0x48) &&
                          write_reg(inertial_, 0x11, 0x40);
    }
    if (!compass_ready_ && (last_compass_probe_ == 0 || now - last_compass_probe_ >= 1000)) {
        last_compass_probe_ = now;
        compass_ready_ = read_reg(compass_, 0x00, &id, 1) && id == 0x80 &&
                         write_reg(compass_, 0x29, 0x06) && write_reg(compass_, 0x0b, 0x08) &&
                         write_reg(compass_, 0x0a, 0xc5);
    }
    uint8_t data[12]{};
    if (inertial_ready_) {
        inertial_ready_ = read_reg(inertial_, 0x22, data, sizeof(data));
        sample.inertial_valid = inertial_ready_;
        sample.gyro_rad_s = vector(data, .00875f * .0174532925f);
        sample.acceleration_g = vector(data + 6, .000122f);
    }
    if (compass_ready_) {
        uint8_t status{};
        compass_ready_ = read_reg(compass_, 0x09, &status, 1);
        if (compass_ready_ && (status & 3) == 1) {
            compass_ready_ = read_reg(compass_, 0x01, data, 6);
            sample.magnetic_valid = compass_ready_;
            sample.magnetic_calibrated = compass_ready_;  // Ideal, already-aligned virtual fixture.
            sample.magnetic_ut = vector(data, 1.f / 37.5f);
        }
    }
    return sample;
}

}  // namespace openshd
