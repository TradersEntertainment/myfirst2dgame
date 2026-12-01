// st_gear.h - what she gathers, owns and wears (docs/design/REWORK_2026_12.md 8): the wallet (sun sparks, mainspring
// cores and fragments: three fragments make a core), the three upgrade lines of the forge (Saat Asasi 1 - 5, Alev
// Kabi 1 - 4, Lokum'un Pirinc Kabugu 1 - 4), the six charms and their three slots, gear_mods() -> the CombatMods the
// fight reads and gear_shell() -> Lokum's ShellStats, purchases with the one-line reason one cannot be made, the
// forge's page as a text model (Turkish first, English second; selection; buy or wear), the abilities and the
// progress kept between sittings as the "gear" section of the existing Saved/SunturnProgress.json.
//
// Owner: builder 3. Numbers and words: Content/Sunturn/Data/gear.json (gear_defaults() equals it; a native test
// proves it). The fight never reads Gear: it reads CombatMods (st_combat_types.h), computed again whenever the gear
// changes (a purchase, a charm worn, an ability).
//
// How the loop uses it:
//   GearTuning t; parse_gear(text, t, report) (or gear_defaults());  Gear g; gear_from_progress_text(file, g, log)
//   CombatMods m = gear_mods(g, t); ShellStats s = gear_shell(g, t);   again after every change
//   every step: gear_add_loot(g, t, out.sparks + out.sparks_by_lokum, out.cores, out.fragments)
//   E at a townsperson / U within 2 m of a lit lamp: forge_open(page, g, t, place, language); keys: forge_key(...)
//   saving (never in a replay): text = gear_progress_text(old_text, g) -> the platform writes it
//
// Contract: tolerant of broken input (a broken or missing progress file is a fresh start, said in one log line);
// no exceptions; deterministic (gear_digest). The forge's strings are UTF-8 (Turkish letters in the data; the compiled
// defaults write them as \x escapes, as st_feel_lab.cpp does).
//
// Portable C++17/20 (TECH_SPEC 4.1).
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_combat_types.h"
#include "st_json.h"

namespace st {

// =============================================================================================
// The tuning (gear.json)
// =============================================================================================

enum class UpgradeLine : std::uint8_t { Staff, Vessel, Shell, Count };
constexpr std::size_t upgrade_line_count = static_cast<std::size_t>(UpgradeLine::Count);
constexpr std::int32_t staff_levels = 5;
constexpr std::int32_t vessel_levels = 4;
constexpr std::int32_t shell_levels = 4;

// A text in both languages (Turkish first).
struct Bilingual {
    std::string tr;
    std::string en;
};

// The price of reaching a level (level 1 is had from the start: 0 + 0).
struct Price {
    std::int32_t sparks = 0;
    std::int32_t cores = 0;
};

struct StaffLevel {                       // 8.2 Saat Asasi
    float damage = 1.0f;                  // 1.0 / 1.4 / 1.9 / 2.5 / 3.2
    float reach = 0.0f;                   // + 0.15 m a level
    std::string flame;                    // the staff's flame: "copper", "amber", "gold", "pale_gold", "sun_white"
    Price price;                          // 60; 140 + 1; 260 + 1; 420 + 2
};

struct VesselLevel {                      // 8.2 Alev Kabi
    std::int32_t flames = 5;              // 5 / 6 / 7 / 8
    std::int32_t focus_steps = 102;       // 0.85 / 0.78 / 0.70 / 0.60 s
    Price price;                          // 80; 160 + 1; 300 + 1
};

struct ShellLevel {                       // 8.2 Lokum'un Pirinc Kabugu
    float damage = 2.0f;                  // 2 / 3 / 4 / 5
    float poise = 3.0f;                   // 3 / 4 / 5 / 6
    std::int32_t cooldown_steps = 336;    // 2.8 / 2.3 / 1.9 / 1.5 s
    std::int32_t shield_steps = 3000;     // 25 / 22 / 19 / 16 s
    Price price;                          // 70; 150 + 1; 260 + 1
};

// 8.3: how a charm is had.
enum class CharmSource : std::uint8_t { Bought, Found };

struct CharmDef {
    CharmId id = CharmId::QuickMainspring;
    Bilingual name;
    Bilingual line;                       // one sentence
    CharmSource source = CharmSource::Bought;
    std::int32_t price = 0;               // sparks (bought)
    std::int32_t found_in = 0;            // chapter 1 .. 5 (found)
    // its effect: only the fields of this charm differ from the neutral values
    float strike_speed = 1.0f;            // Hizli Zemberek 0.75
    std::int32_t combo_window_add = 0;    // Hizli Zemberek +6
    std::int32_t parry_window_add = 0;    // Ayna Dislisi +4
    float parry_energy_mult = 1.0f;       // Ayna Dislisi 2
    bool parry_crit = false;              // Ayna Dislisi
    float crit_mult = 2.0f;
    float dash_cooldown_mult = 1.0f;      // Kor Pelerini 0.7
    bool dash_singe = false;              // Kor Pelerini
    float singe_damage = 1.0f;
    std::int32_t singe_stun_steps = 48;
    float poise_mult = 1.0f;              // Agir Cekic Carki 1.45
    float spark_mult = 1.0f;              // Kivilcim Miknatisi 1.4
    float draw_radius = 0.0f;             // Kivilcim Miknatisi 3.0 (0: unchanged)
    float lokum_radius = 0.0f;            // Kivilcim Miknatisi 14.0 (0: unchanged)
    bool last_breath = false;             // Son Nefes Cani
    std::int32_t last_breath_flames = 2;
    float last_breath_mult = 1.45f;
};

// Every word of the forge's page. Patterns: {sparks} {cores} {fragments} {per_core} {n} {max} {price} {need} {have}
// {chapter} are replaced (gear_format).
struct GearTexts {
    Bilingual title;          // "Atolye" / "The Forge"
    Bilingual wallet;         // "{sparks} kivilcim · {cores} cekirdek · {fragments}/{per_core} parca"
    Bilingual level;          // "Sv. {n} / {max}"
    Bilingual price_sparks;   // "{price} kivilcim"
    Bilingual price_both;     // "{price} kivilcim + {cores} cekirdek"
    Bilingual max_level;      // the price column at the last level
    Bilingual worn;           // a charm's state
    Bilingual owned;
    Bilingual found_in;       // "{chapter}. bolumde bulunur"
    Bilingual slots;          // "Yuvalar {n} / {max}"
    Bilingual close;          // the last line: close
    Bilingual help;           // "W/S sec · Enter al ya da tak · Esc kapat"
    // the one-line reasons a purchase or a change cannot be made
    Bilingual why_max_level;
    Bilingual why_need_sparks;   // "Kivilcim yetmiyor: {need} gerekli, {have} var"
    Bilingual why_need_cores;    // "Zemberek cekirdegi gerekli: {need} gerekli, {have} var"
    Bilingual why_found_only;    // "Bu tilsim satilmaz: {chapter}. bolumde bulunur"
    Bilingual why_slots_full;    // "Uc yuva da dolu: once birini cikar"
    Bilingual why_not_owned;
};

struct GearTuning {
    std::int32_t version = 1;
    std::int32_t fragments_per_core = 3;  // 8.1: three fragments make a core
    std::int32_t charm_slots = 3;         // 8.3 (at most combat_max_slots)
    std::array<StaffLevel, staff_levels> staff = {};
    std::array<VesselLevel, vessel_levels> vessel = {};
    std::array<ShellLevel, shell_levels> shell = {};
    std::array<Bilingual, upgrade_line_count> line_name = {};
    std::array<Bilingual, upgrade_line_count> line_sentence = {};
    std::array<CharmDef, charm_count> charms = {};
    GearTexts texts;
    std::uint64_t source_hash = 0;
};

// The compiled defaults (every number and word of gear.json).
GearTuning gear_defaults();
// Parses gear.json: starts from the defaults; a missing key warns; an unknown key, a wrong type or a value out of range
// is an error and nothing is applied.
bool parse_gear(std::string_view text, GearTuning& out, CombatReport& report, std::string_view file_name = "gear.json");

// =============================================================================================
// What she owns (kept between sittings)
// =============================================================================================

struct Wallet {
    std::int32_t sparks = 0;              // Gunes Kivilcimi
    std::int32_t cores = 0;               // Zemberek Cekirdegi
    std::int32_t fragments = 0;           // 0 .. fragments_per_core - 1 (whole cores are counted in cores)
};

// Per chapter (1 .. 5; index chapter - 1).
struct ChapterGear {
    std::string checkpoint;               // the id of the last lamp she lit there ("" none)
    bool keeper_beaten = false;
    bool guardian_beaten = false;
    std::vector<std::string> niches;      // hidden niches found (their ids)
};

struct Gear {
    Wallet wallet;
    std::array<std::int32_t, upgrade_line_count> levels = {1, 1, 1};   // staff 1 - 5, vessel 1 - 4, shell 1 - 4
    std::uint32_t charms_owned = 0;       // bits of CharmId
    std::array<std::int32_t, combat_max_slots> worn = {-1, -1, -1};    // CharmId per slot, -1 empty
    std::uint32_t abilities = 0;          // bits of AbilityId
    std::array<ChapterGear, combat_chapters> chapters = {};
};

// The fight's numbers from what she owns and wears.
CombatMods gear_mods(const Gear& g, const GearTuning& t);
// Lokum's shell from its level (and the magnet's gather radius).
ShellStats gear_shell(const Gear& g, const GearTuning& t);

// Loot (8.1): sparks added; fragments added and every fragments_per_core of them become a core.
void gear_add_loot(Gear& g, const GearTuning& t, std::int32_t sparks, std::int32_t cores, std::int32_t fragments);

// Why something cannot be had or changed now (None: it can).
enum class GearRefusal : std::uint8_t {
    None,
    MaxLevel,      // the line is at its last level
    NeedSparks,    // not enough sparks
    NeedCores,     // not enough mainspring cores
    FoundOnly,     // a charm that is not sold (found in a chapter)
    Owned,         // a charm already owned (buying again)
    NotOwned,      // wearing a charm she does not own
    SlotsFull,     // three charms worn already
};

GearRefusal gear_upgrade_refusal(const Gear& g, const GearTuning& t, UpgradeLine line);
bool gear_buy_upgrade(Gear& g, const GearTuning& t, UpgradeLine line, GearRefusal* why = nullptr);
GearRefusal gear_charm_refusal(const Gear& g, const GearTuning& t, CharmId c);   // buying it
bool gear_buy_charm(Gear& g, const GearTuning& t, CharmId c, GearRefusal* why = nullptr);
// A found charm (the chapter's niche or a guardian's room): owned from now on. False when it was owned already.
bool gear_find_charm(Gear& g, CharmId c);
bool gear_owns(const Gear& g, CharmId c);
bool gear_wears(const Gear& g, CharmId c);
// Wear into the first empty slot / take off. Taking off needs no reason; wearing may be refused (NotOwned, SlotsFull).
bool gear_wear_charm(Gear& g, const GearTuning& t, CharmId c, GearRefusal* why = nullptr);
bool gear_take_off_charm(Gear& g, CharmId c);
// 10: an ability for good (the Memory Bell).
void gear_grant_ability(Gear& g, AbilityId a);
bool gear_has_ability(const Gear& g, AbilityId a);
// 8.4 progress (chapter 1 .. 5; out of range: ignored).
void gear_set_checkpoint(Gear& g, std::int32_t chapter, std::string_view lamp_id);
void gear_mark_keeper(Gear& g, std::int32_t chapter);
void gear_mark_guardian(Gear& g, std::int32_t chapter);
bool gear_mark_niche(Gear& g, std::int32_t chapter, std::string_view niche_id);   // false: found before

// =============================================================================================
// The forge's page (8.2): a text model the shell draws as a two-language panel
// =============================================================================================

enum class ForgeLanguage : std::uint8_t { TurkishFirst, English };   // "TR · EN" on each line, or English only
enum class ForgePlace : std::uint8_t { Townsperson, Lamp, Book };    // E at a townsperson, U at a lit lamp, Tab's page
enum class ForgeRowKind : std::uint8_t { Upgrade, Charm, Close };
enum class ForgeKey : std::uint8_t { None, Up, Down, Confirm, Close };    // W / S or arrows; Enter or left click; Esc or right click
enum class ForgeAction : std::uint8_t { None, Moved, Bought, Wore, TookOff, Refused, Closed };

struct ForgeRow {
    ForgeRowKind kind = ForgeRowKind::Upgrade;
    std::int32_t index = 0;               // UpgradeLine or CharmId
    std::string name;                     // in the page's language(s)
    std::string sentence;                 // one sentence
    std::string level;                    // "Sv. 2 / 5" (upgrades); "" for charms
    std::string price;                    // "140 kivilcim + 1 cekirdek", "" when nothing is to pay
    std::string state;                    // charms: "takili" / "sende" / "2. bolumde bulunur"
    bool can_act = false;                 // Enter would do something now
    GearRefusal refusal = GearRefusal::None;
    std::string reason;                   // the one line saying what is missing ("" when can_act)
};

struct ForgePage {
    bool open = false;
    ForgePlace place = ForgePlace::Townsperson;
    ForgeLanguage language = ForgeLanguage::TurkishFirst;
    std::int32_t selected = 0;            // row index
    std::vector<ForgeRow> rows;           // the three upgrades, the six charms, close
    std::string title;
    std::string wallet;                   // the wallet line
    std::string slots;                    // the worn charms line
    std::string reason;                   // the selected row's reason ("" when it can act)
    std::string help;                     // the keys line
};

void forge_open(ForgePage& page, const Gear& g, const GearTuning& t, ForgePlace place, ForgeLanguage language);
// Rebuilds the rows and lines from the gear (after a change made elsewhere); keeps the selection.
void forge_refresh(ForgePage& page, const Gear& g, const GearTuning& t);
// One key: Up / Down move (wrapping), Confirm buys an upgrade, buys a charm, wears or takes it off, or closes on the
// Close row; Close closes. Returns what happened (Refused: the page's reason line says why).
ForgeAction forge_key(ForgePage& page, Gear& g, const GearTuning& t, ForgeKey key);
// A bilingual text in the page's language ("TR · EN" with a middle dot, or "EN").
std::string gear_text(const Bilingual& b, ForgeLanguage language);
// Replaces "{name}" in pattern by value, for each pair (the patterns of GearTexts).
std::string gear_format(std::string_view pattern, const std::vector<std::pair<std::string_view, std::string>>& values);
std::string_view gear_refusal_name(GearRefusal r);
std::string_view upgrade_line_key(UpgradeLine l);   // "staff", "vessel", "shell"

// =============================================================================================
// Kept between sittings (8.4): the "gear" section of Saved/SunturnProgress.json
// =============================================================================================

// {"wallet": {"sparks", "cores", "fragments"}, "levels": {"staff", "vessel", "shell"}, "charms": ["key" ...],
//  "worn": ["key" | null x 3], "abilities": ["key" ...], "chapters": [{"checkpoint", "keeper", "guardian",
//  "niches": [...]} x 5]}
json::Value gear_to_json(const Gear& g);
// Tolerant: always fills `out` (defaults for what is missing or broken; unknown keys ignored; levels clamped; a charm
// worn but not owned is taken off). Returns false and appends warnings when something had to be defaulted.
bool gear_from_json(const json::Value& v, Gear& out, std::vector<std::string>& warnings);
// The whole progress file's text: its "gear" member read with gear_from_json. A missing or broken file (or no "gear")
// is a fresh start: returns false and appends exactly one log line saying so.
bool gear_from_progress_text(std::string_view text, Gear& out, std::vector<std::string>& log);
// The progress file's text with "gear" set to the gear and every other member kept as it was (a missing or broken old
// text: just {"gear": ...}). Pretty JSON, '.' decimals, UTF-8.
std::string gear_progress_text(std::string_view old_text, const Gear& g);

std::uint64_t gear_digest(const Gear& g);

}  // namespace st
