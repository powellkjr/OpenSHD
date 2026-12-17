#pragma once

#include "openshd/app.hpp"
#include "sim_haptic.hpp"
#include "sim_imu.hpp"

namespace openshd {

class Simulator final : public Audio, public Speech, public Battery, public Haptics, public Accessory {
public:
    Ports ports(Transport* radio);
    bool start();
    void poll(App& app, bool sd_mounted, uint32_t now);
    void preview_haptics(const App& app, uint32_t now);

private:
    void play(const Playback& request) override;
    void listen() override;
    std::optional<BatteryState> read() const override { return battery_; }
    void pulse() override;
    bool present() const override { return accessory_; }
    void command(App& app, bool sd_mounted, std::string_view line, uint32_t now);
    void imu_command(App& app, std::string_view line);
    void haptic_command(std::string_view line);
    void advance_audio(App& app, uint32_t now);
    bool send_to_bravo(std::string_view line);
    void poll_bravo();

    std::optional<BatteryState> battery_{BatteryState{100, false}};
    bool accessory_{};
    bool uart_ready_{};
    bool overflow_{};
    bool bravo_uart_ready_{};
    std::string bravo_line_;
    SimHaptic haptic_;
    SimImu imu_;
    bool imu_calibrated_{true};
    bool demo_haptics_{true};
    LedEffect haptic_demo_effect_{LedEffect::count};
    uint32_t haptic_demo_revision_{};
    uint32_t haptic_demo_started_{};
    uint32_t haptic_demo_next_cycle_{};
    std::string line_;
    std::optional<std::string> recognized_;
    uint32_t recognized_at_{};
    unsigned pending_playback_ms_{};
    uint32_t playback_started_{};
    unsigned playback_ms_{};
    uint32_t last_pcm_{};
};

void print_state(const App& app, bool sd_mounted);

}  // namespace openshd
