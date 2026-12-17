#pragma once

#include "openshd/orientation.hpp"
#include "sdkconfig.h"
#ifdef CONFIG_OPENSHD_SIM_MPU6050
#include "mpu6050.hpp"
#endif
#include "sim_registers.hpp"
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

    QueueHandle_t samples_{};
    SimRegisters inertial_{8};
#ifdef CONFIG_OPENSHD_SIM_MPU6050
    motion::Mpu6050 mpu_;
#else
    SimRegisters compass_{8};
    bool inertial_ready_{}, compass_ready_{};
    uint32_t last_inertial_probe_{}, last_compass_probe_{};
#endif
};

}  // namespace openshd
