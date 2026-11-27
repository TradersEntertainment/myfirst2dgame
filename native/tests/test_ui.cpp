// test_ui.cpp - M4: the UI. The astrolabe's rim geometry (hours to angles, the arc across
// midnight), what the astrolabe draws (no numbers; Lokum's flame glyph stays put while the sky
// hand moves, hollow when out; the selector), prompts and glyphs by device, the notebook timing and
// voice rules, menu navigation state machines (keyboard, gamepad, pointer), layout determinism and
// robustness against NaN / garbage input.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_loc.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_test.h"
#include "st_text.h"
#include "st_ui.h"

using namespace st;

namespace {

NameId no_image(std::string_view) { return 0; }

Loc test_loc() {
    Loc loc;
    std::vector<std::string> errors;
    loc.load("tr", "tr", R"({"format": 1, "lang": "tr", "strings": {"menu_continue": "Devam et", "lens_dawn": "Şafak"}})", errors);
    loc.load("en", "en", R"({"format": 1, "lang": "en", "strings": {"menu_continue": "Continue", "lens_dawn": "Dawn"}})", errors);
    return loc;
}

UiAstrolabe sample_astrolabe() {
    UiAstrolabe a;
    a.blend = 1.0f;
    a.arc_lo = 18.5f;
    a.arc_hi = 21.5f;
    a.sky_t = 20.0f;
    const float hours[12] = {6.083f, 8, 10, 12, 14, 16, 18, 19, 20, 22, 23, 0};
    for (float h : hours) {
        UiLensSocket s;
        s.hour = h;
        s.color = Color{1.0f, 0.66f, 0.72f, 1.0f};
        s.owned = h == 6.083f;
        s.lens = h == 6.083f ? "dawn" : "";
        a.sockets.push_back(s);
    }
    a.lokum_flame_lit = true;
    a.lokum_flame_hour = 6.083f;
    a.lokum_flame_color = Color{1.0f, 0.66f, 0.72f, 1.0f};
    return a;
}

UiList draw(const UiAstrolabe& a, float time = 0.0f) {
    UiList out;
    UiCtx c;
    c.out = &out;
    c.time = time;
    draw_astrolabe(c, a, -1.0f, -1.0f);
    return out;
}

bool same_cmd(const UiCmd& a, const UiCmd& b) {
    return a.kind == b.kind && a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h && a.x2 == b.x2 && a.y2 == b.y2 &&
           a.radius == b.radius && a.thickness == b.thickness && a.a0 == b.a0 && a.a1 == b.a1 && a.color.r == b.color.r &&
           a.color.g == b.color.g && a.color.b == b.color.b && a.color.a == b.color.a;
}

// The commands that `with` has and `without` lacks (one contiguous block).
std::vector<UiCmd> block_diff(const UiList& with, const UiList& without) {
    std::size_t i = 0;
    while (i < without.cmds.size() && same_cmd(with.cmds[i], without.cmds[i])) ++i;
    const std::size_t n = with.cmds.size() - without.cmds.size();
    return std::vector<UiCmd>(with.cmds.begin() + static_cast<std::ptrdiff_t>(i), with.cmds.begin() + static_cast<std::ptrdiff_t>(i + n));
}

bool all_finite(const UiList& l) {
    for (const UiCmd& c : l.cmds) {
        const float v[] = {c.x, c.y, c.w, c.h, c.x2, c.y2, c.radius, c.thickness, c.a0, c.a1, c.angle_deg, c.color.r, c.color.g,
                           c.color.b, c.color.a, c.size_px, c.letter_spacing_px};
        for (float f : v) {
            if (!is_finite(f)) return false;
        }
        if (c.color.a < 0.0f || c.color.a > 1.0f) return false;
    }
    return true;
}

struct Harness {
    Loc loc = test_loc();
    TextMeasurer measurer;
    Ui ui;
    UiInput in;
    UiList list;
    UiOutput out;
    Harness() {
        ui.init(&loc, &measurer);
        in.dt = 1.0f / 60.0f;
    }
    void press(Button b) {
        in.input.pressed = button_bit(b);
        ui.build(in, list, out, no_image);
        in.input.pressed = 0;
        if (out.settings_changed) in.settings = out.settings;  // Game applies them
    }
    void frame() { ui.build(in, list, out, no_image); }
};

}  // namespace

// ---------------------------------------------------------------- rim geometry (MECHANIC 2.1)

ST_TEST(ui_astrolabe_hour_to_angle) {
    ST_EXPECT_NEAR(astrolabe_angle_deg(0.0f), 90.0f, 1e-4f);   // midnight at the bottom
    ST_EXPECT_NEAR(astrolabe_angle_deg(6.0f), 180.0f, 1e-4f);  // morning on the left
    ST_EXPECT_NEAR(astrolabe_angle_deg(12.0f), 270.0f, 1e-4f); // noon at the top
    ST_EXPECT_NEAR(astrolabe_angle_deg(18.0f), 0.0f, 1e-4f);   // evening on the right
    ST_EXPECT_NEAR(astrolabe_angle_deg(6.083f), 181.245f, 1e-3f);
    // continuous time and negative hours wrap
    ST_EXPECT_NEAR(astrolabe_angle_deg(24.5f), astrolabe_angle_deg(0.5f), 1e-3f);
    ST_EXPECT_NEAR(astrolabe_angle_deg(-1.0f), astrolabe_angle_deg(23.0f), 1e-3f);
    ST_EXPECT(is_finite(astrolabe_angle_deg(std::nanf(""))));
    const Vec2 o{100.0f, 100.0f};
    const Vec2 noon = astrolabe_point(o, 50.0f, 12.0f);
    ST_EXPECT_NEAR(noon.x, 100.0f, 1e-3f);
    ST_EXPECT_NEAR(noon.y, 50.0f, 1e-3f);  // above the centre on screen
    const Vec2 dusk = astrolabe_point(o, 50.0f, 18.0f);
    ST_EXPECT_NEAR(dusk.x, 150.0f, 1e-3f);
}

ST_TEST(ui_astrolabe_arc_across_midnight) {
    float a0 = 0.0f;
    float sweep = 0.0f;
    astrolabe_arc_angles(4.75f, 7.25f, a0, sweep);  // chapter I
    ST_EXPECT_NEAR(a0, 161.25f, 1e-3f);
    ST_EXPECT_NEAR(sweep, 37.5f, 1e-3f);
    astrolabe_arc_angles(22.5f, 25.5f, a0, sweep);  // chapter XII, continuous
    ST_EXPECT_NEAR(a0, 67.5f, 1e-3f);
    ST_EXPECT_NEAR(sweep, 45.0f, 1e-3f);
    astrolabe_arc_angles(22.5f, 1.5f, a0, sweep);  // the same arc written wrapped
    ST_EXPECT_NEAR(a0, 67.5f, 1e-3f);
    ST_EXPECT_NEAR(sweep, 45.0f, 1e-3f);
    astrolabe_arc_angles(0.0f, 24.0f, a0, sweep);  // a loop: the whole rim
    ST_EXPECT_NEAR(sweep, 360.0f, 1e-3f);
    astrolabe_arc_angles(5.283f, 5.283f, a0, sweep);  // fixed time
    ST_EXPECT_NEAR(sweep, 0.0f, 1e-4f);
    ST_EXPECT(astrolabe_arc_contains(22.5f, 25.5f, 0.5f));
    ST_EXPECT(astrolabe_arc_contains(22.5f, 25.5f, 23.0f));
    ST_EXPECT(!astrolabe_arc_contains(22.5f, 25.5f, 12.0f));
    ST_EXPECT(astrolabe_arc_contains(22.5f, 1.5f, 1.5f));
    ST_EXPECT(!astrolabe_arc_contains(4.75f, 7.25f, 8.0f));
    ST_EXPECT(astrolabe_arc_contains(0.0f, 30.0f, 13.0f));
}

ST_TEST(ui_astrolabe_layout) {
    const AstrolabeLayout up = astrolabe_layout(1.0f);
    ST_EXPECT_NEAR(up.rim_r - up.arc_r, 26.0f, 1e-3f);  // CORE_DELTA 4.3
    ST_EXPECT_NEAR(up.socket_r, 9.0f, 1e-3f);
    ST_EXPECT_NEAR(up.selector_r, 15.0f, 1e-3f);
    // bottom-left, about 26 - 34 % of the screen height including the flame glyph outside the rim
    const float height = 2.0f * (up.rim_r + 31.0f + 12.0f);
    ST_EXPECT(height >= 0.26f * ui_height && height <= 0.34f * ui_height);
    ST_EXPECT(up.centre.x < ui_width * 0.2f && up.centre.y > ui_height * 0.6f);
    ST_EXPECT(up.centre.y + up.rim_r + 10.0f < ui_height);
    ST_EXPECT_NEAR(astrolabe_layout(0.0f).alpha, 0.0f, 1e-6f);
    ST_EXPECT(draw(UiAstrolabe{}).cmds.empty());  // lowered: nothing drawn
}

ST_TEST(ui_astrolabe_draws_no_numbers) {
    UiAstrolabe a = sample_astrolabe();
    a.show_selector_glyph = false;
    a.notch_hour = 19.0f;
    a.sockets[3].pulse = true;
    const UiList l = draw(a, 0.3f);
    ST_EXPECT(!l.cmds.empty());
    for (const UiCmd& c : l.cmds) ST_EXPECT(c.kind != UiKind::Text && c.kind != UiKind::Image);  // vector only, no text
    ST_EXPECT(all_finite(l));
}

ST_TEST(ui_astrolabe_R1_2_flame_glyph_keeps_its_hour_while_the_sky_turns) {
    // MECHANIC 2.1: when Lale turns, the sky hand moves and the glyph stays (the flame keeps its hour, drawn)
    UiAstrolabe a = sample_astrolabe();
    UiAstrolabe none = a;
    none.show_lokum_flame = false;
    const std::vector<UiCmd> at20 = block_diff(draw(a), draw(none));
    a.sky_t = 21.4f;
    none.sky_t = 21.4f;
    const std::vector<UiCmd> at21 = block_diff(draw(a), draw(none));
    ST_EXPECT(!at20.empty());
    ST_EXPECT_EQ(at20.size(), at21.size());
    for (std::size_t i = 0; i < at20.size() && i < at21.size(); ++i) ST_EXPECT(same_cmd(at20[i], at21[i]));
    // and it sits at the flame's hour on the rim, outside the sockets
    const AstrolabeLayout L = astrolabe_layout(1.0f);
    const Vec2 p = astrolabe_point(L.centre, L.rim_r + 31.0f, 6.083f);
    bool near_hour = false;
    for (const UiCmd& c : at20) {
        if (std::fabs(c.x - p.x) < 14.0f && std::fabs(c.y - p.y) < 24.0f) near_hour = true;
    }
    ST_EXPECT(near_hour);
}

ST_TEST(ui_astrolabe_flame_glyph_hollow_when_out) {
    UiAstrolabe a = sample_astrolabe();
    UiAstrolabe none = a;
    none.show_lokum_flame = false;
    const std::vector<UiCmd> lit = block_diff(draw(a), draw(none));
    a.lokum_flame_lit = false;
    const std::vector<UiCmd> out = block_diff(draw(a), draw(none));
    bool lit_filled = false;
    for (const UiCmd& c : lit) {
        if ((c.kind == UiKind::Line && c.y == c.y2) || (c.kind == UiKind::Circle && c.thickness == 0.0f)) lit_filled = true;
    }
    bool out_filled = false;
    bool out_outline = false;
    for (const UiCmd& c : out) {
        if (c.kind == UiKind::Circle && c.thickness == 0.0f) out_filled = true;
        if (c.kind == UiKind::Arc) out_outline = true;
    }
    ST_EXPECT(lit_filled);
    ST_EXPECT(out_outline);
    ST_EXPECT(!out_filled);
}

ST_TEST(ui_astrolabe_owned_sockets_glow_in_their_band) {
    const UiAstrolabe a = sample_astrolabe();
    const UiList l = draw(a);
    const AstrolabeLayout L = astrolabe_layout(1.0f);
    std::int32_t coloured = 0;
    for (const UiLensSocket& s : a.sockets) {
        const Vec2 p = astrolabe_point(L.centre, L.rim_r, s.hour);
        bool found = false;
        for (const UiCmd& c : l.cmds) {
            if (c.kind == UiKind::Circle && c.thickness == 0.0f && std::fabs(c.x - p.x) < 0.5f && std::fabs(c.y - p.y) < 0.5f &&
                c.color.r == s.color.r && c.color.g == s.color.g && c.color.a > 0.9f) {
                found = true;
            }
        }
        if (found) ++coloured;
        ST_EXPECT_EQ(found, s.owned);
    }
    ST_EXPECT_EQ(coloured, 1);
}

ST_TEST(ui_astrolabe_selector_hops_between_sky_and_sockets) {
    Harness h;
    h.in.astrolabe = sample_astrolabe();
    h.frame();
    const AstrolabeLayout L = astrolabe_layout(1.0f);
    auto selector_at = [&](Vec2 p) {
        for (const UiCmd& c : h.list.cmds) {
            if (c.kind == UiKind::Circle && c.thickness > 0.0f && std::fabs(c.radius - L.selector_r) < 1e-3f &&
                std::fabs(c.x - p.x) < 0.6f && std::fabs(c.y - p.y) < 0.6f) {
                return true;
            }
        }
        return false;
    };
    ST_EXPECT(selector_at(astrolabe_point(L.centre, L.arc_r, 20.0f)));  // Gök: around the sky hand
    h.in.astrolabe.selected = 0;  // the Dawn socket
    for (int i = 0; i < 30; ++i) h.frame();  // ~0.5 s: the hop has landed
    ST_EXPECT(selector_at(astrolabe_point(L.centre, L.rim_r, 6.083f)));
    // while hidden it snaps without animating
    h.in.astrolabe.blend = 0.0f;
    h.in.astrolabe.selected = -1;
    h.frame();
    h.in.astrolabe.blend = 1.0f;
    h.frame();
    ST_EXPECT(selector_at(astrolabe_point(L.centre, L.arc_r, 20.0f)));
}

// ---------------------------------------------------------------- prompts and glyphs

ST_TEST(ui_glyphs_follow_the_last_device) {
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Interact, InputDevice::Keyboard).a, "E");
    // ACTION 2.2: A confirms, X strikes (the fire acts), B is the hands, LB caps, N is the book
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Interact, InputDevice::Gamepad).a, "A");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Strike, InputDevice::Gamepad).a, "X");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Strike, InputDevice::Keyboard).a, "J");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Hands, InputDevice::Gamepad).a, "B");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Hands, InputDevice::Keyboard).a, "E");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Cap, InputDevice::Gamepad).a, "LB");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Cap, InputDevice::Keyboard).a, "K");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Journal, InputDevice::Keyboard).a, "N");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Companion, InputDevice::Keyboard).a, "Q");
    ST_EXPECT_STR(ui_glyph_spec(UiAction::Companion, InputDevice::Gamepad).a, "Y");
    ST_EXPECT(ui_glyph_spec(UiAction::Astrolabe, InputDevice::Gamepad).shape == GlyphShape::Trigger);
    ST_EXPECT(ui_glyph_spec(UiAction::Jump, InputDevice::Keyboard).shape == GlyphShape::SpaceBar);
    ST_EXPECT(ui_glyph_spec(UiAction::ChooseLight, InputDevice::Gamepad).shape == GlyphShape::DpadVertical);
    for (std::int32_t a = 0; a < static_cast<std::int32_t>(UiAction::Count); ++a) {
        for (InputDevice d : {InputDevice::Keyboard, InputDevice::Gamepad}) {
            const GlyphSpec g = ui_glyph_spec(static_cast<UiAction>(a), d);
            ST_EXPECT(ui_glyph_width(g, 30.0f) >= 18.0f);
            UiList l;
            UiCtx c;
            c.out = &l;
            draw_glyph(c, g, 500.0f, 500.0f, 30.0f, ui_brass, 1.0f, 0.5f);
            ST_EXPECT(!l.cmds.empty());
            ST_EXPECT(all_finite(l));
        }
    }
}

ST_TEST(ui_prompt_group_several_inputs_and_fades) {
    Harness h;
    UiPromptEntry move;
    move.action = UiAction::Move;
    move.label = "Yürü";
    UiPromptEntry jump;
    jump.action = UiAction::Jump;
    jump.label = "Zıpla";
    UiPromptEntry strike;
    strike.action = UiAction::Strike;
    h.in.controls.visible = true;
    h.in.controls.entries = {move, jump, strike};
    h.in.controls.chain.active = true;  // the reserved hook draws nothing yet
    h.in.dt = 0.1f;
    h.frame();
    float first_alpha = 0.0f;
    for (const UiCmd& c : h.list.cmds) {
        if (c.kind == UiKind::Text && h.list.text_of(c) == "Yürü") first_alpha = c.color.a;
    }
    ST_EXPECT(first_alpha > 0.3f && first_alpha < 0.6f);  // half way through the 0.2 s fade in
    h.frame();
    std::int32_t labels = 0;
    for (const UiCmd& c : h.list.cmds) {
        if (c.kind == UiKind::Text && (h.list.text_of(c) == "Yürü" || h.list.text_of(c) == "Zıpla") && c.color.a > 0.9f) ++labels;
    }
    ST_EXPECT_EQ(labels, 2);
    // it fades out over 0.3 s after it disappears, keeping its content
    h.in.controls.visible = false;
    h.frame();
    bool still = false;
    for (const UiCmd& c : h.list.cmds) {
        if (c.kind == UiKind::Text && h.list.text_of(c) == "Yürü" && c.color.a > 0.0f) still = true;
    }
    ST_EXPECT(still);
    h.frame();
    h.frame();
    h.frame();
    for (const UiCmd& c : h.list.cmds) ST_EXPECT(!(c.kind == UiKind::Text && h.list.text_of(c) == "Yürü"));
    // the chain hook is reserved: drawing it adds nothing
    UiList l;
    UiCtx c;
    c.out = &l;
    UiChainHook chain;
    chain.active = true;
    chain.count = 5;
    draw_chain_hook(c, chain, 10.0f, 10.0f, 1.0f);
    ST_EXPECT(l.cmds.empty());
}

ST_TEST(ui_kindle_prompt_kinds) {
    for (UiPromptKind k : {UiPromptKind::Match, UiPromptKind::Lens, UiPromptKind::Meet, UiPromptKind::PutOut, UiPromptKind::Other}) {
        UiList l;
        UiCtx c;
        c.out = &l;
        UiKindlePrompt p;
        p.visible = true;
        p.kind = k;
        p.anchor = {800.0f, 600.0f};
        p.tint = Color{1.0f, 0.66f, 0.72f, 1.0f};
        p.hold = 0.5f;
        draw_kindle_prompt(c, p, 1.0f);
        ST_EXPECT(!l.cmds.empty());
        ST_EXPECT(all_finite(l));
        for (const UiCmd& cmd : l.cmds) ST_EXPECT(cmd.y < 600.0f + 1.0f);  // above the thing
        bool tinted = false;
        for (const UiCmd& cmd : l.cmds) {
            if (cmd.color.r == p.tint.r && cmd.color.g == p.tint.g && cmd.color.b == p.tint.b) tinted = true;
        }
        ST_EXPECT_EQ(tinted, k == UiPromptKind::Lens || k == UiPromptKind::Meet);
    }
    UiList l;
    UiCtx c;
    c.out = &l;
    draw_kindle_prompt(c, UiKindlePrompt{}, 1.0f);
    ST_EXPECT(l.cmds.empty());
}

// ---------------------------------------------------------------- title card, notebook

ST_TEST(ui_title_card_capitals_by_table_and_timing) {
    Harness h;
    h.in.title_numeral = "P";
    h.in.title_place = "Saatli";
    h.in.title_hour = "05.17";
    h.in.title_t = 2.0f;
    h.frame();
    bool found = false;
    for (const UiCmd& c : h.list.cmds) {
        if (c.kind == UiKind::Text && h.list.text_of(c) == "SAATLİ" && c.font == FontId::Title && c.letter_spacing_px > 10.0f) found = true;
    }
    ST_EXPECT(found);
    h.in.settings.language = "en";
    h.frame();
    found = false;
    for (const UiCmd& c : h.list.cmds) {
        if (c.kind == UiKind::Text && h.list.text_of(c) == "SAATLI") found = true;
    }
    ST_EXPECT(found);
    for (float t : {-1.0f, 5.1f}) {
        h.in.title_t = t;
        h.frame();
        for (const UiCmd& c : h.list.cmds) ST_EXPECT(c.kind != UiKind::Text);
    }
}

ST_TEST(ui_notebook_timing_and_voice_rules) {
    ST_EXPECT_NEAR(notebook_line_ink(0.5f, 0.8f, 2.0f), 0.0f, 1e-6f);
    ST_EXPECT_NEAR(notebook_line_ink(1.8f, 0.8f, 2.0f), 0.5f, 1e-6f);
    ST_EXPECT_NEAR(notebook_line_ink(9.0f, 0.8f, 2.0f), 1.0f, 1e-6f);
    ST_EXPECT_NEAR(notebook_line_ink(1.0f, 0.8f, 0.0f), 1.0f, 1e-6f);
    ST_EXPECT_NEAR(notebook_line_ink(std::nanf(""), 0.8f, 2.0f), 0.0f, 1e-6f);
    ST_EXPECT_NEAR(notebook_subtitle_alpha(0.7f, 0.8f), 0.0f, 1e-6f);
    ST_EXPECT_NEAR(notebook_subtitle_alpha(2.0f, 0.8f), 1.0f, 1e-6f);
    Settings s;
    ST_EXPECT(!notebook_needs_subtitle(s));  // Turkish text, Turkish voice
    s.language = "en";
    ST_EXPECT(notebook_needs_subtitle(s));   // English text, Turkish voice: subtitles
    s.subtitles = false;
    ST_EXPECT(!notebook_needs_subtitle(s));
    std::string out;
    auto only_tr = [](std::string_view id) { return id == "vo_sat_1_tr"; };
    notebook_voice_sound("vo_sat_1", "en", only_tr, out);
    ST_EXPECT_STR(out, "vo_sat_1_tr");  // Turkish first
    notebook_voice_sound("vo_sat_1", "tr", only_tr, out);
    ST_EXPECT_STR(out, "vo_sat_1_tr");
    notebook_voice_sound("vo_sat_1", "en", [](std::string_view) { return true; }, out);
    ST_EXPECT_STR(out, "vo_sat_1_en");
    notebook_voice_sound("", "en", only_tr, out);
    ST_EXPECT(out.empty());
}

ST_TEST(ui_notebook_page_layout_is_stable_while_lines_appear) {
    UiNotebook n;
    n.visible = true;
    n.alpha = 1.0f;
    n.heading = "Kule Saati";
    for (const char* t : {"Kule saati her sabah kurulur, gün ağarırken.", "Kırk iki tur. Son turu zorlama, elin anlar.",
                          "Cuma günleri iki damla yağ.", "Ayarı güneşe göre yap, kimsenin saatine göre değil.",
                          "Fırıncı dörtte kalkar. Kedi akşamüstü fırının kapısında olur.", "Kurulmazsa durur. Bu kadar."}) {
        UiNotebookLine l;
        l.text = t;
        n.lines.push_back(l);
    }
    auto first_line_pos = [&](float ink_second) {
        n.lines[0].ink = 1.0f;
        n.lines[1].ink = ink_second;
        UiList list;
        UiCtx c;
        c.out = &list;
        draw_notebook(c, n);
        for (const UiCmd& cmd : list.cmds) {
            if (cmd.kind == UiKind::Text && cmd.font == FontId::Hand && list.text_of(cmd).substr(0, 4) == "Kule" &&
                list.text_of(cmd) != "Kule Saati") {
                return Vec2{cmd.y, cmd.size_px};
            }
        }
        return Vec2{-1.0f, -1.0f};
    };
    const Vec2 a = first_line_pos(0.0f);
    const Vec2 b = first_line_pos(1.0f);
    ST_EXPECT(a.x > 0.0f);
    ST_EXPECT_EQ(a.x, b.x);
    ST_EXPECT_EQ(a.y, b.y);
    // every written piece stays inside the page (60 % of the screen height, centred)
    for (auto& l : n.lines) l.ink = 1.0f;
    UiList list;
    UiCtx c;
    c.out = &list;
    draw_notebook(c, n);
    const float page_bottom = (ui_height - ui_height * 0.6f) * 0.5f - 34.0f + ui_height * 0.6f;
    for (const UiCmd& cmd : list.cmds) {
        if (cmd.kind == UiKind::Text && cmd.font == FontId::Hand) ST_EXPECT(cmd.y + cmd.size_px < page_bottom);
    }
}

ST_TEST(ui_notebook_close_and_subtitle) {
    Harness h;
    h.in.notebook.visible = true;
    h.in.notebook.alpha = 1.0f;
    UiNotebookLine l;
    l.text = "Fenerini söndüremedim.";
    l.ink = 1.0f;
    l.subtitle = "I couldn't put out his lantern.";
    l.subtitle_alpha = 1.0f;
    h.in.notebook.lines.push_back(l);
    h.in.notebook.lale_hand = true;
    h.press(Button::Interact);
    ST_EXPECT(!h.out.notebook_closed);  // not before can_close
    h.in.notebook.can_close = true;
    h.press(Button::Interact);
    ST_EXPECT(h.out.notebook_closed);
    bool sub = false;
    bool her_hand = false;
    for (const UiCmd& c : h.list.cmds) {
        if (c.kind == UiKind::Text && h.list.text_of(c) == "I couldn't put out his lantern." && c.font == FontId::Ui) sub = true;
        if (c.kind == UiKind::Text && c.font == FontId::HandLale) her_hand = true;
    }
    ST_EXPECT(sub);
    ST_EXPECT(her_hand);
}

// ---------------------------------------------------------------- menus

ST_TEST(ui_pause_menu_navigation) {
    Harness h;
    h.press(Button::Pause);
    ST_EXPECT(h.ui.screen() == MenuScreen::Pause);
    ST_EXPECT(h.out.blocks_world);
    ST_EXPECT_EQ(h.ui.cursor(), 0);
    h.press(Button::Up);  // wraps to Quit
    ST_EXPECT_EQ(h.ui.cursor(), static_cast<std::int32_t>(PauseItem::Quit));
    h.press(Button::Down);
    h.press(Button::Down);  // Language
    ST_EXPECT_EQ(h.ui.cursor(), static_cast<std::int32_t>(PauseItem::Language));
    h.press(Button::Right);
    ST_EXPECT(h.out.settings_changed);
    ST_EXPECT_STR(h.out.settings.language, "en");
    // volume: left / right in steps of a tenth, clamped
    for (int i = 0; i < 4; ++i) h.press(Button::Down);  // VolumeMaster
    ST_EXPECT_EQ(h.ui.cursor(), static_cast<std::int32_t>(PauseItem::VolumeMaster));
    h.press(Button::Right);
    ST_EXPECT(!h.out.settings_changed);  // already 1.0
    h.press(Button::Left);
    ST_EXPECT_NEAR(h.out.settings.volume_master, 0.9f, 1e-6f);
    // quit asks first; "no" is the default
    h.press(Button::Up);
    for (int i = 0; i < 5; ++i) h.press(Button::Up);
    ST_EXPECT_EQ(h.ui.cursor(), static_cast<std::int32_t>(PauseItem::Quit));
    h.press(Button::Interact);
    ST_EXPECT(h.ui.confirming());
    h.press(Button::Interact);  // "no"
    ST_EXPECT(!h.ui.confirming());
    ST_EXPECT(!h.out.quit);
    h.press(Button::Interact);
    h.press(Button::Left);  // to "yes"
    h.press(Button::Interact);
    ST_EXPECT(h.out.quit);
    // Back closes the confirmation, then the menu
    Harness g;
    g.press(Button::Pause);
    g.press(Button::Up);
    g.press(Button::Interact);
    g.press(Button::Back);
    ST_EXPECT(!g.ui.confirming() && g.ui.screen() == MenuScreen::Pause);
    g.press(Button::Back);
    ST_EXPECT(g.ui.screen() == MenuScreen::None);
    ST_EXPECT(g.out.resume);
    // menus do not open when the game forbids them
    Harness k;
    k.in.allow_menus = false;
    k.press(Button::Pause);
    ST_EXPECT(k.ui.screen() == MenuScreen::None);
}

ST_TEST(ui_pause_menu_pointer) {
    Harness h;
    h.press(Button::Pause);
    const UiRect row = pause_item_rect(static_cast<std::int32_t>(PauseItem::Subtitles));
    h.in.input.pointer_x = row.x + 20.0f;
    h.in.input.pointer_y = row.y + row.h * 0.5f;
    h.frame();
    ST_EXPECT_EQ(h.ui.cursor(), static_cast<std::int32_t>(PauseItem::Subtitles));
    h.in.input.pointer_click = true;
    h.frame();
    h.in.input.pointer_click = false;
    ST_EXPECT(h.out.settings_changed);
    ST_EXPECT(!h.out.settings.subtitles);
    // a click on a slider sets the volume where it lands (in twentieths)
    const UiRect s = pause_slider_rect(static_cast<std::int32_t>(PauseItem::VolumeMusic));
    h.in.input.pointer_x = s.x + s.w * 0.25f;
    h.in.input.pointer_y = s.y + s.h * 0.5f;
    h.in.input.pointer_click = true;
    h.frame();
    ST_EXPECT(h.out.settings_changed);
    ST_EXPECT_NEAR(h.out.settings.volume_music, 0.25f, 1e-6f);
    // a pointer that does not move does not steal the keyboard's selection
    h.in.input.pointer_click = false;
    h.frame();
    h.press(Button::Up);
    ST_EXPECT_EQ(h.ui.cursor(), static_cast<std::int32_t>(PauseItem::VolumeMusic) - 1);
    h.frame();
    ST_EXPECT_EQ(h.ui.cursor(), static_cast<std::int32_t>(PauseItem::VolumeMusic) - 1);
}

ST_TEST(ui_journal_and_language_choice) {
    Harness h;
    for (int i = 0; i < 3; ++i) {
        UiJournalChapter ch;
        ch.id = i == 0 ? "prologue" : (i == 1 ? "kapadokya" : "nil");
        ch.numeral = i == 0 ? "P" : (i == 1 ? "I" : "IV");
        ch.place = "x";
        ch.hour = static_cast<float>(5 + 3 * i);
        ch.current = i == 1;
        h.in.journal_chapters.push_back(ch);
    }
    h.press(Button::Journal);
    ST_EXPECT(h.ui.screen() == MenuScreen::Journal);
    ST_EXPECT(h.ui.journal_tab() == JournalTab::Map);
    h.press(Button::Right);
    ST_EXPECT(h.ui.journal_tab() == JournalTab::Pages);
    h.press(Button::Left);
    h.press(Button::Left);
    ST_EXPECT(h.ui.journal_tab() == JournalTab::Lenses);  // wraps
    const UiRect tab = journal_tab_rect(1);
    h.in.input.pointer_x = tab.x + 10.0f;
    h.in.input.pointer_y = tab.y + 10.0f;
    h.in.input.pointer_click = true;
    h.frame();
    h.in.input.pointer_click = false;
    ST_EXPECT(h.ui.journal_tab() == JournalTab::Pages);
    ST_EXPECT(all_finite(h.list));
    h.press(Button::Journal);
    ST_EXPECT(h.ui.screen() == MenuScreen::None);

    Harness g;
    g.ui.open(MenuScreen::Language);
    g.frame();
    ST_EXPECT(g.out.blocks_world);
    bool both = false;
    std::int32_t names = 0;
    for (const UiCmd& c : g.list.cmds) {
        if (c.kind == UiKind::Text && (g.list.text_of(c) == "Türkçe" || g.list.text_of(c) == "English")) ++names;
    }
    both = names == 2;
    ST_EXPECT(both);
    g.press(Button::Right);
    g.press(Button::Interact);
    ST_EXPECT(g.out.language_chosen);
    ST_EXPECT_STR(g.out.settings.language, "en");
    ST_EXPECT_STR(g.out.settings.voice_language, "tr");  // the recorded voice stays Turkish: subtitles do the rest
    ST_EXPECT(g.ui.screen() == MenuScreen::None);
}

// ---------------------------------------------------------------- determinism, robustness

ST_TEST(ui_layout_is_deterministic) {
    auto build = []() {
        Harness h;
        h.in.astrolabe = sample_astrolabe();
        h.in.astrolabe.sockets[2].pulse = true;
        h.in.title_t = 1.0f;
        h.in.title_place = "Kapadokya";
        h.in.caption = "Ateş, yakıldığı saati unutmaz.";
        h.in.caption_alpha = 1.0f;
        h.in.letterbox = 0.5f;
        for (int i = 0; i < 20; ++i) h.frame();
        return h.list;
    };
    const UiList a = build();
    const UiList b = build();
    ST_EXPECT_EQ(a.cmds.size(), b.cmds.size());
    ST_EXPECT(a.text == b.text);
    for (std::size_t i = 0; i < a.cmds.size() && i < b.cmds.size(); ++i) ST_EXPECT(same_cmd(a.cmds[i], b.cmds[i]));
}

ST_TEST(ui_garbage_input_never_produces_nan) {
    Rng rng(9u, 3u);
    const float nan = std::nanf("");
    auto junk = [&]() {
        switch (rng.below(5u)) {
            case 0: return nan;
            case 1: return rng.range(-1e6f, 1e6f);
            case 2: return 3.0e38f;
            default: return rng.range(-2.0f, 30.0f);
        }
    };
    for (int round = 0; round < 200; ++round) {
        Harness h;
        h.in.dt = junk();
        h.in.astrolabe = sample_astrolabe();
        h.in.astrolabe.blend = junk();
        h.in.astrolabe.sky_t = junk();
        h.in.astrolabe.arc_lo = junk();
        h.in.astrolabe.arc_hi = junk();
        h.in.astrolabe.lokum_flame_hour = junk();
        h.in.astrolabe.notch_hour = junk();
        h.in.astrolabe.selected = static_cast<std::int32_t>(rng.below(40u)) - 20;
        h.in.title_t = junk();
        h.in.title_place = "Saatli";
        h.in.fade = junk();
        h.in.letterbox = junk();
        h.in.caption = "x";
        h.in.caption_alpha = junk();
        h.in.kindle_prompt.visible = true;
        h.in.kindle_prompt.kind = UiPromptKind::Lens;
        h.in.kindle_prompt.anchor = {junk(), junk()};
        h.in.kindle_prompt.hold = junk();
        h.in.input.pointer_x = junk();
        h.in.input.pointer_y = junk();
        h.in.input.pointer_click = rng.below(2u) == 1u;
        h.in.input.pressed = rng.next_u32();
        for (int i = 0; i < 3; ++i) h.frame();
        ST_EXPECT(all_finite(h.list));
    }
}
