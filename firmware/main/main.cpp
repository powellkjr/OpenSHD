#include "board.hpp"
#include "esp_now_transport.hpp"

#include <cstdio>

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#ifdef CONFIG_OPENSHD_SIMULATOR
#include "simulator.hpp"
#endif

extern "C" void app_main() {
    using namespace openshd;
    EspNowTransport radio;
    const auto status = radio.start();
    auto* transport = status == ESP_OK ? &radio : nullptr;
    if (!transport) ESP_LOGW("openshd", "Radio unavailable (%s)", esp_err_to_name(status));

#ifdef CONFIG_OPENSHD_SIMULATOR
    Simulator simulator;
    if (!simulator.start()) ESP_LOGW("openshd", "Serial injection unavailable");
    const auto ports = simulator.ports(transport);
#else
    Ports ports{};
    ports.radio = transport;
#endif

    App app(radio.agent(), ports, CONFIG_OPENSHD_LED_SPEED);
    board::start_controls();
    board::Ring ring;
    ring.start();
#ifdef CONFIG_OPENSHD_A16_CONTROLS
    board::StatusPixel status_pixel;
    status_pixel.start();
#endif
    const bool sd_mounted = board::mount_voice_pack(app);
    app.tick(static_cast<uint32_t>(esp_timer_get_time() / 1000));
    app.start();
    ESP_LOGI("openshd", "OpenSHD ready agent=%s radio=%s sd=%s", app.agent().c_str(),
             transport ? "ready" : "absent", sd_mounted ? "mounted" : "absent");
    ESP_LOGI("openshd", "Ring engine ready, %d pixels on GPIO11", CONFIG_OPENSHD_LED_PIXELS);

    auto last_demo = LedEffect::count;
    auto last_mode = LedEffect::count;
    while (true) {
        const auto now = static_cast<uint32_t>(esp_timer_get_time() / 1000);
        app.tick(now);
        radio.poll(app);
        board::poll_controls(app, now);
#ifdef CONFIG_OPENSHD_SIMULATOR
        simulator.poll(app, sd_mounted, now);
        simulator.preview_haptics(app, now);
#endif
        const auto demo = app.demo_playing() ? app.demo_effect() : LedEffect::count;
        const auto mode = app.demo_mode();
        if (demo != LedEffect::count && (demo != last_demo || mode != last_mode)) {
            std::printf("DEMO effect=%s mode=%s\n", led_effect_name(demo), demo_mode_name(mode).data());
        }
        last_demo = demo;
        last_mode = mode;
        ring.draw(app, now);
#ifdef CONFIG_OPENSHD_A16_CONTROLS
        status_pixel.draw(app, now);
#endif
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
