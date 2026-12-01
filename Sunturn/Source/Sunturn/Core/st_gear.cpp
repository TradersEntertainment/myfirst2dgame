// st_gear.cpp - the wallet, the forge, the charms and the progress kept between sittings (see st_gear.h).
// STUB (ARCH): the architecture pass wrote gear_defaults() (generated from the same table as gear.json: every number and
// word), gear_mods / gear_shell (the gear -> fight contract), the names and the digest; builder 3 implements the parser,
// the loot, the purchases and charms, the forge's page, the save text, and deletes this marker.
#include "st_gear.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_combat_types.h"
#include "st_json.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

// Named namespace (not anonymous): Unreal may compile core files in one unity blob.
namespace gear_detail {

Bilingual bi(std::string_view tr, std::string_view en) {
    Bilingual b;
    b.tr = std::string(tr);
    b.en = std::string(en);
    return b;
}

Price price(std::int32_t sparks, std::int32_t cores) {
    Price p;
    p.sparks = sparks;
    p.cores = cores;
    return p;
}

StaffLevel staff_level(float damage, float reach, std::string_view flame, std::int32_t sparks, std::int32_t cores) {
    StaffLevel l;
    l.damage = damage;
    l.reach = reach;
    l.flame = std::string(flame);
    l.price = price(sparks, cores);
    return l;
}

VesselLevel vessel_level(std::int32_t flames, std::int32_t focus_steps, std::int32_t sparks, std::int32_t cores) {
    VesselLevel l;
    l.flames = flames;
    l.focus_steps = focus_steps;
    l.price = price(sparks, cores);
    return l;
}

ShellLevel shell_level(float damage, float poise, std::int32_t cooldown_steps, std::int32_t shield_steps, std::int32_t sparks,
                       std::int32_t cores) {
    ShellLevel l;
    l.damage = damage;
    l.poise = poise;
    l.cooldown_steps = cooldown_steps;
    l.shield_steps = shield_steps;
    l.price = price(sparks, cores);
    return l;
}

std::int32_t clamp_level(std::int32_t level, std::int32_t levels) { return clamp_of(level, 1, levels); }

}  // namespace gear_detail

// =============================================================================================
// Defaults (generated from the table that wrote gear.json: keep them equal)
// =============================================================================================

GearTuning gear_defaults() {
    using gear_detail::bi;
    GearTuning t;
    t.fragments_per_core = 3;
    t.charm_slots = 3;
    t.staff[0] = gear_detail::staff_level(1.0f, 0.0f, "copper", 0, 0);
    t.staff[1] = gear_detail::staff_level(1.4f, 0.15f, "amber", 60, 0);
    t.staff[2] = gear_detail::staff_level(1.9f, 0.3f, "gold", 140, 1);
    t.staff[3] = gear_detail::staff_level(2.5f, 0.45f, "pale_gold", 260, 1);
    t.staff[4] = gear_detail::staff_level(3.2f, 0.6f, "sun_white", 420, 2);
    t.vessel[0] = gear_detail::vessel_level(5, 102, 0, 0);
    t.vessel[1] = gear_detail::vessel_level(6, 94, 80, 0);
    t.vessel[2] = gear_detail::vessel_level(7, 84, 160, 1);
    t.vessel[3] = gear_detail::vessel_level(8, 72, 300, 1);
    t.shell[0] = gear_detail::shell_level(2.0f, 3.0f, 336, 3000, 0, 0);
    t.shell[1] = gear_detail::shell_level(3.0f, 4.0f, 276, 2640, 70, 0);
    t.shell[2] = gear_detail::shell_level(4.0f, 5.0f, 228, 2280, 150, 1);
    t.shell[3] = gear_detail::shell_level(5.0f, 6.0f, 180, 1920, 260, 1);
    t.line_name[0] = bi("Saat Asas\xC4\xB1", "The Clock Staff");
    t.line_sentence[0] = bi("Asan\xC4\xB1n vuru\xC5\x9Fu a\xC4\x9F\xC4\xB1rla\xC5\x9F\xC4\xB1r, erimi uzar, alevi alt\xC4\xB1na d\xC3\xB6ner.", "Her strikes hit harder and reach farther; the staff's flame turns to gold.");
    t.line_name[1] = bi("Alev Kab\xC4\xB1", "The Flame Vessel");
    t.line_sentence[1] = bi("Kaba bir alev daha s\xC4\xB1\xC4\x9F" "ar; odaklan\xC4\xB1nca daha \xC3\xA7" "abuk tutu\xC5\x9Fur.", "The vessel holds one more flame, and focus kindles it sooner.");
    t.line_name[2] = bi("Lokum'un Pirin\xC3\xA7 Kabu\xC4\x9Fu", "Lokum's Brass Shell");
    t.line_sentence[2] = bi("Kabuk daha sert \xC3\xA7" "arpar, daha \xC3\xA7" "abuk d\xC3\xB6ner; alt\xC4\xB1n kabuk daha s\xC4\xB1k a\xC3\xA7\xC4\xB1l\xC4\xB1r.", "The shell strikes harder and comes back sooner; the golden shell returns more often.");
    {
        CharmDef& c = t.charms[0];
        c.id = CharmId::QuickMainspring;
        c.name = bi("H\xC4\xB1zl\xC4\xB1 Zemberek", "Quick Mainspring");
        c.line = bi("Vuru\xC5\x9Flar d\xC3\xB6rtte bir h\xC4\xB1zlan\xC4\xB1r, seri vuru\xC5\x9Fun penceresi geni\xC5\x9Fler.", "Strikes come a quarter faster and the combo's window widens.");
        c.source = CharmSource::Bought;
        c.price = 120;
        c.strike_speed = 0.75f;
        c.combo_window_add = 6;
    }
    {
        CharmDef& c = t.charms[1];
        c.id = CharmId::MirrorGear;
        c.name = bi("Ayna Di\xC5\x9Flisi", "Mirror Gear");
        c.line = bi("Kar\xC5\x9F\xC4\xB1lama penceresi uzar; kar\xC5\x9F\xC4\xB1lama iki kat enerji verir, ard\xC4\xB1ndan gelen vuru\xC5\x9F \xC3\xA7ift keser.", "The parry window grows; a parry gives twice the energy and the next hit strikes double.");
        c.source = CharmSource::Found;
        c.found_in = 2;
        c.parry_window_add = 4;
        c.parry_energy_mult = 2.0f;
        c.parry_crit = true;
        c.crit_mult = 2.0f;
    }
    {
        CharmDef& c = t.charms[2];
        c.id = CharmId::EmberCloak;
        c.name = bi("Kor Pelerini", "Ember Cloak");
        c.line = bi("At\xC4\xB1lma daha \xC3\xA7" "abuk d\xC3\xB6ner; i\xC3\xA7inden ge\xC3\xA7ti\xC4\x9Fin d\xC3\xBC\xC5\x9Fman\xC4\xB1 yakar.", "The dash comes back sooner and singes the foes it passes through.");
        c.source = CharmSource::Bought;
        c.price = 150;
        c.dash_cooldown_mult = 0.7f;
        c.dash_singe = true;
        c.singe_damage = 1.0f;
        c.singe_stun_steps = 48;
    }
    {
        CharmDef& c = t.charms[3];
        c.id = CharmId::HeavyHammer;
        c.name = bi("A\xC4\x9F\xC4\xB1r \xC3\x87" "eki\xC3\xA7 \xC3\x87" "ark\xC4\xB1", "Heavy Hammer Gear");
        c.line = bi("Bek\xC3\xA7ilerin dengesini daha \xC3\xA7" "abuk k\xC4\xB1rars\xC4\xB1n.", "You break the keepers' poise sooner.");
        c.source = CharmSource::Found;
        c.found_in = 3;
        c.poise_mult = 1.45f;
    }
    {
        CharmDef& c = t.charms[4];
        c.id = CharmId::SparkMagnet;
        c.name = bi("K\xC4\xB1v\xC4\xB1lc\xC4\xB1m M\xC4\xB1knat\xC4\xB1s\xC4\xB1", "Spark Magnet");
        c.line = bi("Daha \xC3\xA7ok k\xC4\xB1v\xC4\xB1lc\xC4\xB1m d\xC3\xBC\xC5\x9F" "er; sen ve Lokum onlar\xC4\xB1 uzaktan \xC3\xA7" "ekersiniz.", "More sparks fall, and you and Lokum draw them from farther away.");
        c.source = CharmSource::Bought;
        c.price = 90;
        c.spark_mult = 1.4f;
        c.draw_radius = 3.0f;
        c.lokum_radius = 14.0f;
    }
    {
        CharmDef& c = t.charms[5];
        c.id = CharmId::LastBreathBell;
        c.name = bi("Son Nefes \xC3\x87" "an\xC4\xB1", "Last Breath Bell");
        c.line = bi("Bir ya da iki alevin kal\xC4\xB1nca vuru\xC5\x9Flar\xC4\xB1n a\xC4\x9F\xC4\xB1rla\xC5\x9F\xC4\xB1r, alt\xC4\xB1n bir hale yanar.", "With one or two flames left your strikes grow heavier and a gold aura burns.");
        c.source = CharmSource::Found;
        c.found_in = 4;
        c.last_breath = true;
        c.last_breath_flames = 2;
        c.last_breath_mult = 1.45f;
    }
    t.texts.title = bi("At\xC3\xB6lye", "The Forge");
    t.texts.wallet = bi("{sparks} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m \xC2\xB7 {cores} \xC3\xA7" "ekirdek \xC2\xB7 {fragments}/{per_core} par\xC3\xA7" "a", "{sparks} sparks \xC2\xB7 {cores} cores \xC2\xB7 {fragments}/{per_core} fragments");
    t.texts.level = bi("Sv. {n} / {max}", "Lv. {n} / {max}");
    t.texts.price_sparks = bi("{price} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m", "{price} sparks");
    t.texts.price_both = bi("{price} k\xC4\xB1v\xC4\xB1lc\xC4\xB1m + {cores} \xC3\xA7" "ekirdek", "{price} sparks + {cores} cores");
    t.texts.max_level = bi("En y\xC3\xBCksek seviye", "Highest level");
    t.texts.worn = bi("Tak\xC4\xB1l\xC4\xB1", "Worn");
    t.texts.owned = bi("Sende", "Owned");
    t.texts.found_in = bi("{chapter}. b\xC3\xB6l\xC3\xBCmde bulunur", "Found in chapter {chapter}");
    t.texts.slots = bi("Yuvalar {n} / {max}", "Slots {n} / {max}");
    t.texts.close = bi("Kapat", "Close");
    t.texts.help = bi("W/S se\xC3\xA7 \xC2\xB7 Enter al ya da tak \xC2\xB7 Esc kapat", "W/S choose \xC2\xB7 Enter buy or wear \xC2\xB7 Esc close");
    t.texts.why_max_level = bi("Bu zaten en y\xC3\xBCksek seviye.", "This is already the highest level.");
    t.texts.why_need_sparks = bi("K\xC4\xB1v\xC4\xB1lc\xC4\xB1m yetmiyor: {need} gerekli, {have} var.", "Not enough sparks: {need} needed, {have} owned.");
    t.texts.why_need_cores = bi("Zemberek \xC3\xA7" "ekirde\xC4\x9Fi yetmiyor: {need} gerekli, {have} var.", "Not enough mainspring cores: {need} needed, {have} owned.");
    t.texts.why_found_only = bi("Bu t\xC4\xB1ls\xC4\xB1m sat\xC4\xB1lmaz: {chapter}. b\xC3\xB6l\xC3\xBCmde bulunur.", "This charm is not sold: it is found in chapter {chapter}.");
    t.texts.why_slots_full = bi("\xC3\x9C\xC3\xA7 yuva da dolu: \xC3\xB6nce birini \xC3\xA7\xC4\xB1kar.", "All three slots are full: take one off first.");
    t.texts.why_not_owned = bi("Bu t\xC4\xB1ls\xC4\xB1m sende de\xC4\x9Fil.", "You do not own this charm.");
    return t;
}

bool parse_gear(std::string_view text, GearTuning& out, CombatReport& report, std::string_view file_name) {
    report.errors.clear();
    report.warnings.clear();
    json::Value root;
    json::ParseError perr;
    if (!json::parse(text, root, perr)) {
        report.errors.push_back(perr.format(file_name));
        return false;
    }
    report.warnings.push_back(cat({file_name, ": not read yet (st_gear STUB, builder 3): compiled defaults used"}));
    out = gear_defaults();   // the contract: the defaults, then the file (the stub stops at the defaults)
    return true;
}

// =============================================================================================
// Gear -> the fight (implemented: the contract with st_combat and st_lokum)
// =============================================================================================

CombatMods gear_mods(const Gear& g, const GearTuning& t) {
    CombatMods m;
    const std::int32_t sl = gear_detail::clamp_level(g.levels[0], staff_levels);
    const std::int32_t vl = gear_detail::clamp_level(g.levels[1], vessel_levels);
    const StaffLevel& staff = t.staff[static_cast<std::size_t>(sl - 1)];
    const VesselLevel& vessel = t.vessel[static_cast<std::size_t>(vl - 1)];
    m.staff_level = sl;
    m.staff_damage = staff.damage;
    m.reach_add = staff.reach;
    m.vessel_level = vl;
    m.max_flames = vessel.flames;
    m.focus_steps = vessel.focus_steps;
    m.abilities = g.abilities;
    for (std::size_t slot = 0; slot < g.worn.size(); ++slot) {
        const std::int32_t c = g.worn[slot];
        if (c < 0 || static_cast<std::size_t>(c) >= charm_count) continue;
        if (static_cast<std::int32_t>(slot) >= t.charm_slots) continue;
        const CharmDef& d = t.charms[static_cast<std::size_t>(c)];
        m.charms |= charm_bit(static_cast<CharmId>(c));
        m.strike_speed *= d.strike_speed;
        m.combo_window_add += d.combo_window_add;
        m.parry_window_add += d.parry_window_add;
        m.parry_energy_mult *= d.parry_energy_mult;
        if (d.parry_crit) {
            m.parry_crit = true;
            m.crit_mult = d.crit_mult;
        }
        m.dash_cooldown_mult *= d.dash_cooldown_mult;
        if (d.dash_singe) {
            m.dash_singe = true;
            m.singe_damage = d.singe_damage;
            m.singe_stun_steps = d.singe_stun_steps;
        }
        m.poise_mult *= d.poise_mult;
        m.spark_mult *= d.spark_mult;
        if (d.draw_radius > 0.0f) m.draw_radius = max_of(m.draw_radius, d.draw_radius);
        if (d.lokum_radius > 0.0f) m.lokum_gather_radius = max_of(m.lokum_gather_radius, d.lokum_radius);
        if (d.last_breath) {
            m.last_breath = true;
            m.last_breath_flames = d.last_breath_flames;
            m.last_breath_mult = d.last_breath_mult;
        }
    }
    return m;
}

ShellStats gear_shell(const Gear& g, const GearTuning& t) {
    ShellStats s;
    const std::int32_t level = gear_detail::clamp_level(g.levels[2], shell_levels);
    const ShellLevel& l = t.shell[static_cast<std::size_t>(level - 1)];
    s.level = level;
    s.damage = l.damage;
    s.poise = l.poise;
    s.cooldown_steps = l.cooldown_steps;
    s.shield_steps = l.shield_steps;
    s.gather_radius = gear_mods(g, t).lokum_gather_radius;
    return s;
}

// =============================================================================================
// Loot, purchases, charms, progress (STUB: builder 3)
// =============================================================================================

void gear_add_loot(Gear& g, const GearTuning& t, std::int32_t sparks, std::int32_t cores, std::int32_t fragments) {
    (void)g;
    (void)t;
    (void)sparks;
    (void)cores;
    (void)fragments;
}

GearRefusal gear_upgrade_refusal(const Gear& g, const GearTuning& t, UpgradeLine line) {
    (void)g;
    (void)t;
    (void)line;
    return GearRefusal::MaxLevel;
}

bool gear_buy_upgrade(Gear& g, const GearTuning& t, UpgradeLine line, GearRefusal* why) {
    (void)g;
    (void)t;
    (void)line;
    if (why != nullptr) *why = GearRefusal::MaxLevel;
    return false;
}

GearRefusal gear_charm_refusal(const Gear& g, const GearTuning& t, CharmId c) {
    (void)g;
    (void)t;
    (void)c;
    return GearRefusal::FoundOnly;
}

bool gear_buy_charm(Gear& g, const GearTuning& t, CharmId c, GearRefusal* why) {
    (void)g;
    (void)t;
    (void)c;
    if (why != nullptr) *why = GearRefusal::FoundOnly;
    return false;
}

bool gear_owns(const Gear& g, CharmId c) { return (g.charms_owned & charm_bit(c)) != 0u; }

bool gear_wears(const Gear& g, CharmId c) {
    for (const std::int32_t w : g.worn) {
        if (w == static_cast<std::int32_t>(c)) return true;
    }
    return false;
}

bool gear_find_charm(Gear& g, CharmId c) {
    (void)g;
    (void)c;
    return false;
}

bool gear_wear_charm(Gear& g, const GearTuning& t, CharmId c, GearRefusal* why) {
    (void)g;
    (void)t;
    (void)c;
    if (why != nullptr) *why = GearRefusal::NotOwned;
    return false;
}

bool gear_take_off_charm(Gear& g, CharmId c) {
    (void)g;
    (void)c;
    return false;
}

void gear_grant_ability(Gear& g, AbilityId a) { g.abilities |= ability_bit(a); }

bool gear_has_ability(const Gear& g, AbilityId a) { return (g.abilities & ability_bit(a)) != 0u; }

void gear_set_checkpoint(Gear& g, std::int32_t chapter, std::string_view lamp_id) {
    (void)g;
    (void)chapter;
    (void)lamp_id;
}

void gear_mark_keeper(Gear& g, std::int32_t chapter) {
    (void)g;
    (void)chapter;
}

void gear_mark_guardian(Gear& g, std::int32_t chapter) {
    (void)g;
    (void)chapter;
}

bool gear_mark_niche(Gear& g, std::int32_t chapter, std::string_view niche_id) {
    (void)g;
    (void)chapter;
    (void)niche_id;
    return false;
}

// =============================================================================================
// The forge's page (STUB: builder 3)
// =============================================================================================

void forge_open(ForgePage& page, const Gear& g, const GearTuning& t, ForgePlace place, ForgeLanguage language) {
    (void)g;
    page = ForgePage{};
    page.open = true;
    page.place = place;
    page.language = language;
    page.title = gear_text(t.texts.title, language);
}

void forge_refresh(ForgePage& page, const Gear& g, const GearTuning& t) {
    (void)page;
    (void)g;
    (void)t;
}

ForgeAction forge_key(ForgePage& page, Gear& g, const GearTuning& t, ForgeKey key) {
    (void)g;
    (void)t;
    if (key == ForgeKey::Close) {
        page.open = false;
        return ForgeAction::Closed;
    }
    return ForgeAction::None;
}

std::string gear_text(const Bilingual& b, ForgeLanguage language) {
    if (language == ForgeLanguage::English) return b.en;
    return cat({b.tr, " \xC2\xB7 ", b.en});
}

std::string gear_format(std::string_view pattern, const std::vector<std::pair<std::string_view, std::string>>& values) {
    std::string out(pattern);
    for (const std::pair<std::string_view, std::string>& v : values) {
        replace_all(out, cat({"{", v.first, "}"}), v.second);
    }
    return out;
}

std::string_view gear_refusal_name(GearRefusal r) {
    switch (r) {
        case GearRefusal::None: return "none";
        case GearRefusal::MaxLevel: return "max_level";
        case GearRefusal::NeedSparks: return "need_sparks";
        case GearRefusal::NeedCores: return "need_cores";
        case GearRefusal::FoundOnly: return "found_only";
        case GearRefusal::Owned: return "owned";
        case GearRefusal::NotOwned: return "not_owned";
        case GearRefusal::SlotsFull: return "slots_full";
    }
    return "?";
}

std::string_view upgrade_line_key(UpgradeLine l) {
    switch (l) {
        case UpgradeLine::Staff: return "staff";
        case UpgradeLine::Vessel: return "vessel";
        case UpgradeLine::Shell: return "shell";
        case UpgradeLine::Count: break;
    }
    return "?";
}

// =============================================================================================
// Kept between sittings (STUB: builder 3)
// =============================================================================================

json::Value gear_to_json(const Gear& g) {
    (void)g;
    return json::Value::object();
}

bool gear_from_json(const json::Value& v, Gear& out, std::vector<std::string>& warnings) {
    (void)v;
    out = Gear{};
    warnings.push_back("gear: not read yet (st_gear STUB, builder 3): a fresh start");
    return false;
}

bool gear_from_progress_text(std::string_view text, Gear& out, std::vector<std::string>& log) {
    (void)text;
    out = Gear{};
    log.push_back("SunturnProgress.json: gear not read yet (st_gear STUB, builder 3): a fresh start");
    return false;
}

std::string gear_progress_text(std::string_view old_text, const Gear& g) {
    (void)g;
    return std::string(old_text);
}

std::uint64_t gear_digest(const Gear& g) {
    CombatHash h;
    h.i32(g.wallet.sparks);
    h.i32(g.wallet.cores);
    h.i32(g.wallet.fragments);
    for (const std::int32_t l : g.levels) h.i32(l);
    h.u32(g.charms_owned);
    for (const std::int32_t w : g.worn) h.i32(w);
    h.u32(g.abilities);
    for (const ChapterGear& c : g.chapters) {
        h.u32(static_cast<std::uint32_t>(c.checkpoint.size()));
        for (const char ch : c.checkpoint) h.byte(static_cast<std::uint8_t>(ch));
        h.flag(c.keeper_beaten);
        h.flag(c.guardian_beaten);
        h.u32(static_cast<std::uint32_t>(c.niches.size()));
        for (const std::string& n : c.niches) {
            h.u32(static_cast<std::uint32_t>(n.size()));
            for (const char ch : n) h.byte(static_cast<std::uint8_t>(ch));
        }
    }
    return h.h;
}

}  // namespace st
