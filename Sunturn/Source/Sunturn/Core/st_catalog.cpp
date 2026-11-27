// st_catalog.cpp - Owner: M1. STUB (ARCH): lookups work on whatever was added; the JSON
// parsers are placeholders.
#include "st_catalog.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace st {

bool Catalog::load(const FileLoader&, std::vector<std::string>&, std::vector<std::string>& warnings) {
    warnings.push_back("catalog loading not implemented yet (M1 stub)");
    return true;
}

const AssetInfo* Catalog::asset(std::string_view id) const {
    for (const AssetInfo& a : assets_) {
        if (a.id == id) return &a;
    }
    return nullptr;
}
const SoundInfo* Catalog::sound(std::string_view id) const {
    for (const SoundInfo& s : sounds_) {
        if (s.id == id) return &s;
    }
    return nullptr;
}
const MoodPreset* Catalog::preset(std::string_view id) const {
    for (const MoodPreset& p : presets_) {
        if (p.id == id) return &p;
    }
    return nullptr;
}
const LensInfo* Catalog::lens(std::string_view id) const {
    for (const LensInfo& l : game_.lenses) {
        if (l.id == id) return &l;
    }
    return nullptr;
}
const ChapterEntry* Catalog::chapter(std::string_view id) const {
    for (const ChapterEntry& c : game_.chapters) {
        if (c.id == id) return &c;
    }
    return nullptr;
}
void Catalog::add_asset(AssetInfo a) { assets_.push_back(std::move(a)); }
void Catalog::add_sound(SoundInfo s) { sounds_.push_back(std::move(s)); }
void Catalog::add_preset(MoodPreset p) { presets_.push_back(std::move(p)); }
void Catalog::set_game(GameInfo g) { game_ = std::move(g); }

bool parse_assets_json(std::string_view file_name, std::string_view, std::vector<AssetInfo>&, std::vector<std::string>& errors) {
    errors.push_back(std::string(file_name) + ": not implemented yet (M1 stub)");
    return false;
}
bool parse_audio_json(std::string_view file_name, std::string_view, std::vector<SoundInfo>&, std::vector<std::string>& errors) {
    errors.push_back(std::string(file_name) + ": not implemented yet (M1 stub)");
    return false;
}
bool parse_game_json(std::string_view file_name, std::string_view, GameInfo&, std::vector<std::string>& errors) {
    errors.push_back(std::string(file_name) + ": not implemented yet (M1 stub)");
    return false;
}

}  // namespace st
