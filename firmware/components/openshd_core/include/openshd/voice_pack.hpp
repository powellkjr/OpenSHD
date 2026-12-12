#pragma once

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <string_view>

namespace openshd {

enum class Cue { ready, channel, battery, low_battery, pulse, accessory, unavailable, incoming, compass, gesture, party, menu, count };
enum class AssetSource { sd, flash, generic };
enum class Priority { normal, alert };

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
