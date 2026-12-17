#pragma once

#include "sim_registers.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace openshd {

class SimHaptic {
public:
    enum class Operation { play, heartbeat, real_time, stop, status };
    bool start(i2c_master_bus_handle_t bus);
    bool enqueue(Operation operation, uint8_t value = 0, bool quiet = false);

private:
    struct Request {
        Operation operation;
        uint8_t value;
        bool quiet;
    };

    static void worker(void* context);
    void handle(Request request);
    bool play(const uint8_t* sequence, size_t size);

    SimRegisters device_{10};
    QueueHandle_t queue_{};
};

}  // namespace openshd
