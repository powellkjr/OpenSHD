#pragma once

#include "openshd/voice_pack.hpp"

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace openshd {

enum class Result { ok, invalid, unavailable, busy };
enum class PartyOp { hello, advert, join, leave, state, ready, sync, pong };

struct PartyMessage {
    PartyOp op;
    std::string sender, recipient, instance;
    uint32_t id{}, at{};
    std::string payload;
};

constexpr size_t party_frame_limit = 250;
std::string encode_party(const PartyMessage& message);
std::optional<PartyMessage> decode_party(std::string_view frame);

struct PartyMember {
    std::string agent;
    unsigned ready{};  // 0 pending, 1 ready, 2 not ready, 3 outside the current check.
};

struct PartyOption {
    std::string code, instance;
};

struct PartyState {
    std::string instance, code, leader;
    uint32_t revision{}, timer_id{}, timer_deadline{}, timer_paused_ms{}, ready_id{}, ready_deadline{};
    std::vector<PartyMember> members;
};

class Party {
public:
    using Send = std::function<bool(const PartyMessage&)>;
    using Notice = std::function<void(std::string, bool, VoicePhrase)>;

    Party(std::string agent, Send send, Notice notice);
    const PartyState& state() const { return state_; }
    bool member(std::string_view agent) const;
    void tick(uint32_t now);
    bool receive(const PartyMessage& message);
    std::optional<Result> dispatch(std::string_view command);
    void set_presence(std::string_view alias, std::string_view squad);
    std::optional<std::string> resolve_agent(std::string_view name) const;
    bool alias_available(std::string_view name) const;
    std::string nearby_squads() const;
    std::vector<PartyOption> nearby_parties() const;
    uint32_t remaining_ms() const;
    bool ready_check_active() const { return state_.ready_deadline != 0; }
    bool can_respond_to_ready_check() const;

private:
    struct Advert { std::string instance, leader, code; uint32_t seen{}; };
    struct Nearby { std::string alias, squad; uint32_t seen{}; };
    bool send(PartyOp op, std::string_view to, std::string_view payload = {}, std::string_view instance = {});
    bool leader() const { return state_.leader == agent_; }
    void publish();
    void advertise();
    void hello();
    void reply_state(std::string_view to);
    void apply_state(PartyState next, uint32_t leader_time);
    void set_ready(std::string_view agent, bool ready);
    Result timer(std::string_view verb);
    void report(std::string text, bool signal = false, VoicePhrase phrase = {}) {
        notice_(std::move(text), signal, std::move(phrase));
    }

    std::string agent_;
    std::string alias_, squad_;
    Send send_;
    Notice notice_;
    PartyState state_;
    std::map<std::string, Advert> adverts_;
    std::map<std::string, Nearby, std::less<>> nearby_;
    std::map<std::string, uint32_t> last_response_;
    std::map<std::string, uint32_t> last_membership_;
    std::optional<Advert> joining_;
    std::optional<uint32_t> sync_sent_;
    uint32_t now_{}, sequence_{}, periodic_at_{}, join_at_{};
    uint32_t local_deadline_{}, local_ready_deadline_{}, announced_timer_{}, completed_timer_{};
    bool have_clock_{}, warned_{};
    int32_t clock_offset_{};
};

}  // namespace openshd
