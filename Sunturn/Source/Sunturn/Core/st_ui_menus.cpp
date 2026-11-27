// st_ui_menus.cpp - Owner: M4. The Ui class: per-frame composition of the widgets, the menu
// state machines (pause with quit confirmation, journal, first-run language choice) driven by
// keyboard, gamepad and the mouse pointer, and the drawing of the menus and the journal.
#include "st_ui.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include "st_curve.h"
#include "st_loc.h"
#include "st_math.h"
#include "st_str.h"
#include "st_text.h"

namespace st {

namespace {

constexpr float pause_x = 200.0f;
constexpr float pause_value_x = 720.0f;
constexpr float pause_top = 292.0f;
constexpr float pause_row = 50.0f;
constexpr float pause_gap = 22.0f;
constexpr float pause_label_size = 31.0f;
constexpr float slider_w = 300.0f;

// The book: two pages side by side.
constexpr float book_x = 190.0f;
constexpr float book_y = 136.0f;
constexpr float book_w = 1540.0f;
constexpr float book_h = 840.0f;

float pause_row_y(std::int32_t index) {
    float y = pause_top + static_cast<float>(index) * pause_row;
    // groups: continue | language, voice, subtitles | quality | five volumes | quit
    if (index > static_cast<std::int32_t>(PauseItem::Continue)) y += pause_gap;
    if (index > static_cast<std::int32_t>(PauseItem::Subtitles)) y += pause_gap;
    if (index > static_cast<std::int32_t>(PauseItem::Quality)) y += pause_gap;
    if (index > static_cast<std::int32_t>(PauseItem::VolumeVoice)) y += pause_gap;
    return y;
}

bool is_volume(PauseItem item) {
    return item == PauseItem::VolumeMaster || item == PauseItem::VolumeMusic || item == PauseItem::VolumeAmbience ||
           item == PauseItem::VolumeSfx || item == PauseItem::VolumeVoice;
}

float* volume_of(PauseItem item, Settings& s) {
    switch (item) {
        case PauseItem::VolumeMaster: return &s.volume_master;
        case PauseItem::VolumeMusic: return &s.volume_music;
        case PauseItem::VolumeAmbience: return &s.volume_ambience;
        case PauseItem::VolumeSfx: return &s.volume_sfx;
        case PauseItem::VolumeVoice: return &s.volume_voice;
        default: break;
    }
    return nullptr;
}

std::string_view pause_label_key(PauseItem item) {
    switch (item) {
        case PauseItem::Continue: return "menu_continue";
        case PauseItem::Language: return "menu_language";
        case PauseItem::VoiceLanguage: return "menu_voice_language";
        case PauseItem::Subtitles: return "menu_subtitles";
        case PauseItem::Quality: return "menu_quality";
        case PauseItem::VolumeMaster: return "menu_volume_master";
        case PauseItem::VolumeMusic: return "menu_volume_music";
        case PauseItem::VolumeAmbience: return "menu_volume_ambience";
        case PauseItem::VolumeSfx: return "menu_volume_sfx";
        case PauseItem::VolumeVoice: return "menu_volume_voice";
        case PauseItem::Quit: return "menu_quit";
        case PauseItem::Count: break;
    }
    return "menu_continue";
}

std::string_view lang_name_key(std::string_view lang) { return lang == "en" ? "menu_lang_en" : "menu_lang_tr"; }

std::string_view quality_key(std::int32_t q) {
    switch (q) {
        case 1: return "menu_quality_1";
        case 2: return "menu_quality_2";
        case 4: return "menu_quality_4";
        default: break;
    }
    return "menu_quality_3";
}

std::string_view tab_key(std::int32_t i) {
    switch (i) {
        case 0: return "journal_map";
        case 1: return "journal_pages";
        case 2: return "journal_postcards";
        default: break;
    }
    return "journal_lenses";
}

std::string_view loc_get(const UiCtx& c, std::string_view key) {
    if (c.loc == nullptr) return key;
    return c.loc->get(key);
}

float text_w(const UiCtx& c, FontId f, float size, std::string_view s, float ls) {
    if (c.measure == nullptr) return TextMeasurer::approx_width(f, size, s, ls);
    return c.measure->width(f, size, s, ls);
}

bool image_ok(const UiCtx& c, std::string_view id) {
    if (id.empty() || c.intern == nullptr || !*c.intern) return false;
    if (c.has_image != nullptr && *c.has_image) return (*c.has_image)(id);
    return true;
}

float cap_top(float cy, float size) { return cy - 0.47f * size; }

Vec2 polar(Vec2 o, float r, float deg) {
    const float a = deg * deg_to_rad;
    return {o.x + r * std::cos(a), o.y + r * std::sin(a)};
}

void lozenge(UiCtx& c, float cx, float cy, float d, Color col) {
    ui_line(*c.out, cx - d, cy, cx, cy - d, 1.2f, col);
    ui_line(*c.out, cx, cy - d, cx + d, cy, 1.2f, col);
    ui_line(*c.out, cx + d, cy, cx, cy + d, 1.2f, col);
    ui_line(*c.out, cx, cy + d, cx - d, cy, 1.2f, col);
}

bool pointer_moved(const InputState& in, float last_x, float last_y) {
    return in.pointer_x >= 0.0f && in.pointer_y >= 0.0f && (in.pointer_x != last_x || in.pointer_y != last_y);
}

}  // namespace

// ================================================================ pure layout helpers

bool ui_rect_contains(const UiRect& r, float px, float py) {
    return px >= r.x && py >= r.y && px < r.x + r.w && py < r.y + r.h;
}

UiRect pause_item_rect(std::int32_t index) {
    const std::int32_t i = clamp_of(index, 0, pause_item_count - 1);
    return UiRect{pause_x - 40.0f, pause_row_y(i) - 8.0f, 900.0f, pause_row - 4.0f};
}

UiRect pause_slider_rect(std::int32_t index) {
    const std::int32_t i = clamp_of(index, 0, pause_item_count - 1);
    return UiRect{pause_value_x, pause_row_y(i) - 4.0f, slider_w, 36.0f};
}

UiRect confirm_button_rect(std::int32_t index) {
    const float cx = index == 0 ? 860.0f : 1060.0f;
    return UiRect{cx - 80.0f, 572.0f, 160.0f, 60.0f};
}

UiRect language_choice_rect(std::int32_t index) {
    const float cx = index == 0 ? 760.0f : 1160.0f;
    return UiRect{cx - 170.0f, 470.0f, 340.0f, 110.0f};
}

UiRect journal_tab_rect(std::int32_t index) {
    const float w = 270.0f;
    const float x0 = ui_width * 0.5f - 2.0f * w;
    return UiRect{x0 + static_cast<float>(clamp_of(index, 0, 3)) * w, 56.0f, w, 56.0f};
}

bool pause_adjust(PauseItem item, std::int32_t dir, Settings& s) {
    const Settings before = s;
    switch (item) {
        case PauseItem::Language: s.language = s.language == "tr" ? "en" : "tr"; break;
        case PauseItem::VoiceLanguage: s.voice_language = s.voice_language == "tr" ? "en" : "tr"; break;
        case PauseItem::Subtitles: s.subtitles = !s.subtitles; break;
        case PauseItem::Quality: s.quality = clamp_of(s.quality + (dir < 0 ? -1 : 1), 1, 4); break;
        default:
            if (float* v = volume_of(item, s)) {
                const float step = 0.1f;
                const float raw = (is_finite(*v) ? *v : 1.0f) + (dir < 0 ? -step : step);
                *v = clamp01(std::floor(raw * 10.0f + 0.5f) / 10.0f);
            }
            break;
    }
    return s.language != before.language || s.voice_language != before.voice_language || s.subtitles != before.subtitles ||
           s.quality != before.quality || s.volume_master != before.volume_master || s.volume_music != before.volume_music ||
           s.volume_ambience != before.volume_ambience || s.volume_sfx != before.volume_sfx || s.volume_voice != before.volume_voice;
}

// ================================================================ Ui

void Ui::init(const Loc* loc, const TextMeasurer* measurer) {
    loc_ = loc;
    measurer_ = measurer;
    screen_ = MenuScreen::None;
    cursor_ = 0;
    confirm_ = false;
    confirm_cursor_ = 1;
    tab_ = JournalTab::Map;
    journal_cursor_ = 0;
    time_ = 0.0f;
    menu_alpha_ = 0.0f;
    prompt_alpha_ = 0.0f;
    controls_alpha_ = 0.0f;
    kindle_alpha_ = 0.0f;
    selector_angle_ = -1.0f;
    selector_radius_ = -1.0f;
    last_pointer_x_ = -1.0f;
    last_pointer_y_ = -1.0f;
    lines_.reserve(32);
    scratch_.reserve(256);
}

void Ui::open(MenuScreen s) {
    if (s != screen_) menu_alpha_ = 0.0f;
    screen_ = s;
    cursor_ = 0;
    confirm_ = false;
    confirm_cursor_ = 1;
    if (s == MenuScreen::Journal) tab_ = JournalTab::Map;
}

void Ui::handle_menus(const UiInput& in, UiOutput& result) {
    const InputState& ip = in.input;
    if (screen_ == MenuScreen::None) {
        if (!in.allow_menus) return;
        if (was_pressed(ip, Button::Pause)) {
            open(MenuScreen::Pause);
            return;
        }
        if (was_pressed(ip, Button::Journal)) {
            open(MenuScreen::Journal);
            // start on the current chapter
            for (std::size_t i = 0; i < in.journal_chapters.size(); ++i) {
                if (in.journal_chapters[i].current) journal_cursor_ = static_cast<std::int32_t>(i);
            }
            return;
        }
        return;
    }
    switch (screen_) {
        case MenuScreen::Pause: handle_pause(in, result); break;
        case MenuScreen::Journal: handle_journal(in, result); break;
        case MenuScreen::Language: handle_language(in, result); break;
        case MenuScreen::None: break;
    }
}

void Ui::handle_pause(const UiInput& in, UiOutput& result) {
    const InputState& ip = in.input;
    const bool moved = pointer_moved(ip, last_pointer_x_, last_pointer_y_);
    if (confirm_) {
        if (was_pressed(ip, Button::Left) || was_pressed(ip, Button::Right) || was_pressed(ip, Button::Up) ||
            was_pressed(ip, Button::Down)) {
            confirm_cursor_ = 1 - confirm_cursor_;
        }
        std::int32_t clicked = -1;
        for (std::int32_t i = 0; i < 2; ++i) {
            if (ui_rect_contains(confirm_button_rect(i), ip.pointer_x, ip.pointer_y)) {
                if (moved) confirm_cursor_ = i;
                if (ip.pointer_click) clicked = i;
            }
        }
        if (was_pressed(ip, Button::Back) || was_pressed(ip, Button::Pause)) {
            confirm_ = false;
            return;
        }
        if (was_pressed(ip, Button::Interact) || clicked >= 0) {
            if (clicked >= 0) confirm_cursor_ = clicked;
            if (confirm_cursor_ == 0) {
                result.quit = true;
            } else {
                confirm_ = false;
            }
        }
        return;
    }
    if (was_pressed(ip, Button::Back) || was_pressed(ip, Button::Pause)) {
        screen_ = MenuScreen::None;
        result.resume = true;
        return;
    }
    if (was_pressed(ip, Button::Up)) cursor_ = mod_pos(cursor_ - 1, pause_item_count);
    if (was_pressed(ip, Button::Down)) cursor_ = mod_pos(cursor_ + 1, pause_item_count);
    std::int32_t clicked = -1;
    for (std::int32_t i = 0; i < pause_item_count; ++i) {
        if (ui_rect_contains(pause_item_rect(i), ip.pointer_x, ip.pointer_y)) {
            if (moved) cursor_ = i;
            if (ip.pointer_click) clicked = i;
        }
    }
    const PauseItem item = static_cast<PauseItem>(cursor_);
    if (was_pressed(ip, Button::Left) && pause_adjust(item, -1, result.settings)) result.settings_changed = true;
    if (was_pressed(ip, Button::Right) && pause_adjust(item, +1, result.settings)) result.settings_changed = true;
    if (clicked >= 0) {
        cursor_ = clicked;
        const PauseItem ci = static_cast<PauseItem>(clicked);
        if (is_volume(ci)) {
            const UiRect r = pause_slider_rect(clicked);
            if (ui_rect_contains(r, ip.pointer_x, ip.pointer_y)) {
                float* v = volume_of(ci, result.settings);
                const float nv = clamp01(std::floor((ip.pointer_x - r.x) / r.w * 20.0f + 0.5f) / 20.0f);
                if (v != nullptr && *v != nv) {
                    *v = nv;
                    result.settings_changed = true;
                }
            }
            return;
        }
    }
    if (was_pressed(ip, Button::Interact) || clicked >= 0) {
        switch (static_cast<PauseItem>(cursor_)) {
            case PauseItem::Continue:
                screen_ = MenuScreen::None;
                result.resume = true;
                break;
            case PauseItem::Quit:
                confirm_ = true;
                confirm_cursor_ = 1;
                break;
            case PauseItem::Quality:
                result.settings.quality = result.settings.quality >= 4 ? 1 : result.settings.quality + 1;
                result.settings_changed = true;
                break;
            case PauseItem::Language:
            case PauseItem::VoiceLanguage:
            case PauseItem::Subtitles:
                if (pause_adjust(static_cast<PauseItem>(cursor_), +1, result.settings)) result.settings_changed = true;
                break;
            default: break;
        }
    }
}

void Ui::handle_journal(const UiInput& in, UiOutput& result) {
    const InputState& ip = in.input;
    const bool moved = pointer_moved(ip, last_pointer_x_, last_pointer_y_);
    if (was_pressed(ip, Button::Back) || was_pressed(ip, Button::Pause) || was_pressed(ip, Button::Journal)) {
        screen_ = MenuScreen::None;
        result.resume = true;
        return;
    }
    const std::int32_t tabs = static_cast<std::int32_t>(JournalTab::Count);
    std::int32_t tab = static_cast<std::int32_t>(tab_);
    if (was_pressed(ip, Button::Left) || was_pressed(ip, Button::TurnBack)) tab = mod_pos(tab - 1, tabs);
    if (was_pressed(ip, Button::Right) || was_pressed(ip, Button::TurnForward)) tab = mod_pos(tab + 1, tabs);
    for (std::int32_t i = 0; i < tabs; ++i) {
        if (ip.pointer_click && ui_rect_contains(journal_tab_rect(i), ip.pointer_x, ip.pointer_y)) tab = i;
    }
    (void)moved;
    tab_ = static_cast<JournalTab>(tab);
    const std::int32_t n = static_cast<std::int32_t>(in.journal_chapters.size());
    if (n > 0) {
        if (was_pressed(ip, Button::Up)) journal_cursor_ = mod_pos(journal_cursor_ - 1, n);
        if (was_pressed(ip, Button::Down)) journal_cursor_ = mod_pos(journal_cursor_ + 1, n);
        journal_cursor_ = clamp_of(journal_cursor_, 0, n - 1);
    } else {
        journal_cursor_ = 0;
    }
}

void Ui::handle_language(const UiInput& in, UiOutput& result) {
    const InputState& ip = in.input;
    const bool moved = pointer_moved(ip, last_pointer_x_, last_pointer_y_);
    if (was_pressed(ip, Button::Left) || was_pressed(ip, Button::Right) || was_pressed(ip, Button::Up) ||
        was_pressed(ip, Button::Down)) {
        cursor_ = 1 - clamp_of(cursor_, 0, 1);
    }
    std::int32_t clicked = -1;
    for (std::int32_t i = 0; i < 2; ++i) {
        if (ui_rect_contains(language_choice_rect(i), ip.pointer_x, ip.pointer_y)) {
            if (moved) cursor_ = i;
            if (ip.pointer_click) clicked = i;
        }
    }
    if (was_pressed(ip, Button::Interact) || clicked >= 0) {
        if (clicked >= 0) cursor_ = clicked;
        result.settings.language = cursor_ == 1 ? "en" : "tr";
        result.settings_changed = result.settings.language != in.settings.language;
        result.language_chosen = true;
        screen_ = MenuScreen::None;
    }
}

void Ui::build(const UiInput& in, UiList& out, UiOutput& result, const ImageIntern& intern) {
    out.cmds.clear();
    out.text.clear();
    result = UiOutput{};
    result.settings = in.settings;
    const float dt = (is_finite(in.dt) && in.dt > 0.0f) ? min_of(in.dt, 0.25f) : 0.0f;
    time_ += dt;
    if (time_ > 3600.0f) time_ -= 3600.0f;  // keeps float precision for the pulses

    handle_menus(in, result);
    last_pointer_x_ = in.input.pointer_x;
    last_pointer_y_ = in.input.pointer_y;
    if (screen_ == MenuScreen::None && in.notebook.visible && in.notebook.can_close &&
        (was_pressed(in.input, Button::Interact) || in.input.pointer_click)) {
        result.notebook_closed = true;
    }

    UiCtx c;
    c.out = &out;
    c.measure = measurer_;
    c.loc = loc_;
    c.intern = &intern;
    c.has_image = has_image_ ? &has_image_ : nullptr;
    c.device = in.input.device;
    c.lang = result.settings.language;
    c.time = time_;
    c.lines = &lines_;
    c.scratch = &scratch_;

    // fades: prompts in 0.2 s, out 0.3 s (ART_DIRECTION 10); hidden under menus and the page
    const bool play = screen_ == MenuScreen::None && !in.notebook.visible;
    auto fade_step = [dt](float& v, bool on) { v = move_toward(v, on ? 1.0f : 0.0f, dt / (on ? 0.2f : 0.3f)); };
    const bool prompt_on = play && in.prompt.visible && !in.prompt.entries.empty();
    const bool controls_on = play && in.controls.visible && !in.controls.entries.empty();
    const bool kindle_on = play && in.kindle_prompt.visible && in.kindle_prompt.kind != UiPromptKind::None;
    if (prompt_on) last_prompt_ = in.prompt;
    if (controls_on) last_controls_ = in.controls;
    if (kindle_on) last_kindle_ = in.kindle_prompt;
    fade_step(prompt_alpha_, prompt_on);
    fade_step(controls_alpha_, controls_on);
    fade_step(kindle_alpha_, kindle_on);
    menu_alpha_ = move_toward(menu_alpha_, screen_ != MenuScreen::None ? 1.0f : 0.0f, dt / 0.25f);

    // the selector hops between the sky hand and the sockets (about 0.15 s)
    {
        const UiAstrolabe& a = in.astrolabe;
        float target = astrolabe_angle_deg(a.sky_t);
        float mix = 0.0f;
        if (a.selected >= 0 && static_cast<std::size_t>(a.selected) < a.sockets.size()) {
            target = astrolabe_angle_deg(a.sockets[static_cast<std::size_t>(a.selected)].hour);
            mix = 1.0f;
        }
        if (selector_angle_ < 0.0f || a.blend <= 0.0f) {
            selector_angle_ = target;
            selector_radius_ = mix;
        } else {
            const float k = 1.0f - std::exp(-dt * 22.0f);
            float d = wrap(target - selector_angle_ + 180.0f, 360.0f) - 180.0f;
            selector_angle_ = wrap(selector_angle_ + d * k, 360.0f);
            selector_radius_ += (mix - selector_radius_) * k;
            d = wrap(target - selector_angle_ + 180.0f, 360.0f) - 180.0f;
            if (abs_of(d) < 0.05f) selector_angle_ = target;
        }
    }

    // ---- the picture layer
    draw_letterbox(c, in.letterbox);
    for (const UiInput::Bubble& b : in.bubbles) draw_bubble(c, b);
    draw_caption(c, in.caption, in.caption_alpha);
    draw_prompt_group(c, last_prompt_, prompt_alpha_, false);
    draw_prompt_group(c, last_controls_, controls_alpha_, true);
    draw_kindle_prompt(c, last_kindle_, kindle_alpha_);
    draw_astrolabe(c, in.astrolabe, selector_angle_, selector_radius_);
    // ---- fade over the world; the title card and the page speak over it
    if (in.fade > 0.0f) {
        Color fc = in.fade_color;
        fc.a = clamp01(in.fade);
        ui_rect(out, 0.0f, 0.0f, ui_width, ui_height, fc);
    }
    draw_title_card(c, in);
    draw_notebook(c, in.notebook);
    // ---- menus
    switch (screen_) {
        case MenuScreen::Pause: draw_pause(c, in, result); break;
        case MenuScreen::Journal: draw_journal(c, in); break;
        case MenuScreen::Language: draw_language(c, in); break;
        case MenuScreen::None: break;
    }
    if (in.settings.debug_overlay && !in.debug_lines.empty()) draw_debug(c, in.debug_lines);

    result.screen = screen_;
    result.blocks_world = screen_ != MenuScreen::None;
}

// ================================================================ pause menu

namespace {

void menu_hints(UiCtx& c, std::string_view select_key, std::string_view back_key, float alpha) {
    UiPromptGroup g;
    g.visible = true;
    g.entries.resize(2);
    g.entries[0].action = UiAction::Interact;
    g.entries[0].label.assign(loc_get(c, select_key));
    g.entries[1].action = UiAction::Back;
    g.entries[1].label.assign(loc_get(c, back_key));
    draw_prompt_group(c, g, alpha * 0.85f, true);
}

void slider(UiCtx& c, float x, float cy, float value, bool selected, float a) {
    const float v = clamp01(is_finite(value) ? value : 0.0f);
    ui_line(*c.out, x, cy + 0.9f, x + slider_w, cy + 0.9f, 1.2f, ui_fade(ui_shadow, 0.35f * a));
    ui_line(*c.out, x, cy, x + slider_w, cy, 1.2f, ui_fade(ui_brass_aged, 0.45f * a));
    ui_line(*c.out, x, cy, x + slider_w * v, cy, 2.2f, ui_fade(selected ? ui_brass_bright : ui_brass, 0.95f * a));
    for (std::int32_t i = 0; i <= 10; ++i) {
        const float tx = x + slider_w * static_cast<float>(i) / 10.0f;
        const float th = (i % 5 == 0) ? 6.0f : 3.5f;
        ui_line(*c.out, tx, cy + 4.0f, tx, cy + 4.0f + th, 1.0f, ui_fade(ui_brass_aged, 0.4f * a));
    }
    const float kx = x + slider_w * v;
    ui_circle(*c.out, kx, cy + 0.9f, 6.5f, ui_fade(ui_shadow, 0.4f * a), 0.0f);
    ui_circle(*c.out, kx, cy, 6.5f, ui_fade(selected ? ui_brass_bright : ui_brass, a), 0.0f);
    ui_circle(*c.out, kx, cy, 9.5f, ui_fade(ui_brass, 0.6f * a), 1.0f);
}

}  // namespace

void Ui::draw_pause(UiCtx& c, const UiInput& in, const UiOutput& result) {
    const float a = ease(Ease::OutSine, menu_alpha_);
    ui_rect(*c.out, 0.0f, 0.0f, ui_width, ui_height, ui_fade(ui_shadow, 0.62f * a));
    // a soft darker band behind the column (graded, no edge)
    for (std::int32_t i = 0; i < 10; ++i) {
        const float k = static_cast<float>(i);
        ui_rect(*c.out, 0.0f, 0.0f, 1200.0f - k * 70.0f, ui_height, ui_fade(ui_shadow, 0.035f * a));
    }
    const Settings& s = result.settings;
    // heading: the chapter, quietly
    if (!in.chapter_place.empty() || !in.chapter_numeral.empty()) {
        std::string caps;
        utf8_to_upper(in.chapter_place, c.lang, caps);
        scratch_.assign(in.chapter_numeral);
        if (!in.chapter_numeral.empty() && !caps.empty()) scratch_.append("  \xC2\xB7  ");
        scratch_.append(caps);
        ui_text_halo(c, scratch_, FontId::Title, 25.0f, pause_x, 194.0f, UiAlign::Left, ui_fade(ui_brass_bright, 0.9f * a), 7.0f, 0.8f);
        ui_line(*c.out, pause_x, 236.0f, pause_x + 260.0f, 236.0f, 1.0f, ui_fade(ui_brass, 0.7f * a));
        lozenge(c, pause_x + 274.0f, 236.0f, 4.0f, ui_fade(ui_brass, 0.7f * a));
    }
    const float dim = confirm_ ? 0.35f : 1.0f;
    for (std::int32_t i = 0; i < pause_item_count; ++i) {
        const PauseItem item = static_cast<PauseItem>(i);
        const bool sel = i == cursor_;
        const float y = pause_row_y(i);
        const float cy = y + pause_label_size * 0.47f;
        const Color label_col = sel ? ui_brass_bright : ui_bone;
        const float la = (sel ? 1.0f : 0.78f) * a * dim;
        const std::string_view label = loc_get(c, pause_label_key(item));
        ui_text_halo(c, label, FontId::Ui, pause_label_size, pause_x, y, UiAlign::Left, ui_fade(label_col, la), 0.4f, 0.8f);
        if (sel) {
            lozenge(c, pause_x - 22.0f, cy, 4.5f, ui_fade(ui_brass_bright, a * dim));
            ui_line(*c.out, pause_x, y + pause_label_size * 1.12f, pause_x + text_w(c, FontId::Ui, pause_label_size, label, 0.4f),
                    y + pause_label_size * 1.12f, 1.0f, ui_fade(ui_brass, 0.8f * a * dim));
        }
        const float va = (sel ? 1.0f : 0.7f) * a * dim;
        std::string_view value;
        switch (item) {
            case PauseItem::Language: value = loc_get(c, lang_name_key(s.language)); break;
            case PauseItem::VoiceLanguage: value = loc_get(c, lang_name_key(s.voice_language)); break;
            case PauseItem::Subtitles: value = loc_get(c, s.subtitles ? "menu_on" : "menu_off"); break;
            case PauseItem::Quality: {
                value = loc_get(c, quality_key(s.quality));
                for (std::int32_t q = 1; q <= 4; ++q) {
                    const float dx = pause_value_x + text_w(c, FontId::Ui, 29.0f, value, 0.3f) + 26.0f + static_cast<float>(q) * 15.0f;
                    if (q <= s.quality) {
                        ui_circle(*c.out, dx, cy, 3.4f, ui_fade(sel ? ui_brass_bright : ui_brass, va), 0.0f);
                    } else {
                        ui_circle(*c.out, dx, cy, 3.4f, ui_fade(ui_brass_aged, 0.6f * va), 1.0f);
                    }
                }
                break;
            }
            default: break;
        }
        if (is_volume(item)) {
            Settings copy = s;
            slider(c, pause_value_x, cy, *volume_of(item, copy), sel, a * dim);
        } else if (!value.empty()) {
            ui_text_halo(c, value, FontId::Ui, 29.0f, pause_value_x, y + 1.0f, UiAlign::Left, ui_fade(sel ? ui_bone : ui_bone, va), 0.3f, 0.8f);
            if (sel && item != PauseItem::Quality) {
                const float vw = text_w(c, FontId::Ui, 29.0f, value, 0.3f);
                ui_text(*c.out, "\xE2\x80\xB9", FontId::Ui, 29.0f, pause_value_x - 22.0f, y + 1.0f, UiAlign::Left, ui_fade(ui_brass, va), 0.0f);
                ui_text(*c.out, "\xE2\x80\xBA", FontId::Ui, 29.0f, pause_value_x + vw + 12.0f, y + 1.0f, UiAlign::Left, ui_fade(ui_brass, va), 0.0f);
            }
        }
    }
    if (confirm_) {
        ui_rect(*c.out, 0.0f, 0.0f, ui_width, ui_height, ui_fade(ui_shadow, 0.55f * a));
        const std::string_view q = loc_get(c, "menu_quit_confirm");
        ui_text_halo(c, q, FontId::Ui, 38.0f, ui_width * 0.5f, 470.0f, UiAlign::Center, ui_fade(ui_bone, a), 0.5f, 1.0f);
        ui_line(*c.out, ui_width * 0.5f - 120.0f, 540.0f, ui_width * 0.5f + 120.0f, 540.0f, 1.0f, ui_fade(ui_brass, 0.7f * a));
        for (std::int32_t i = 0; i < 2; ++i) {
            const UiRect r = confirm_button_rect(i);
            const bool sel = i == confirm_cursor_;
            const std::string_view word = loc_get(c, i == 0 ? "menu_yes" : "menu_no");
            const float cx = r.x + r.w * 0.5f;
            ui_text_halo(c, word, FontId::Ui, 33.0f, cx, r.y + 10.0f, UiAlign::Center, ui_fade(sel ? ui_brass_bright : ui_bone, (sel ? 1.0f : 0.7f) * a), 0.4f, 0.9f);
            if (sel) {
                const float w = text_w(c, FontId::Ui, 33.0f, word, 0.4f);
                ui_line(*c.out, cx - w * 0.5f, r.y + 50.0f, cx + w * 0.5f, r.y + 50.0f, 1.0f, ui_fade(ui_brass, 0.85f * a));
            }
        }
    }
    menu_hints(c, "menu_hint_select", "menu_hint_back", a);
}

// ================================================================ language choice (first run)

void Ui::draw_language(UiCtx& c, const UiInput&) {
    const float a = ease(Ease::OutSine, menu_alpha_);
    ui_rect(*c.out, 0.0f, 0.0f, ui_width, ui_height, Color{0.0f, 0.0f, 0.0f, 1.0f});
    // a small engraved sun over the choice: the only ornament
    draw_sun_disc(c, ui_width * 0.5f, 380.0f, 9.0f, ui_brass, 0.85f * a);
    ui_line(*c.out, ui_width * 0.5f, 470.0f, ui_width * 0.5f, 580.0f, 1.0f, ui_fade(ui_brass, 0.6f * a));
    const char* names[2] = {"T\xC3\xBCrk\xC3\xA7" "e", "English"};
    for (std::int32_t i = 0; i < 2; ++i) {
        const UiRect r = language_choice_rect(i);
        const bool sel = i == cursor_;
        const float cx = r.x + r.w * 0.5f;
        ui_text(*c.out, names[i], FontId::Title, 52.0f, cx + 3.0f, r.y + 24.0f, UiAlign::Center,
                ui_fade(sel ? ui_brass_bright : ui_bone, (sel ? 1.0f : 0.5f) * a), 6.0f);
        if (sel) {
            const float w = text_w(c, FontId::Title, 52.0f, names[i], 6.0f);
            ui_line(*c.out, cx - w * 0.5f, r.y + 96.0f, cx + w * 0.5f, r.y + 96.0f, 1.0f, ui_fade(ui_brass, 0.8f * a));
            lozenge(c, cx, r.y + 96.0f, 4.0f, ui_fade(ui_brass_bright, a));
        }
    }
    const GlyphSpec g = ui_glyph_spec(UiAction::Interact, c.device);
    draw_glyph(c, g, ui_width * 0.5f, 700.0f, 30.0f, ui_brass, 0.75f * a, -1.0f);
}

// ================================================================ the journal

namespace {

constexpr float page_w = book_w * 0.5f;

void book_spread(UiCtx& c, float a) {
    // the open book: a shadow, two pages (gutters meet in the middle), a thin binding line
    for (std::int32_t i = 0; i < 5; ++i) {
        const float k = static_cast<float>(i + 1) * 5.0f;
        ui_round_rect(*c.out, book_x - k * 0.5f, book_y - k * 0.3f + 10.0f, book_w + k, book_h + k * 0.6f, k, ui_fade(ui_shadow, 0.08f * a), 0.0f);
    }
    for (std::int32_t side = 0; side < 2; ++side) {
        const float x = book_x + static_cast<float>(side) * page_w;
        ui_rect(*c.out, x, book_y, page_w, book_h, ui_fade(ui_paper, a));
        const Color fibre = ui_fade(Color{0.55f, 0.48f, 0.38f, 1.0f}, 0.04f * a);
        for (float y = book_y + 5.0f; y < book_y + book_h; y += 6.0f) ui_line(*c.out, x, y, x + page_w, y, 1.0f, fibre);
        for (std::int32_t i = 0; i < 16; ++i) {
            const float k = static_cast<float>(i);
            const float gx = side == 0 ? x + page_w - (k + 1.0f) * 3.0f : x + k * 3.0f;
            ui_rect(*c.out, gx, book_y, 3.0f, book_h, ui_fade(Color{0.33f, 0.26f, 0.18f, 1.0f}, 0.12f * (1.0f - k / 16.0f) * a));
        }
        for (std::int32_t i = 0; i < 3; ++i) {
            const float k = static_cast<float>(i) * 1.5f;
            ui_rect_outline(*c.out, x + k, book_y + k, page_w - 2.0f * k, book_h - 2.0f * k,
                            ui_fade(Color{0.45f, 0.36f, 0.25f, 1.0f}, (0.15f - 0.04f * static_cast<float>(i)) * a), 1.5f);
        }
    }
    ui_line(*c.out, book_x + page_w, book_y, book_x + page_w, book_y + book_h, 1.5f, ui_fade(Color{0.25f, 0.19f, 0.13f, 1.0f}, 0.5f * a));
}

Color ink_a(float a) { return ui_fade(ui_ink, a); }

void mini_sky(UiCtx& c, float x, float y, float w, float h, float hour, float a) {
    // a horizon, the day's path as dots, and the sun or the moon where this hour puts it
    const float hy = y + h;
    ui_line(*c.out, x, hy, x + w, hy, 1.0f, ink_a(0.7f * a));
    const Vec2 o{x + w * 0.5f, hy};
    const float r = min_of(w * 0.5f, h) - 4.0f;
    for (std::int32_t i = 1; i < 12; ++i) {
        const Vec2 p = polar(o, r, 180.0f + static_cast<float>(i) * 15.0f);
        ui_circle(*c.out, p.x, p.y, 0.9f, ink_a(0.45f * a), 0.0f);
    }
    const float hh = hour_of(hour);
    const bool day = hh >= 6.0f && hh <= 18.0f;
    const float k = day ? (hh - 6.0f) / 12.0f : wrap(hh - 18.0f, 24.0f) / 12.0f;
    const Vec2 p = polar(o, r, 180.0f + k * 180.0f);
    if (day) {
        draw_sun_disc(c, p.x, p.y, 5.5f, ui_ink, 0.85f * a);
    } else {
        draw_moon_disc(c, p.x, p.y, 6.0f, ui_ink, 0.85f * a);
        for (std::int32_t i = 0; i < 3; ++i) {
            const float sx = x + w * (0.18f + 0.3f * static_cast<float>(i));
            const float sy = y + h * (0.2f + 0.18f * static_cast<float>(i % 2));
            ui_line(*c.out, sx - 2.5f, sy, sx + 2.5f, sy, 1.0f, ink_a(0.5f * a));
            ui_line(*c.out, sx, sy - 2.5f, sx, sy + 2.5f, 1.0f, ink_a(0.5f * a));
        }
    }
}

void mini_lantern(UiCtx& c, float cx, float cy, Color wash, float a) {
    const float k = 1.5f;  // drawn at 1.5x the base sizes below
    // a watercolour wash in the band, then a small lantern in ink over it
    ui_circle(*c.out, cx - k * 3.0f, cy + k * 2.0f, k * 17.0f, ui_fade(wash, 0.30f * a), 0.0f);
    ui_circle(*c.out, cx + k * 4.0f, cy - k * 3.0f, k * 12.0f, ui_fade(wash, 0.28f * a), 0.0f);
    ui_circle(*c.out, cx, cy, k * 6.0f, ui_fade(wash, 0.45f * a), 0.0f);
    const Color ln = ink_a(0.85f * a);
    ui_rect_outline(*c.out, cx - k * 7.0f, cy - k * 9.0f, k * 14.0f, k * 19.0f, ln, 1.1f);
    ui_line(*c.out, cx - k * 7.0f, cy - k * 9.0f, cx, cy - k * 15.0f, 1.1f, ln);
    ui_line(*c.out, cx + k * 7.0f, cy - k * 9.0f, cx, cy - k * 15.0f, 1.1f, ln);
    ui_circle(*c.out, cx, cy - k * 18.0f, k * 2.6f, ln, 1.0f);
    ui_line(*c.out, cx - k * 9.0f, cy + k * 10.0f, cx + k * 9.0f, cy + k * 10.0f, 1.1f, ln);
    ui_line(*c.out, cx, cy - k * 9.0f, cx, cy + k * 10.0f, 0.8f, ink_a(0.4f * a));
}

}  // namespace

void Ui::draw_journal(UiCtx& c, const UiInput& in) {
    const float a = ease(Ease::OutSine, menu_alpha_);
    ui_rect(*c.out, 0.0f, 0.0f, ui_width, ui_height, ui_fade(ui_shadow, 0.72f * a));
    book_spread(c, a);
    // tabs over the book
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(JournalTab::Count); ++i) {
        const UiRect r = journal_tab_rect(i);
        const bool sel = i == static_cast<std::int32_t>(tab_);
        const std::string_view label = loc_get(c, tab_key(i));
        const float cx = r.x + r.w * 0.5f;
        ui_text_halo(c, label, FontId::Ui, 28.0f, cx, r.y + 8.0f, UiAlign::Center, ui_fade(sel ? ui_brass_bright : ui_bone, (sel ? 1.0f : 0.6f) * a), 1.0f, 0.9f);
        if (sel) {
            const float w = text_w(c, FontId::Ui, 28.0f, label, 1.0f);
            ui_line(*c.out, cx - w * 0.5f, r.y + 46.0f, cx + w * 0.5f, r.y + 46.0f, 1.0f, ui_fade(ui_brass, 0.85f * a));
        }
        if (i > 0) ui_circle(*c.out, r.x, r.y + 24.0f, 2.0f, ui_fade(ui_brass, 0.6f * a), 0.0f);
    }
    const std::vector<UiJournalChapter>& chs = in.journal_chapters;
    const std::int32_t n = static_cast<std::int32_t>(chs.size());
    const std::int32_t cur = n > 0 ? clamp_of(journal_cursor_, 0, n - 1) : -1;
    const float lx = book_x;
    const float rx = book_x + page_w;
    const float top = book_y;

    switch (tab_) {
        case JournalTab::Map: {
            // the left page: the dial of twelve hours, the route drawn around it
            const Vec2 o{lx + page_w * 0.5f, top + book_h * 0.5f};
            const float R = 280.0f;
            const bool map_image = image_ok(c, "journal_map");
            if (map_image) {
                ui_image(*c.out, (*c.intern)("journal_map"), lx + 40.0f, top + 40.0f, page_w - 80.0f, book_h - 80.0f, ui_fade(Color{1.0f, 1.0f, 1.0f, 1.0f}, a), 0.0f);
            } else {
                ui_circle(*c.out, o.x, o.y, R + 22.0f, ink_a(0.25f * a), 1.0f);
                ui_circle(*c.out, o.x, o.y, R, ink_a(0.35f * a), 1.0f);
                for (std::int32_t h = 0; h < 24; ++h) {
                    const float ang = astrolabe_angle_deg(static_cast<float>(h));
                    const Vec2 p0 = polar(o, R + 4.0f, ang);
                    const Vec2 p1 = polar(o, R + (h % 6 == 0 ? 16.0f : 9.0f), ang);
                    ui_line(*c.out, p0.x, p0.y, p1.x, p1.y, 1.0f, ink_a((h % 6 == 0 ? 0.5f : 0.3f) * a));
                }
                draw_sun_disc(c, o.x, o.y - R * 0.55f, 7.0f, ui_ink, 0.45f * a);
                draw_moon_disc(c, o.x, o.y + R * 0.55f, 7.0f, ui_ink, 0.45f * a);
                ui_line(*c.out, o.x - R + 30.0f, o.y, o.x + R - 30.0f, o.y, 1.0f, ink_a(0.18f * a));
            }
            auto entry_pos = [&](std::int32_t i) {
                const UiJournalChapter& ch = chs[static_cast<std::size_t>(i)];
                if (map_image || (ch.hour < 0.0f && (ch.map_pos.x != 0.0f || ch.map_pos.y != 0.0f))) {
                    return Vec2{lx + 40.0f + ch.map_pos.x * (page_w - 80.0f), top + 40.0f + ch.map_pos.y * (book_h - 80.0f)};
                }
                // the last chapter returns to the first chapter's hour: set it just inside the ring
                const bool repeat = i > 0 && chs[0].hour >= 0.0f && ch.hour >= 0.0f && abs_of(hour_delta(ch.hour, chs[0].hour)) < 0.3f;
                const float hr = ch.hour >= 0.0f ? ch.hour : static_cast<float>(i) * 2.0f;
                return polar(o, repeat ? R - 34.0f : R, astrolabe_angle_deg(hr));
            };
            // the route: dotted along the ring from one chapter to the next (done: ink, ahead: faint)
            std::int32_t reached = -1;
            for (std::int32_t i = 0; i < n; ++i) {
                if (chs[static_cast<std::size_t>(i)].completed || chs[static_cast<std::size_t>(i)].current) reached = i;
            }
            // the route runs through the chapters that can be played, in dial order
            std::int32_t prev = -1;
            for (std::int32_t j = 0; j < n; ++j) {
                if (!chs[static_cast<std::size_t>(j)].playable) continue;
                if (prev < 0) {
                    prev = j;
                    continue;
                }
                const std::int32_t i = prev;
                prev = j;
                const UiJournalChapter& c0 = chs[static_cast<std::size_t>(i)];
                const UiJournalChapter& c1 = chs[static_cast<std::size_t>(j)];
                const float da = c0.hour >= 0.0f && c1.hour >= 0.0f ? wrap(c1.hour - c0.hour, 24.0f) : 0.0f;
                const bool done = j <= reached;
                const Vec2 pa = entry_pos(i);
                const Vec2 pb = entry_pos(j);
                const float dot_a = (done ? 0.75f : 0.28f) * a;
                if (!map_image && da > 0.2f) {
                    const float a0 = astrolabe_angle_deg(c0.hour);
                    const float sweep = da * 15.0f;
                    const std::int32_t dots = max_of(2, static_cast<std::int32_t>(sweep * deg_to_rad * (R - 16.0f) / 13.0f));
                    for (std::int32_t k = 1; k < dots; ++k) {
                        const Vec2 p = polar(o, R - 16.0f, a0 + sweep * static_cast<float>(k) / static_cast<float>(dots));
                        ui_circle(*c.out, p.x, p.y, 1.6f, ink_a(dot_a), 0.0f);
                    }
                } else {
                    const float len = length(pb - pa);
                    const std::int32_t dots = max_of(2, static_cast<std::int32_t>(len / 13.0f));
                    for (std::int32_t k = 1; k < dots; ++k) {
                        const Vec2 p = pa + (pb - pa) * (static_cast<float>(k) / static_cast<float>(dots));
                        ui_circle(*c.out, p.x, p.y, 1.6f, ink_a(dot_a), 0.0f);
                    }
                }
            }
            for (std::int32_t i = 0; i < n; ++i) {
                const UiJournalChapter& ch = chs[static_cast<std::size_t>(i)];
                const Vec2 p = entry_pos(i);
                const bool sel = i == cur;
                if (ch.completed) {
                    ui_circle(*c.out, p.x, p.y, 6.0f, ink_a(0.85f * a), 0.0f);
                    ui_circle(*c.out, p.x, p.y, 10.0f, ink_a(0.6f * a), 1.0f);
                } else if (ch.current) {
                    ui_circle(*c.out, p.x, p.y, 4.0f, ink_a(0.85f * a), 0.0f);
                    ui_circle(*c.out, p.x, p.y, 11.0f, ink_a(0.85f * a), 1.4f);
                } else if (ch.playable) {
                    ui_circle(*c.out, p.x, p.y, 6.0f, ink_a(0.55f * a), 1.0f);
                } else {
                    ui_circle(*c.out, p.x, p.y, 3.5f, ink_a(0.3f * a), 1.0f);
                }
                if (sel) ui_circle(*c.out, p.x, p.y, 17.0f, ui_fade(Color{0.55f, 0.36f, 0.18f, 1.0f}, 0.8f * a), 1.3f);
                const Vec2 lp = map_image ? Vec2{p.x, p.y - 36.0f} : polar(o, (p.x - o.x) * (p.x - o.x) + (p.y - o.y) * (p.y - o.y) > (R - 20.0f) * (R - 20.0f) ? R + 44.0f : R - 62.0f, astrolabe_angle_deg(ch.hour >= 0.0f ? ch.hour : static_cast<float>(i) * 2.0f));
                ui_text(*c.out, ch.numeral, FontId::Title, 23.0f, lp.x, cap_top(lp.y, 23.0f), UiAlign::Center,
                        ink_a((ch.playable ? 0.85f : 0.4f) * a), 1.5f);
            }
            // the right page: the chapter under the cursor
            if (cur >= 0) {
                const UiJournalChapter& ch = chs[static_cast<std::size_t>(cur)];
                const float x = rx + 90.0f;
                float y = top + 110.0f;
                ui_text(*c.out, ch.numeral, FontId::Title, 64.0f, x, y, UiAlign::Left, ink_a(0.9f * a), 4.0f);
                y += 92.0f;
                ui_text(*c.out, ch.place, FontId::Ui, 44.0f, x, y, UiAlign::Left, ink_a(0.92f * a), 0.5f);
                y += 64.0f;
                ui_line(*c.out, x, y, x + 300.0f, y, 1.0f, ink_a(0.45f * a));
                y += 30.0f;
                if (!ch.heading.empty()) {
                    ui_text(*c.out, ch.heading, FontId::Hand, 32.0f, x, y, UiAlign::Left, ink_a(0.9f * a), 0.0f);
                    y += 62.0f;
                }
                if (ch.hour >= 0.0f) {
                    format_clock(ch.hour, c.lang, scratch_);
                    ui_text(*c.out, scratch_, FontId::Ui, 28.0f, x, y, UiAlign::Left, ink_a(0.65f * a), 3.0f);
                    mini_sky(c, x + 130.0f, y - 18.0f, 110.0f, 48.0f, ch.hour, a);
                    y += 70.0f;
                }
                if (!ch.playable) {
                    ui_text(*c.out, loc_get(c, "journal_yet_to_come"), FontId::HandLale, 34.0f, x, y, UiAlign::Left, ui_fade(ui_ink_lale, 0.7f * a), 0.0f);
                } else if (!ch.line.empty()) {
                    ui_text_block(c, ch.line, FontId::HandLale, 34.0f, x, y, page_w - 180.0f, UiAlign::Left, ui_fade(ui_ink_lale, 0.9f * a), 0.0f, 0.0f);
                }
            }
            break;
        }
        case JournalTab::Pages: {
            // the left page: an index of the chapters; the right: his page and her line
            float y = top + 90.0f;
            for (std::int32_t i = 0; i < n; ++i) {
                const UiJournalChapter& ch = chs[static_cast<std::size_t>(i)];
                const bool sel = i == cur;
                const float ia = (ch.playable ? (sel ? 1.0f : 0.75f) : 0.35f) * a;
                ui_text(*c.out, ch.numeral, FontId::Title, 26.0f, lx + 130.0f, y, UiAlign::Right, ink_a(ia), 1.5f);
                ui_text(*c.out, ch.place, FontId::Ui, 28.0f, lx + 160.0f, y - 1.0f, UiAlign::Left, ink_a(ia), 0.3f);
                if (sel) {
                    lozenge(c, lx + 92.0f, y + 13.0f, 4.0f, ink_a(a));
                    ui_line(*c.out, lx + 160.0f, y + 36.0f, lx + 160.0f + text_w(c, FontId::Ui, 28.0f, ch.place, 0.3f), y + 36.0f, 1.0f, ink_a(0.6f * a));
                }
                y += 50.0f;
            }
            if (cur >= 0) {
                const UiJournalChapter& ch = chs[static_cast<std::size_t>(cur)];
                const float x = rx + 80.0f;
                float yy = top + 80.0f;
                if (!ch.heading.empty()) {
                    ui_text(*c.out, ch.heading, FontId::Hand, 32.0f, x, yy, UiAlign::Left, ink_a(0.92f * a), 0.0f);
                    yy += 58.0f;
                    ui_line(*c.out, rx + 50.0f, yy, rx + page_w - 50.0f, yy, 1.0f, ink_a(0.4f * a));
                    ui_line(*c.out, rx + 50.0f, yy + 4.0f, rx + page_w - 50.0f, yy + 4.0f, 1.0f, ink_a(0.3f * a));
                    yy += 36.0f;
                }
                const float sw = 420.0f;
                const float sh = 300.0f;
                if (image_ok(c, ch.sketch)) {
                    ui_image(*c.out, (*c.intern)(ch.sketch), rx + (page_w - sw) * 0.5f, yy, sw, sh, ui_fade(Color{1.0f, 1.0f, 1.0f, 1.0f}, 0.95f * a), 0.0f);
                } else {
                    // no sketch yet: a pencil frame, empty, as in a book waiting for its drawing
                    ui_rect_outline(*c.out, rx + (page_w - sw) * 0.5f, yy, sw, sh, ui_fade(ui_graphite, 0.25f * a), 1.0f);
                }
                yy += sh + 50.0f;
                if (!ch.line.empty()) {
                    ui_text_block(c, ch.line, FontId::HandLale, 36.0f, x, yy, page_w - 160.0f, UiAlign::Left, ui_fade(ui_ink_lale, 0.92f * a), 0.0f, 0.0f);
                }
            }
            break;
        }
        case JournalTab::Postcards: {
            std::int32_t slot = 0;
            for (std::int32_t i = 0; i < n; ++i) {
                const UiJournalChapter& ch = chs[static_cast<std::size_t>(i)];
                if (!ch.playable) continue;
                const std::int32_t page = slot / 4;
                const std::int32_t k = slot % 4;
                if (page > 1) break;
                const float px = (page == 0 ? lx : rx) + 70.0f + static_cast<float>(k % 2) * 330.0f;
                const float py = top + 90.0f + static_cast<float>(k / 2) * 360.0f;
                const float w = 290.0f;
                const float h = 200.0f;
                const bool sel = i == cur;
                std::string& id = scratch_;
                id.assign("postcard_");
                id.append(ch.id);
                if (ch.postcard && image_ok(c, id)) {
                    ui_rect(*c.out, px - 8.0f, py - 8.0f + 3.0f, w + 16.0f, h + 16.0f, ui_fade(ui_shadow, 0.18f * a));
                    ui_rect(*c.out, px - 8.0f, py - 8.0f, w + 16.0f, h + 16.0f, ui_fade(Color{0.93f, 0.90f, 0.84f, 1.0f}, a));
                    ui_image(*c.out, (*c.intern)(id), px, py, w, h, ui_fade(Color{1.0f, 1.0f, 1.0f, 1.0f}, a), 0.0f);
                } else {
                    // photo corners waiting for a card
                    const Color k2 = ink_a(0.4f * a);
                    const float cs = 18.0f;
                    ui_line(*c.out, px, py, px + cs, py, 1.0f, k2);
                    ui_line(*c.out, px, py, px, py + cs, 1.0f, k2);
                    ui_line(*c.out, px + w, py, px + w - cs, py, 1.0f, k2);
                    ui_line(*c.out, px + w, py, px + w, py + cs, 1.0f, k2);
                    ui_line(*c.out, px, py + h, px + cs, py + h, 1.0f, k2);
                    ui_line(*c.out, px, py + h, px, py + h - cs, 1.0f, k2);
                    ui_line(*c.out, px + w, py + h, px + w - cs, py + h, 1.0f, k2);
                    ui_line(*c.out, px + w, py + h, px + w, py + h - cs, 1.0f, k2);
                }
                const std::string_view cap = ch.postcard && !ch.postcard_caption.empty() ? std::string_view(ch.postcard_caption) : std::string_view(ch.place);
                ui_text(*c.out, cap, FontId::HandLale, 28.0f, px + w * 0.5f, py + h + 20.0f, UiAlign::Center,
                        ui_fade(ui_ink_lale, (ch.postcard ? 0.85f : 0.4f) * a), 0.0f);
                if (sel) lozenge(c, px - 26.0f, py + h * 0.5f, 4.5f, ink_a(a));
                ++slot;
            }
            break;
        }
        case JournalTab::Lenses: {
            // the left page: the twelve sockets of the dial, the owned glass in its band
            const Vec2 o{lx + page_w * 0.5f, top + book_h * 0.5f};
            const float R = 230.0f;
            ui_circle(*c.out, o.x, o.y, R, ink_a(0.3f * a), 1.0f);
            ui_circle(*c.out, o.x, o.y, R + 30.0f, ink_a(0.18f * a), 1.0f);
            for (const UiLensSocket& sk : in.astrolabe.sockets) {
                const Vec2 p = polar(o, R, astrolabe_angle_deg(sk.hour));
                draw_lens_bead(c, p.x, p.y, 15.0f, sk.color, sk.owned, ui_ink, a);
            }
            draw_sun_disc(c, o.x, o.y - 70.0f, 8.0f, ui_ink, 0.4f * a);
            draw_moon_disc(c, o.x, o.y + 70.0f, 8.0f, ui_ink, 0.4f * a);
            // the right page: the hour legend - each lens, its colour, the sky at its hour, its light
            float y = top + 86.0f;
            for (const UiLensSocket& lens : in.legend) {
                const float rowa = (lens.owned ? 1.0f : 0.45f) * a;
                draw_lens_bead(c, rx + 92.0f, y + 26.0f, 15.0f, lens.color, lens.owned, ui_ink, a);
                scratch_.assign("lens_");
                scratch_.append(lens.lens);
                ui_text(*c.out, loc_get(c, scratch_), FontId::Hand, 34.0f, rx + 136.0f, y + 2.0f, UiAlign::Left, ink_a(0.92f * rowa), 0.0f);
                format_clock(lens.hour, c.lang, scratch_);
                ui_text(*c.out, scratch_, FontId::Ui, 24.0f, rx + 140.0f, y + 52.0f, UiAlign::Left, ink_a(0.6f * rowa), 2.0f);
                mini_sky(c, rx + 420.0f, y + 6.0f, 110.0f, 50.0f, lens.hour, rowa);
                mini_lantern(c, rx + 620.0f, y + 32.0f, lens.color, rowa);
                y += 136.0f;
                ui_line(*c.out, rx + 70.0f, y - 22.0f, rx + page_w - 70.0f, y - 22.0f, 1.0f, ink_a(0.12f * a));
            }
            break;
        }
        case JournalTab::Count: break;
    }
    UiPromptGroup g;
    g.visible = true;
    g.entries.resize(2);
    g.entries[0].action = UiAction::Move;
    g.entries[0].label.assign(loc_get(c, "journal_hint_pages"));
    g.entries[1].action = UiAction::Back;
    g.entries[1].label.assign(loc_get(c, "menu_hint_close"));
    g.anchor = {ui_width * 0.5f, book_y + book_h + 70.0f};
    draw_prompt_group(c, g, a * 0.85f, false);
}

}  // namespace st
