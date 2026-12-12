#pragma once

#include "openshd/orientation.hpp"
#include "driver/i2c_master.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

namespace openshd {

class SimImu {
public:
    bool start(i2c_master_bus_handle_t bus);
    std::optional<motion::Sample> take();

private:
    static void worker(void* context);
    motion::Sample read(uint32_t now);

    i2c_master_dev_handle_t inertial_{}, compass_{};
    QueueHandle_t samples_{};
    bool inertial_ready_{}, compass_ready_{};
    uint32_t last_inertial_probe_{}, last_compass_probe_{};
};

}  // namespace openshd
