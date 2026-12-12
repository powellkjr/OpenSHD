#include "board.hpp"
#include "control_log.hpp"

#include <cstdio>
#include <sys/stat.h>

#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "sdmmc_cmd.h"
#include "sdkconfig.h"

namespace openshd::board {
namespace {

constexpr char tag[] = "openshd_board";
constexpr char pack_dir[] = "/sd/voice/";
QueueHandle_t turns{};

struct Button {
    gpio_num_t pin;
    bool raw{};
    bool stable{};
    uint32_t changed{};

    bool update(uint32_t now, bool enabled = true) {
        const bool pressed = enabled && gpio_get_level(pin) == 0;
        if (pressed != raw) {
            raw = pressed;
            changed = now;
        }
        if (stable == raw || now - changed < 20) return false;
        stable = raw;
        return true;
    }
};

Button ptt_button{ptt};
Button isac_button{isac};
Button click_button{encoder_click};

#ifdef CONFIG_OPENSHD_SIMULATOR
// Wokwi keyboard inputs use pins reserved for the unpopulated Flipper interface.
Button menu_previous{GPIO_NUM_1};
Button menu_next{GPIO_NUM_2};
Button menu_key{GPIO_NUM_16};

bool shortcut_held() {
    // The focused KY-040 also responds to the arrow keys with its built-in bindings.
    return gpio_get_level(isac) == 0 || gpio_get_level(menu_previous.pin) == 0 ||
           gpio_get_level(menu_next.pin) == 0 || gpio_get_level(menu_key.pin) == 0;
}
#endif

void encoder_edge(void*) {
#ifdef CONFIG_OPENSHD_SIMULATOR
    if (shortcut_held()) return;
#endif
    const int step = gpio_get_level(encoder_dt) ? 1 : -1;
    BaseType_t woken = pdFALSE;
    xQueueSendFromISR(turns, &step, &woken);
    if (woken) portYIELD_FROM_ISR();
}

void step_encoder(App& app, int step) {
    app.rotate(step);
    log_control(app, "encoder", step > 0 ? "cw" : "ccw");
}

bool sd_clip_readable(std::string_view filename) {
    const auto path = pack_dir + std::string(filename);
    struct stat file {};
    return stat(path.c_str(), &file) == 0 && S_ISREG(file.st_mode) && file.st_size > 0 &&
           file.st_size % 2 == 0;
}

}  // namespace

void start_controls() {
    gpio_config_t input{};
    input.pin_bit_mask = (1ULL << ptt) | (1ULL << isac) | (1ULL << encoder_clk) |
                         (1ULL << encoder_dt) | (1ULL << encoder_click);
#ifdef CONFIG_OPENSHD_SIMULATOR
    input.pin_bit_mask |= (1ULL << menu_previous.pin) | (1ULL << menu_next.pin) | (1ULL << menu_key.pin);
#endif
    input.mode = GPIO_MODE_INPUT;
    input.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&input));
    turns = xQueueCreate(16, sizeof(int));
    if (!turns) {
        ESP_LOGW(tag, "Encoder queue unavailable");
        return;
    }
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_set_intr_type(encoder_clk, GPIO_INTR_NEGEDGE));
    ESP_ERROR_CHECK(gpio_isr_handler_add(encoder_clk, encoder_edge, nullptr));
}

void poll_controls(App& app, uint32_t now) {
    if (ptt_button.update(now)) {
        const auto result = app.ptt(ptt_button.stable);
        log_control(app, "ptt", ptt_button.stable ? "down" : "up", result);
    }
    if (isac_button.update(now)) {
        app.isac_button(isac_button.stable);
        log_control(app, "isac", isac_button.stable ? "down" : "up");
    }
    bool encoder_click_enabled = true;
#ifdef CONFIG_OPENSHD_SIMULATOR
    // Space can also press the focused KY-040. The PTT shortcut takes priority.
    encoder_click_enabled = gpio_get_level(ptt) != 0;
    if (menu_previous.update(now) && menu_previous.stable) step_encoder(app, -1);
    if (menu_next.update(now) && menu_next.stable) step_encoder(app, 1);
    const bool key_changed = menu_key.update(now);
#endif
    const bool click_changed = click_button.update(now, encoder_click_enabled);
    bool menu_pressed = click_button.stable;
    bool menu_changed = click_changed;
#ifdef CONFIG_OPENSHD_SIMULATOR
    menu_pressed |= menu_key.stable;
    menu_changed |= key_changed;
#endif
    if (menu_changed && menu_pressed != app.menu_button_held()) {
        app.menu_button(menu_pressed);
        log_control(app, "encoder-click", menu_pressed ? "down" : "up");
    }
    int step;
    while (turns && xQueueReceive(turns, &step, 0)) {
#ifdef CONFIG_OPENSHD_SIMULATOR
        if (shortcut_held()) continue;
#endif
        step_encoder(app, step);
    }
}

bool mount_voice_pack(App& app) {
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = SPI2_HOST;
    spi_bus_config_t bus{};
    bus.sclk_io_num = sd_sck;
    bus.mosi_io_num = sd_mosi;
    bus.miso_io_num = sd_miso;
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.data4_io_num = -1;
    bus.data5_io_num = -1;
    bus.data6_io_num = -1;
    bus.data7_io_num = -1;
    const auto bus_status = spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
    if (bus_status != ESP_OK) {
        ESP_LOGW(tag, "SD SPI bus unavailable (%s)", esp_err_to_name(bus_status));
        return false;
    }

    sdspi_device_config_t slot = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot.host_id = SPI2_HOST;
    slot.gpio_cs = sd_cs;
    esp_vfs_fat_mount_config_t mount{};
    mount.max_files = 2;
    sdmmc_card_t* card{};
    const auto status = esp_vfs_fat_sdspi_mount("/sd", &host, &slot, &mount, &card);
    if (status != ESP_OK) {
        ESP_LOGW(tag, "SD unavailable (%s)", esp_err_to_name(status));
        spi_bus_free(SPI2_HOST);
        return false;
    }

    if (auto* manifest = std::fopen("/sd/voice/manifest.txt", "rb")) {
        std::string text(manifest_limit + 1, '\0');
        text.resize(std::fread(text.data(), 1, text.size(), manifest));
        VoicePack pack;
        if (!std::ferror(manifest) && pack.load(text)) {
            app.set_voice_pack(std::move(pack), sd_clip_readable);
            ESP_LOGI(tag, "Loaded SD voice pack");
        } else {
            ESP_LOGW(tag, "Invalid SD voice manifest");
        }
        std::fclose(manifest);
    }
    return true;
}

bool Ring::transmission_done(rmt_channel_handle_t, const rmt_tx_done_event_data_t*, void* context) {
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(static_cast<Ring*>(context)->available_, &woken);
    return woken == pdTRUE;
}

void Ring::start() {
    led::Config config;
    config.pixels = CONFIG_OPENSHD_LED_PIXELS;
    config.offset = CONFIG_OPENSHD_LED_OFFSET;
#ifndef CONFIG_OPENSHD_LED_CLOCKWISE
    config.clockwise = false;
#endif
    config.ceiling = CONFIG_OPENSHD_LED_CEILING;
    config.speed_percent = CONFIG_OPENSHD_LED_SPEED;
    config.seed = CONFIG_OPENSHD_LED_SEED;
    engine_ = led::Engine(config);
    available_ = xSemaphoreCreateBinaryStatic(&buffer_storage_);
    if (!available_) return;
    xSemaphoreGive(available_);

    rmt_tx_channel_config_t channel{};
    channel.gpio_num = ring_data;
    channel.clk_src = RMT_CLK_SRC_DEFAULT;
    channel.resolution_hz = 10000000;
    channel.mem_block_symbols = 48;
    channel.trans_queue_depth = 1;

    rmt_bytes_encoder_config_t encoder{};
    // At 10 MHz each tick is 100 ns. WS2812 bytes are transmitted GRB, MSB first.
    encoder.bit0 = {.duration0 = 4, .level0 = 1, .duration1 = 8, .level1 = 0};
    encoder.bit1 = {.duration0 = 8, .level0 = 1, .duration1 = 4, .level1 = 0};
    encoder.flags.msb_first = 1;
    rmt_tx_event_callbacks_t callbacks{};
    callbacks.on_trans_done = transmission_done;
    ready_ = rmt_new_tx_channel(&channel, &channel_) == ESP_OK &&
             rmt_new_bytes_encoder(&encoder, &encoder_) == ESP_OK &&
             rmt_tx_register_event_callbacks(channel_, &callbacks, this) == ESP_OK &&
             rmt_enable(channel_) == ESP_OK;
    if (!ready_) ESP_LOGW(tag, "LED ring unavailable");
}

void Ring::draw(const App& app, uint32_t now) {
    if (!ready_ || now - last_draw_ < 20) return;
    if (xSemaphoreTake(available_, 0) != pdTRUE) return;
    last_draw_ = now;
    const auto effect = app.led_effect();
    const auto revision = app.animation_revision();
    if (effect != last_effect_ ||
        (revision != last_revision_ && effect != LedEffect::transmit && effect != LedEffect::receive)) {
        effect_since_ = now;
        last_effect_ = effect;
    }
    last_revision_ = revision;
    const auto count = engine_.pixel_count();
    engine_.render(effect, now - effect_since_, app.led_inputs(effect), pixels_);
    for (size_t i = 0; i < count; ++i) {
        frame_[i * 3] = pixels_[i].g;
        frame_[i * 3 + 1] = pixels_[i].r;
        frame_[i * 3 + 2] = pixels_[i].b;
    }
    rmt_transmit_config_t tx{};
    tx.flags.queue_nonblocking = 1;
    // The completion callback returns ownership of the frame buffer.
    if (rmt_transmit(channel_, encoder_, frame_.data(), count * 3, &tx) != ESP_OK) xSemaphoreGive(available_);
}

}  // namespace openshd::board
