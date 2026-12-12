#include "sim_haptic.hpp"

#include <cstdio>

#include "freertos/task.h"

namespace openshd {
namespace {

constexpr uint8_t address = 0x5a;
constexpr uint8_t mode = 0x01, rtp = 0x02, library = 0x03, waveform = 0x04, go = 0x0c;
constexpr uint8_t control2 = 0x1c, control3 = 0x1d;
constexpr int timeout_ms = 10;

}  // namespace

bool SimHaptic::start(i2c_master_bus_handle_t bus) {
    i2c_device_config_t target{};
    target.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    target.device_address = address;
    target.scl_speed_hz = 100000;
    if (i2c_master_bus_add_device(bus, &target, &device_) != ESP_OK) return false;

    queue_ = xQueueCreate(8, sizeof(Request));
    if (queue_ && xTaskCreate(worker, "sim_haptic", 3072, this, 4, nullptr) == pdPASS) return true;
    if (queue_) vQueueDelete(queue_);
    queue_ = nullptr;
    i2c_master_bus_rm_device(device_);
    return false;
}

bool SimHaptic::enqueue(Operation operation, uint8_t value, bool quiet) {
    const Request request{operation, value, quiet};
    return queue_ && xQueueSend(queue_, &request, 0) == pdTRUE;
}

void SimHaptic::worker(void* context) {
    auto& self = *static_cast<SimHaptic*>(context);
    Request request{};
    for (;;) {
        if (xQueueReceive(self.queue_, &request, portMAX_DELAY) == pdTRUE) self.handle(request);
    }
}

bool SimHaptic::write(uint8_t reg, uint8_t value) {
    const uint8_t bytes[]{reg, value};
    return i2c_master_transmit(device_, bytes, sizeof(bytes), timeout_ms) == ESP_OK;
}

bool SimHaptic::play(const uint8_t* sequence, size_t size) {
    return write(mode, 0) && write(library, 1) && write(go, 0) &&
           i2c_master_transmit(device_, sequence, size, timeout_ms) == ESP_OK && write(go, 1);
}

void SimHaptic::handle(Request request) {
    bool ok = false;
    switch (request.operation) {
        case Operation::play: {
            const uint8_t sequence[]{waveform, request.value, 0};
            ok = play(sequence, sizeof(sequence));
            break;
        }
        case Operation::heartbeat: {
            const uint8_t sequence[]{waveform, 1, 0x87, 2, 0};
            ok = play(sequence, sizeof(sequence));
            break;
        }
        case Operation::real_time:
            ok = write(control2, 0x75) && write(control3, 0xa8) && write(rtp, request.value) && write(mode, 5);
            break;
        case Operation::stop:
            ok = write(rtp, 0) && write(go, 0) && write(mode, 0);
            break;
        case Operation::status: {
            const uint8_t start = 0;
            uint8_t regs[go + 1]{};
            ok = i2c_master_transmit_receive(device_, &start, 1, regs, sizeof(regs), timeout_ms) == ESP_OK;
            if (ok) {
                std::printf("HAPTIC DRV2605L address=0x5a id=%u mode=0x%02x rtp=%u go=%u\n",
                            regs[0] >> 5, regs[mode], regs[rtp], regs[go] & 1);
                return;
            }
            break;
        }
    }
    if (!request.quiet) std::puts(ok ? "HAPTIC I2C ok" : "HAPTIC I2C unavailable (0x5a)");
}

}  // namespace openshd
