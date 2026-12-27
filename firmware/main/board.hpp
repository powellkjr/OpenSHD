#pragma once

#include "driver/gpio.h"
#include "driver/rmt_tx.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "openshd/app.hpp"
#include "sdkconfig.h"

namespace openshd::board {

// OpenSHD-GPIO-Map.md, architecture v0.4.
constexpr gpio_num_t ptt = GPIO_NUM_4;
constexpr gpio_num_t isac = GPIO_NUM_15;
constexpr gpio_num_t encoder_clk = GPIO_NUM_12;
constexpr gpio_num_t encoder_dt = GPIO_NUM_13;
constexpr gpio_num_t encoder_click = GPIO_NUM_14;
constexpr gpio_num_t ring_data = GPIO_NUM_11;
constexpr gpio_num_t sd_sck = GPIO_NUM_39;
constexpr gpio_num_t sd_mosi = GPIO_NUM_40;
constexpr gpio_num_t sd_miso = GPIO_NUM_41;
constexpr gpio_num_t sd_cs = GPIO_NUM_42;

void start_controls();
void poll_controls(App& app, uint32_t now);
bool mount_voice_pack(App& app);

#ifdef CONFIG_OPENSHD_A16_CONTROLS
class StatusPixel {
public:
    void start();
    void draw(const App& app, uint32_t now);

private:
    rmt_channel_handle_t channel_{};
    rmt_encoder_handle_t encoder_{};
    std::optional<std::array<uint8_t, 3>> frame_;
    uint32_t last_draw_{};
    uint32_t last_battery_check_{};
    uint32_t low_since_{};
    bool low_{};
    bool ready_{};
};
#endif

class Ring {
public:
    void start();
    void draw(const App& app, uint32_t now);

private:
    static bool transmission_done(rmt_channel_handle_t, const rmt_tx_done_event_data_t*, void* context);
    led::Engine engine_;
    led::Pixels pixels_{};
    rmt_channel_handle_t channel_{};
    rmt_encoder_handle_t encoder_{};
    StaticSemaphore_t buffer_storage_{};
    SemaphoreHandle_t available_{};
    bool ready_{};
    uint32_t last_draw_{};
    uint32_t effect_since_{};
    uint32_t last_revision_{};
    LedEffect last_effect_{LedEffect::count};
    std::array<uint8_t, led::max_pixels * 3> frame_{};
};

}  // namespace openshd::board
