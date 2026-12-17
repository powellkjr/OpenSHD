#pragma once

#include "openshd/protocol.hpp"

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace openshd {

enum class Cue { ready, channel, battery, low_battery, pulse, accessory, unavailable, incoming, compass, gesture, party, menu, count };
enum class AssetSource { sd, flash, generic };
enum class Priority { normal, alert };

// Semantic speech is independent of the v1 cue and its fallback asset.
// Every key references literal storage. Never use an identifier as a path.
struct VoicePhrase {
    std::string_view id{};
    std::vector<std::string_view> clips{};

    static VoicePhrase online() { return {"system.online", {"online"}}; }
    static VoicePhrase party_connected(std::string_view code);
    static VoicePhrase party_created(std::string_view code);
    static VoicePhrase radio_selected(Channel channel, std::string_view target);
    static VoicePhrase check_started(std::string_view agent);
    static VoicePhrase check_complete() { return {"check.complete", {"check_complete"}}; }
    static VoicePhrase check_timeout() { return {"check.timeout", {"check_timeout"}}; }
    static VoicePhrase timer_started() { return {"timer.started", {"timer_started"}}; }
    static VoicePhrase timer_warning() { return {"timer.warning", {"timer_warning"}}; }
    static VoicePhrase battery_low(unsigned percent);
};

struct Clip {
    AssetSource source;
    std::string asset;
};

constexpr size_t manifest_limit = 2048;
std::string_view cue_name(Cue cue);

class VoicePack {
public:
    using Readable = std::function<bool(std::string_view)>;

    bool load(std::string_view manifest);
    Clip resolve(Cue cue, const Readable& sd_readable = {}) const;

private:
    std::array<std::string, static_cast<size_t>(Cue::count)> paths_{};
};

}  // namespace openshd
