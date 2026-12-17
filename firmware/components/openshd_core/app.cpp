#include "openshd/app.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace openshd {
namespace {

constexpr uint32_t ptt_refresh_ms = 300;
constexpr uint32_t ptt_expiry_ms = 1200;
constexpr uint32_t channel_wheel_ms = 1600;
constexpr std::array channels{Channel::party, Channel::squad, Channel::direct};
constexpr std::string_view channel_prefixes = "PSA";
constexpr std::array channel_colors{led::Color::standby, led::Color::banshee, led::Color::dark_zone};
constexpr size_t channel_index(Channel channel) { return static_cast<size_t>(channel); }
std::string format_channel_id(Channel channel, std::string_view name) {
    if (name.empty() && channel == Channel::direct) return {};
    if (channel != Channel::direct && (name.empty() || name == "open")) name = "0000";
    return channel_prefixes[channel_index(channel)] + std::string(name);
}

std::string_view route_target(Channel channel, std::string_view target) {
    const char prefix = static_cast<char>(channel_prefixes[channel_index(channel)] - 'A' + 'a');
    if (target.size() == 5 && target.front() == prefix && parse_unsigned(target.substr(1))) {
        target.remove_prefix(1);
    }
    return channel != Channel::direct && target == "0000" ? "open" : target;
}
constexpr int demo_effect_count = static_cast<int>(LedEffect::count);

constexpr uint32_t menu_timeout_ms = 3000;
constexpr std::array menu_colors{led::Color::standby, led::Color::banshee, led::Color::dark_zone,
                                 led::Color::teal, led::Color::amber, led::Color::green,
                                 led::Color::rogue, led::Color::white};

constexpr uint32_t menu_hold_ms = 600;
constexpr unsigned demos_group = 7;
enum class MenuAction { run, list, open, prompt, group, demo_category, demo_effect };
struct Action {
    std::string_view label, command;
    MenuAction type{MenuAction::run};
    Menu screen{Menu::home};
    LedEffect demo{LedEffect::count};
    std::string_view prompt{};
};
constexpr Action prompt(std::string_view label, std::string_view message, std::string_view prefix) {
    return {label, message, MenuAction::prompt, Menu::home, LedEffect::count, prefix};
}
struct MenuPage { const Action* actions; size_t count; };

template <size_t N>
constexpr MenuPage page(const Action (&actions)[N]) {
    static_assert(N <= menu_colors.size());
    return {actions, N};
}

constexpr Action root_actions[]{
    {"Channels", "", MenuAction::group}, {"Party", "", MenuAction::group},
    {"Squad", "", MenuAction::group}, {"Agents", "", MenuAction::group},
    {"Timer", "", MenuAction::group}, {"Device", "", MenuAction::group},
    {"Effects", "", MenuAction::group}, {"Demos", "", MenuAction::group}
};
constexpr Action channel_actions[]{
    {"Select channel", "", MenuAction::open, Menu::channels},
    prompt("Private channel", "Say channel private followed by the agent ID.", "channel private")
};
constexpr Action party_actions[]{
    {"List parties", "find nearby parties", MenuAction::list},
    prompt("Create party", "Say create party channel followed by four digits.", "create party channel"),
    {"Join party", "", MenuAction::open, Menu::join_party},
    {"Leave party", "leave party"},
    {"Switch to party", "switch to party channel"},
    {"Party status", "party status"},
    {"Ready check", "initiate ready check"}
};
constexpr Action squad_actions[]{
    {"List squads", "list squads", MenuAction::list},
    prompt("Create squad", "Say create squad followed by four digits.", "create squad"),
    prompt("Join squad", "Say join squad followed by four digits.", "join squad"),
    {"Leave squad", "leave squad"},
    {"Switch to squad", "switch to squad channel"}
};
constexpr Action agent_actions[]{
    {"List agents", "identify nearby agents"},
    {"Change ID", "Say change agent ID followed by your new ID.", MenuAction::prompt},
    {"Block agent", "Say block agent followed by their ID.", MenuAction::prompt}
};
constexpr Action timer_actions[]{
    {"Start ten-minute party timer", "start ten-minute party timer"},
    {"Time remaining", "time remaining"},
    {"Pause party timer", "pause party timer"},
    {"Resume party timer", "resume party timer"},
    {"Add two minutes", "add two minutes"},
    {"Cancel party timer", "cancel party timer"}
};
constexpr Action device_actions[]{
    {"Volume", "", MenuAction::open, Menu::volume},
    {"Brightness", "", MenuAction::open, Menu::brightness},
    {"Show compass", "show compass"},
    {"Turn compass off", "compass off"},
    {"Check accessories", "accessory"},
    {"Accessory scan", "accessory scan"},
    {"Battery", "battery"}, {"Status", "status"}
};
constexpr Action effect_actions[]{
    {"Pulse", "pulse"}, {"Rogue", "effect rogue"}, {"Recovery", "effect recovery"},
    {"Dark Zone scan", "effect dark-zone"}, {"Banshee", "effect banshee"}, {"Jammer", "effect jammer"}
};
constexpr Action demo_choice(std::string_view label, LedEffect effect) {
    return {label, "", MenuAction::demo_effect, Menu::demo, effect};
}
constexpr Action demo_actions[]{
    {"Navigation", "", MenuAction::demo_category}, {"Radio and Voice", "", MenuAction::demo_category},
    {"Device Status", "", MenuAction::demo_category}, {"Beacon Effects", "", MenuAction::demo_category},
    demo_choice("Demo loop", LedEffect::count)
};
constexpr Action demo_navigation[]{
    demo_choice("Party", LedEffect::party), demo_choice("Squad", LedEffect::squad),
    demo_choice("Private", LedEffect::direct), demo_choice("Channel wheel", LedEffect::channel_preview),
    demo_choice("Menu wheel", LedEffect::menu_preview), demo_choice("Compass", LedEffect::compass),
    demo_choice("Volume", LedEffect::volume), demo_choice("Brightness", LedEffect::brightness)
};
constexpr Action demo_radio[]{
    demo_choice("Transmit", LedEffect::transmit), demo_choice("Receive", LedEffect::receive),
    demo_choice("Listening", LedEffect::listening), demo_choice("Processing", LedEffect::processing),
    demo_choice("Speaking", LedEffect::speaking)
};
constexpr Action demo_device[]{
    demo_choice("Battery", LedEffect::battery), demo_choice("Low battery", LedEffect::low_battery),
    demo_choice("Charging", LedEffect::charging), demo_choice("Accessory scan", LedEffect::accessory_scan),
    demo_choice("Confirmation", LedEffect::confirmation), demo_choice("Ready check", LedEffect::ready_check),
    demo_choice("Error", LedEffect::error)
};
constexpr Action demo_beacon[]{
    demo_choice("Startup", LedEffect::startup), demo_choice("Standby", LedEffect::standby),
    demo_choice("Rogue", LedEffect::rogue), demo_choice("Recovery", LedEffect::recovery),
    demo_choice("Pulse", LedEffect::pulse), demo_choice("Dark Zone scan", LedEffect::dark_zone),
    demo_choice("Banshee", LedEffect::banshee), demo_choice("Jammer", LedEffect::jammer)
};
constexpr MenuPage groups[]{page(channel_actions), page(party_actions), page(squad_actions), page(agent_actions),
                            page(timer_actions), page(device_actions), page(effect_actions), page(demo_actions)};
constexpr MenuPage demo_pages[]{page(demo_navigation), page(demo_radio), page(demo_device), page(demo_beacon)};
static_assert(std::size(groups) == std::size(root_actions));
static_assert(std::size(demo_pages) + 1 == std::size(demo_actions));

MenuPage menu_page(std::optional<unsigned> group, std::optional<unsigned> demo_page) {
    if (demo_page) return demo_pages[*demo_page];
    return group ? groups[*group] : page(root_actions);
}

uint32_t demo_interval(unsigned speed) {
    uint32_t interval = 2000;
    for (int i = 0; i < demo_effect_count; ++i) {
        interval = std::max(interval, led::duration_ms(static_cast<LedEffect>(i)) * 100 / speed);
    }
    return interval;
}

}  // namespace

App::App(std::string agent, Ports ports, unsigned animation_speed)
    : agent_(std::move(agent)), ports_(ports),
      coordination_(agent_, [this](const PartyMessage& message) { return ports_.radio && ports_.radio->send(message); },
          [this](std::string text, bool signal, VoicePhrase phrase) {
              if (party_notices_.size() >= 16) party_notices_.pop_front();
              party_notices_.push_back({std::move(text), signal, std::move(phrase)});
          }),
      animation_speed_(std::clamp(animation_speed, 25U, 400U)),
      demo_interval_(demo_interval(animation_speed_)) {}

void App::start() {
    request_animation(LedEffect::startup);
    cue(Cue::ready, "ISAC online.", VoicePhrase::online());
}

void App::tick(uint32_t now_ms) {
    now_ = now_ms;
    if (channel_wheel_at_ && now_ - *channel_wheel_at_ >= channel_wheel_ms) channel_wheel_at_.reset();
    if (menu_pressed_at_ && !menu_hold_handled_ && now_ - *menu_pressed_at_ >= menu_hold_ms) {
        menu_hold_handled_ = true;
        back();
    }
    if (menu_ != Menu::home && menu_ != Menu::demo && !menu_button_held() && !menu_remaining_ms()) {
        menu_ = Menu::home;
        menu_group_.reset();
        demo_page_.reset();
        channel_wheel_at_.reset();
    }
    coordination_.tick(now_ms);
    if (party_route_pending_ && !tx_ && !coordination_.ready_check_active()) activate_party_route();
    envelope_.advance(now_ms);
    if (requested_effect_ != LedEffect::count && now_ - requested_at_ >= requested_duration_) {
        requested_effect_ = LedEffect::count;
    }
    if (demo_playing() && demo_mode_ == LedEffect::count) {
        const uint32_t steps = (now_ - demo_since_) / demo_interval_;
        if (steps > 0) {
            demo_effect_ = static_cast<LedEffect>((static_cast<uint32_t>(demo_effect_) + steps) % demo_effect_count);
            demo_since_ += steps * demo_interval_;
        }
    }
    if (rx_ && now_ - last_receive_ >= ptt_expiry_ms) rx_.reset();
    if (tx_ && now_ - last_send_ >= ptt_refresh_ms) {
        ports_.radio->send(*tx_);
        last_send_ = now_;
    }
    if (!party_notices_.empty() && !transmitting() && !receiving() && !audio_playing_ &&
        static_cast<int32_t>(now_ - party_notice_at_) >= 0) {
        auto notice = std::move(party_notices_.front());
        party_notices_.pop_front();
        party_notice_at_ = now_ + 1100;
        cue(Cue::party, std::move(notice.message), std::move(notice.phrase));
        if (notice.signal) {
            request_animation(LedEffect::confirmation);
            if (ports_.haptics) ports_.haptics->pulse();
        }
    }
}

LedEffect App::led_effect() const {
    if (tx_) return LedEffect::transmit;
    if (rx_) return LedEffect::receive;
    if (coordination_.ready_check_active()) return LedEffect::ready_check;
    if (isac_held_ && menu_ == Menu::home && ports_.speech) return LedEffect::listening;
    if (menu_ == Menu::actions || menu_ == Menu::join_party) return LedEffect::menu_preview;
    if (demo_playing()) return demo_effect_;
    if (menu_ == Menu::channels ||
        (menu_ == Menu::home && channel_wheel_at_ && joined_channel(channel_))) return LedEffect::channel_preview;
    if (requested_effect_ != LedEffect::count) return requested_effect_;
    if (audio_playing_) return LedEffect::speaking;
    if (compass_on_ && orientation().north_on_ring_deg) return LedEffect::compass;
    if (menu_ == Menu::volume) return LedEffect::volume;
    if (menu_ == Menu::brightness) return LedEffect::brightness;
    if (const auto state = battery()) {
        if (state->charging) return LedEffect::charging;
        if (state->percent <= 15) return LedEffect::low_battery;
    }
    switch (channel_) {
        case Channel::party: return LedEffect::party;
        case Channel::squad: return LedEffect::squad;
        case Channel::direct: return LedEffect::direct;
    }
    return LedEffect::party;
}

void App::request_animation(LedEffect effect, uint32_t duration_ms) {
    requested_effect_ = effect;
    requested_at_ = now_;
    requested_duration_ = duration_ms ? duration_ms :
        std::max<uint32_t>(1, led::duration_ms(effect) * 100 / animation_speed_);
    if (menu_ != Menu::demo) ++animation_revision_;
}

void App::end_processing() {
    if (requested_effect_ == LedEffect::processing) requested_effect_ = LedEffect::count;
}

led::Inputs App::led_inputs(LedEffect effect) const {
    led::Inputs inputs;
    inputs.envelope = envelope_.level();
    inputs.brightness = brightness_;
    inputs.level = 100;
    if (effect == LedEffect::ready_check) {
        for (const auto& member : coordination_.state().members) {
            if (member.ready == 3 || inputs.readiness_count >= inputs.readiness.size()) continue;
            inputs.readiness[inputs.readiness_count++] = member.ready == 1 ? led::Color::green :
                member.ready == 2 ? led::Color::rogue : led::Color::amber;
        }
        if (const auto choice = ready_choice(); !choice.empty()) inputs.ready_selected = choice == "Ready";
        if (!inputs.readiness_count && demo_playing()) {
            inputs.readiness = {led::Color::green, led::Color::rogue, led::Color::amber, led::Color::green};
            inputs.readiness_count = 4;
            inputs.ready_selected = true;
        }
    }
    if (effect == LedEffect::compass) {
        inputs.north_on_ring_deg = orientation().north_on_ring_deg;
        if (!inputs.north_on_ring_deg && demo_playing()) inputs.north_on_ring_deg = 348.75f;
    }
    if (effect == LedEffect::accessory_scan) inputs.down_on_ring_deg = orientation().down_on_ring_deg;
    if (effect == LedEffect::channel_preview) {
        auto& wheel = inputs.wheel;
        for (size_t offset = 0; offset < channels.size(); ++offset) {
            const auto index = (channel_index(channel_) + offset) % channels.size();
            if (demo_playing() || joined_channel(channels[index])) {
                wheel.colors[wheel.count++] = channel_colors[index];
            }
        }
        wheel.selected = demo_playing() || joined_channel(channel_);
        if (!demo_playing() && channel_wheel_at_) {
            wheel.age_ms = now_ - *channel_wheel_at_;
            wheel.direction = channel_wheel_direction_;
            wheel.changed = channel_wheel_changed_;
        }
    }
    if (effect == LedEffect::menu_preview) {
        auto& wheel = inputs.wheel;
        const bool joining = menu_ == Menu::join_party;
        const auto count = joining ? party_options_.size() : menu_page(menu_group_, demo_page_).count;
        wheel.count = static_cast<unsigned>(std::min(count, menu_colors.size()));
        const auto selected = joining ? party_index_ : demo_playing() ? 0U : menu_index_;
        for (unsigned i = 0; i < wheel.count; ++i) {
            wheel.colors[i] = menu_colors[((selected + i) % count) % menu_colors.size()];
        }
        if (!demo_playing()) {
            wheel.age_ms = now_ - menu_at_;
            wheel.direction = menu_direction_;
        }
    }
    if (effect == LedEffect::volume) inputs.level = demo_playing() ? 60 : volume_;
    if (effect == LedEffect::brightness) inputs.level = demo_playing() ? 70 : brightness_;
    if (effect == LedEffect::battery || effect == LedEffect::charging) {
        const auto state = battery();
        inputs.level = demo_playing() ? 65 : state ? state->percent : 0;
    }
    return inputs;
}

void App::cue(Cue event, std::string message, VoicePhrase phrase, Priority priority) {
    if (ports_.audio) {
        ports_.audio->play({event, voice_pack_.resolve(event, sd_readable_), priority, volume_,
                            std::move(message), std::move(phrase)});
    }
}

void App::submit_motion(const motion::Sample& sample) {
    if (const auto gesture = orientation_.update(sample)) motion_gesture(*gesture);
}

void App::motion_gesture(motion::Gesture gesture) {
    if (transmitting() || receiving() || audio_playing_ || menu_ == Menu::demo) return;
    if (gesture == motion::Gesture::double_tap && coordination_.ready_check_active() &&
        coordination_.dispatch("ready") == Result::ok) {
        cue(Cue::gesture, "Ready status confirmed.");
        if (ports_.haptics) ports_.haptics->pulse();
        return;
    }
    const char* message = gesture == motion::Gesture::shake ? "Shake detected." :
                          gesture == motion::Gesture::double_tap ? "Double tap detected." : "Tilt detected.";
    request_animation(LedEffect::confirmation);
    cue(Cue::gesture, message);
    if (ports_.haptics) ports_.haptics->pulse();
}

void App::set_voice_pack(VoicePack pack, VoicePack::Readable sd_readable) {
    voice_pack_ = std::move(pack);
    sd_readable_ = std::move(sd_readable);
}

std::optional<BatteryState> App::battery() const {
    return ports_.battery ? ports_.battery->read() : std::nullopt;
}

bool App::accessory_present() const {
    return ports_.accessory && ports_.accessory->present();
}

void App::battery_changed() {
    const auto state = battery();
    const bool low = state && state->percent <= 15 && !state->charging;
    if (low && !battery_low_) {
        cue(Cue::low_battery, "Battery low. " + std::to_string(state->percent) + " percent remaining.",
            VoicePhrase::battery_low(state->percent), Priority::alert);
        if (ports_.haptics) ports_.haptics->pulse();
    }
    battery_low_ = low;
}

void App::accessory_changed() {
    if (accessory_present()) {
        request_animation(LedEffect::confirmation);
        cue(Cue::accessory, "Accessory connected.");
    }
    else cue(Cue::unavailable, "Accessory disconnected.");
}

void App::isac() {
    input_prompt_ = {};
    if (coordination_.ready_check_active()) {
        const auto choice = ready_choice();
        cue(Cue::menu, choice.empty() ? "Ready check in progress." : std::string(choice));
        return;
    }
    if (menu_ != Menu::home) {
        cue(Cue::menu, menu_text());
        return;
    }
    if (ports_.speech) {
        if (!isac_held_) request_animation(LedEffect::listening, 6000);
        ports_.speech->listen();
    }
    else cue(Cue::ready, "ISAC online.", VoicePhrase::online());
}

void App::isac_button(bool pressed) {
    if (isac_held_ == pressed) return;
    isac_held_ = pressed;
    if (pressed) isac();
}

Result App::dispatch(std::string_view command) {
    input_prompt_ = {};
    std::string normalized(command);
    for (auto& c : normalized) {
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    }
    const auto first = normalized.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return Result::invalid;
    const auto last = normalized.find_last_not_of(" \t\r\n");
    const auto full = std::string_view(normalized).substr(first, last - first + 1);
    const bool leaving_party = full == "leave party";
    if (leaving_party && (transmitting() || coordination_.ready_check_active())) return Result::busy;
    if (full == "initiate ready check" && coordination_.state().leader != agent_) {
        cue(Cue::unavailable, coordination_.state().instance.empty() ? "Join a party before starting a ready check." :
            "Only the party leader can start a ready check.");
        return Result::unavailable;
    }
    const bool was_independent = coordination_.state().instance.empty();
    if (const auto result = coordination_.dispatch(full)) {
        if (was_independent && !coordination_.state().instance.empty()) activate_party_route();
        if (leaving_party && *result == Result::ok) {
            party_route_pending_ = false;
            channel_wheel_at_.reset();
            if (managed_ptt_) {
                managed_ptt_ = false;
                rx_.reset();
            }
        }
        return *result;
    }
    if (full == "show compass") return dispatch("compass on");
    if (full == "start a party timer") return dispatch("start ten-minute party timer");
    if (full == "leave private") {
        if (peer_.empty()) return Result::unavailable;
        if (channel_ == Channel::direct) {
            const auto result = select_channel(Channel::party, {}, true);
            if (result != Result::ok) return result;
        } else cue(Cue::channel, "Left private channel.");
        peer_.clear();
        channel_wheel_at_.reset();
        return Result::ok;
    }
    if (full == "demo.stop") {
        stop_demo();
        return Result::ok;
    }
    if (full == "switch to party channel") {
        if (coordination_.state().instance.empty()) return Result::unavailable;
        return select_channel(Channel::party, {}, true);
    }
    if (full == "list squads") {
        cue(Cue::channel, coordination_.nearby_squads());
        return Result::ok;
    }
    if (full == "switch to squad channel") {
        return joined_channel(Channel::squad) ? select_channel(Channel::squad, {}) : Result::unavailable;
    }
    if (full == "leave squad") {
        if (!joined_channel(Channel::squad)) return Result::unavailable;
        if (channel_ == Channel::squad) return select_channel(Channel::squad, "open");
        squad_ = "open";
        coordination_.set_presence(agent_alias_, squad_);
        cue(Cue::channel, "Left squad.");
        return Result::ok;
    }
    auto input = full;
    const auto verb = take_word(input);
    const auto argument = take_word(input);
    const auto target = take_word(input);
    const auto owner = take_word(input);
    if (!take_word(input).empty()) return Result::invalid;

    if ((verb == "create" || verb == "join") && argument == "squad" && owner.empty()) {
        const auto squad = route_target(Channel::squad, target);
        if (squad.size() != 4 || !parse_unsigned(squad)) return Result::invalid;
        return select_channel(Channel::squad, squad);
    }
    if (verb == "change" && argument == "agent" && target == "id") {
        if (!valid_id(owner) || owner == "-") return Result::invalid;
        if (!coordination_.alias_available(owner)) return Result::unavailable;
        agent_alias_ = owner == agent_ ? std::string{} : std::string(owner);
        coordination_.set_presence(agent_alias_, squad_);
        cue(Cue::ready, "Agent ID set to " + agent_display_id() + ".");
        return Result::ok;
    }
    if ((verb == "block" || verb == "unblock") && argument == "agent" && owner.empty()) {
        const auto id = coordination_.resolve_agent(route_target(Channel::direct, target));
        if (!id || *id == agent_) return Result::invalid;
        const auto blocked = std::find(blocked_agents_.begin(), blocked_agents_.end(), *id);
        if (verb == "unblock") {
            if (blocked != blocked_agents_.end()) blocked_agents_.erase(blocked);
        } else {
            if (blocked == blocked_agents_.end()) {
                if (blocked_agents_.size() >= 32) return Result::unavailable;
                blocked_agents_.push_back(*id);
            }
            if (rx_ && rx_->sender == *id) rx_.reset();
            if (tx_ && tx_->channel == Channel::direct && tx_->destination == *id) ptt(false);
        }
        cue(Cue::ready, "Agent " + std::string(target) + (verb == "block" ? " blocked." : " unblocked."));
        return Result::ok;
    }
    if (!owner.empty() && verb != "channel") return Result::invalid;

    if (verb.substr(0, 5) == "demo.") {
        if (!argument.empty()) return Result::invalid;
        for (int i = 0; i <= demo_effect_count; ++i) {
            const auto mode = static_cast<LedEffect>(i);
            if (demo_mode_name(mode) == verb) {
                select_demo(mode);
                return Result::ok;
            }
        }
        return Result::invalid;
    }

    if (verb == "channel") {
        const auto channel = parse_channel(argument);
        if (!channel) return Result::invalid;
        const auto destination = route_target(*channel, target);
        if (*channel == Channel::party && owner.empty() && !destination.empty() &&
            destination == coordination_.state().code) return select_channel(Channel::party, {}, true);
        if (!owner.empty()) {
            if (*channel != Channel::direct || destination.empty() || owner.front() != 'a') return Result::invalid;
            const auto host = owner.substr(1);
            if (host != agent_ && host != destination) return Result::invalid;
        }
        if (*channel == Channel::direct && !destination.empty()) {
            const auto id = coordination_.resolve_agent(destination);
            return id ? select_channel(*channel, *id) : Result::invalid;
        }
        return select_channel(*channel, destination);
    }
    if (!target.empty()) return Result::invalid;
    if (verb == "brightness" || verb == "volume") {
        const auto level = parse_unsigned(argument);
        if (!level || *level > 100) return Result::invalid;
        if (verb == "brightness") {
            brightness_ = *level;
            request_animation(LedEffect::brightness, 1400);
        } else {
            volume_ = *level;
        }
        return Result::ok;
    }
    if (verb == "accessory" && argument == "scan") {
        request_animation(LedEffect::accessory_scan, 1700);
        return Result::ok;
    }
    if (verb == "compass") {
        if (argument == "off") {
            compass_on_ = false;
            return Result::ok;
        }
        if (!argument.empty() && argument != "on") return Result::invalid;
        const auto view = orientation();
        if (!view.north_on_ring_deg || !view.magnetic_heading_deg) {
            cue(Cue::unavailable, "Calibrated magnetic heading unavailable.");
            return Result::unavailable;
        }
        compass_on_ = true;
        if (menu_ == Menu::demo) menu_ = Menu::home;
        cue(Cue::compass, "Magnetic heading " +
            std::to_string(static_cast<unsigned>(std::lround(*view.magnetic_heading_deg)) % 360) + " degrees.");
        return Result::ok;
    }
    if (verb == "effect") {
        constexpr LedEffect cosmetic[]{LedEffect::rogue, LedEffect::recovery, LedEffect::pulse,
                                        LedEffect::dark_zone, LedEffect::banshee, LedEffect::jammer};
        for (const auto effect : cosmetic) {
            if (argument == led_effect_name(effect)) {
                request_animation(effect);
                return Result::ok;
            }
        }
        return Result::invalid;
    }
    if (!argument.empty()) return Result::invalid;
    if (verb == "status") {
        cue(Cue::ready, "ISAC online.", VoicePhrase::online());
    } else if (verb == "pulse") {
        request_animation(LedEffect::pulse);
        cue(Cue::pulse, "Pulse activated.");
        if (ports_.haptics) ports_.haptics->pulse();
    } else if (verb == "battery") {
        const auto state = battery();
        if (!state) {
            request_animation(LedEffect::error);
            cue(Cue::unavailable, "Battery reading unavailable.");
            return Result::unavailable;
        }
        auto message = "Battery at " + std::to_string(state->percent) + " percent.";
        if (state->charging) message += " Charging.";
        request_animation(state->charging ? LedEffect::charging : LedEffect::battery, 1700);
        cue(Cue::battery, std::move(message));
    } else if (verb == "accessory") {
        if (!accessory_present()) {
            request_animation(LedEffect::error);
            cue(Cue::unavailable, "No accessory connected.");
            return Result::unavailable;
        }
        cue(Cue::accessory, "Accessory connected.");
    } else {
        request_animation(LedEffect::error);
        return Result::invalid;
    }
    return Result::ok;
}

const std::string& App::destination() const {
    switch (channel_) {
        case Channel::party: return managed_ptt_ ? coordination_.state().instance : party_;
        case Channel::squad: return squad_;
        case Channel::direct: return peer_;
    }
    return party_;
}

std::string_view App::active_channel_name() const {
    if (channel_ == Channel::party && managed_ptt_) return coordination_.state().code;
    return destination();
}

std::string App::active_channel_id() const { return format_channel_id(channel_, active_channel_name()); }

std::string App::channel_id(Channel channel) const {
    return format_channel_id(channel, joined_destination(channel));
}

void App::activate_party_route() {
    // An admission can arrive while talking. Finish the old route's transmission first.
    // Creation and admission already have a spoken confirmation.
    party_route_pending_ = select_channel(Channel::party, {}, true, false) == Result::busy;
}

bool App::receive(const PartyMessage& message) {
    const bool was_independent = coordination_.state().instance.empty();
    if (!coordination_.receive(message)) return false;
    if (was_independent && !coordination_.state().instance.empty()) activate_party_route();
    return true;
}

Result App::select_channel(Channel channel, std::string_view target, bool use_joined_party, bool announce) {
    if (tx_) return Result::busy;
    if (!target.empty() && (!valid_id(target) || (channel == Channel::direct && target == agent_))) {
        return Result::invalid;
    }
    if (channel == Channel::direct && target.empty() && peer_.empty()) return Result::unavailable;
    if (channel == Channel::direct && agent_blocked(target.empty() ? std::string_view(peer_) : target)) {
        return Result::unavailable;
    }

    const bool managed = channel == Channel::party && use_joined_party && !coordination_.state().instance.empty();
    const bool changed = managed != managed_ptt_ || channel != channel_ || (!target.empty() && target != destination());
    if (changed) {
        if (coordination_.ready_check_active()) return Result::busy;
        rx_.reset();
        if (menu_ == Menu::demo) exit_demo();
    }
    managed_ptt_ = managed;
    channel_ = channel;
    channel_wheel_at_.reset();
    if (!target.empty()) {
        switch (channel) {
            case Channel::party: party_ = target; break;
            case Channel::squad:
                squad_ = target;
                coordination_.set_presence(agent_alias_, squad_);
                break;
            case Channel::direct:
                peer_ = target;
                break;
        }
    }
    cue(Cue::channel, "Channel set to " + std::string(channel_name(channel_)) + " " +
        std::string(active_channel_name()) + ".",
        announce ? VoicePhrase::radio_selected(channel_, active_channel_name()) : VoicePhrase{});
    return Result::ok;
}

void App::select_demo(LedEffect mode) {
    menu_ = Menu::demo;
    menu_group_.reset();
    demo_page_.reset();
    demo_playing_ = true;
    demo_mode_ = mode;
    demo_effect_ = mode == LedEffect::count ? LedEffect::party : mode;
    demo_since_ = now_;
    ++animation_revision_;
}

void App::exit_demo() {
    menu_ = Menu::home;
    demo_playing_ = false;
    requested_effect_ = LedEffect::count;
    ++animation_revision_;
}

void App::stop_demo() {
    exit_demo();
    demo_mode_ = LedEffect::count;
    if (!coordination_.ready_check_active()) {
        channel_ = Channel::party;
        managed_ptt_ = !coordination_.state().instance.empty();
    }
    compass_on_ = false;
    channel_wheel_at_.reset();
}

std::string App::menu_text() const {
    switch (menu_) {
        case Menu::home: return "Home";
        case Menu::join_party: {
            const auto& option = party_options_[party_index_];
            return (option.instance == coordination_.state().instance ? "Current P" : "Join P") + option.code;
        }
        case Menu::actions: return std::string(menu_page(menu_group_, demo_page_).actions[menu_index_].label);
        case Menu::channels: return "Channel " + std::string(channel_name(channel_)) + " " +
            std::string(active_channel_name());
        case Menu::volume: return "Volume " + std::to_string(volume_) + " percent";
        case Menu::brightness: return "Brightness " + std::to_string(brightness_) + " percent";
        case Menu::demo: {
            const std::string prefix = demo_playing_ ? "Demo " : "Paused ";
            if (demo_mode_ == LedEffect::count) return prefix + "loop";
            std::string name = led_effect_name(demo_mode_);
            std::replace(name.begin(), name.end(), '-', ' ');
            return prefix + name;
        }
    }
    return {};
}

uint32_t App::menu_remaining_ms() const {
    if (menu_ == Menu::home || menu_ == Menu::demo || coordination_.ready_check_active()) return 0;
    return menu_timeout_ms - std::min(menu_timeout_ms, now_ - menu_at_);
}

std::string_view App::ready_choice() const {
    if (!coordination_.can_respond_to_ready_check()) return {};
    return ready_choice_for_ == coordination_.state().ready_id && ready_choice_no_ ? "Not ready" : "Ready";
}

void App::click() {
    input_prompt_ = {};
    if (coordination_.ready_check_active()) {
        const auto choice = ready_choice();
        if (!choice.empty() && dispatch(choice == "Ready" ? "ready" : "not ready") == Result::ok) {
            cue(Cue::party, std::string(choice) + " selected.");
        }
        return;
    }
    channel_wheel_at_.reset();
    menu_at_ = now_;
    menu_direction_ = 0;
    switch (menu_) {
        case Menu::home:
            menu_group_.reset();
            demo_page_.reset();
            menu_index_ = 0;
            menu_ = Menu::actions;
            break;
        case Menu::actions: {
            const auto& selected = menu_page(menu_group_, demo_page_).actions[menu_index_];
            switch (selected.type) {
                case MenuAction::group:
                    menu_group_ = menu_index_;
                    menu_index_ = 0;
                    break;
                case MenuAction::demo_category:
                    demo_page_ = menu_index_;
                    menu_index_ = 0;
                    break;
                case MenuAction::demo_effect:
                    select_demo(selected.demo);
                    break;
                case MenuAction::open:
                    menu_ = selected.screen;
                    if (menu_ == Menu::join_party) {
                        // Freeze the order while scrolling, then validate the selection on click.
                        party_options_ = coordination_.nearby_parties();
                        party_index_ = 0;
                        if (party_options_.empty()) {
                            menu_ = Menu::home;
                            cue(Cue::menu, "No nearby parties detected. Try again after discovery.");
                        } else if (!isac_held_) cue(Cue::menu, menu_text());
                    }
                    break;
                case MenuAction::prompt:
                    menu_ = Menu::home;
                    input_prompt_ = selected.prompt;
                    cue(Cue::menu, std::string(selected.command));
                    if (ports_.speech) ports_.speech->listen();
                    break;
                case MenuAction::list:
                    dispatch(selected.command);
                    return;
                case MenuAction::run: {
                    menu_ = Menu::home;
                    const auto result = dispatch(selected.command);
                    if (result != Result::ok && selected.command != "initiate ready check")
                        cue(Cue::unavailable, result == Result::busy ? "Busy." : "Unavailable.");
                    break;
                }
            }
            break;
        }
        case Menu::join_party: {
            const auto& option = party_options_[party_index_];
            menu_ = Menu::home;
            const auto candidates = coordination_.nearby_parties();
            if (std::none_of(candidates.begin(), candidates.end(), [&](const auto& candidate) {
                    return candidate.instance == option.instance && candidate.code == option.code;
                })) {
                cue(Cue::unavailable, "Party no longer available.");
            } else if (option.instance == coordination_.state().instance) {
                if (dispatch("switch to party channel") != Result::ok) cue(Cue::unavailable, "Busy.");
            } else if (!coordination_.state().instance.empty()) {
                cue(Cue::unavailable, "Leave your current party before joining another.");
            } else {
                const auto result = dispatch("join party channel " + option.code);
                if (result == Result::ok) cue(Cue::menu, "Joining P" + option.code + ".");
                else if (result != Result::busy) cue(Cue::unavailable, "Party unavailable.");
            }
            break;
        }
        case Menu::channels:
        case Menu::volume:
        case Menu::brightness: back(); return;
        case Menu::demo:
            demo_playing_ = !demo_playing_;
            demo_since_ = now_;
            ++animation_revision_;
            break;
    }
    if (isac_held_ && menu_ != Menu::home) cue(Cue::menu, menu_text());
}

void App::back() {
    input_prompt_ = {};
    if (coordination_.ready_check_active()) return;
    menu_at_ = now_;
    menu_direction_ = 0;
    channel_wheel_at_.reset();
    if (menu_ == Menu::demo) {
        exit_demo();
        menu_ = Menu::actions;
        menu_group_ = demos_group;
        menu_index_ = 0;
    } else if (menu_ != Menu::home && menu_ != Menu::actions) {
        menu_ = Menu::actions;
    } else if (demo_page_) {
        menu_index_ = *demo_page_;
        demo_page_.reset();
    } else if (menu_group_) {
        menu_index_ = *menu_group_;
        menu_group_.reset();
    } else {
        menu_ = Menu::home;
    }
    if (isac_held_ && menu_ != Menu::home) cue(Cue::menu, menu_text());
}

void App::menu_button(bool pressed) {
    if (pressed == menu_button_held()) return;
    if (pressed) {
        menu_pressed_at_ = now_;
        menu_hold_handled_ = false;
    } else {
        menu_pressed_at_.reset();
        if (!menu_hold_handled_) click();
    }
}

void App::rotate(int direction) {
    if (direction == 0) return;
    input_prompt_ = {};
    if (coordination_.ready_check_active()) {
        const auto choice = ready_choice();
        if (!choice.empty()) {
            ready_choice_for_ = coordination_.state().ready_id;
            ready_choice_no_ = choice == "Ready";
            cue(Cue::menu, std::string(ready_choice()));
        }
        return;
    }
    const int step = direction > 0 ? 1 : -1;
    if (menu_remaining_ms()) menu_at_ = now_;
    if (menu_ == Menu::actions) {
        const int count = static_cast<int>(menu_page(menu_group_, demo_page_).count);
        menu_index_ = (static_cast<int>(menu_index_) + step + count) % count;
        menu_direction_ = step;
    } else if (menu_ == Menu::join_party) {
        const int count = static_cast<int>(party_options_.size());
        party_index_ = (static_cast<int>(party_index_) + step + count) % count;
        menu_direction_ = step;
        if (!isac_held_) cue(Cue::menu, menu_text());
    } else if (menu_ == Menu::volume || menu_ == Menu::brightness) {
        auto& level = menu_ == Menu::volume ? volume_ : brightness_;
        level = static_cast<unsigned>(std::clamp(static_cast<int>(level) + 5 * step, 0, 100));
    } else {
        if (menu_ == Menu::demo) exit_demo();
        rotate_channel(step);
    }
    if (isac_held_ && menu_ != Menu::home) cue(Cue::menu, menu_text());
}

std::string_view App::joined_destination(Channel channel) const {
    switch (channel) {
        case Channel::party:
            if (!coordination_.state().instance.empty()) return coordination_.state().code;
            return party_ == "open" ? std::string_view{} : party_;
        case Channel::squad: return squad_ == "open" ? std::string_view{} : squad_;
        case Channel::direct: return agent_blocked(peer_) ? std::string_view{} : peer_;
    }
    return {};
}

bool App::agent_blocked(std::string_view id) const {
    return std::find(blocked_agents_.begin(), blocked_agents_.end(), id) != blocked_agents_.end();
}

void App::rotate_channel(int step) {
    if (tx_) return;
    const int count = static_cast<int>(channels.size());
    const int current = static_cast<int>(channel_index(channel_));
    for (int distance = 1; distance <= count; ++distance) {
        const auto next = channels[(current + step * distance + count) % count];
        if (!joined_channel(next)) continue;
        // An agent can still be on the open Party route after joining a managed party.
        const bool joining_route = next == Channel::party && !managed_ptt_ &&
                                   !coordination_.state().instance.empty();
        const bool changed = next != channel_ || joining_route;
        const bool rotate = next != channel_ && joined_channel(channel_);
        if (changed && select_channel(next, {}, true) != Result::ok) return;
        channel_wheel_at_ = now_;
        channel_wheel_direction_ = rotate ? step : 0;
        channel_wheel_changed_ = changed;
        return;
    }
}

Result App::ptt(bool pressed) {
    if (pressed) input_prompt_ = {};
    if (!ports_.radio) return Result::unavailable;
    if (pressed) {
        if (tx_) return Result::ok;
        if (rx_) return Result::busy;
        if (destination().empty()) return Result::unavailable;
        if (channel_ == Channel::direct && agent_blocked(destination())) return Result::unavailable;
        Packet packet{Ptt::begin, channel_, destination(), agent_, ++session_};
        if (!ports_.radio->send(packet)) return Result::unavailable;
        tx_ = std::move(packet);
        last_send_ = now_;
    } else if (tx_) {
        auto packet = std::move(*tx_);
        tx_.reset();
        packet.event = Ptt::end;
        if (!ports_.radio->send(packet)) return Result::unavailable;
    }
    return Result::ok;
}

bool App::receive(const Packet& packet) {
    if (tx_ || packet.sender == agent_ || agent_blocked(packet.sender)) return false;
    const auto& instance = coordination_.state().instance;
    const bool party_traffic = packet.channel == Channel::party && !instance.empty() && packet.destination == instance;
    if (party_traffic) {
        if (!coordination_.member(packet.sender)) return false;
    } else if (managed_ptt_ || packet.channel != channel_) return false;
    else if (channel_ == Channel::direct) {
        if (packet.destination != agent_ || packet.sender != peer_) return false;
    } else if (packet.destination != destination()) {
        return false;
    }
    if (rx_ && (rx_->sender != packet.sender || rx_->session != packet.session)) return false;
    if (packet.event == Ptt::end) {
        if (!rx_) return false;
        rx_.reset();
    } else {
        if (!rx_) cue(Cue::incoming, "Incoming transmission from " + packet.sender + ".");
        rx_ = packet;
        last_receive_ = now_;
    }
    return true;
}

}  // namespace openshd
