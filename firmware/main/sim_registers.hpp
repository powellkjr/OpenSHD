#pragma once

#include "driver/i2c_master.h"

namespace openshd {

// Both simulated peripherals use 8-bit register addresses on the same 100 kHz bus.
class SimRegisters {
public:
    explicit SimRegisters(int timeout_ms) : timeout_ms_(timeout_ms) {}

    bool attach(i2c_master_bus_handle_t bus, uint16_t address) {
        i2c_device_config_t config{};
        config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        config.device_address = address;
        config.scl_speed_hz = 100000;
        return i2c_master_bus_add_device(bus, &config, &device_) == ESP_OK;
    }

    void detach() {
        if (device_) i2c_master_bus_rm_device(device_);
        device_ = nullptr;
    }

    bool read(uint8_t reg, uint8_t* data, size_t size) const {
        return device_ && i2c_master_transmit_receive(device_, &reg, 1, data, size, timeout_ms_) == ESP_OK;
    }

    bool write(uint8_t reg, uint8_t value) const {
        const uint8_t bytes[]{reg, value};
        return transmit(bytes, sizeof(bytes));
    }

    bool transmit(const uint8_t* bytes, size_t size) const {
        return device_ && i2c_master_transmit(device_, bytes, size, timeout_ms_) == ESP_OK;
    }

private:
    i2c_master_dev_handle_t device_{};
    int timeout_ms_;
};

}  // namespace openshd
