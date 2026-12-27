#pragma once

#include "openshd/protocol.hpp"
#include "openshd/voice_pack.hpp"
#include "openshd/animation.hpp"
#include "openshd/orientation.hpp"
#include "openshd/party.hpp"

#include <deque>

namespace openshd {

struct Playback {
    Cue cue;
    Clip clip;
    Priority priority;
    unsigned volume;
    std::string message;
    VoicePhrase phrase{};
};

struct Audio {
    virtual ~Audio() = default;
    virtual void play(const Playback& request) = 0;
};

struct Speech {
    virtual ~Speech() = default;
    virtual void listen() = 0;
};

struct BatteryState {
    unsigned percent;
    bool charging;
    bool low() const { return percent <= 15 && !charging; }
};

struct Battery {
    virtual ~Battery() = default;
    virtual std::optional<BatteryState> read() const = 0;
};

struct Haptics {
    virtual ~Haptics() = default;
    virtual void pulse() = 0;
};

struct Accessory {
    virtual ~Accessory() = default;
    virtual bool present() const = 0;
};

struct Transport {
    virtual ~Transport() = default;
    virtual bool send(const Packet& packet) = 0;
    virtual bool send(const PartyMessage&) { return false; }
};

struct Ports {
    Audio* audio{};
    Speech* speech{};
    Battery* battery{};
    Haptics* haptics{};
    Accessory* accessory{};
    Transport* radio{};
};

enum class Menu { home, actions, channels, volume, brightness, demo, join_party };

class App {
public:
    App(std::string agent, Ports ports = {}, unsigned animation_speed = 100);

    void start();
    void tick(uint32_t now_ms);
    Result dispatch(std::string_view command);
    void isac();
    void isac_button(bool pressed);
    void click();
    void back();
    void menu_button(bool pressed);
    void rotate(int direction);
    Result ptt(bool pressed);
    bool receive(const Packet& packet);
    bool receive(const PartyMessage& message);
    void battery_changed();
    void accessory_changed();
    void set_voice_pack(VoicePack pack, VoicePack::Readable sd_readable);
    void request_animation(LedEffect effect, uint32_t duration_ms = 0);
    void end_processing();
    void set_audio_playing(bool active) { audio_playing_ = active; }
    bool audio_playing() const { return audio_playing_; }
    void submit_pcm(const int16_t* samples, size_t count) { envelope_.submit(samples, count); }
    void submit_motion(const motion::Sample& sample);
    void motion_gesture(motion::Gesture gesture);
    motion::Orientation orientation() const { return orientation_.read(now_); }
    const Party& coordination() const { return coordination_; }
    led::Inputs led_inputs(LedEffect effect) const;

    const std::string& agent() const { return agent_; }
    const std::string& agent_display_id() const { return agent_alias_.empty() ? agent_ : agent_alias_; }
    Menu menu() const { return menu_; }
    std::string menu_text() const;
    std::string_view input_prompt() const { return input_prompt_; }
    uint32_t menu_remaining_ms() const;
    std::string_view ready_choice() const;
    bool menu_button_held() const { return menu_pressed_at_.has_value(); }
    bool isac_button_held() const { return isac_held_; }
    LedEffect led_effect() const;
    LedEffect demo_effect() const { return demo_effect_; }
    LedEffect demo_mode() const { return demo_mode_; }
    bool demo_playing() const { return menu_ == Menu::demo && demo_playing_; }
    uint32_t animation_revision() const { return animation_revision_; }
    Channel channel() const { return channel_; }
    const std::string& destination() const;
    std::string channel_id(Channel channel) const;
    std::string active_channel_id() const;
    unsigned volume() const { return volume_; }
    unsigned brightness() const { return brightness_; }
    bool transmitting() const { return tx_.has_value(); }
    const std::optional<Packet>& receiving() const { return rx_; }
    std::optional<BatteryState> battery() const;
    bool accessory_present() const;

private:
    void cue(Cue event, std::string message, VoicePhrase phrase = {}, Priority priority = Priority::normal);
    Result select_channel(Channel channel, std::string_view destination, bool use_joined_party = false,
                          bool announce = true);
    void activate_party_route();
    std::string_view joined_destination(Channel channel) const;
    bool joined_channel(Channel channel) const { return !joined_destination(channel).empty(); }
    std::string_view active_channel_name() const;
    void rotate_channel(int step);
    void select_demo(LedEffect mode);
    void stop_demo();
    void exit_demo();
    bool agent_blocked(std::string_view id) const;

    std::string agent_;
    std::string agent_alias_;
    std::vector<std::string> blocked_agents_;
    Ports ports_;
    Party coordination_;
    bool managed_ptt_{};
    bool party_route_pending_{};
    struct PartyNotice { std::string message; bool signal; VoicePhrase phrase; };
    std::deque<PartyNotice> party_notices_;
    uint32_t party_notice_at_{};
    VoicePack voice_pack_;
    VoicePack::Readable sd_readable_;
    Menu menu_{Menu::home};
    std::string_view input_prompt_;
    unsigned menu_index_{};
    std::vector<PartyOption> party_options_;
    unsigned party_index_{};
    std::optional<unsigned> menu_group_;
    std::optional<unsigned> demo_page_;
    uint32_t menu_at_{};
    std::optional<uint32_t> menu_pressed_at_;
    bool menu_hold_handled_{};
    int menu_direction_{};
    bool isac_held_{};
    std::optional<uint32_t> ready_choice_for_;
    bool ready_choice_no_{};
    LedEffect demo_effect_{LedEffect::party};
    LedEffect demo_mode_{LedEffect::count};
    bool demo_playing_{};
    uint32_t demo_since_{};
    unsigned animation_speed_;
    uint32_t demo_interval_;
    Channel channel_{Channel::party};
    std::string party_{"open"};
    std::string squad_{"open"};
    std::string peer_;
    std::optional<uint32_t> channel_wheel_at_;
    int channel_wheel_direction_{};
    bool channel_wheel_changed_{};
    unsigned volume_{60};
    bool battery_low_{};
    unsigned brightness_{100};
    led::PcmEnvelope envelope_;
    bool audio_playing_{};
    bool compass_on_{};
    motion::Service orientation_;
    LedEffect requested_effect_{LedEffect::count};
    uint32_t requested_at_{};
    uint32_t requested_duration_{};
    uint32_t animation_revision_{};
    uint32_t now_{};
    uint32_t last_send_{};
    uint32_t last_receive_{};
    uint32_t session_{};
    std::optional<Packet> tx_;
    std::optional<Packet> rx_;
};

}  // namespace openshd
