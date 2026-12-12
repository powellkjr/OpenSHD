#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace openshd {

enum class Channel { party, squad, direct };
enum class Ptt { begin, end };

struct Packet {
    Ptt event;
    Channel channel;
    std::string destination;
    std::string sender;
    uint32_t session;
};

constexpr unsigned packet_limit = 80;
bool valid_id(std::string_view id);
std::string_view take_word(std::string_view& line);
std::optional<unsigned> parse_unsigned(std::string_view word);
std::string_view channel_name(Channel channel);
std::optional<Channel> parse_channel(std::string_view name);
std::optional<Packet> parse_packet(std::string_view body);
std::string encode_packet(const Packet& packet);
std::optional<Packet> decode_packet(std::string_view frame);

}  // namespace openshd
