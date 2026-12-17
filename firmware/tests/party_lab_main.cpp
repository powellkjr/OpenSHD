#include "party_lab.hpp"

#include <algorithm>
#include <iostream>

using namespace openshd;

namespace {

std::string quote(std::string_view text) {
    std::string result = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') result += '\\';
        if (static_cast<unsigned char>(c) >= 32) result += c;
    }
    return result + '"';
}

// Restrict phone input to the agent's dispatcher. Ready responses require the
// server's check token, and identity changes are reserved for the developer.
bool phone_phrase(std::string_view phrase) {
    if (phrase.empty() || phrase.size() > 105 ||
        !std::all_of(phrase.begin(), phrase.end(), [](char c) { return c >= 32 && c <= 126; })) return false;
    std::string verb(take_word(phrase));
    for (auto& c : verb)
        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    constexpr std::string_view allowed[]{
        "create", "join", "leave", "find", "identify", "party", "initiate", "start",
        "pause", "resume", "add", "cancel", "time", "switch", "list", "block", "unblock",
        "channel", "brightness", "volume", "accessory", "compass", "show", "effect",
        "status", "pulse", "battery"
    };
    return verb.substr(0, 5) == "demo." || std::find(std::begin(allowed), std::end(allowed), verb) != std::end(allowed);
}

bool submit_pcm(App& app, std::string_view hex) {
    // Up to 50 ms of 16 kHz mono PCM, little-endian signed 16-bit.
    std::array<int16_t, 800> samples;
    if (!app.audio_playing() || hex.empty() || hex.size() % 4 || hex.size() > samples.size() * 4) return false;
    const auto nibble = [](char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < hex.size(); i += 4) {
        const int a = nibble(hex[i]), b = nibble(hex[i+1]), c = nibble(hex[i+2]), d = nibble(hex[i+3]);
        if (a < 0 || b < 0 || c < 0 || d < 0) return false;
        const int word = (c << 12) | (d << 8) | (a << 4) | b;
        samples[i / 4] = static_cast<int16_t>(word >= 32768 ? word - 65536 : word);
    }
    app.submit_pcm(samples.data(), hex.size() / 4);
    return true;
}

class Dashboard {
public:
    Dashboard() { last_effect_.fill(LedEffect::count); }

    bool handle(std::string_view line) {
        auto action = take_word(line);
        const bool realtime = action == "live";
        if (realtime) action = take_word(line);
        if (action == "reset" || action == "scenario" || action == "navigation") {
            const auto seed = parse_unsigned(take_word(line)).value_or(217);
            event_offset_ += sim_->event_count();
            sim_ = std::make_unique<lab::Simulation>(seed);
            last_effect_.fill(LedEffect::count);
            if (action == "scenario") {
                sim_->command(0, "create party channel 0217");
                sim_->advance(1300);
                sim_->command(1, "join party channel 0217");
                sim_->command(2, "join party channel 0217");
                sim_->advance(2800);
                for (size_t i = 0; i < 3; ++i) sim_->command(i, "switch to party channel");
                sim_->command(0, "initiate ready check");
                sim_->command(0, "start ten-minute party timer");
                sim_->advance(1500);
            } else if (action == "navigation") {
                if (!sim_->command(0, "create party channel P0217")) return false;
                sim_->advance(1300);
                if (!sim_->command(2, "join party channel P0217")) return false;
                sim_->advance(2800);
                if (sim_->app(0).coordination().state().members.size() != 2 ||
                    !sim_->command(2, "switch to party channel") ||
                    !sim_->command(0, "channel squad S8456") ||
                    !sim_->command(1, "channel squad S8456") ||
                    !sim_->command(0, "channel private A6408") ||
                    !sim_->command(3, "channel private A2462") ||
                    !sim_->command(0, "channel party P0217")) return false;
                sim_->advance(2200);
            }
            return true;
        }
        if (action == "state") return true;
        if (action == "advance") {
            const auto ms = parse_unsigned(take_word(line));
            if (!ms || *ms > 720000) return false;
            sim_->advance(*ms);
            return true;
        }
        if (action == "network") {
            const auto delay = parse_unsigned(take_word(line)), loss = parse_unsigned(take_word(line));
            const auto duplicate = parse_unsigned(take_word(line)), jitter = parse_unsigned(take_word(line));
            if (!delay || *delay > 5000 || !loss || *loss > 100 || !duplicate || *duplicate > 100 ||
                !jitter || *jitter > 5000) return false;
            sim_->network = {*delay, *loss, *duplicate, *jitter};
            return true;
        }
        const auto idx = parse_unsigned(take_word(line));
        if (!idx || *idx >= lab::Simulation::ids.size()) return false;
        const auto value = take_word(line);
        if (realtime && action == "playback") {
            if ((value != "on" && value != "off") || !take_word(line).empty()) return false;
            auto& app = sim_->app(*idx);
            app.set_audio_playing(value == "on");
            if (!app.audio_playing()) {
                constexpr int16_t silence = 0;
                app.submit_pcm(&silence, 1);
                sim_->advance(0);
            }
            return true;
        }
        if (realtime && action == "pcm") {
            if (!take_word(line).empty() || !submit_pcm(sim_->app(*idx), value)) return false;
            sim_->advance(0);
            return true;
        }
        if (action == "control") {
            auto& app = sim_->app(*idx);
            if (value == "left" || value == "right") app.rotate(value == "left" ? -1 : 1);
            else if (value == "menu") app.click();
            else if (value == "back") app.back();
            else if (value == "menu-down" || value == "menu-up") app.menu_button(value == "menu-down");
            else if (value == "isac") app.isac();
            else if (value == "isac-down" || value == "isac-up") app.isac_button(value == "isac-down");
            else return false;
            if (!realtime) sim_->advance(20);
            return true;
        }
        if (action == "cmd" || action == "voice") {
            const std::string phrase = std::string(value) + std::string(line);
            if (action == "voice" && !phone_phrase(phrase)) return false;
            const auto ok = sim_->command(*idx, phrase);
            if (!realtime) sim_->advance(100);
            return ok;
        }
        if (action == "reboot") {
            sim_->reboot(*idx);
            last_effect_[*idx] = LedEffect::count;
            return true;
        }
        if (action == "ptt" && (value == "down" || value == "up")) {
            const bool ok = sim_->app(*idx).ptt(value == "down") == Result::ok;
            if (!realtime) sim_->advance(100);
            return ok;
        }
        if (action == "connect" && (value == "0" || value == "1")) {
            sim_->connected(*idx, value == "1");
            return true;
        }
        if (action == "partition") {
            const auto group = parse_unsigned(value);
            if (!group || *group > 9) return false;
            sim_->partition(*idx, *group);
            return true;
        }
        if (action == "battery") {
            const auto level = parse_unsigned(value);
            if (!level || *level > 100) return false;
            sim_->battery(*idx, *level);
            return true;
        }
        if (action == "heading") {
            const auto degrees = parse_unsigned(value);
            if (!degrees || *degrees > 359) return false;
            sim_->heading(*idx, *degrees);
            return true;
        }
        if (action == "accessory" && (value == "0" || value == "1")) {
            sim_->accessory(*idx, value == "1");
            return true;
        }
        if (action == "gesture" && (value == "shake" || value == "double-tap" || value == "tilt")) {
            sim_->gesture(*idx, value == "shake" ? motion::Gesture::shake :
                                value == "double-tap" ? motion::Gesture::double_tap : motion::Gesture::tilt);
            if (!realtime) sim_->advance(100);
            return true;
        }
        return false;
    }

    void snapshot(bool ok) {
        const auto now = sim_->now();
        std::cout << "{\"ok\":" << (ok ? "true" : "false") << ",\"time\":" << now << ",\"agents\":[";
        for (size_t i = 0; i < lab::Simulation::ids.size(); ++i) {
            if (i) std::cout << ',';
            const auto& app = sim_->app(i);
            const auto& party = app.coordination().state();
            const auto effect = app.led_effect();
            if (effect != last_effect_[i]) {
                effect_since_[i] = now;
                last_effect_[i] = effect;
            }
            led::Pixels pixels;
            const auto inputs = app.led_inputs(effect);
            ring_.render(effect, now - effect_since_[i], inputs, pixels);
            std::cout << "{\"id\":" << quote(app.agent_display_id()) << ",\"radioId\":" << quote(app.agent()) <<
                ",\"party\":" << quote(party.code) <<
                ",\"partyChannel\":" << quote(app.channel_id(Channel::party)) <<
                ",\"squadChannel\":" << quote(app.channel_id(Channel::squad)) <<
                ",\"privateChannel\":" << quote(app.channel_id(Channel::direct)) <<
                ",\"activeChannelId\":" << quote(app.active_channel_id()) <<
                ",\"role\":" << quote(party.code.empty() ? "Independent" : party.leader == app.agent() ? "Leader" : "Member") <<
                ",\"online\":" << (sim_->online(i) ? "true" : "false") << ",\"group\":" << sim_->group(i) <<
                ",\"effect\":" << quote(led_effect_name(effect)) <<
                ",\"channel\":" << quote(channel_name(app.channel())) <<
                ",\"menuRemaining\":" << app.menu_remaining_ms() <<
                ",\"menuHeld\":" << (app.menu_button_held() ? "true" : "false") <<
                ",\"isacHeld\":" << (app.isac_button_held() ? "true" : "false") <<
                ",\"inputPrompt\":" << quote(app.input_prompt()) <<
                ",\"volume\":" << app.volume() << ",\"brightness\":" << app.brightness() <<
                ",\"demoSelected\":" << (app.menu() == Menu::demo ? "true" : "false") <<
                ",\"demoPlaying\":" << (app.demo_playing() ? "true" : "false") <<
                ",\"menu\":" << quote(app.menu_text()) << ",\"destination\":" <<
                quote(!party.instance.empty() && app.destination() == party.instance ? party.code : app.destination()) <<
                ",\"accessory\":" << (app.accessory_present() ? "true" : "false") <<
                ",\"battery\":" << app.battery()->percent << ",\"timer\":" << app.coordination().remaining_ms() <<
                ",\"checking\":" << (app.coordination().ready_check_active() ? "true" : "false") <<
                ",\"checkId\":" << quote(party.instance + "/" + std::to_string(party.ready_id)) <<
                ",\"tx\":" << (app.transmitting() ? "true" : "false") <<
                ",\"rx\":" << (app.receiving() ? "true" : "false") <<
                ",\"playingAudio\":" << (app.audio_playing() ? "true" : "false") <<
                ",\"envelope\":" << +inputs.envelope <<
                ",\"readyChoice\":" << quote(app.ready_choice()) << ",\"members\":[";
            bool comma = false;
            for (const auto& m : party.members) {
                if (comma) std::cout << ',';
                comma = true;
                std::cout << "{\"id\":" << quote(m.agent) << ",\"ready\":" << m.ready << '}';
            }
            std::cout << "],\"pixels\":[";
            for (unsigned p = 0; p < ring_.pixel_count(); ++p) {
                if (p) std::cout << ',';
                const auto color = pixels[p];
                std::cout << '[' << +color.r << ',' << +color.g << ',' << +color.b << ']';
            }
            const auto& events = sim_->events();
            bool haptic = false;
            for (auto it = events.rbegin(); it != events.rend() && now - it->time < 450; ++it)
                haptic |= it->kind == "haptic" && it->recipient == app.agent();
            std::cout << "],\"haptic\":" << (haptic ? "true" : "false") << ",\"speech\":[";
            std::vector<std::string_view> speech;
            std::vector<const lab::Event*> notices;
            for (auto it = events.rbegin(); it != events.rend() && (speech.size() < 5 || notices.size() < 12); ++it) {
                if (it->recipient != app.agent()) continue;
                if (it->kind == "speech" && speech.size() < 5) speech.push_back(it->detail);
                if ((it->kind == "speech" || it->kind == "haptic") && notices.size() < 12) notices.push_back(&*it);
            }
            for (size_t j = 0; j < speech.size(); ++j) {
                if (j) std::cout << ',';
                std::cout << quote(speech[j]);
            }
            std::cout << "],\"notices\":[";
            for (auto it = notices.rbegin(); it != notices.rend(); ++it) {
                if (it != notices.rbegin()) std::cout << ',';
                const auto& notice = **it;
                std::cout << "{\"id\":" << event_offset_ + notice.id << ",\"kind\":" << quote(notice.kind)
                          << ",\"text\":" << quote(notice.detail);
                if (notice.kind == "speech") {
                    std::cout << ",\"phrase\":" << quote(notice.phrase.id)
                              << ",\"priority\":" << quote(notice.priority == Priority::alert ? "alert" : "normal")
                              << ",\"clips\":[";
                    for (size_t j = 0; j < notice.phrase.clips.size(); ++j) {
                        if (j) std::cout << ',';
                        std::cout << quote(notice.phrase.clips[j]);
                    }
                    std::cout << ']';
                }
                std::cout << '}';
            }
            std::cout << "]}";
        }
        std::cout << "],\"events\":[";
        const auto& events = sim_->events();
        const auto first = events.size() > 100 ? events.size() - 100 : 0;
        for (auto j = first; j < events.size(); ++j) {
            if (j != first) std::cout << ',';
            const auto& e = events[j];
            std::cout << '[' << e.time << ',' << quote(e.kind) << ',' << quote(e.sender) << ',' <<
                quote(e.recipient) << ',' << quote(e.detail) << ',' << quote(e.result) << ']';
        }
        std::cout << "]}" << std::endl;
    }

private:
    // Keep session cursors valid when a scenario replaces the simulation.
    uint64_t event_offset_{};
    std::unique_ptr<lab::Simulation> sim_ = std::make_unique<lab::Simulation>();
    std::array<LedEffect, lab::Simulation::ids.size()> last_effect_;
    std::array<uint32_t, lab::Simulation::ids.size()> effect_since_{};
    const led::Engine ring_{[] { led::Config config; config.ceiling = 200; return config; }()};
};

}  // namespace

int main() {
    Dashboard lab;
    for (std::string input; std::getline(std::cin, input);) lab.snapshot(lab.handle(input));
}
