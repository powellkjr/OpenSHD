#include "board.hpp"
#include "control_log.hpp"

#include <cstdio>
#include <sys/stat.h>

#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "sdmmc_cmd.h"
#include "sdkconfig.h"

#ifdef CONFIG_OPENSHD_A16_CONTROLS
#include "driver/i2c_master.h"
#endif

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
        return sample(now, enabled && gpio_get_level(pin) == 0);
    }

    bool release() {
        raw = false;
        const bool was_pressed = stable;
        stable = false;
        return was_pressed;
    }

    bool sample(uint32_t now, bool pressed) {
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

void publish_ptt(App& app) {
    const auto result = app.ptt(ptt_button.stable);
    log_control(app, "ptt", ptt_button.stable ? "down" : "up", result);
}

#ifdef CONFIG_OPENSHD_A16_CONTROLS
constexpr uint32_t button_poll_ms = 10;
constexpr uint32_t button_stale_ms = 50;
constexpr int button_timeout_ms = 10;
constexpr uint8_t input_port = 0x00;
constexpr uint8_t ptt_mask = 1 << 1;
constexpr uint8_t isac_mask = 1 << 2;
constexpr uint8_t click_mask = 1 << 3;
i2c_master_dev_handle_t button_expander{};
uint32_t last_attempt{};
uint32_t last_sample{};
bool have_sample{};
bool ptt_needs_release{};

struct ChargerBattery {
    i2c_master_dev_handle_t device{};
    enum class Phase { idle, trigger, status, voltage };
    Phase phase{Phase::idle};
    uint32_t cycle_started{};
    uint32_t conversion_started{};
    uint32_t last_valid{};
    unsigned low_samples{};
    bool charging{};
    bool low{};

    bool read(uint8_t reg, uint8_t* data, size_t size) const {
        return i2c_master_transmit_receive(device, &reg, 1, data, size, 5) == ESP_OK;
    }

    bool poll(uint32_t now) {
        if (!device) return false;
        switch (phase) {
        case Phase::idle: {
            if (now - cycle_started < 1000) break;
            cycle_started = now;
            uint8_t part{};
            if (read(0x48, &part, 1) && ((part >> 3) & 7) == 3)
                phase = Phase::trigger;
            else
                low_samples = 0;
            break;
        }
        case Phase::trigger: {
            // ADC enable and one-shot mode. Leave all charge controls alone.
            const uint8_t command[] = {0x2e, 0xc0};
            if (i2c_master_transmit(device, command, sizeof(command), 5) == ESP_OK) {
                conversion_started = now;
                phase = Phase::status;
            } else {
                low_samples = 0;
                phase = Phase::idle;
            }
            break;
        }
        case Phase::status: {
            if (now - conversion_started < 400) break;
            uint8_t status[3]{};
            if (!read(0x1c, status, sizeof(status)) || !(status[2] & (1 << 5))) {
                low_samples = 0;
                phase = Phase::idle;
                break;
            }
            const auto charge_state = status[0] >> 5;
            charging = (charge_state >= 1 && charge_state <= 4) || charge_state == 6;
            phase = Phase::voltage;
            break;
        }
        case Phase::voltage: {
            phase = Phase::idle;
            uint8_t bytes[2]{};
            if (!read(0x3b, bytes, sizeof(bytes))) {
                low_samples = 0;
                break;
            }
            const int millivolts = (bytes[0] << 8) | bytes[1];
            if (millivolts < 4000 || millivolts > 9000) {
                low_samples = 0;
                break;
            }
            last_valid = now;
            if (charging || millivolts >= 6900) low = false;
            if (charging || millivolts > 6600) low_samples = 0;
            else if (low_samples < 3 && ++low_samples == 3) low = true;
            break;
        }
        }
        if (now - last_valid >= 3000) {
            low = false;
        }
        return low;
    }
};

ChargerBattery charger_battery;

void start_a16_i2c() {
    i2c_master_bus_config_t bus_config{};
    bus_config.i2c_port = I2C_NUM_0;
    bus_config.sda_io_num = GPIO_NUM_5;
    bus_config.scl_io_num = GPIO_NUM_6;
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    i2c_master_bus_handle_t bus{};
    const auto status = i2c_new_master_bus(&bus_config, &bus);
    if (status != ESP_OK) {
        ESP_LOGW(tag, "A16 I2C bus unavailable (%s)", esp_err_to_name(status));
        return;
    }
    const auto add_device = [bus](uint16_t address, uint32_t speed,
                                  i2c_master_dev_handle_t* handle, const char* name) {
        i2c_device_config_t config{};
        config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        config.device_address = address;
        config.scl_speed_hz = speed;
        const auto result = i2c_master_bus_add_device(bus, &config, handle);
        if (result != ESP_OK) ESP_LOGW(tag, "A16 %s unavailable (%s)", name, esp_err_to_name(result));
    };
    add_device(0x20, 400000, &button_expander, "button expander");
    add_device(0x6b, 100000, &charger_battery.device, "charger");
    if (!button_expander && !charger_battery.device) i2c_del_master_bus(bus);
}

void expire_buttons(App& app, uint32_t now) {
    if (!have_sample || now - last_sample < button_stale_ms) return;
    have_sample = false;
    ptt_needs_release = true;
    if (ptt_button.release()) publish_ptt(app);
    if (isac_button.release()) {
        app.isac_button(false);
        log_control(app, "isac", "up");
    }
    if (click_button.release() && app.menu_button_held()) {
        app.menu_button(false);
        log_control(app, "encoder-click", "up");
    }
}
#endif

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

rmt_bytes_encoder_config_t pixel_encoder_config() {
    rmt_bytes_encoder_config_t encoder{};
    // At 10 MHz each tick is 100 ns. WS2812 bytes are transmitted GRB, MSB first.
    encoder.bit0 = {.duration0 = 4, .level0 = 1, .duration1 = 8, .level1 = 0};
    encoder.bit1 = {.duration0 = 8, .level0 = 1, .duration1 = 4, .level1 = 0};
    encoder.flags.msb_first = 1;
    return encoder;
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
    input.pin_bit_mask = (1ULL << encoder_clk) | (1ULL << encoder_dt);
#ifdef CONFIG_OPENSHD_A16_CONTROLS
    start_a16_i2c();
#else
    input.pin_bit_mask |= (1ULL << ptt) | (1ULL << isac) | (1ULL << encoder_click);
#endif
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
#ifdef CONFIG_OPENSHD_A16_CONTROLS
    expire_buttons(app, now);
    bool fresh = false;
    uint8_t levels = 0xff;
    if (button_expander && now - last_attempt >= button_poll_ms) {
        last_attempt = now;
        fresh = i2c_master_transmit_receive(button_expander, &input_port, 1, &levels, 1,
                                            button_timeout_ms) == ESP_OK;
        now = static_cast<uint32_t>(esp_timer_get_time() / 1000);
        expire_buttons(app, now);
        if (fresh) {
            have_sample = true;
            last_sample = now;
            if (levels & ptt_mask) ptt_needs_release = false;
        }
    }
    if (fresh && ptt_button.sample(now, !ptt_needs_release && !(levels & ptt_mask))) publish_ptt(app);
    const bool isac_changed = fresh && isac_button.sample(now, !(levels & isac_mask));
    const bool click_changed = fresh && click_button.sample(now, !(levels & click_mask));
#else
    if (ptt_button.update(now)) publish_ptt(app);
    const bool isac_changed = isac_button.update(now);
#endif
    if (isac_changed) {
        app.isac_button(isac_button.stable);
        log_control(app, "isac", isac_button.stable ? "down" : "up");
    }
#ifndef CONFIG_OPENSHD_A16_CONTROLS
    bool encoder_click_enabled = true;
#endif
#ifdef CONFIG_OPENSHD_SIMULATOR
    // Space can also press the focused KY-040. The PTT shortcut takes priority.
    encoder_click_enabled = gpio_get_level(ptt) != 0;
    if (menu_previous.update(now) && menu_previous.stable) step_encoder(app, -1);
    if (menu_next.update(now) && menu_next.stable) step_encoder(app, 1);
    const bool key_changed = menu_key.update(now);
#endif
#ifndef CONFIG_OPENSHD_A16_CONTROLS
    const bool click_changed = click_button.update(now, encoder_click_enabled);
#endif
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

#ifdef CONFIG_OPENSHD_A16_CONTROLS
void StatusPixel::start() {
    rmt_tx_channel_config_t channel{};
    channel.gpio_num = GPIO_NUM_15;
    channel.clk_src = RMT_CLK_SRC_DEFAULT;
    channel.resolution_hz = 10000000;
    channel.mem_block_symbols = 48;
    channel.trans_queue_depth = 1;
    auto encoder = pixel_encoder_config();
    // The side-view SK6812 specifies a 0.30 us typical zero high time.
    encoder.bit0.duration0 = 3;
    encoder.bit0.duration1 = 9;
    ready_ = rmt_new_tx_channel(&channel, &channel_) == ESP_OK &&
             rmt_new_bytes_encoder(&encoder, &encoder_) == ESP_OK &&
             rmt_enable(channel_) == ESP_OK;
    if (!ready_) {
        if (encoder_) rmt_del_encoder(encoder_);
        if (channel_) rmt_del_channel(channel_);
        ESP_LOGW(tag, "A16 status pixel unavailable");
    }
}

void StatusPixel::draw(const App& app, uint32_t now) {
#ifdef CONFIG_OPENSHD_A16_CONTROLS
    const bool charger_low = charger_battery.poll(now);
#endif
    if (!ready_ || now - last_draw_ < 20) return;
    if (now - last_battery_check_ >= 250) {
        last_battery_check_ = now;
        const auto battery = app.battery();
        bool low = battery && battery->low();
#ifdef CONFIG_OPENSHD_A16_CONTROLS
        low = low || charger_low;
#endif
        if (low && !low_) low_since_ = now;
        low_ = low;
    }

    // SK6812 wire order is GRB. Leave the data line low between updates.
    std::array<uint8_t, 3> next{5, 0, 0};  // Dim green while idle.
    if (app.transmitting()) next = {12, 40, 0};  // Orange.
    else if (app.receiving()) next = {26, 0, 26};  // Cyan.
    if (low_) {
        constexpr uint32_t repeat_ms = 5000;
        constexpr uint32_t pulse_ms = 120;
        const auto phase = (now - low_since_) % repeat_ms;
        if (phase < 4 * pulse_ms)
            next = (phase / pulse_ms) % 2 == 0 ? std::array<uint8_t, 3>{0, 42, 0}
                                               : std::array<uint8_t, 3>{};
    }

    if (frame_ == next || rmt_tx_wait_all_done(channel_, 0) != ESP_OK) return;
    frame_ = next;
    rmt_transmit_config_t tx{};
    tx.flags.queue_nonblocking = 1;
    if (rmt_transmit(channel_, encoder_, frame_->data(), frame_->size(), &tx) != ESP_OK)
        frame_.reset();
    last_draw_ = now;
}
#endif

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

    const auto encoder = pixel_encoder_config();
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
