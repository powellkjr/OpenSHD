#include "party_lab.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace openshd::lab {

struct Simulation::Agent : Audio, Speech, Haptics, Transport, Battery, Accessory {
    Simulation& lab;
    size_t index;
    bool online{true}, attached{};
    unsigned group{}, level{100};
    std::optional<motion::Sample> motion;
    App core;

    Agent(Simulation& sim, size_t i)
        : lab(sim), index(i), core(std::string(ids[i]), {this, this, this, this, this, this}) {}
    uint32_t clock() const { return lab.now_ + 100000 * static_cast<uint32_t>(index); }
    void play(const Playback& cue) override {
        lab.record("speech", index, index, cue.message, {}, cue.phrase, cue.priority);
    }
    void listen() override { lab.record("speech", index, index, "Listening."); }
    void pulse() override { lab.record("haptic", index, index, "pulse"); }
    bool send(const Packet& packet) override { return lab.route(index, encode_packet(packet)); }
    bool send(const PartyMessage& message) override { return lab.route(index, encode_party(message)); }
    std::optional<BatteryState> read() const override { return BatteryState{level, false}; }
    bool present() const override { return attached; }
};

Simulation::Simulation(unsigned seed) : random_(seed) {
    for (size_t i = 0; i < ids.size(); ++i) reboot(i);
    advance(0);
}
Simulation::~Simulation() = default;

App& Simulation::app(size_t i) { return agents_.at(i)->core; }
bool Simulation::command(size_t i, std::string_view text) {
    const auto result = app(i).dispatch(text);
    record("command", i, i, std::string(text), result == Result::ok ? "ok" :
           result == Result::busy ? "busy" : result == Result::invalid ? "invalid" : "unavailable");
    return result == Result::ok;
}
bool Simulation::online(size_t i) const { return agents_.at(i)->online; }
unsigned Simulation::group(size_t i) const { return agents_.at(i)->group; }
void Simulation::connected(size_t i, bool on) { agents_.at(i)->online = on; }
void Simulation::partition(size_t i, unsigned group) { agents_.at(i)->group = group; }
void Simulation::reboot(size_t i) {
    // Network conditions belong to the lab and survive a device reboot.
    auto& current = agents_.at(i);
    auto replacement = std::make_unique<Agent>(*this, i);
    if (current) {
        replacement->online = current->online;
        replacement->group = current->group;
    }
    current = std::move(replacement);
    current->core.tick(current->clock());
}
void Simulation::battery(size_t i, unsigned percent) {
    agents_.at(i)->level = std::min(percent, 100U);
    app(i).battery_changed();
}
void Simulation::accessory(size_t i, bool present) {
    agents_.at(i)->attached = present;
    app(i).accessory_changed();
}
void Simulation::gesture(size_t i, motion::Gesture event) { app(i).motion_gesture(event); }
void Simulation::heading(size_t i, unsigned degrees) {
    const float heading = degrees * .0174532925f;
    auto& agent = *agents_.at(i);
    agent.motion = motion::Sample{agent.clock(), {0,0,1}, {},
                                  {-35 * std::sin(heading), 35 * std::cos(heading), -28}, true, true, true};
    // Reacquire at the new stationary pose instead of treating a jump as a field disturbance.
    agent.core.submit_motion({agent.clock() - 1});
    agent.core.submit_motion(*agent.motion);
}

void Simulation::record(std::string kind, size_t from, size_t to, std::string detail, std::string result,
                        VoicePhrase phrase, Priority priority) {
    if (events_.size() == 20000) events_.erase(events_.begin(), events_.begin() + 1000);
    events_.push_back({now_, std::move(kind), std::string(ids[from]), std::string(ids[to]),
                       std::move(detail), std::move(result), ++event_count_, std::move(phrase), priority});
}
bool Simulation::reachable(size_t from, size_t to) const {
    return agents_[to] && agents_[from]->online && agents_[to]->online &&
           agents_[from]->group == agents_[to]->group;
}
bool Simulation::route(size_t from, std::string bytes) {
    if (!agents_[from] || !agents_[from]->online) return false;
    for (size_t to = 0; to < ids.size(); ++to) {
        if (from == to) continue;
        if (!reachable(from, to) || random_() % 100 < network.loss_percent) {
            record("network", from, to, bytes, "lost");
            continue;
        }
        const uint32_t due = now_ + network.delay_ms + random_() % (network.jitter_ms + 1);
        pending_.push_back({due, from, to, bytes});
        if (random_() % 100 < network.duplicate_percent) pending_.push_back({due + 5, from, to, bytes});
    }
    return true;
}
void Simulation::advance(uint32_t ms) {
    const uint32_t end = now_ + ms;
    for (;;) {
        for (auto& agent : agents_) {
            agent->core.tick(agent->clock());
            if (agent->motion) {
                agent->motion->time_ms = agent->clock();
                agent->core.submit_motion(*agent->motion);
            }
        }
        std::vector<Delivery> due;
        for (auto it = pending_.begin(); it != pending_.end();) {
            if (it->at <= now_) {
                due.push_back(std::move(*it));
                it = pending_.erase(it);
            } else ++it;
        }
        for (const auto& message : due) {
            bool accepted = false;
            const auto to = message.recipient, from = message.sender;
            const auto available = reachable(from, to);
            if (available) {
                if (const auto party = decode_party(message.bytes)) accepted = app(to).receive(*party);
                else if (const auto ptt = decode_packet(message.bytes)) accepted = app(to).receive(*ptt);
            }
            record("network", from, to, message.bytes, !available ? "lost" : accepted ? "accepted" : "ignored");
        }
        if (now_ == end) break;
        now_ += std::min(25U, end - now_);
    }
}

}  // namespace openshd::lab
