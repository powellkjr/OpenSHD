#include "openshd/party.hpp"
#include "openshd/protocol.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <iterator>
#include <set>

namespace openshd {
namespace {

constexpr std::array<std::string_view, 8> operations{"hello","advert","join","leave","state","ready","sync","pong"};
constexpr size_t max_members = 6, max_discoveries = 32;
constexpr unsigned lifetime_ms = 15000, period_ms = 5000;

bool code_valid(std::string_view code) {
    return code.size() == 4 && code != "0000" && code.find_first_not_of("0123456789") == code.npos;
}
std::string_view party_code(std::string_view code) {
    if (code.size() == 5 && code.front() == 'p') code.remove_prefix(1);
    return code;
}
std::string digits(std::string_view code) {
    static constexpr std::array<std::string_view, 10> words{
        "zero","one","two","three","four","five","six","seven","eight","nine"};
    std::string out;
    for (const char digit : code) {
        if (!out.empty()) out += ' ';
        out += words[digit - '0'];
    }
    return out;
}
uint32_t remaining(uint32_t deadline, uint32_t now) {
    const auto delta = static_cast<int32_t>(deadline - now);
    return deadline && delta > 0 ? static_cast<uint32_t>(delta) : 0;
}
std::string instance_id(std::string_view agent, uint32_t now, uint32_t sequence) {
    uint64_t hash = 14695981039346656037ULL;
    for (const char c : agent) hash = (hash ^ static_cast<uint8_t>(c)) * 1099511628211ULL;
    hash = (hash ^ now) * 1099511628211ULL;
    hash = (hash ^ sequence) * 1099511628211ULL;
    char out[17];
    std::snprintf(out, sizeof(out), "%016llx", static_cast<unsigned long long>(hash));
    return out;
}
template <typename State>
auto find_member(State& state, std::string_view id) {
    return std::find_if(state.members.begin(), state.members.end(), [id](const auto& m) { return m.agent == id; });
}
bool all_participants_ready(const PartyState& state) {
    return std::all_of(state.members.begin(), state.members.end(), [](const auto& m) {
        return m.ready == 1 || m.ready == 3;
    });
}
std::string state_payload(const PartyState& s) {
    auto text = s.code + " " + std::to_string(s.revision) + " " + std::to_string(s.timer_id) +
                " " + std::to_string(s.timer_deadline) + " " + std::to_string(s.timer_paused_ms) +
                " " + std::to_string(s.ready_id) + " " + std::to_string(s.ready_deadline);
    for (const auto& m : s.members) text += " " + m.agent + ":" + std::to_string(m.ready);
    return text;
}
std::optional<PartyState> parse_state(const PartyMessage& msg) {
    std::string_view words = msg.payload;
    PartyState s;
    s.code = take_word(words);
    if (!code_valid(s.code)) return {};
    uint32_t* numbers[]{&s.revision, &s.timer_id, &s.timer_deadline, &s.timer_paused_ms, &s.ready_id, &s.ready_deadline};
    for (auto* target : numbers) {
        const auto value = parse_unsigned(take_word(words));
        if (!value) return {};
        *target = *value;
    }
    if (!s.revision || (s.timer_deadline && s.timer_paused_ms) ||
        ((s.timer_deadline || s.timer_paused_ms) && !s.timer_id) ||
        (s.ready_deadline && !s.ready_id)) return {};
    for (auto field = take_word(words); !field.empty(); field = take_word(words)) {
        const auto pos = field.find(':');
        if (pos == field.npos) return {};
        const auto agent = field.substr(0, pos);
        const auto ready = parse_unsigned(field.substr(pos + 1));
        if (!valid_id(agent) || !ready || *ready > 3 || s.members.size() == max_members ||
            find_member(s, agent) != s.members.end()) return {};
        s.members.push_back({std::string(agent), *ready});
    }
    if (find_member(s, msg.sender) == s.members.end()) return {};
    s.leader = msg.sender;
    s.instance = msg.instance;
    return s;
}

}  // namespace

std::string encode_party(const PartyMessage& m) {
    return "OP1 " + std::string(operations[static_cast<size_t>(m.op)]) + " " + m.sender + " " +
           m.recipient + " " + m.instance + " " + std::to_string(m.id) + " " +
           std::to_string(m.at) + (m.payload.empty() ? "" : " " + m.payload);
}

std::optional<PartyMessage> decode_party(std::string_view f) {
    if (f.size() > party_frame_limit || f.find_first_of("\r\n\t") != f.npos || take_word(f) != "OP1") return {};
    const auto op = take_word(f);
    const auto it = std::find(operations.begin(), operations.end(), op);
    const auto sender = take_word(f), recipient = take_word(f), instance = take_word(f);
    const auto id = parse_unsigned(take_word(f)), at = parse_unsigned(take_word(f));
    if (it == operations.end() || !valid_id(sender) || !valid_id(recipient) || !valid_id(instance) ||
        !id || !*id || !at) return {};
    const auto payload = f.find_first_not_of(' ');
    return PartyMessage{static_cast<PartyOp>(it - operations.begin()), std::string(sender), std::string(recipient),
        std::string(instance), *id, *at, payload == f.npos ? std::string{} : std::string(f.substr(payload))};
}

Party::Party(std::string agent, Send send, Notice notice)
    : agent_(std::move(agent)), send_(std::move(send)), notice_(std::move(notice)) {}

bool Party::member(std::string_view agent) const {
    return find_member(state_, agent) != state_.members.end();
}
bool Party::send(PartyOp op, std::string_view to, std::string_view payload, std::string_view instance) {
    if (instance.empty()) instance = state_.instance.empty() ? "-" : std::string_view(state_.instance);
    return send_({op, agent_, std::string(to), std::string(instance), ++sequence_, now_, std::string(payload)});
}
void Party::reply_state(std::string_view to) { send(PartyOp::state, to, state_payload(state_)); }
void Party::advertise() { send(PartyOp::advert, "-", state_.code); }
void Party::hello() {
    if (alias_.empty() && squad_.empty()) send(PartyOp::hello, "-", {}, "-");
    else send(PartyOp::hello, "-", (alias_.empty() ? agent_ : alias_) + " " +
              (squad_.empty() ? "open" : squad_), "-");
}
void Party::set_presence(std::string_view alias, std::string_view squad) {
    if (alias == agent_ || !valid_id(alias) || alias == "-") alias = {};
    if (!valid_id(squad) || squad == "open" || squad == "-") squad = {};
    if (alias == alias_ && squad == squad_) return;
    alias_ = alias;
    squad_ = squad;
    hello();
}
std::optional<std::string> Party::resolve_agent(std::string_view name) const {
    if (!valid_id(name) || name == "-") return {};
    const auto raw = nearby_.find(name);
    if (name == agent_ || member(name) || (raw != nearby_.end() && now_ - raw->second.seen < lifetime_ms))
        return std::string(name);
    const std::string* sender = name == alias_ ? &agent_ : nullptr;
    for (const auto& [id, peer] : nearby_) {
        if (now_ - peer.seen >= lifetime_ms || peer.alias != name) continue;
        if (sender) return {};
        sender = &id;
    }
    return sender ? *sender : std::string(name);
}
bool Party::alias_available(std::string_view name) const {
    if (name == agent_) return true;
    if (member(name)) return false;
    return std::none_of(nearby_.begin(), nearby_.end(), [&](const auto& entry) {
        return now_ - entry.second.seen < lifetime_ms &&
               (entry.first == name || entry.second.alias == name);
    });
}

std::string Party::nearby_squads() const {
    std::set<std::string_view> squads;
    if (!squad_.empty()) squads.insert(squad_);
    for (const auto& [id, peer] : nearby_) {
        if (now_ - peer.seen < lifetime_ms && !peer.squad.empty()) squads.insert(peer.squad);
    }
    if (squads.empty()) return "No nearby squads.";
    std::string text = "Nearby squads.";
    for (const auto squad : squads) text += " Squad " + std::string(squad) + ".";
    return text;
}
void Party::publish() {
    ++state_.revision;
    for (const auto& m : state_.members) if (m.agent != agent_) reply_state(m.agent);
}
uint32_t Party::remaining_ms() const {
    return state_.timer_paused_ms ? state_.timer_paused_ms : remaining(local_deadline_, now_);
}

bool Party::can_respond_to_ready_check() const {
    const auto self = find_member(state_, agent_);
    return ready_check_active() && self != state_.members.end() && self->ready != 3 &&
           remaining(leader() ? state_.ready_deadline : local_ready_deadline_, now_) > 0;
}

void Party::tick(uint32_t now) {
    now_ = now;
    if (now_ - periodic_at_ >= period_ms) {
        periodic_at_ = now_;
        hello();
        if (leader()) {
            advertise();
            for (const auto& m : state_.members) if (m.agent != agent_) reply_state(m.agent);
        } else if (!state_.leader.empty()) {
            sync_sent_ = now_;
            send(PartyOp::sync, state_.leader);
        }
        for (auto it = nearby_.begin(); it != nearby_.end();) {
            it = now_ - it->second.seen >= lifetime_ms ? nearby_.erase(it) : std::next(it);
        }
        for (auto it = adverts_.begin(); it != adverts_.end();) {
            it = now_ - it->second.seen >= lifetime_ms ? adverts_.erase(it) : std::next(it);
        }
    }
    if (joining_ && now_ - join_at_ >= period_ms) {
        joining_.reset();
        report("Party join timed out.");
    }
    if (state_.timer_id && state_.timer_id != completed_timer_ && local_deadline_) {
        const auto left = remaining_ms();
        if (!left) {
            completed_timer_ = state_.timer_id;
            report("Party timer complete.", true);
        } else if (left <= 60000 && !warned_) {
            warned_ = true;
            report("One minute remaining.", false, VoicePhrase::timer_warning());
        }
    }
    if (leader() && state_.ready_deadline && !remaining(state_.ready_deadline, now_)) {
        state_.ready_deadline = 0;
        publish();
        report("Ready check timed out.", false, VoicePhrase::check_timeout());
    }
}

std::vector<PartyOption> Party::nearby_parties() const {
    std::vector<PartyOption> options;
    for (const auto& [instance, ad] : adverts_) {
        if (instance != state_.instance && now_ - ad.seen < lifetime_ms)
            options.push_back({ad.code, instance});
    }
    std::sort(options.begin(), options.end(), [](const auto& a, const auto& b) { return a.code < b.code; });
    if (!state_.instance.empty()) options.insert(options.begin(), PartyOption{state_.code, state_.instance});
    return options;
}

std::optional<Result> Party::dispatch(std::string_view cmd) {
    constexpr std::string_view create = "create party channel ", join = "join party channel ";
    if (cmd.substr(0, create.size()) == create) {
        const auto code = party_code(cmd.substr(create.size()));
        if (!code_valid(code)) return Result::invalid;
        if (!state_.instance.empty() || joining_) return Result::busy;
        state_ = {};
        state_.instance = instance_id(agent_, now_, sequence_ + 1);
        state_.code = code;
        state_.leader = agent_;
        state_.members.push_back({agent_, 3});
        state_.revision = 1;
        advertise();
        report("Party channel " + digits(code) + " created.", true, VoicePhrase::party_created(code));
        return Result::ok;
    }
    if (cmd.substr(0, join.size()) == join) {
        const auto code = party_code(cmd.substr(join.size()));
        if (!code_valid(code)) return Result::invalid;
        if (!state_.instance.empty() || joining_) return Result::busy;
        const Advert* match = nullptr;
        for (const auto& entry : adverts_) {
            if (entry.second.code != code || now_ - entry.second.seen >= lifetime_ms) continue;
            if (match) {
                report("More than one party uses that code.");
                return Result::busy;
            }
            match = &entry.second;
        }
        if (!match) return Result::unavailable;
        joining_ = *match;
        join_at_ = now_;
        if (!send(PartyOp::join, match->leader, {}, match->instance)) {
            joining_.reset();
            return Result::unavailable;
        }
        return Result::ok;
    }
    if (cmd == "leave party") {
        if (state_.instance.empty()) return Result::unavailable;
        if (leader() && state_.members.size() > 1) {
            report("The leader must remain while other agents are connected.");
            return Result::busy;
        }
        if (!leader() && !send(PartyOp::leave, state_.leader)) return Result::unavailable;
        const auto code = state_.code;
        state_ = {};
        local_deadline_ = completed_timer_ = announced_timer_ = 0;
        local_ready_deadline_ = 0;
        warned_ = have_clock_ = false;
        sync_sent_.reset();
        last_response_.clear();
        last_membership_.clear();
        report("Disconnected from party channel " + digits(code) + ".");
        return Result::ok;
    }
    if (cmd == "find nearby parties") {
        const auto options = nearby_parties();
        const auto count = options.size();
        auto listing = std::to_string(count) + (count == 1 ? " nearby party detected." : " nearby parties detected.");
        for (const auto& option : options) {
            listing += option.instance == state_.instance ? " Current party channel " : " Party channel ";
            listing += digits(option.code) + ".";
        }
        report(std::move(listing));
        return Result::ok;
    }
    if (cmd == "identify nearby agents") {
        std::string text = "Nearby agents.";
        for (const auto& [id, peer] : nearby_) {
            if (now_ - peer.seen < lifetime_ms) text += " " + (peer.alias.empty() ? id : peer.alias) + ".";
        }
        report(text == "Nearby agents." ? "No nearby agents." : std::move(text));
        return Result::ok;
    }
    if (cmd == "party status") {
        if (state_.instance.empty()) return Result::unavailable;
        report("Party channel " + digits(state_.code) + ". " + std::to_string(state_.members.size()) + " agents connected.");
        return Result::ok;
    }
    if (cmd == "initiate ready check") {
        if (!leader()) return Result::unavailable;
        if (state_.ready_deadline) return Result::busy;
        state_.ready_id = ++sequence_;
        state_.ready_deadline = now_ + 30000;
        last_response_.clear();
        for (auto& m : state_.members) m.ready = m.agent == agent_ ? 1 : 0;
        report("Agent " + agent_ + " has initiated a ready check.", false, VoicePhrase::check_started(agent_));
        set_ready(agent_, true);
        return Result::ok;
    }
    if (cmd == "ready" || cmd == "not ready") {
        if (!can_respond_to_ready_check()) return Result::unavailable;
        if (leader()) set_ready(agent_, cmd == "ready");
        else if (!send(PartyOp::ready, state_.leader, std::to_string(state_.ready_id) +
                       (cmd == "ready" ? " 1" : " 0"))) return Result::unavailable;
        return Result::ok;
    }
    if (cmd == "start ten-minute party timer" || cmd == "pause party timer" || cmd == "resume party timer" ||
        cmd == "add two minutes" || cmd == "cancel party timer" || cmd == "time remaining") return timer(cmd);
    return {};
}

Result Party::timer(std::string_view verb) {
    if (state_.instance.empty()) return Result::unavailable;
    if (verb == "time remaining") {
        const auto seconds = (remaining_ms() + 999) / 1000;
        report(std::to_string(seconds / 60) + " minutes, " + std::to_string(seconds % 60) + " seconds remaining.");
        return Result::ok;
    }
    if (!leader()) return Result::unavailable;
    const auto left = remaining_ms();
    if (verb == "start ten-minute party timer") {
        if (left) return Result::busy;
        state_.timer_id = ++sequence_;
        state_.timer_deadline = now_ + 600000;
        warned_ = false;
        report("Ten-minute party timer started.", false, VoicePhrase::timer_started());
    } else if (!left) return Result::unavailable;
    else if (verb == "pause party timer") {
        if (state_.timer_paused_ms) return Result::busy;
        state_.timer_paused_ms = left;
        state_.timer_deadline = 0;
        report("Party timer paused.");
    } else if (verb == "resume party timer") {
        if (!state_.timer_paused_ms) return Result::busy;
        state_.timer_deadline = now_ + left;
        state_.timer_paused_ms = 0;
        report("Party timer resumed.");
    } else if (verb == "add two minutes") {
        if (left >= 23U * 60 * 60 * 1000) return Result::invalid;
        if (state_.timer_paused_ms) state_.timer_paused_ms += 120000;
        else state_.timer_deadline += 120000;
        warned_ = false;
        report("Two minutes added to party timer.");
    } else {
        state_.timer_deadline = state_.timer_paused_ms = 0;
        report("Party timer cancelled.");
    }
    local_deadline_ = state_.timer_deadline;
    publish();
    return Result::ok;
}

void Party::set_ready(std::string_view agent, bool ready) {
    auto it = find_member(state_, agent);
    if (it == state_.members.end() || it->ready == 3) return;
    const unsigned status = ready ? 1 : 2;
    if (it->ready != status) {
        it->ready = status;
        report("Agent " + std::string(agent) + (ready ? " is ready." : " is not ready."));
    }
    if (all_participants_ready(state_)) {
        state_.ready_deadline = 0;
        report("Ready check complete. All agents ready.", true, VoicePhrase::check_complete());
    }
    publish();
}

void Party::apply_state(PartyState next, uint32_t leader_time) {
    const auto before = std::move(state_);
    state_ = std::move(next);
    if (before.instance.empty()) {
        joining_.reset();
        sync_sent_ = now_;
        send(PartyOp::sync, state_.leader);
        report("Connected to party channel " + digits(state_.code) + ".", true, VoicePhrase::party_connected(state_.code));
    } else {
        for (const auto& old : before.members) if (!member(old.agent))
            report("Agent " + old.agent + " has left the channel.");
        for (const auto& m : state_.members) {
            if (find_member(before, m.agent) == before.members.end())
                report("Agent " + m.agent + " has joined the channel.");
        }
    }
    const auto previous_deadline = local_deadline_;
    const auto local_deadline = [this, leader_time](uint32_t deadline) -> uint32_t {
        if (!deadline) return 0;
        return have_clock_ ? deadline - clock_offset_ : now_ + remaining(deadline, leader_time);
    };
    local_ready_deadline_ = local_deadline(state_.ready_deadline);
    local_deadline_ = local_deadline(state_.timer_deadline);
    if (state_.timer_id != announced_timer_ && (state_.timer_deadline || state_.timer_paused_ms)) {
        announced_timer_ = state_.timer_id;
        warned_ = false;
        report("Ten-minute party timer started.", false, VoicePhrase::timer_started());
    } else if (before.timer_paused_ms == 0 && state_.timer_paused_ms) report("Party timer paused.");
    else if (before.timer_paused_ms && state_.timer_deadline) report("Party timer resumed.");
    else if ((before.timer_deadline || before.timer_paused_ms) && !state_.timer_deadline && !state_.timer_paused_ms)
        report("Party timer cancelled.");
    else if ((previous_deadline && local_deadline_ && static_cast<int32_t>(local_deadline_ - previous_deadline) > 60000) ||
             (before.timer_paused_ms && state_.timer_paused_ms > before.timer_paused_ms)) {
        warned_ = false;
        report("Two minutes added to party timer.");
    }
    const bool participant = find_member(state_, agent_)->ready != 3;
    if (participant && state_.ready_id && state_.ready_id != before.ready_id) {
        report("Agent " + state_.leader + " has initiated a ready check.", false, VoicePhrase::check_started(state_.leader));
    }
    if (participant && state_.ready_id && !state_.ready_deadline &&
        (before.ready_deadline || state_.ready_id != before.ready_id)) {
        const bool all_ready = all_participants_ready(state_);
        report(all_ready ? "Ready check complete. All agents ready." : "Ready check timed out.", all_ready,
               all_ready ? VoicePhrase::check_complete() : VoicePhrase::check_timeout());
    }
}

bool Party::receive(const PartyMessage& m) {
    if (m.sender == agent_ || (m.recipient != "-" && m.recipient != agent_)) return false;
    if (m.op == PartyOp::hello || m.op == PartyOp::advert) {
        if (m.recipient != "-") return false;
        if (m.op == PartyOp::hello) {
            std::string_view presence = m.payload;
            const auto alias = take_word(presence), squad = take_word(presence);
            if ((!alias.empty() && !valid_id(alias)) || (!squad.empty() && !valid_id(squad)) ||
                !take_word(presence).empty()) return false;
            if (nearby_.size() < max_discoveries || nearby_.count(m.sender)) {
                nearby_[m.sender] = {alias == m.sender || alias == "-" ? "" : std::string(alias),
                                     squad == "open" || squad == "-" ? "" : std::string(squad), now_};
            }
            if (leader()) advertise();
            return true;
        }
        if (!code_valid(m.payload) || m.instance == "-") return false;
        if (nearby_.size() < max_discoveries || nearby_.count(m.sender)) nearby_[m.sender].seen = now_;
        if (adverts_.size() >= max_discoveries && !adverts_.count(m.instance)) return false;
        auto& ad = adverts_[m.instance];
        if (!ad.leader.empty() && ad.leader != m.sender) return false;
        if (ad.leader.empty() && state_.instance != m.instance) {
            auto spoken = digits(m.payload);
            spoken.front() -= 'a' - 'A';
            report("New party channel created. " + spoken + ".");
        }
        ad = {m.instance, m.sender, m.payload, now_};
        return true;
    }
    if (m.recipient != agent_ || m.instance == "-") return false;
    if (m.op == PartyOp::state) {
        const bool from_leader = !state_.instance.empty() && m.instance == state_.instance && m.sender == state_.leader;
        const bool admission = joining_ && m.sender == joining_->leader && m.instance == joining_->instance;
        if (!from_leader && !admission) return false;
        auto next = parse_state(m);
        if (!next || (admission && next->code != joining_->code) ||
            find_member(*next, agent_) == next->members.end())
            return false;
        if (!state_.instance.empty() && next->revision <= state_.revision) return false;
        apply_state(std::move(*next), m.at);
        return true;
    }
    if (m.instance != state_.instance) return false;
    if (m.op == PartyOp::pong && m.sender == state_.leader && sync_sent_) {
        const auto echoed = parse_unsigned(m.payload);
        if (!echoed || *echoed != *sync_sent_ || now_ - *echoed > 400) return false;
        clock_offset_ = static_cast<int32_t>(m.at - (*echoed + (now_ - *echoed) / 2));
        have_clock_ = true;
        sync_sent_.reset();
        if (state_.timer_deadline) local_deadline_ = state_.timer_deadline - clock_offset_;
        if (state_.ready_deadline) local_ready_deadline_ = state_.ready_deadline - clock_offset_;
        return true;
    }
    if (!leader()) return false;
    if (m.op == PartyOp::join && m.payload.empty()) {
        if (const auto history = last_membership_.find(m.sender); history != last_membership_.end() &&
            m.id <= history->second) {
            if (member(m.sender)) reply_state(m.sender);
            return false;
        }
        if (state_.members.size() == max_members ||
            (!last_membership_.count(m.sender) && last_membership_.size() == max_discoveries)) return false;
        last_membership_[m.sender] = m.id;
        if (member(m.sender)) { reply_state(m.sender); return true; }
        state_.members.push_back({m.sender, 3});
        report("Agent " + m.sender + " has joined the channel.");
        publish();
        return true;
    }
    if (!member(m.sender)) return false;
    if (m.op == PartyOp::sync && m.payload.empty()) return send(PartyOp::pong, m.sender, std::to_string(m.at));
    if (m.op == PartyOp::leave && m.payload.empty()) {
        if (m.id <= last_membership_[m.sender]) return false;
        last_membership_[m.sender] = m.id;
        state_.members.erase(find_member(state_, m.sender));
        last_response_.erase(m.sender);
        report("Agent " + m.sender + " has left the channel.");
        if (ready_check_active()) set_ready(agent_, true);
        else publish();
        return true;
    }
    if (m.op == PartyOp::ready && remaining(state_.ready_deadline, now_)) {
        std::string_view payload = m.payload;
        const auto check = parse_unsigned(take_word(payload));
        const auto response = take_word(payload);
        if (!check || *check != state_.ready_id || (response != "0" && response != "1") ||
            !take_word(payload).empty() || find_member(state_, m.sender)->ready == 3 ||
            (last_response_.count(m.sender) && m.id <= last_response_[m.sender])) return false;
        last_response_[m.sender] = m.id;
        set_ready(m.sender, response == "1");
        return true;
    }
    return false;
}

}  // namespace openshd
