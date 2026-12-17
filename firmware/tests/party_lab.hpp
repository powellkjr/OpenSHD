#pragma once

#include "openshd/app.hpp"

#include <array>
#include <memory>
#include <random>
#include <string>
#include <vector>

namespace openshd::lab {

struct Event {
    uint32_t time;
    std::string kind, sender, recipient, detail, result;
    uint64_t id;
    VoicePhrase phrase{};
    Priority priority{Priority::normal};
};

struct Network {
    unsigned delay_ms{40}, loss_percent{}, duplicate_percent{}, jitter_ms{};
};

class Simulation {
public:
    explicit Simulation(unsigned seed = 217);
    ~Simulation();
    App& app(size_t i);
    bool command(size_t i, std::string_view text);
    void advance(uint32_t ms);
    bool online(size_t i) const;
    unsigned group(size_t i) const;
    void connected(size_t i, bool on);
    void partition(size_t i, unsigned group);
    void reboot(size_t i);
    void battery(size_t i, unsigned percent);
    void accessory(size_t i, bool present);
    void gesture(size_t i, motion::Gesture event);
    void heading(size_t i, unsigned degrees);
    Network network;
    uint32_t now() const { return now_; }
    const std::vector<Event>& events() const { return events_; }
    uint64_t event_count() const { return event_count_; }
    static constexpr std::array<std::string_view, 4> ids{"2462", "8121", "3904", "6408"};

private:
    struct Agent;
    struct Delivery { uint32_t at; size_t sender, recipient; std::string bytes; };
    bool route(size_t from, std::string bytes);
    void record(std::string kind, size_t from, size_t to, std::string detail, std::string result = {},
                VoicePhrase phrase = {}, Priority priority = Priority::normal);
    bool reachable(size_t from, size_t to) const;
    std::array<std::unique_ptr<Agent>, ids.size()> agents_;
    std::vector<Delivery> pending_;
    std::vector<Event> events_;
    uint64_t event_count_{};
    std::mt19937 random_;
    uint32_t now_{};
};

}  // namespace openshd::lab
