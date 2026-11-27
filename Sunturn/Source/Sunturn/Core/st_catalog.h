// st_catalog.h - global data catalogues: assets.json, audio.json, game.json, sky_presets.json.
// Owner: M1 (sky preset parsing is delegated to M2's parse_sky_presets in st_sky.h).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_hourlight.h"
#include "st_json.h"
#include "st_math.h"
#include "st_mood.h"
#include "st_platform.h"

namespace st {

struct AssetSocket {
    std::string name;      // "light", "hang", "sit", "emit", "interact", ...
    Xform xform;           // local to the asset origin (scene space axes)
    Color light_color;     // light sockets only (linear)
    float light_cd = 0.0f;
    float light_radius = 0.0f;
};

struct AssetInfo {
    std::string id;
    Vec3 bounds_lo;        // scene-space local bounds (metres)
    Vec3 bounds_hi;
    std::string category;
    std::uint8_t layer = 1;            // Layer enum value
    std::uint8_t sway = 0;             // 0 none, 1 canopy, 2 tuft, 3 cloth
    std::vector<std::string> materials;
    std::vector<AssetSocket> sockets;
    std::vector<std::string> tags;     // "tags": e.g. "open_flame" (validator V16: such a mesh must be a flame prop)
    bool placeholder = false;          // tmp_* or unknown: platforms draw a box of bounds
};

// Asset socket lookup (nullptr if the asset has no socket of that name).
const AssetSocket* find_socket(const AssetInfo& a, std::string_view name);
bool asset_has_tag(const AssetInfo& a, std::string_view tag);

enum class SoundCategory : std::uint8_t { Music, Ambience, Sfx, Ui, Voice };  // Voice: notebook voice-over

struct SoundInfo {
    std::string id;
    std::string file;                  // relative to SourceAssets/ (informational for the core)
    SoundCategory category = SoundCategory::Sfx;
    bool loop = false;
    float gain = 1.0f;                 // linear base gain
    float pitch_var = 0.0f;            // +- relative pitch variance per play
    bool positional = false;
    float radius = 15.0f;
    float length_s = 0.0f;             // seconds (music gaps need it); 0 = unknown
};

struct ChapterEntry {
    std::string id;
    std::string numeral;
    Vec2 map_pos;                      // journal map position (0..1 page space)
    std::string lens;                  // lens granted (may be empty)
    bool playable = true;              // false: "yet to come" on the dial
};

// game.json "lenses": [{"id": "dawn", "hour": 6.083, "color": "#ffa8b8", "note": "tun_chime_glass_c6",
// "name": "lens_dawn"}]. The colour equals its band's (validator); "note" is the lens's glass
// note played when it kindles (MECHANIC 2.2).
struct LensInfo {
    std::string id;
    Color color;                       // sRGB for UI
    float hour = 0.0f;
    std::string name_key;              // loc key
    std::string note;                  // sound id
};

struct PuppetInfo {
    std::string rig;                     // rigs/<rig>.json (its "clips" names the clip set)
    std::vector<std::pair<std::string, std::string>> outfit;  // part-set -> variant
};

struct GameInfo {
    PuppetInfo player;                   // "player": {"rig": "lale", "outfit": {"hat": "straw"}}
    PuppetInfo companion;                // "companion": {"rig": "lokum"}
    std::vector<ChapterEntry> chapters;  // dial / journal order
    std::vector<LensInfo> lenses;
    std::string first;                   // chapter started on a new game
    std::string finale;
    // "hour_light": bands, margins, Lokum's reaches, pool light and mote tuning (DATA_FORMATS
    // 3.1). Absent keys keep default_hour_params(); the loader checks the bands tile the circle.
    HourParams hour_light = default_hour_params();
};

class Catalog {
public:
    // Loads assets.json, audio.json, game.json and sky_presets.json through the loader.
    // Missing assets.json/audio.json/sky_presets.json are warnings (empty catalogues; the sky
    // presets fall back to the built-ins of st_mood); a missing game.json or bad JSON anywhere
    // is an error. Errors are "file:line:col: json.path: message". Returns errors.empty() for
    // this call. Whatever could be read is kept (a bad entry is skipped, the rest stays usable).
    bool load(const FileLoader& loader, std::vector<std::string>& errors, std::vector<std::string>& warnings);

    const AssetInfo* asset(std::string_view id) const;    // nullptr if unknown
    const SoundInfo* sound(std::string_view id) const;
    const MoodPreset* preset(std::string_view id) const;
    const LensInfo* lens(std::string_view id) const;
    const ChapterEntry* chapter(std::string_view id) const;
    const GameInfo& game() const { return game_; }
    const std::vector<AssetInfo>& assets() const { return assets_; }
    const std::vector<SoundInfo>& sounds() const { return sounds_; }
    const std::vector<MoodPreset>& presets() const { return presets_; }

    // Test / tool hooks.
    void add_asset(AssetInfo a);
    void add_sound(SoundInfo s);
    void add_preset(MoodPreset p);
    void set_game(GameInfo g);

private:
    std::vector<AssetInfo> assets_;    // sorted by id
    std::vector<SoundInfo> sounds_;    // sorted by id
    std::vector<MoodPreset> presets_;
    GameInfo game_;
};

// Parsers usable on their own (tools, tests). file_name is used in messages. Unknown keys are
// errors; bad entries are skipped and reported, good ones are kept (out is sorted by id for
// assets and sounds). parse_game_json also reads "hour_light" (absent keys keep
// default_hour_params()) and rejects bands that do not tile the 24 h circle (the defaults stay).
bool parse_assets_json(std::string_view file_name, std::string_view text, std::vector<AssetInfo>& out, std::vector<std::string>& errors);
bool parse_audio_json(std::string_view file_name, std::string_view text, std::vector<SoundInfo>& out, std::vector<std::string>& errors);
bool parse_game_json(std::string_view file_name, std::string_view text, GameInfo& out, std::vector<std::string>& errors);
// Parses one "hour_light" object of game.json into p (starting from p's current values).
bool parse_hour_light_json(const json::Value& v, json::Diag& diag, std::string_view what, HourParams& p);

}  // namespace st
