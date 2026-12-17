#include "sim_haptic.hpp"

#include <cstdio>

#include "freertos/task.h"

namespace openshd {
namespace {

constexpr uint8_t address = 0x5a;
constexpr uint8_t mode = 0x01, rtp = 0x02, library = 0x03, waveform = 0x04, go = 0x0c;
constexpr uint8_t control2 = 0x1c, control3 = 0x1d;

}  // namespace

bool SimHaptic::start(i2c_master_bus_handle_t bus) {
    if (!device_.attach(bus, address)) return false;

    queue_ = xQueueCreate(8, sizeof(Request));
    if (queue_ && xTaskCreate(worker, "sim_haptic", 3072, this, 4, nullptr) == pdPASS) return true;
    if (queue_) vQueueDelete(queue_);
    queue_ = nullptr;
    device_.detach();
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

bool SimHaptic::play(const uint8_t* sequence, size_t size) {
    return device_.write(mode, 0) && device_.write(library, 1) && device_.write(go, 0) &&
           device_.transmit(sequence, size) && device_.write(go, 1);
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
            ok = device_.write(control2, 0x75) && device_.write(control3, 0xa8) &&
                 device_.write(rtp, request.value) && device_.write(mode, 5);
            break;
        case Operation::stop:
            ok = device_.write(rtp, 0) && device_.write(go, 0) && device_.write(mode, 0);
            break;
        case Operation::status: {
            uint8_t regs[go + 1]{};
            ok = device_.read(0, regs, sizeof(regs));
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
