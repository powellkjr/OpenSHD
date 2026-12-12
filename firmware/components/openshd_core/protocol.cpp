#include "openshd/protocol.hpp"

#include <algorithm>
#include <charconv>

namespace openshd {

bool valid_id(std::string_view id) {
    return !id.empty() && id.size() <= 16 &&
           std::all_of(id.begin(), id.end(), [](char c) {
               return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
           });
}

std::string_view take_word(std::string_view& line) {
    const auto first = line.find_first_not_of(" \t\r\n");
    if (first == line.npos) {
        line = {};
        return {};
    }
    line.remove_prefix(first);
    const auto end = line.find_first_of(" \t\r\n");
    const auto word = line.substr(0, end);
    line.remove_prefix(word.size());
    return word;
}

std::optional<unsigned> parse_unsigned(std::string_view word) {
    if (word.empty()) return {};
    unsigned value{};
    const auto end = word.data() + word.size();
    const auto result = std::from_chars(word.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) return {};
    return value;
}

std::string_view channel_name(Channel channel) {
    switch (channel) {
        case Channel::party: return "party";
        case Channel::squad: return "squad";
        case Channel::direct: return "private";
    }
    return {};
}

std::optional<Channel> parse_channel(std::string_view name) {
    if (name == "party") return Channel::party;
    if (name == "squad") return Channel::squad;
    if (name == "private") return Channel::direct;
    return {};
}

std::optional<Packet> parse_packet(std::string_view body) {
    if (body.size() > packet_limit) return {};
    const auto event = take_word(body);
    const auto channel = parse_channel(take_word(body));
    const auto destination = take_word(body);
    const auto sender = take_word(body);
    const auto session = parse_unsigned(take_word(body));
    if ((event != "begin" && event != "end") || !channel || !valid_id(destination) ||
        !valid_id(sender) || !session || !take_word(body).empty()) return {};
    return Packet{event == "begin" ? Ptt::begin : Ptt::end, *channel,
                  std::string(destination), std::string(sender), *session};
}

std::string encode_packet(const Packet& packet) {
    return std::string(packet.event == Ptt::begin ? "OS1 begin " : "OS1 end ") +
           std::string(channel_name(packet.channel)) + " " + packet.destination +
           " " + packet.sender + " " + std::to_string(packet.session);
}

std::optional<Packet> decode_packet(std::string_view frame) {
    if (frame.size() > packet_limit || take_word(frame) != "OS1") return {};
    return parse_packet(frame);
}

}  // namespace openshd
