// st_ui_preview.cpp - M4 tool: builds every UI widget and screen with the real core Ui (st_ui)
// from hand-made UiInputs and writes one UI draw-list dump per scenario and language
// (DATA_FORMATS 9 "U"), for pipeline/ui/raster.py to rasterise into previews/ui/*.png.
// Native tool only (never compiled inside Unreal): stdio is fine here.
//
//   build/st_ui_preview --data DIR --text pipeline/ui/preview_text.json --out DIR
//                       [--have id,id,...] [--only NAME] [--list]
// --have: the image ids that exist (others are treated as missing: the UI never draws them).
// Exit codes: 0 ok, 1 data problems (dumps still written), 2 usage / IO.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_frame.h"
#include "st_frame_dump.h"
#include "st_json.h"
#include "st_loc.h"
#include "st_math.h"
#include "st_platform.h"
#include "st_str.h"
#include "st_text.h"
#include "st_ui.h"

namespace {

bool read_file(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    char buf[65536];
    out.clear();
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        out.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    return true;
}

bool write_file(const std::string& path, const std::string& text) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr) return false;
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    return std::fclose(f) == 0 && ok;
}

st::Color hex(std::uint32_t rgb) {
    return st::Color{static_cast<float>((rgb >> 16) & 0xFFu) / 255.0f, static_cast<float>((rgb >> 8) & 0xFFu) / 255.0f,
                     static_cast<float>(rgb & 0xFFu) / 255.0f, 1.0f};
}

// MECHANIC R7.1 bands (sRGB).
st::Color band_color(float hour) {
    const float h = st::hour_of(hour);
    if (h >= 23.0f || h < 4.0f) return hex(0x8AFFC8);
    if (h < 5.75f) return hex(0xB4A8F0);
    if (h < 8.5f) return hex(0xFFA8B8);
    if (h < 15.5f) return hex(0xFFF2B0);
    if (h < 19.5f) return hex(0xFFB347);
    if (h < 21.0f) return hex(0x7EA2FF);
    return hex(0xFF5E3A);
}

struct Lens {
    const char* id;
    float hour;
};
constexpr Lens socket_hours[12] = {{"dawn", 6.083f}, {"", 8.0f},  {"", 10.0f},        {"noon", 12.0f}, {"", 14.0f},      {"", 16.0f},
                                   {"", 18.0f},      {"", 19.0f}, {"blue_hour", 20.0f}, {"evening", 22.0f}, {"", 23.0f}, {"midnight", 0.0f}};

std::vector<st::UiLensSocket> sockets(std::initializer_list<const char*> owned) {
    std::vector<st::UiLensSocket> out;
    for (const Lens& l : socket_hours) {
        st::UiLensSocket s;
        s.lens = l.id;
        s.hour = l.hour;
        s.color = band_color(l.hour);
        for (const char* o : owned) {
            if (s.lens == o) s.owned = true;
        }
        out.push_back(s);
    }
    return out;
}

std::int32_t socket_index(std::string_view id) {
    for (std::int32_t i = 0; i < 12; ++i) {
        if (id == socket_hours[i].id) return i;
    }
    return -1;
}

struct Text {
    st::json::Value root;
    std::string page_line(std::string_view chapter, std::string_view lang, std::size_t i) const {
        const st::json::Value* pages = root.find("pages");
        const st::json::Value* p = pages != nullptr ? pages->find(chapter) : nullptr;
        const st::json::Value* arr = p != nullptr ? p->find(lang) : nullptr;
        if (arr == nullptr || !arr->is_array() || i >= arr->size()) return {};
        return std::string(arr->at(i).as_string());
    }
    std::size_t page_size(std::string_view chapter, std::string_view lang) const {
        const st::json::Value* pages = root.find("pages");
        const st::json::Value* p = pages != nullptr ? pages->find(chapter) : nullptr;
        const st::json::Value* arr = p != nullptr ? p->find(lang) : nullptr;
        return arr != nullptr && arr->is_array() ? arr->size() : 0;
    }
    std::string lale(std::string_view chapter, std::string_view lang) const {
        const st::json::Value* pages = root.find("pages");
        const st::json::Value* p = pages != nullptr ? pages->find(chapter) : nullptr;
        const st::json::Value* l = p != nullptr ? p->find("lale") : nullptr;
        const st::json::Value* s = l != nullptr ? l->find(lang) : nullptr;
        return s != nullptr ? std::string(s->as_string()) : std::string();
    }
    std::string heading(std::string_view chapter, std::string_view lang) const {
        const st::json::Value* h = root.find("headings");
        const st::json::Value* c = h != nullptr ? h->find(chapter) : nullptr;
        const st::json::Value* s = c != nullptr ? c->find(lang) : nullptr;
        return s != nullptr ? std::string(s->as_string()) : std::string();
    }
};

struct Ctx {
    st::Loc loc;
    st::TextMeasurer measurer;
    Text text;
    std::vector<std::string> have;
    std::string lang;
};

std::string_view L(const Ctx& c, std::string_view key) { return c.loc.get(key); }

// ---- scenarios: each fills a UiInput (and may open a menu) ----

struct Scenario {
    const char* name;
    std::function<void(Ctx&, st::UiInput&, st::Ui&)> fill;
    float settle = 1.0f;  // seconds of updates before the dump (fades settle)
};

void place_card(Ctx& c, st::UiInput& in, std::string_view numeral, std::string_view place_tr, std::string_view place_en,
                std::string_view name_tr, std::string_view name_en, float hour) {
    in.title_t = 2.2f;
    in.title_numeral = std::string(numeral);
    in.title_place = std::string(c.lang == "tr" ? place_tr : place_en);
    in.title_name = std::string(c.lang == "tr" ? name_tr : name_en);
    st::format_clock(hour, c.lang, in.title_hour);
}

void astrolabe_base(st::UiInput& in, float lo, float hi, float sky, std::initializer_list<const char*> owned) {
    in.astrolabe.blend = 1.0f;
    in.astrolabe.arc_lo = lo;
    in.astrolabe.arc_hi = hi;
    in.astrolabe.sky_t = sky;
    const float h = st::hour_of(sky);
    in.astrolabe.sun_up = h >= 6.0f && h <= 18.5f;
    in.astrolabe.sockets = sockets(owned);
}

void lokum_flame(st::UiInput& in, bool lit, float hour) {
    in.astrolabe.lokum_flame_lit = lit;
    in.astrolabe.lokum_flame_hour = hour;
    in.astrolabe.lokum_flame_color = band_color(hour);
}

void notebook_page(Ctx& c, st::UiInput& in, std::string_view chapter, std::string_view voice, float ink_lines, bool lale) {
    st::UiNotebook& n = in.notebook;
    n.visible = true;
    n.alpha = 1.0f;
    n.page_id = std::string(chapter);
    n.lale_hand = lale;
    const std::string_view text_lang = c.lang;
    const bool subs = voice != text_lang;
    if (lale) {
        st::UiNotebookLine l;
        l.text = c.text.lale(chapter, voice);
        l.ink = st::clamp01(ink_lines);
        if (subs) {
            l.subtitle = c.text.lale(chapter, text_lang);
            l.subtitle_alpha = 1.0f;
        }
        n.lines.push_back(l);
        n.can_close = ink_lines >= 1.0f;
        return;
    }
    n.heading = c.text.heading(chapter, voice);
    if (chapter == "P") n.sketch = "sketch_sat_doorstep";
    if (chapter == "I") n.sketch = "sketch_kap_field";
    const std::size_t count = c.text.page_size(chapter, voice);
    for (std::size_t i = 0; i < count; ++i) {
        const float k = ink_lines - static_cast<float>(i);
        st::UiNotebookLine l;
        l.text = c.text.page_line(chapter, voice, i);
        l.ink = st::clamp01(k);
        if (subs) {
            l.subtitle = c.text.page_line(chapter, text_lang, i);
            l.subtitle_alpha = st::clamp01(k * 2.5f);
        }
        n.lines.push_back(l);
    }
    n.can_close = ink_lines >= static_cast<float>(count);
}

void journal_data(Ctx& c, st::UiInput& in) {
    struct Ch {
        const char* id;
        const char* numeral;
        const char* place_tr;
        const char* place_en;
        float hour;
        bool playable;
        int state;  // 2 completed, 1 current, 0 ahead
        const char* lens;
    };
    const Ch chs[] = {
        {"prologue", "P", "Saatli", "Saatli", 5.283f, true, 2, ""},
        {"kapadokya", "I", "Kapadokya", "Cappadocia", 6.083f, true, 2, "dawn"},
        {"isfahan", "II", "İsfahan", "Isfahan", 8.0f, false, 0, ""},
        {"jaipur", "III", "Jaipur", "Jaipur", 10.0f, false, 0, ""},
        {"nil", "IV", "Nil", "The Nile", 12.0f, true, 1, ""},
        {"ada", "V", "Ada", "The Island", 14.0f, false, 0, ""},
        {"turkana", "VI", "Turkana", "Turkana", 16.0f, false, 0, ""},
        {"and", "VII", "And Dağları", "The Andes", 18.0f, false, 0, ""},
        {"yukatan", "VIII", "Yukatan", "Yucatán", 19.0f, false, 0, ""},
        {"prag", "IX", "Prag", "Prague", 20.0f, true, 0, ""},
        {"japonya", "X", "Japonya", "Japan", 22.0f, true, 0, ""},
        {"okyanus", "XI", "Okyanus", "The Ocean", 23.0f, false, 0, ""},
        {"kuzey", "XII", "Kuzey", "The North", 0.0f, true, 0, ""},
        {"finale", "F", "Saatli", "Saatli", 5.283f, true, 0, ""},
    };
    for (const Ch& ch : chs) {
        st::UiJournalChapter j;
        j.id = ch.id;
        j.numeral = ch.numeral;
        j.place = c.lang == "tr" ? ch.place_tr : ch.place_en;
        j.heading = c.text.heading(ch.numeral, c.lang);
        j.hour = ch.hour;
        j.playable = ch.playable;
        j.completed = ch.state == 2;
        j.current = ch.state == 1;
        j.lens = ch.lens;
        if (j.completed) {
            j.line = c.text.lale(ch.numeral, c.lang);
            j.postcard = true;
        }
        if (std::string_view(ch.numeral) == "P") j.sketch = "sketch_sat_doorstep";
        if (std::string_view(ch.numeral) == "I") j.sketch = "sketch_kap_field";
        in.journal_chapters.push_back(j);
    }
    in.astrolabe.sockets = sockets({"dawn"});
    const char* lenses[5] = {"dawn", "noon", "blue_hour", "evening", "midnight"};
    const float hours[5] = {6.083f, 12.0f, 20.0f, 22.0f, 0.0f};
    for (std::size_t i = 0; i < 5; ++i) {
        st::UiLensSocket s;
        s.lens = lenses[i];
        s.hour = hours[i];
        s.color = band_color(hours[i]);
        s.owned = i == 0;
        in.legend.push_back(s);
    }
}

st::UiPromptEntry entry(const Ctx& c, st::UiAction a, std::string_view key, bool hold = false, float progress = 0.0f) {
    st::UiPromptEntry e;
    e.action = a;
    if (!key.empty()) e.label = std::string(L(c, key));
    e.hold = hold;
    e.hold_progress = progress;
    return e;
}

std::vector<Scenario> scenarios() {
    std::vector<Scenario> s;
    s.push_back({"title_kapadokya", [](Ctx& c, st::UiInput& in, st::Ui&) {
                     place_card(c, in, "I", "Kapadokya", "Cappadocia", "Balonların Vadisi", "The Valley of Balloons", 6.083f);
                 }});
    s.push_back({"title_saatli", [](Ctx& c, st::UiInput& in, st::Ui&) {
                     place_card(c, in, "P", "Saatli", "Saatli", "Duran Saat", "The Stopped Clock", 5.283f);
                 }});
    s.push_back({"title_kuzey_fading", [](Ctx& c, st::UiInput& in, st::Ui&) {
                     place_card(c, in, "XII", "Kuzey", "The North", "Kuzey Feneri", "The Northern Light", 0.0f);
                     in.title_t = 0.7f;
                 }});
    s.push_back({"astrolabe_1_prologue", [](Ctx&, st::UiInput& in, st::Ui&) {
                     // P: fixed 05:17, no lenses; Lokum carries grandfather's 18:47 from the lantern
                     astrolabe_base(in, 5.283f, 5.283f, 5.283f, {});
                     in.astrolabe.turn_locked = true;
                     lokum_flame(in, true, 18.783f);
                 }});
    s.push_back({"astrolabe_2_kapadokya_turning", [](Ctx&, st::UiInput& in, st::Ui&) {
                     // I: arc 04:45 - 07:15, the sky turned to 05:30 (still the moon), Lokum kindled at 05:20
                     astrolabe_base(in, 4.75f, 7.25f, 5.55f, {});
                     lokum_flame(in, true, 5.333f);
                     in.astrolabe.show_selector_glyph = false;
                 }});
    s.push_back({"astrolabe_3_kept_flame_far", [](Ctx&, st::UiInput& in, st::Ui&) {
                     // IX: arc 18:30 - 21:30, sky 20:40 (blue), Lokum's flame kept at Dawn 06:05, far round the rim
                     astrolabe_base(in, 18.5f, 21.5f, 20.67f, {"dawn", "noon"});
                     lokum_flame(in, true, 6.083f);
                 }});
    s.push_back({"astrolabe_4_three_lenses_selected", [](Ctx&, st::UiInput& in, st::Ui&) {
                     // X: arc 20:00 - 23:30, sky 21:10, three lenses owned, the selector on Noon
                     astrolabe_base(in, 20.0f, 23.5f, 21.17f, {"dawn", "noon", "blue_hour"});
                     lokum_flame(in, true, 21.17f);
                     in.astrolabe.selected = socket_index("noon");
                     in.astrolabe.show_selector_glyph = true;
                 }});
    s.push_back({"astrolabe_5_flame_out", [](Ctx&, st::UiInput& in, st::Ui&) {
                     // XII: arc 22:30 - 01:30 across midnight, sky 23:40, Lokum's flame out (hollow at its last hour)
                     astrolabe_base(in, 22.5f, 25.5f, 23.67f, {"dawn", "noon", "blue_hour", "evening"});
                     lokum_flame(in, false, 20.0f);
                 }});
    s.push_back({"astrolabe_6_hint_pulse", [](Ctx&, st::UiInput& in, st::Ui& ui) {
                     // IV: arc 10:00 - 14:00, sky 11:40, the needed Dawn socket pulses (L3)
                     astrolabe_base(in, 10.0f, 14.0f, 11.67f, {"dawn"});
                     lokum_flame(in, true, 11.67f);
                     in.astrolabe.sockets[static_cast<std::size_t>(socket_index("dawn"))].pulse = true;
                     (void)ui;
                 },
                 1.25f});
    s.push_back({"astrolabe_7_hint_notch", [](Ctx&, st::UiInput& in, st::Ui&) {
                     // I: the notch glows on the arc at the needed sky hour (before dawn, 05:00)
                     astrolabe_base(in, 4.75f, 7.25f, 6.3f, {});
                     lokum_flame(in, false, 6.3f);
                     in.astrolabe.notch_hour = 5.0f;
                 },
                 1.2f});
    s.push_back({"astrolabe_8_rising_gamepad", [](Ctx&, st::UiInput& in, st::Ui&) {
                     astrolabe_base(in, 20.0f, 23.5f, 22.4f, {"dawn", "noon", "blue_hour"});
                     lokum_flame(in, true, 12.0f);
                     in.astrolabe.blend = 0.55f;
                     in.astrolabe.show_selector_glyph = true;
                     in.input.device = st::InputDevice::Gamepad;
                 }});
    s.push_back({"prompts_kindle", [](Ctx&, st::UiInput& in, st::Ui&) {
                     in.kindle_prompt.visible = true;
                     in.kindle_prompt.kind = st::UiPromptKind::Match;
                     in.kindle_prompt.anchor = {760.0f, 640.0f};
                 }});
    s.push_back({"prompts_kindle_lens_gamepad", [](Ctx&, st::UiInput& in, st::Ui&) {
                     in.kindle_prompt.visible = true;
                     in.kindle_prompt.kind = st::UiPromptKind::Lens;
                     in.kindle_prompt.tint = band_color(6.083f);
                     in.kindle_prompt.anchor = {760.0f, 640.0f};
                     in.input.device = st::InputDevice::Gamepad;
                     astrolabe_base(in, 10.0f, 14.0f, 11.67f, {"dawn"});
                     lokum_flame(in, false, 11.67f);
                     in.astrolabe.selected = socket_index("dawn");
                 }});
    s.push_back({"prompts_meet_and_put_out", [](Ctx&, st::UiInput& in, st::Ui&) {
                     in.kindle_prompt.visible = true;
                     in.kindle_prompt.kind = st::UiPromptKind::PutOut;
                     in.kindle_prompt.hold = 0.45f;
                     in.kindle_prompt.anchor = {1220.0f, 600.0f};
                     in.prompt.visible = true;
                     in.prompt.anchor = {700.0f, 560.0f};
                     st::UiPromptEntry e;
                     e.action = st::UiAction::Interact;
                     in.prompt.entries.push_back(e);
                 }});
    s.push_back({"prompts_controls_keyboard", [](Ctx& c, st::UiInput& in, st::Ui&) {
                     in.controls.visible = true;
                     in.controls.entries = {entry(c, st::UiAction::Move, "ctl_move"), entry(c, st::UiAction::Jump, "ctl_jump"),
                                            entry(c, st::UiAction::Strike, "ctl_strike"), entry(c, st::UiAction::Interact, "ctl_interact"),
                                            entry(c, st::UiAction::Companion, "ctl_companion"),
                                            entry(c, st::UiAction::Astrolabe, "ctl_astrolabe", true, 0.0f)};
                 }});
    s.push_back({"prompts_controls_gamepad", [](Ctx& c, st::UiInput& in, st::Ui&) {
                     in.input.device = st::InputDevice::Gamepad;
                     in.controls.visible = true;
                     in.controls.entries = {entry(c, st::UiAction::Move, "ctl_move"), entry(c, st::UiAction::Jump, "ctl_jump"),
                                            entry(c, st::UiAction::Strike, "ctl_strike"), entry(c, st::UiAction::Interact, "ctl_interact"),
                                            entry(c, st::UiAction::Companion, "ctl_companion"),
                                            entry(c, st::UiAction::Astrolabe, "ctl_astrolabe", true, 0.0f)};
                 }});
    s.push_back({"prompts_astrolabe_controls", [](Ctx& c, st::UiInput& in, st::Ui&) {
                     astrolabe_base(in, 4.75f, 7.25f, 6.3f, {"dawn"});
                     lokum_flame(in, true, 5.333f);
                     in.astrolabe.show_selector_glyph = true;
                     in.controls.visible = true;
                     in.controls.entries = {entry(c, st::UiAction::TurnSky, "ctl_turn"), entry(c, st::UiAction::ChooseLight, "ctl_choose"),
                                            entry(c, st::UiAction::Interact, "ctl_interact")};
                 }});
    s.push_back({"notebook_P_open_tr_voice", [](Ctx& c, st::UiInput& in, st::Ui&) { notebook_page(c, in, "P", "tr", 6.0f, false); }});
    s.push_back({"notebook_P_writing", [](Ctx& c, st::UiInput& in, st::Ui&) { notebook_page(c, in, "P", "tr", 2.55f, false); }});
    s.push_back({"notebook_P_en_voice", [](Ctx& c, st::UiInput& in, st::Ui&) { notebook_page(c, in, "P", "en", 6.0f, false); }});
    s.push_back({"notebook_I_page", [](Ctx& c, st::UiInput& in, st::Ui&) { notebook_page(c, in, "I", "tr", 6.0f, false); }});
    s.push_back({"notebook_XII_page", [](Ctx& c, st::UiInput& in, st::Ui&) { notebook_page(c, in, "XII", "tr", 6.0f, false); }});
    s.push_back({"notebook_P_lale_close", [](Ctx& c, st::UiInput& in, st::Ui&) { notebook_page(c, in, "P", "tr", 1.0f, true); }});
    s.push_back({"notebook_F_lale_last", [](Ctx& c, st::UiInput& in, st::Ui&) { notebook_page(c, in, "F", "tr", 1.0f, true); }});
    s.push_back({"caption_letterbox", [](Ctx& c, st::UiInput& in, st::Ui&) {
                     in.letterbox = 1.0f;
                     in.caption = std::string(L(c, "nb_sbx_open_2"));
                     in.caption_alpha = 1.0f;
                 }});
    s.push_back({"bubble_sign", [](Ctx&, st::UiInput& in, st::Ui&) {
                     st::UiInput::Bubble b;
                     b.anchor = {980.0f, 560.0f};
                     b.icons = {"icon_bell", "icon_cup"};
                     in.bubbles.push_back(b);
                 }});
    s.push_back({"pause_menu", [](Ctx& c, st::UiInput& in, st::Ui& ui) {
                     in.chapter_numeral = "I";
                     in.chapter_place = c.lang == "tr" ? "Kapadokya" : "Cappadocia";
                     ui.open(st::MenuScreen::Pause);
                 }});
    s.push_back({"pause_menu_volume", [](Ctx& c, st::UiInput& in, st::Ui& ui) {
                     in.chapter_numeral = "IX";
                     in.chapter_place = c.lang == "tr" ? "Prag" : "Prague";
                     in.settings.volume_music = 0.6f;
                     ui.open(st::MenuScreen::Pause);
                     st::UiInput step = in;
                     st::UiList l;
                     st::UiOutput o;
                     for (int i = 0; i < 6; ++i) {
                         step.input.pressed = st::button_bit(st::Button::Down);
                         ui.build(step, l, o, [](std::string_view) { return 0; });
                     }
                 }});
    s.push_back({"pause_quit_confirm", [](Ctx& c, st::UiInput& in, st::Ui& ui) {
                     in.chapter_numeral = "X";
                     in.chapter_place = c.lang == "tr" ? "Japonya" : "Japan";
                     ui.open(st::MenuScreen::Pause);
                     st::UiInput step = in;
                     st::UiList l;
                     st::UiOutput o;
                     step.input.pressed = st::button_bit(st::Button::Up);
                     ui.build(step, l, o, [](std::string_view) { return 0; });
                     step.input.pressed = st::button_bit(st::Button::Interact);
                     ui.build(step, l, o, [](std::string_view) { return 0; });
                 }});
    s.push_back({"language_first_run", [](Ctx& c, st::UiInput&, st::Ui& ui) {
                     ui.open(st::MenuScreen::Language);
                     (void)c;
                 }});
    const char* tabs[4] = {"journal_map", "journal_pages", "journal_postcards", "journal_lenses"};
    for (int t = 0; t < 4; ++t) {
        s.push_back({tabs[t], [t](Ctx& c, st::UiInput& in, st::Ui& ui) {
                         journal_data(c, in);
                         st::UiInput step = in;
                         st::UiList l;
                         st::UiOutput o;
                         step.input.pressed = st::button_bit(st::Button::Journal);
                         ui.build(step, l, o, [](std::string_view) { return 0; });
                         for (int i = 0; i < t; ++i) {
                             step.input.pressed = st::button_bit(st::Button::Right);
                             ui.build(step, l, o, [](std::string_view) { return 0; });
                         }
                         if (t == 1) {
                             step.input.pressed = st::button_bit(st::Button::Up);
                             for (int i = 0; i < 3; ++i) ui.build(step, l, o, [](std::string_view) { return 0; });
                         }
                         (void)ui;
                     }});
    }
    s.push_back({"debug_overlay", [](Ctx&, st::UiInput& in, st::Ui&) {
                     in.settings.debug_overlay = true;
                     in.debug_lines = {"sandbox_hour  t 12.00  hour 12.00", "pools 3  motes 74  lights 9 (3 shadowed)",
                                       "lokum: settled  flame 06:05 (dawn)", "focus: lamp_2  (meet)"};
                 }});
    return s;
}

}  // namespace

int main(int argc, char** argv) {
    std::string data = "../Sunturn/Content/Sunturn/Data";
    std::string text_path = "../pipeline/ui/preview_text.json";
    std::string out_dir = "build/ui_preview";
    std::string only;
    bool list = false;
    Ctx ctx;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        auto next = [&](std::string& dst) {
            if (i + 1 >= argc) return false;
            dst = argv[++i];
            return true;
        };
        std::string have;
        if (a == "--data" && next(data)) continue;
        if (a == "--text" && next(text_path)) continue;
        if (a == "--out" && next(out_dir)) continue;
        if (a == "--only" && next(only)) continue;
        if (a == "--list") {
            list = true;
            continue;
        }
        if (a == "--have" && next(have)) {
            std::vector<std::string_view> parts;
            st::split(have, ',', parts);
            for (std::string_view p : parts) {
                if (!p.empty()) ctx.have.emplace_back(p);
            }
            continue;
        }
        std::fputs("usage: st_ui_preview --data DIR --text FILE --out DIR [--have id,...] [--only NAME] [--list]\n", stderr);
        return 2;
    }
    const std::vector<Scenario> all = scenarios();
    if (list) {
        for (const Scenario& s : all) std::printf("%s\n", s.name);
        return 0;
    }
    int status = 0;
    std::vector<std::string> errors;
    for (const char* lang : {"tr", "en"}) {
        std::string bytes;
        const std::string path = data + "/loc/" + lang + ".json";
        if (!read_file(path, bytes)) {
            std::fprintf(stderr, "cannot read %s\n", path.c_str());
            return 2;
        }
        if (!ctx.loc.load(lang, path, bytes, errors)) status = 1;
    }
    std::string text_bytes;
    st::json::ParseError perr;
    if (!read_file(text_path, text_bytes) || !st::json::parse(text_bytes, ctx.text.root, perr)) {
        std::fprintf(stderr, "cannot read the notebook text %s (run pipeline/ui/notebook_text.py)\n", text_path.c_str());
        return 2;
    }
    for (const std::string& e : errors) std::fprintf(stderr, "%s\n", e.c_str());
    for (const std::string& m : ctx.loc.missing_keys()) std::fprintf(stderr, "loc missing: %s\n", m.c_str());

    std::size_t written = 0;
    for (const Scenario& sc : all) {
        if (!only.empty() && only != sc.name) continue;
        for (const char* lang : {"tr", "en"}) {
            ctx.lang = lang;
            ctx.loc.set_language(lang);
            st::Ui ui;
            ui.init(&ctx.loc, &ctx.measurer);
            const std::vector<std::string> have = ctx.have;
            ui.set_image_query([have](std::string_view id) {
                for (const std::string& h : have) {
                    if (h == id) return true;
                }
                return false;
            });
            st::UiInput in;
            in.settings.language = lang;
            sc.fill(ctx, in, ui);
            st::FrameView fv;
            auto intern = [&fv](std::string_view id) -> st::NameId {
                for (std::size_t i = 0; i < fv.names.size(); ++i) {
                    if (fv.names[i] == id) return static_cast<st::NameId>(i);
                }
                fv.names.emplace_back(id);
                return static_cast<st::NameId>(fv.names.size() - 1);
            };
            st::UiOutput result;
            // let the fades settle; the input's edges only count once
            const std::int32_t steps = static_cast<std::int32_t>(sc.settle / 0.05f);
            for (std::int32_t k = 0; k < steps; ++k) {
                st::UiInput step = in;
                step.dt = 0.05f;
                step.input.pressed = 0;
                ui.build(step, fv.ui, result, intern);
            }
            std::string json;
            st::dump_ui_json(fv, json);
            const std::string file = out_dir + "/" + sc.name + "_" + lang + ".json";
            if (!write_file(file, json)) {
                std::fprintf(stderr, "cannot write %s\n", file.c_str());
                return 2;
            }
            ++written;
        }
    }
    std::printf("st_ui_preview: %zu dumps in %s\n", written, out_dir.c_str());
    return status;
}
