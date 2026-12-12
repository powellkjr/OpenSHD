#include "openshd/voice_pack.hpp"

namespace openshd {
namespace {

constexpr std::array<std::string_view, static_cast<size_t>(Cue::count)> names{
    "ready", "channel", "battery", "low_battery", "pulse", "accessory", "unavailable", "incoming",
    "compass", "gesture", "party", "menu"
};

bool valid_path(std::string_view path) {
    // Pack clips live directly under the pack directory on FAT.
    return path.size() > 4 && path.size() <= 48 && path.substr(path.size() - 4) == ".raw" &&
           path.front() != '.' && path.find_first_not_of(
               "abcdefghijklmnopqrstuvwxyz0123456789-_.") == path.npos;
}

}  // namespace

std::string_view cue_name(Cue cue) {
    const size_t index = static_cast<size_t>(cue);
    return index < names.size() ? names[index] : std::string_view{};
}

bool VoicePack::load(std::string_view manifest) {
    if (manifest.size() > manifest_limit) return false;
    decltype(paths_) paths;
    bool version = false;
    bool language = false;
    bool codec = false;
    bool sample_rate = false;
    while (!manifest.empty()) {
        const auto end = manifest.find('\n');
        auto line = manifest.substr(0, end);
        manifest.remove_prefix(end == manifest.npos ? manifest.size() : end + 1);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.empty() || line.front() == '#') continue;

        const auto equals = line.find('=');
        if (equals == line.npos) return false;
        const auto key = line.substr(0, equals);
        const auto value = line.substr(equals + 1);
        if (key == "version") {
            if (version || value != "1") return false;
            version = true;
        } else if (key == "language") {
            if (language || value.empty() || value.size() > 16 ||
                value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-") != value.npos) {
                return false;
            }
            language = true;
        } else if (key == "codec") {
            if (codec || value != "pcm_s16le") return false;
            codec = true;
        } else if (key == "sample_rate") {
            if (sample_rate || value != "16000") return false;
            sample_rate = true;
        } else if (key == "attribution" || key == "license") {
            continue;
        } else {
            for (size_t i = 0; i < names.size(); ++i) {
                if (key != names[i]) continue;
                if (!paths[i].empty() || !valid_path(value)) return false;
                paths[i] = value;
                break;
            }
        }
    }
    if (!version || !language || !codec || !sample_rate) return false;
    paths_ = std::move(paths);
    return true;
}

Clip VoicePack::resolve(Cue cue, const Readable& sd_readable) const {
    const size_t index = static_cast<size_t>(cue);
    if (index < paths_.size() && !paths_[index].empty() && sd_readable && sd_readable(paths_[index])) {
        return {AssetSource::sd, paths_[index]};
    }
    // Built-in cue IDs are independent of filenames supplied by a voice pack.
    if (index < paths_.size() && cue != Cue::accessory && cue != Cue::unavailable) {
        return {AssetSource::flash, std::string(cue_name(cue))};
    }
    return {AssetSource::generic, "beep"};
}

}  // namespace openshd
