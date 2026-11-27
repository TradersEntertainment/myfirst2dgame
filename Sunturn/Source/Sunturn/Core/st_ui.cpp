// st_ui.cpp - Owner: M4. Draw-list primitives, the astrolabe's geometry, input glyphs and the
// in-play widgets (title card, prompts, kindle prompt, astrolabe, notebook page, captions,
// bubble, letterbox, debug). The menus and the journal are in st_ui_menus.cpp.
#include "st_ui.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "st_curve.h"
#include "st_loc.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_str.h"
#include "st_text.h"

namespace st {

// ================================================================ primitives

namespace {
UiCmd& push(UiList& out, UiKind k) {
    out.cmds.emplace_back();
    out.cmds.back().kind = k;
    return out.cmds.back();
}
float fin(float v) { return is_finite(v) ? v : 0.0f; }
// Widgets anchored far outside the canvas are skipped (and NaN anchors never reach a loop).
bool on_canvas(float x, float y) {
    return is_finite(x) && is_finite(y) && x > -2000.0f && x < ui_width + 2000.0f && y > -2000.0f && y < ui_height + 2000.0f;
}
}  // namespace

Color ui_fade(Color c, float alpha) {
    c.a = clamp01(c.a * (is_finite(alpha) ? alpha : 0.0f));
    return c;
}

Color ui_from_linear(Color linear) {
    auto f = [](float v) {
        const float x = clamp01(is_finite(v) ? v : 0.0f);
        return x <= 0.0031308f ? 12.92f * x : 1.055f * std::pow(x, 1.0f / 2.4f) - 0.055f;
    };
    return Color{f(linear.r), f(linear.g), f(linear.b), clamp01(linear.a)};
}

void ui_rect(UiList& out, float x, float y, float w, float h, Color c) {
    UiCmd& cmd = push(out, UiKind::Rect);
    cmd.x = fin(x);
    cmd.y = fin(y);
    cmd.w = fin(w);
    cmd.h = fin(h);
    cmd.color = c;
}
void ui_rect_outline(UiList& out, float x, float y, float w, float h, Color c, float thickness) {
    ui_rect(out, x, y, w, h, c);
    out.cmds.back().thickness = max_of(fin(thickness), 0.1f);
}
void ui_round_rect(UiList& out, float x, float y, float w, float h, float radius, Color c, float thickness) {
    UiCmd& cmd = push(out, UiKind::RoundRect);
    cmd.x = fin(x);
    cmd.y = fin(y);
    cmd.w = fin(w);
    cmd.h = fin(h);
    cmd.radius = fin(radius);
    cmd.color = c;
    cmd.thickness = fin(thickness);
}
void ui_line(UiList& out, float x0, float y0, float x1, float y1, float thickness, Color c) {
    UiCmd& cmd = push(out, UiKind::Line);
    cmd.x = fin(x0);
    cmd.y = fin(y0);
    cmd.x2 = fin(x1);
    cmd.y2 = fin(y1);
    cmd.thickness = fin(thickness);
    cmd.color = c;
}
void ui_arc(UiList& out, float cx, float cy, float radius, float a0, float a1, float thickness, Color c) {
    UiCmd& cmd = push(out, UiKind::Arc);
    cmd.x = fin(cx);
    cmd.y = fin(cy);
    cmd.radius = fin(radius);
    cmd.a0 = fin(a0);
    cmd.a1 = fin(a1);
    cmd.thickness = fin(thickness);
    cmd.color = c;
}
void ui_circle(UiList& out, float cx, float cy, float radius, Color c, float thickness) {
    UiCmd& cmd = push(out, UiKind::Circle);
    cmd.x = fin(cx);
    cmd.y = fin(cy);
    cmd.radius = fin(radius);
    cmd.color = c;
    cmd.thickness = fin(thickness);
}
void ui_image(UiList& out, NameId image, float x, float y, float w, float h, Color tint, float angle_deg) {
    UiCmd& cmd = push(out, UiKind::Image);
    cmd.image = image;
    cmd.x = fin(x);
    cmd.y = fin(y);
    cmd.w = fin(w);
    cmd.h = fin(h);
    cmd.color = tint;
    cmd.angle_deg = fin(angle_deg);
}
void ui_text(UiList& out, std::string_view utf8, FontId font, float size_px, float x, float y, UiAlign align, Color c,
             float letter_spacing_px) {
    UiCmd& cmd = push(out, UiKind::Text);
    cmd.text_offset = static_cast<std::uint32_t>(out.text.size());
    cmd.text_length = static_cast<std::uint32_t>(utf8.size());
    out.text.append(utf8.data(), utf8.size());
    cmd.font = font;
    cmd.size_px = fin(size_px);
    cmd.x = fin(x);
    cmd.y = fin(y);
    cmd.align = align;
    cmd.color = c;
    cmd.letter_spacing_px = fin(letter_spacing_px);
}
void ui_clip_push(UiList& out, float x, float y, float w, float h) {
    UiCmd& cmd = push(out, UiKind::ClipPush);
    cmd.x = fin(x);
    cmd.y = fin(y);
    cmd.w = fin(w);
    cmd.h = fin(h);
}
void ui_clip_pop(UiList& out) { push(out, UiKind::ClipPop); }

// ================================================================ text helpers

namespace {
// Text y is the top of the line box; the baseline sits 0.8 em below it (DATA_FORMATS 9 U).
// Capitals are 0.66 em tall, so a capital centred on cy starts 0.47 em above it.
float cap_top(float cy, float size) { return cy - 0.47f * size; }

float text_w(const UiCtx& c, FontId f, float size, std::string_view s, float ls) {
    if (c.measure == nullptr) return TextMeasurer::approx_width(f, size, s, ls);
    return c.measure->width(f, size, s, ls);
}
bool image_ok(const UiCtx& c, std::string_view id) {
    if (id.empty() || c.intern == nullptr || !*c.intern) return false;
    if (c.has_image != nullptr && *c.has_image) return (*c.has_image)(id);
    return true;
}
void image(UiCtx& c, std::string_view id, float x, float y, float w, float h, Color tint) {
    ui_image(*c.out, (*c.intern)(id), x, y, w, h, tint, 0.0f);
}
}  // namespace

void ui_text_halo(UiCtx& c, std::string_view utf8, FontId font, float size_px, float x, float y, UiAlign align, Color color,
                  float letter_spacing_px, float strength) {
    if (utf8.empty() || color.a <= 0.0f) return;
    const float k = clamp01(strength) * color.a;
    if (k > 0.0f) {
        // Two soft rings of shadow copies: a halo, not an outline (ART_DIRECTION 10: no box).
        const float r1 = max_of(1.2f, size_px * 0.045f);
        const float r2 = r1 * 2.2f;
        const float d = 0.7071f;
        const float offs[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {d, d}, {-d, d}, {d, -d}, {-d, -d}};
        for (const auto& o : offs) {
            ui_text(*c.out, utf8, font, size_px, x + o[0] * r2, y + o[1] * r2, align, ui_fade(ui_shadow, 0.10f * k),
                    letter_spacing_px);
        }
        for (const auto& o : offs) {
            ui_text(*c.out, utf8, font, size_px, x + o[0] * r1, y + o[1] * r1, align, ui_fade(ui_shadow, 0.16f * k),
                    letter_spacing_px);
        }
    }
    ui_text(*c.out, utf8, font, size_px, x, y, align, color, letter_spacing_px);
}

float ui_text_block(UiCtx& c, std::string_view utf8, FontId font, float size_px, float x, float y, float max_width,
                    UiAlign align, Color color, float halo, float line_height_px) {
    std::vector<TextLine> local;
    std::vector<TextLine>& lines = c.lines != nullptr ? *c.lines : local;
    TextMeasurer fallback;
    const TextMeasurer& m = c.measure != nullptr ? *c.measure : fallback;
    wrap_text(m, font, size_px, 0.0f, utf8, max_width, lines);
    const float lh = line_height_px > 0.0f ? line_height_px : m.line_height(font, size_px);
    float yy = y;
    for (const TextLine& l : lines) {
        ui_text_halo(c, utf8.substr(l.offset, l.length), font, size_px, x, yy, align, color, 0.0f, halo);
        yy += lh;
    }
    return yy - y;
}

// ================================================================ astrolabe geometry

float astrolabe_angle_deg(float hour) {
    const float h = is_finite(hour) ? wrap(hour, 24.0f) : 0.0f;
    return wrap(90.0f + 15.0f * h, 360.0f);
}

Vec2 astrolabe_point(Vec2 centre, float radius, float hour) {
    const float a = astrolabe_angle_deg(hour) * deg_to_rad;
    return {centre.x + radius * std::cos(a), centre.y + radius * std::sin(a)};
}

void astrolabe_arc_angles(float lo, float hi, float& a0, float& sweep) {
    const float l = is_finite(lo) ? lo : 0.0f;
    const float h = is_finite(hi) ? hi : l;
    float span = h - l;
    if (span < 0.0f) span = wrap(span, 24.0f);  // 22.5 -> 1.5 means across midnight
    a0 = astrolabe_angle_deg(l);
    sweep = clamp_of(span, 0.0f, 24.0f) * 15.0f;
}

bool astrolabe_arc_contains(float lo, float hi, float h) {
    if (!is_finite(lo) || !is_finite(hi) || !is_finite(h)) return false;
    float span = hi - lo;
    if (span < 0.0f) span = wrap(span, 24.0f);
    if (span >= 24.0f) return true;
    const float d = wrap(h - lo, 24.0f);
    return d <= span + 1e-4f;
}

AstrolabeLayout astrolabe_layout(float blend) {
    AstrolabeLayout l;
    const float e = ease(Ease::OutCubic, clamp01(fin(blend)));
    l.alpha = e;
    l.scale = 0.92f + 0.08f * e;
    l.centre = {236.0f - 36.0f * (1.0f - e), 836.0f + 30.0f * (1.0f - e)};
    l.arc_r = 112.0f * l.scale;
    l.rim_r = l.arc_r + 26.0f * l.scale;
    l.socket_r = 9.0f * l.scale;
    l.selector_r = 15.0f * l.scale;
    return l;
}

// ================================================================ small drawings

namespace {

// An engraved hairline: a dark line half a pixel below, then the brass.
void engraved_arc(UiCtx& c, Vec2 o, float r, float a0, float a1, float th, Color col) {
    ui_arc(*c.out, o.x, o.y + 0.9f, r, a0, a1, th, ui_fade(ui_shadow, 0.35f * col.a));
    ui_arc(*c.out, o.x, o.y, r, a0, a1, th, col);
}
void engraved_line(UiCtx& c, float x0, float y0, float x1, float y1, float th, Color col) {
    ui_line(*c.out, x0, y0 + 0.9f, x1, y1 + 0.9f, th, ui_fade(ui_shadow, 0.35f * col.a));
    ui_line(*c.out, x0, y0, x1, y1, th, col);
}
Vec2 polar(Vec2 o, float r, float deg) {
    const float a = deg * deg_to_rad;
    return {o.x + r * std::cos(a), o.y + r * std::sin(a)};
}

// A filled teardrop by horizontal strokes (the draw list has no polygon): a round body of
// radius r centred at (cx, cy) rising to a point at cy - height.
void fill_teardrop(UiCtx& c, float cx, float cy, float r, float height, Color col) {
    // strokes are 1 px apart: refuse coordinates where that would never end
    if (!is_finite(cx) || !is_finite(cy) || abs_of(cx) > 1.0e5f || abs_of(cy) > 1.0e5f || !(r > 0.0f) || r > 500.0f ||
        !(height > 0.0f) || height > 1000.0f) {
        return;
    }
    const float top = cy - height;
    const float bottom = cy + r;
    const float step = 1.0f;
    for (float y = top + 0.5f; y < bottom; y += step) {
        float half = 0.0f;
        if (y >= cy) {
            const float dy = y - cy;
            half = std::sqrt(max_of(0.0f, r * r - dy * dy));
        } else {
            // Above the centre: the flank curves in from the full radius to the tip.
            const float k = (cy - y) / max_of(height, 1e-3f);  // 0 at the centre .. 1 at the tip
            half = r * std::pow(max_of(0.0f, 1.0f - k), 0.85f) * (1.0f - 0.25f * k * (1.0f - k));
        }
        if (half > 0.05f) ui_line(*c.out, cx - half, y, cx + half, y, step * 1.06f, col);
    }
}
void outline_teardrop(UiCtx& c, float cx, float cy, float r, float height, Color col, float th) {
    // The round part from the left flank under the body to the right flank, then two strokes to the tip.
    ui_arc(*c.out, cx, cy, r, -10.0f, 190.0f, th, col);
    const float tip_y = cy - height;
    const std::int32_t n = 6;
    float px = cx + r;
    float py = cy;
    float qx = cx - r;
    float qy = cy;
    for (std::int32_t i = 1; i <= n; ++i) {
        const float k = static_cast<float>(i) / static_cast<float>(n);
        const float y = cy - k * (cy - tip_y);
        const float half = r * std::pow(max_of(0.0f, 1.0f - k), 0.85f) * (1.0f - 0.25f * k * (1.0f - k));
        ui_line(*c.out, px, py, cx + half, y, th, col);
        ui_line(*c.out, qx, qy, cx - half, y, th, col);
        px = cx + half;
        py = y;
        qx = cx - half;
        qy = y;
    }
}

}  // namespace

void draw_flame_glyph(UiCtx& c, float cx, float base_y, float height, Color color, bool lit, float alpha) {
    if (alpha <= 0.0f) return;
    const float r = height * 0.30f;
    const float cy = base_y - r;
    if (lit) {
        ui_circle(*c.out, cx, cy - height * 0.12f, height * 0.5f, ui_fade(color, 0.08f * alpha), 0.0f);  // soft light
        fill_teardrop(c, cx, cy, r, height - r, ui_fade(color, 0.95f * alpha));
        fill_teardrop(c, cx, cy + r * 0.25f, r * 0.45f, (height - r) * 0.45f, ui_fade(ui_flame_core, 0.95f * alpha));
    } else {
        outline_teardrop(c, cx, cy, r, height - r, ui_fade(color, 0.85f * alpha), 1.2f);
    }
}

void draw_sun_disc(UiCtx& c, float cx, float cy, float r, Color color, float alpha) {
    ui_circle(*c.out, cx, cy, r * 1.9f, ui_fade(color, 0.08f * alpha), 0.0f);
    ui_circle(*c.out, cx, cy + 0.9f, r * 0.62f, ui_fade(ui_shadow, 0.3f * alpha), 0.0f);
    ui_circle(*c.out, cx, cy, r * 0.62f, ui_fade(color, alpha), 0.0f);
    ui_circle(*c.out, cx, cy, r * 0.9f, ui_fade(color, 0.85f * alpha), 1.1f);
    for (std::int32_t i = 0; i < 12; ++i) {
        const float a = static_cast<float>(i) * 30.0f + 15.0f;
        const float len = (i % 2 == 0) ? 1.55f : 1.3f;
        const Vec2 p0 = polar({cx, cy}, r * 1.08f, a);
        const Vec2 p1 = polar({cx, cy}, r * len, a);
        ui_line(*c.out, p0.x, p0.y, p1.x, p1.y, 1.0f, ui_fade(color, 0.85f * alpha));
    }
}

void draw_moon_disc(UiCtx& c, float cx, float cy, float r, Color color, float alpha) {
    // Crescent lit on the left: outer circle r, inner circle 0.875 r offset 0.5 r to the right.
    ui_circle(*c.out, cx, cy, r * 1.9f, ui_fade(color, 0.07f * alpha), 0.0f);
    const float d = 0.5f * r;
    const float r2 = 0.875f * r;
    const float xi = (d * d + r * r - r2 * r2) / (2.0f * d);
    const float a_outer = std::atan2(std::sqrt(max_of(0.0f, r * r - xi * xi)), xi) * rad_to_deg;  // ~61
    const float a_inner = std::atan2(std::sqrt(max_of(0.0f, r * r - xi * xi)), xi - d) * rad_to_deg;  // ~91
    // fill: strokes of the crescent's body
    for (std::int32_t i = 0; i < 4; ++i) {
        const float k = (static_cast<float>(i) + 0.5f) / 4.0f;
        ui_arc(*c.out, cx - 0.12f * r * k, cy, r * (0.95f - 0.12f * k), a_outer + 18.0f + 10.0f * k,
               360.0f - a_outer - 18.0f - 10.0f * k, max_of(1.0f, 0.16f * r), ui_fade(color, 0.85f * alpha));
    }
    ui_arc(*c.out, cx, cy, r, a_outer, 360.0f - a_outer, 1.1f, ui_fade(color, alpha));
    ui_arc(*c.out, cx + d, cy, r2, a_inner, 360.0f - a_inner, 1.1f, ui_fade(color, alpha));
}

void draw_lens_bead(UiCtx& c, float cx, float cy, float r, Color glass, bool owned, Color rim, float alpha) {
    if (alpha <= 0.0f) return;
    if (owned) {
        ui_circle(*c.out, cx, cy, r * 1.75f, ui_fade(glass, 0.14f * alpha), 0.0f);
        ui_circle(*c.out, cx, cy, r * 0.82f, ui_fade(glass, 0.95f * alpha), 0.0f);
        Color deep = glass;
        deep.r *= 0.62f;
        deep.g *= 0.62f;
        deep.b *= 0.62f;
        ui_arc(*c.out, cx, cy, r * 0.58f, 20.0f, 160.0f, r * 0.34f, ui_fade(deep, 0.55f * alpha));  // shade below
        ui_circle(*c.out, cx - r * 0.3f, cy - r * 0.32f, max_of(1.0f, r * 0.2f), ui_fade(ui_bone, 0.9f * alpha), 0.0f);
        ui_circle(*c.out, cx, cy, r, ui_fade(rim, 0.95f * alpha), 1.3f);
    } else {
        const bool on_paper = 0.2126f * rim.r + 0.7152f * rim.g + 0.0722f * rim.b < 0.4f;
        if (!on_paper) ui_circle(*c.out, cx, cy, r * 0.86f, ui_fade(ui_shadow, 0.13f * alpha), 0.0f);  // the empty seat
        ui_circle(*c.out, cx, cy + 0.8f, r, ui_fade(ui_shadow, 0.25f * alpha), 1.2f);
        ui_circle(*c.out, cx, cy, r, ui_fade(rim, 0.5f * alpha), 1.2f);
    }
}

// ================================================================ glyphs

GlyphSpec ui_glyph_spec(UiAction action, InputDevice device) {
    const bool pad = device == InputDevice::Gamepad;
    // ACTION.md 2.2: X strikes and does the fire acts, B is the hands, A jumps and confirms in
    // menus, LB caps (held: put out); keyboard J strikes, E is the hands, K caps, N opens the book.
    switch (action) {
        case UiAction::Move: return pad ? GlyphSpec{GlyphShape::Stick, "", "h"} : GlyphSpec{GlyphShape::KeyPair, "A", "D"};
        case UiAction::Jump: return pad ? GlyphSpec{GlyphShape::FaceButton, "A", ""} : GlyphSpec{GlyphShape::SpaceBar, "", ""};
        case UiAction::Strike: return pad ? GlyphSpec{GlyphShape::FaceButton, "X", ""} : GlyphSpec{GlyphShape::Key, "J", ""};
        case UiAction::Interact: return pad ? GlyphSpec{GlyphShape::FaceButton, "A", ""} : GlyphSpec{GlyphShape::Key, "E", ""};
        case UiAction::Hands: return pad ? GlyphSpec{GlyphShape::FaceButton, "B", ""} : GlyphSpec{GlyphShape::Key, "E", ""};
        case UiAction::Cap: return pad ? GlyphSpec{GlyphShape::Shoulder, "LB", ""} : GlyphSpec{GlyphShape::Key, "K", ""};
        case UiAction::Companion: return pad ? GlyphSpec{GlyphShape::FaceButton, "Y", ""} : GlyphSpec{GlyphShape::Key, "Q", ""};
        case UiAction::Astrolabe: return pad ? GlyphSpec{GlyphShape::Trigger, "LT", ""} : GlyphSpec{GlyphShape::WideKey, "Tab", ""};
        case UiAction::TurnSky: return pad ? GlyphSpec{GlyphShape::ShoulderPair, "LB", "RB"} : GlyphSpec{GlyphShape::KeyPair, "A", "D"};
        case UiAction::ChooseLight: return pad ? GlyphSpec{GlyphShape::DpadVertical, "", ""} : GlyphSpec{GlyphShape::KeyColumn, "W", "S"};
        case UiAction::Hurry: return pad ? GlyphSpec{GlyphShape::Trigger, "RT", ""} : GlyphSpec{GlyphShape::WideKey, "Shift", ""};
        case UiAction::Journal: return pad ? GlyphSpec{GlyphShape::View, "", ""} : GlyphSpec{GlyphShape::Key, "N", ""};
        case UiAction::Pause: return pad ? GlyphSpec{GlyphShape::Menu, "", ""} : GlyphSpec{GlyphShape::WideKey, "Esc", ""};
        case UiAction::Back: return pad ? GlyphSpec{GlyphShape::FaceButton, "B", ""} : GlyphSpec{GlyphShape::WideKey, "Esc", ""};
        case UiAction::Up: return pad ? GlyphSpec{GlyphShape::Stick, "", "v"} : GlyphSpec{GlyphShape::Key, "W", ""};
        case UiAction::Down: return pad ? GlyphSpec{GlyphShape::Stick, "", "v"} : GlyphSpec{GlyphShape::Key, "S", ""};
        case UiAction::Count: break;
    }
    return GlyphSpec{GlyphShape::Key, "?", ""};
}

namespace {
float wide_key_w(std::string_view label, float s) { return TextMeasurer::approx_width(FontId::Ui, s * 0.5f, label, 0.6f) + s * 0.9f; }
}  // namespace

float ui_glyph_width(const GlyphSpec& g, float s) {
    switch (g.shape) {
        case GlyphShape::Key:
        case GlyphShape::FaceButton:
        case GlyphShape::DpadVertical:
        case GlyphShape::View:
        case GlyphShape::Menu: return s;
        case GlyphShape::WideKey: return max_of(wide_key_w(g.a, s), s * 1.3f);
        case GlyphShape::KeyPair: return s * 2.2f;
        case GlyphShape::KeyColumn: return s * 0.8f;
        case GlyphShape::SpaceBar: return s * 2.4f;
        case GlyphShape::MouseLeft:
        case GlyphShape::MouseWheel: return s * 0.66f;
        case GlyphShape::Shoulder: return s * 1.3f;
        case GlyphShape::Trigger: return s * 1.15f;
        case GlyphShape::ShoulderPair: return s * 2.8f;
        case GlyphShape::Stick: return g.b == "h" ? s * 1.9f : s;
    }
    return s;
}

namespace {

void letter(UiCtx& c, std::string_view s, float cx, float cy, float size, Color col) {
    ui_text(*c.out, s, FontId::Ui, size, cx, cap_top(cy, size), UiAlign::Center, col, 0.0f);
}
void chevron(UiCtx& c, float cx, float cy, float size, float dir_deg, Color col) {
    // a small open chevron pointing along dir_deg
    const Vec2 tip = polar({cx, cy}, size * 0.5f, dir_deg);
    const Vec2 a = polar({cx, cy}, size * 0.5f, dir_deg + 140.0f);
    const Vec2 b = polar({cx, cy}, size * 0.5f, dir_deg - 140.0f);
    ui_line(*c.out, a.x, a.y, tip.x, tip.y, 1.3f, col);
    ui_line(*c.out, b.x, b.y, tip.x, tip.y, 1.3f, col);
}
void ring(UiCtx& c, float cx, float cy, float r, Color col, float th) {
    ui_circle(*c.out, cx, cy + 0.9f, r, ui_fade(ui_shadow, 0.3f * col.a), th);
    ui_circle(*c.out, cx, cy, r, col, th);
}
void pill(UiCtx& c, float cx, float cy, float w, float h, float radius, Color col, float th) {
    ui_round_rect(*c.out, cx - w * 0.5f, cy - h * 0.5f + 0.9f, w, h, radius, ui_fade(ui_shadow, 0.3f * col.a), th);
    ui_round_rect(*c.out, cx - w * 0.5f, cy - h * 0.5f, w, h, radius, col, th);
}

}  // namespace

void draw_glyph(UiCtx& c, const GlyphSpec& g, float cx, float cy, float s, Color color, float alpha, float hold) {
    if (!(alpha > 0.0f) || !on_canvas(cx, cy) || !(s > 0.0f) || s > 400.0f) return;
    const Color line = ui_fade(color, alpha);
    // On paper (a dark ink colour) the letters are ink; on the picture they are bone, and a soft
    // shadow under the whole glyph keeps it legible on a bright sky (a halo, not a box).
    const bool on_paper = 0.2126f * color.r + 0.7152f * color.g + 0.0722f * color.b < 0.4f;
    const Color text = on_paper ? line : ui_fade(ui_bone, alpha);
    const float r = s * 0.5f;
    const float th = max_of(1.2f, s * 0.05f);
    const float gw = ui_glyph_width(g, s);
    const bool is_round = g.shape == GlyphShape::Key || g.shape == GlyphShape::FaceButton || g.shape == GlyphShape::View ||
                       g.shape == GlyphShape::Menu || (g.shape == GlyphShape::Stick && g.b != "h");
    if (!on_paper) {
        for (std::int32_t i = 0; i < 3; ++i) {
            const float grow = 4.0f + 4.0f * static_cast<float>(i);
            const float hh = s + grow;
            const float ww = is_round ? hh : gw + grow;
            ui_round_rect(*c.out, cx - ww * 0.5f, cy - hh * 0.5f, ww, hh, hh * 0.5f, ui_fade(ui_shadow, 0.075f * alpha), 0.0f);
        }
    }
    switch (g.shape) {
        case GlyphShape::Key:
            ring(c, cx, cy, r, line, th);
            letter(c, g.a, cx, cy, s * 0.58f, text);
            break;
        case GlyphShape::FaceButton:
            ring(c, cx, cy, r, line, th);
            ui_circle(*c.out, cx, cy, r - 3.0f, ui_fade(color, 0.35f * alpha), 1.0f);
            letter(c, g.a, cx, cy, s * 0.54f, text);
            break;
        case GlyphShape::WideKey: {
            const float w = ui_glyph_width(g, s);
            pill(c, cx, cy, w, s * 0.82f, s * 0.41f, line, th);
            ui_text(*c.out, g.a, FontId::Ui, s * 0.5f, cx, cap_top(cy, s * 0.5f), UiAlign::Center, text, 0.6f);
            break;
        }
        case GlyphShape::KeyPair: {
            const float off = s * 0.6f;
            ring(c, cx - off, cy, r * 0.92f, line, th);
            ring(c, cx + off, cy, r * 0.92f, line, th);
            letter(c, g.a, cx - off, cy, s * 0.52f, text);
            letter(c, g.b, cx + off, cy, s * 0.52f, text);
            break;
        }
        case GlyphShape::KeyColumn: {
            const float off = s * 0.5f;
            ring(c, cx, cy - off, r * 0.78f, line, th);
            ring(c, cx, cy + off, r * 0.78f, line, th);
            letter(c, g.a, cx, cy - off, s * 0.44f, text);
            letter(c, g.b, cx, cy + off, s * 0.44f, text);
            break;
        }
        case GlyphShape::SpaceBar: {
            const float w = s * 2.4f;
            pill(c, cx, cy, w, s * 0.6f, s * 0.3f, line, th);
            const float y = cy + s * 0.04f;
            ui_line(*c.out, cx - s * 0.45f, y, cx + s * 0.45f, y, 1.2f, text);
            ui_line(*c.out, cx - s * 0.45f, y, cx - s * 0.45f, y - s * 0.12f, 1.2f, text);
            ui_line(*c.out, cx + s * 0.45f, y, cx + s * 0.45f, y - s * 0.12f, 1.2f, text);
            break;
        }
        case GlyphShape::MouseLeft:
        case GlyphShape::MouseWheel: {
            const float w = s * 0.64f;
            const float h = s * 0.98f;
            const float x0 = cx - w * 0.5f;
            const float y0 = cy - h * 0.5f;
            pill(c, cx, cy, w, h, w * 0.5f, line, th);
            ui_line(*c.out, x0 + 1.0f, y0 + h * 0.42f, x0 + w - 1.0f, y0 + h * 0.42f, 1.0f, line);
            if (g.shape == GlyphShape::MouseLeft) {
                ui_line(*c.out, cx, y0 + 1.0f, cx, y0 + h * 0.42f, 1.0f, line);
                // the left button, filled with strokes
                for (float x = x0 + w * 0.16f; x < cx - 1.0f; x += 1.0f) {
                    const float t = (cx - x) / (w * 0.5f);
                    const float top = y0 + h * 0.08f + h * 0.18f * t * t;
                    ui_line(*c.out, x, top, x, y0 + h * 0.4f, 1.05f, ui_fade(color, 0.7f * alpha));
                }
            } else {
                ui_round_rect(*c.out, cx - 1.6f, y0 + h * 0.12f, 3.2f, h * 0.2f, 1.6f, text, 0.0f);
            }
            break;
        }
        case GlyphShape::Shoulder:
        case GlyphShape::Trigger: {
            const float w = ui_glyph_width(g, s);
            const float h = g.shape == GlyphShape::Shoulder ? s * 0.62f : s * 0.78f;
            pill(c, cx, cy, w, h, g.shape == GlyphShape::Shoulder ? s * 0.16f : s * 0.32f, line, th);
            ui_text(*c.out, g.a, FontId::Ui, s * 0.42f, cx, cap_top(cy, s * 0.42f), UiAlign::Center, text, 0.8f);
            break;
        }
        case GlyphShape::ShoulderPair: {
            const GlyphSpec one{GlyphShape::Shoulder, g.a, ""};
            const GlyphSpec two{GlyphShape::Shoulder, g.b, ""};
            const float off = s * 0.72f;
            draw_glyph(c, one, cx - off, cy, s, color, alpha, -1.0f);
            draw_glyph(c, two, cx + off, cy, s, color, alpha, -1.0f);
            break;
        }
        case GlyphShape::Stick:
            ring(c, cx, cy, r, line, th);
            ui_circle(*c.out, cx, cy, r * 0.56f, ui_fade(color, 0.5f * alpha), 1.0f);
            ui_circle(*c.out, cx, cy, r * 0.2f, text, 0.0f);
            if (g.b == "h") {
                chevron(c, cx - r - s * 0.28f, cy, s * 0.32f, 180.0f, line);
                chevron(c, cx + r + s * 0.28f, cy, s * 0.32f, 0.0f, line);
            } else if (g.b == "v") {
                chevron(c, cx, cy - r * 0.62f, s * 0.22f, 270.0f, text);
                chevron(c, cx, cy + r * 0.62f, s * 0.22f, 90.0f, text);
            }
            break;
        case GlyphShape::DpadVertical: {
            const float a = s * 0.17f;  // half arm width
            const float l = s * 0.48f;  // arm length from the centre
            const Color col = line;
            // outline of a cross
            ui_line(*c.out, cx - a, cy - l, cx + a, cy - l, th, col);
            ui_line(*c.out, cx - a, cy + l, cx + a, cy + l, th, col);
            ui_line(*c.out, cx - l, cy - a, cx - l, cy + a, th, col);
            ui_line(*c.out, cx + l, cy - a, cx + l, cy + a, th, col);
            ui_line(*c.out, cx - a, cy - l, cx - a, cy - a, th, col);
            ui_line(*c.out, cx + a, cy - l, cx + a, cy - a, th, col);
            ui_line(*c.out, cx - a, cy + l, cx - a, cy + a, th, col);
            ui_line(*c.out, cx + a, cy + l, cx + a, cy + a, th, col);
            ui_line(*c.out, cx - l, cy - a, cx - a, cy - a, th, col);
            ui_line(*c.out, cx - l, cy + a, cx - a, cy + a, th, col);
            ui_line(*c.out, cx + l, cy - a, cx + a, cy - a, th, col);
            ui_line(*c.out, cx + l, cy + a, cx + a, cy + a, th, col);
            chevron(c, cx, cy - l * 0.6f, s * 0.2f, 270.0f, text);
            chevron(c, cx, cy + l * 0.6f, s * 0.2f, 90.0f, text);
            break;
        }
        case GlyphShape::View:
            ring(c, cx, cy, r, line, th);
            ui_rect_outline(*c.out, cx - s * 0.2f, cy - s * 0.14f, s * 0.26f, s * 0.2f, text, 1.0f);
            ui_rect_outline(*c.out, cx - s * 0.06f, cy - s * 0.04f, s * 0.26f, s * 0.2f, text, 1.0f);
            break;
        case GlyphShape::Menu:
            ring(c, cx, cy, r, line, th);
            for (std::int32_t i = -1; i <= 1; ++i) {
                const float y = cy + static_cast<float>(i) * s * 0.12f;
                ui_line(*c.out, cx - s * 0.17f, y, cx + s * 0.17f, y, 1.2f, text);
            }
            break;
    }
    if (hold >= 0.0f) {
        if (is_round) {
            // a ring that fills clockwise from the top
            const float rr = r + 4.0f;
            ui_arc(*c.out, cx, cy, rr, 0.0f, 360.0f, 1.0f, ui_fade(color, 0.25f * alpha));
            if (hold > 0.0f) ui_arc(*c.out, cx, cy, rr, 270.0f, 270.0f + 360.0f * clamp01(hold), 2.2f, ui_fade(ui_brass_bright, alpha));
        } else {
            // wide glyphs: a hairline under the glyph that fills from the left
            const float y = cy + s * 0.62f;
            ui_line(*c.out, cx - gw * 0.5f, y, cx + gw * 0.5f, y, 1.0f, ui_fade(color, 0.3f * alpha));
            if (hold > 0.0f) ui_line(*c.out, cx - gw * 0.5f, y, cx - gw * 0.5f + gw * clamp01(hold), y, 2.2f, ui_fade(ui_brass_bright, alpha));
        }
    }
}

// ================================================================ title card

void draw_title_card(UiCtx& c, const UiInput& in) {
    const float t = in.title_t;
    if (!(t >= 0.0f) || t > 5.0f) return;
    // 0 - 1.4 s in (sine), hold, 3.6 - 5.0 s out. The rule draws itself out from the centre.
    float a = 1.0f;
    if (t < 1.4f) a = ease(Ease::InOutSine, t / 1.4f);
    if (t > 3.6f) a = 1.0f - ease(Ease::InOutSine, (t - 3.6f) / 1.4f);
    const float drift = t / 5.0f;  // letters open very slowly while it stands
    const float cx = ui_width * 0.5f;
    const float cy = ui_height * 0.40f;

    std::string local;
    std::string& caps = c.scratch != nullptr ? *c.scratch : local;
    utf8_to_upper(in.title_place, c.lang, caps);
    const float place_size = 70.0f;
    const float place_ls = 15.0f + 3.0f * drift;
    if (!in.title_numeral.empty()) {
        ui_text_halo(c, in.title_numeral, FontId::Title, 40.0f, cx, cy - 104.0f, UiAlign::Center, ui_fade(ui_brass_bright, a),
                     10.0f + 2.0f * drift, 0.8f);
    }
    // a hair rule with a lozenge, drawn outward
    const float rule = 150.0f * ease(Ease::OutCubic, clamp01((t - 0.3f) / 1.3f));
    const float ry = cy - 44.0f;
    if (rule > 1.0f) {
        const Color br = ui_fade(ui_brass, 0.9f * a);
        ui_line(*c.out, cx - 14.0f - rule, ry + 0.9f, cx - 14.0f, ry + 0.9f, 1.2f, ui_fade(ui_shadow, 0.35f * a));
        ui_line(*c.out, cx + 14.0f, ry + 0.9f, cx + 14.0f + rule, ry + 0.9f, 1.2f, ui_fade(ui_shadow, 0.35f * a));
        ui_line(*c.out, cx - 14.0f - rule, ry, cx - 14.0f, ry, 1.2f, br);
        ui_line(*c.out, cx + 14.0f, ry, cx + 14.0f + rule, ry, 1.2f, br);
        const float d = 5.0f;
        ui_line(*c.out, cx - d, ry, cx, ry - d, 1.2f, br);
        ui_line(*c.out, cx, ry - d, cx + d, ry, 1.2f, br);
        ui_line(*c.out, cx + d, ry, cx, ry + d, 1.2f, br);
        ui_line(*c.out, cx, ry + d, cx - d, ry, 1.2f, br);
    }
    ui_text_halo(c, caps, FontId::Title, place_size, cx + place_ls * 0.5f, cy - 18.0f, UiAlign::Center, ui_fade(ui_bone, a), place_ls,
                 1.0f);
    float y = cy + 76.0f;
    if (!in.title_name.empty()) {
        ui_text_halo(c, in.title_name, FontId::Ui, 34.0f, cx, y, UiAlign::Center, ui_fade(ui_bone, 0.88f * a), 0.5f, 0.9f);
        y += 52.0f;
    }
    if (!in.title_hour.empty()) {
        ui_text_halo(c, in.title_hour, FontId::Ui, 28.0f, cx + 3.0f, y, UiAlign::Center, ui_fade(ui_brass_bright, 0.9f * a), 6.0f,
                     0.8f);
    }
}

// ================================================================ prompts

namespace {
constexpr float prompt_glyph = 30.0f;  // ring diameter (ART_DIRECTION 10: 28 px glyph in a thin ring)
constexpr float prompt_gap = 44.0f;
constexpr float prompt_label_size = 25.0f;

float entry_width(UiCtx& c, const UiPromptEntry& e, InputDevice dev) {
    const GlyphSpec g = ui_glyph_spec(e.action, dev);
    float w = ui_glyph_width(g, prompt_glyph);
    if (!e.label.empty()) w += 12.0f + text_w(c, FontId::Ui, prompt_label_size, e.label, 0.3f);
    return w;
}
}  // namespace

void draw_prompt_group(UiCtx& c, const UiPromptGroup& g, float alpha, bool bottom_row) {
    if (!(alpha > 0.0f) || g.entries.empty() || (!bottom_row && !on_canvas(g.anchor.x, g.anchor.y))) return;
    float total = 0.0f;
    for (std::size_t i = 0; i < g.entries.size(); ++i) {
        total += entry_width(c, g.entries[i], c.device);
        if (i + 1 < g.entries.size()) total += prompt_gap;
    }
    const Vec2 anchor = bottom_row ? Vec2{ui_width * 0.5f, ui_height - 84.0f} : g.anchor;
    float x = anchor.x - total * 0.5f;
    const float cy = anchor.y - prompt_glyph * 0.5f - 6.0f;
    for (std::size_t i = 0; i < g.entries.size(); ++i) {
        const UiPromptEntry& e = g.entries[i];
        const GlyphSpec spec = ui_glyph_spec(e.action, c.device);
        const float gw = ui_glyph_width(spec, prompt_glyph);
        const float ea = alpha * (e.enabled ? 1.0f : 0.4f);
        draw_glyph(c, spec, x + gw * 0.5f, cy, prompt_glyph, ui_brass, ea, e.hold ? e.hold_progress : -1.0f);
        x += gw;
        if (!e.label.empty()) {
            x += 12.0f;
            ui_text_halo(c, e.label, FontId::Ui, prompt_label_size, x, cap_top(cy, prompt_label_size) - 1.0f, UiAlign::Left,
                         ui_fade(ui_bone, 0.92f * ea), 0.3f, 0.9f);
            x += text_w(c, FontId::Ui, prompt_label_size, e.label, 0.3f);
        }
        if (i + 1 < g.entries.size()) {
            // a quiet separator dot between inputs
            ui_circle(*c.out, x + prompt_gap * 0.5f, cy, 1.6f, ui_fade(ui_brass, 0.6f * alpha), 0.0f);
            x += prompt_gap;
        }
    }
    if (bottom_row) draw_chain_hook(c, g.chain, x + 28.0f, cy, alpha);
}

void draw_chain_hook(UiCtx&, const UiChainHook&, float, float, float) {
    // Reserved. The chain indicator of the action layer will be drawn here, after the controls
    // row: small and quiet (GAME_BIBLE 10: no visible count, no score, no meter). ACTION.md decides.
}

void draw_kindle_prompt(UiCtx& c, const UiKindlePrompt& k, float alpha) {
    if (!(alpha > 0.0f) || k.kind == UiPromptKind::None || !on_canvas(k.anchor.x, k.anchor.y)) return;
    // R10 [action]: the fire acts are the strike (X / J); putting out is the cap held (LB / K)
    const GlyphSpec g = ui_glyph_spec(k.kind == UiPromptKind::PutOut ? UiAction::Cap : UiAction::Strike, c.device);
    const bool has_icon = k.kind != UiPromptKind::Other;
    const float icon_w = has_icon ? 22.0f : 0.0f;
    const float gw = ui_glyph_width(g, prompt_glyph);
    const float total = gw + (has_icon ? 10.0f + icon_w : 0.0f);
    const float x = k.anchor.x - total * 0.5f;
    const float cy = k.anchor.y - prompt_glyph * 0.5f - 6.0f;
    const bool holding = k.kind == UiPromptKind::PutOut;
    draw_glyph(c, g, x + gw * 0.5f, cy, prompt_glyph, ui_brass, alpha, holding ? k.hold : -1.0f);
    const float ix = x + gw + 10.0f + icon_w * 0.5f;
    switch (k.kind) {
        case UiPromptKind::Match: {
            // a struck-to-be match: a pale stick leaning right, a dark head
            const Color wood = {0.80f, 0.70f, 0.52f, 1.0f};
            ui_line(*c.out, ix - 6.0f, cy + 10.0f, ix + 4.0f, cy - 6.0f, 2.2f, ui_fade(ui_shadow, 0.35f * alpha));
            ui_line(*c.out, ix - 6.0f, cy + 9.0f, ix + 4.0f, cy - 7.0f, 1.8f, ui_fade(wood, 0.95f * alpha));
            ui_circle(*c.out, ix + 4.8f, cy - 8.2f, 3.0f, ui_fade(Color{0.45f, 0.17f, 0.12f, 1.0f}, alpha), 0.0f);
            break;
        }
        case UiPromptKind::Lens:
            draw_lens_bead(c, ix, cy, 7.5f, k.tint, true, ui_brass, alpha);
            break;
        case UiPromptKind::Meet:
            draw_flame_glyph(c, ix, cy + 10.0f, 20.0f, k.tint, true, alpha);
            break;
        case UiPromptKind::PutOut:
            draw_flame_glyph(c, ix, cy + 10.0f, 20.0f, ui_bone, false, alpha);
            break;
        case UiPromptKind::None:
        case UiPromptKind::Other: break;
    }
}

// ================================================================ the astrolabe

void draw_astrolabe(UiCtx& c, const UiAstrolabe& a, float selector_angle_deg, float selector_radius) {
    const AstrolabeLayout L = astrolabe_layout(a.blend);
    if (L.alpha <= 0.003f) return;
    const float al = L.alpha;
    const Vec2 o = L.centre;
    const float s = L.scale;
    const float sky_h = hour_of(fin(a.sky_t));

    // a soft shade under the instrument so it reads on a bright sky (no edge: many faint steps)
    for (std::int32_t i = 0; i < 8; ++i) {
        const float k = static_cast<float>(i) / 7.0f;
        ui_circle(*c.out, o.x, o.y, L.rim_r + (40.0f - 46.0f * k) * s, ui_fade(ui_shadow, 0.016f * al), 0.0f);
    }
    // the faint body: bezel, hour ticks, the 24 h rim ring, the day's inner track
    engraved_arc(c, o, L.rim_r + 10.0f * s, 0.0f, 360.0f, 1.0f, ui_fade(ui_brass_aged, 0.24f * al));
    for (std::int32_t h = 0; h < 24; ++h) {
        // the sockets mark their own hours: no tick through a bead
        bool socket_here = false;
        for (const UiLensSocket& sk : a.sockets) {
            if (abs_of(hour_delta(sk.hour, static_cast<float>(h))) < 0.4f) socket_here = true;
        }
        if (socket_here) continue;
        const float ang = astrolabe_angle_deg(static_cast<float>(h));
        const bool major = h % 6 == 0;
        const Vec2 p0 = polar(o, L.rim_r + 4.0f * s, ang);
        const Vec2 p1 = polar(o, L.rim_r + (major ? 10.0f : 7.0f) * s, ang);
        ui_line(*c.out, p0.x, p0.y, p1.x, p1.y, 1.0f, ui_fade(ui_brass_aged, (major ? 0.5f : 0.28f) * al));
    }
    engraved_arc(c, o, L.rim_r, 0.0f, 360.0f, 1.5f, ui_fade(ui_brass_aged, 0.36f * al));
    // polished where the thumb turns it (lower left): only a little warmer
    ui_arc(*c.out, o.x, o.y, L.rim_r + 10.0f * s, 122.0f, 172.0f, 1.0f, ui_fade(ui_brass_bright, 0.16f * al));
    ui_arc(*c.out, o.x, o.y, L.arc_r, 0.0f, 360.0f, 1.0f, ui_fade(ui_brass_aged, 0.13f * al));
    // the engraved scale inside the arc: fine dots, every half hour
    for (std::int32_t i = 0; i < 48; ++i) {
        const Vec2 p = polar(o, L.arc_r - 15.0f * s, static_cast<float>(i) * 7.5f);
        ui_circle(*c.out, p.x, p.y, (i % 4 == 0) ? 1.1f : 0.7f, ui_fade(ui_brass_aged, ((i % 4 == 0) ? 0.34f : 0.22f) * al), 0.0f);
    }
    // the horizon (06:00 - 18:00) and the boss
    engraved_line(c, o.x - L.arc_r + 14.0f * s, o.y, o.x - 12.0f * s, o.y, 1.0f, ui_fade(ui_brass_aged, 0.22f * al));
    engraved_line(c, o.x + 12.0f * s, o.y, o.x + L.arc_r - 14.0f * s, o.y, 1.0f, ui_fade(ui_brass_aged, 0.22f * al));

    // the chapter's arc: bright on the rim, and the thin brass arc the sky hand runs on
    float a0 = 0.0f;
    float sweep = 0.0f;
    astrolabe_arc_angles(a.arc_lo, a.arc_hi, a0, sweep);
    const bool locked = a.turn_locked || sweep < 0.5f;
    if (!locked) {
        ui_arc(*c.out, o.x, o.y, L.rim_r, a0, a0 + sweep, 6.0f * s, ui_fade(ui_brass_bright, 0.10f * al));
        engraved_arc(c, o, L.rim_r, a0, a0 + sweep, 2.4f, ui_fade(ui_brass_bright, 0.95f * al));
        engraved_arc(c, o, L.arc_r, a0, a0 + sweep, 1.5f, ui_fade(ui_brass, 0.85f * al));
        if (sweep < 359.0f) {
            for (const float end : {a0, a0 + sweep}) {
                const Vec2 p0 = polar(o, L.arc_r - 5.0f * s, end);
                const Vec2 p1 = polar(o, L.arc_r + 5.0f * s, end);
                ui_line(*c.out, p0.x, p0.y, p1.x, p1.y, 1.3f, ui_fade(ui_brass, 0.85f * al));
            }
        }
    }

    // L3 hint: a notch glowing on the arc at the needed sky hour
    if (a.notch_hour >= 0.0f) {
        const float pulse = 0.5f + 0.5f * std::sin(c.time * two_pi_f / 1.6f);
        const float ang = astrolabe_angle_deg(a.notch_hour);
        const Vec2 p = polar(o, L.arc_r, ang);
        ui_circle(*c.out, p.x, p.y, 9.0f * s, ui_fade(ui_brass_bright, (0.10f + 0.12f * pulse) * al), 0.0f);
        const Vec2 p0 = polar(o, L.arc_r - 8.0f * s, ang);
        const Vec2 p1 = polar(o, L.arc_r + 8.0f * s, ang);
        ui_line(*c.out, p0.x, p0.y, p1.x, p1.y, 2.2f, ui_fade(ui_brass_bright, (0.55f + 0.45f * pulse) * al));
    }

    // the sky hand: a needle from the boss, the sun or the moon on the arc
    {
        const float ang = astrolabe_angle_deg(sky_h);
        const Vec2 tip = polar(o, L.arc_r - 11.0f * s, ang);
        const Vec2 tail = polar(o, 14.0f * s, ang + 180.0f);
        ui_line(*c.out, tail.x, tail.y + 0.9f, tip.x, tip.y + 0.9f, 1.4f, ui_fade(ui_shadow, 0.35f * al));
        ui_line(*c.out, tail.x, tail.y, tip.x, tip.y, 1.4f, ui_fade(ui_brass, 0.9f * al));
        ui_circle(*c.out, o.x, o.y, 4.5f * s, ui_fade(ui_brass_aged, 0.95f * al), 0.0f);
        ui_circle(*c.out, o.x, o.y, 7.5f * s, ui_fade(ui_brass_aged, 0.6f * al), 1.0f);
        const Vec2 body = polar(o, L.arc_r, ang);
        if (a.sun_up) {
            draw_sun_disc(c, body.x, body.y, 7.5f * s, ui_brass_bright, al);
        } else {
            draw_moon_disc(c, body.x, body.y, 7.5f * s, ui_bone, al);
        }
        if (locked) {
            // stops either side of the hand: the sky cannot be turned here
            for (const float side : {-1.0f, 1.0f}) {
                const Vec2 p0 = polar(o, L.arc_r - 6.0f * s, ang + side * 9.0f);
                const Vec2 p1 = polar(o, L.arc_r + 6.0f * s, ang + side * 9.0f);
                ui_line(*c.out, p0.x, p0.y, p1.x, p1.y, 1.4f, ui_fade(ui_brass, 0.8f * al));
            }
        }
    }

    // the twelve sockets
    for (const UiLensSocket& sk : a.sockets) {
        const Vec2 p = polar(o, L.rim_r, astrolabe_angle_deg(sk.hour));
        draw_lens_bead(c, p.x, p.y, L.socket_r, sk.color, sk.owned, ui_brass_aged, al);
        if (sk.pulse) {
            const float k = wrap(c.time, 1.6f) / 1.6f;
            ui_circle(*c.out, p.x, p.y, L.socket_r + 13.0f * s * ease(Ease::OutCubic, k), ui_fade(sk.owned ? sk.color : ui_brass_bright, (1.0f - k) * 0.8f * al), 1.6f);
        }
    }

    // Lokum's flame: on the ring at his flame's hour, outside the sockets, upright
    if (a.show_lokum_flame) {
        const float ang = astrolabe_angle_deg(a.lokum_flame_hour);
        const Vec2 p0 = polar(o, L.rim_r + 12.0f * s, ang);
        const Vec2 p1 = polar(o, L.rim_r + 19.0f * s, ang);
        ui_line(*c.out, p0.x, p0.y, p1.x, p1.y, 1.1f, ui_fade(a.lokum_flame_lit ? a.lokum_flame_color : ui_brass_aged, 0.7f * al));
        const Vec2 g = polar(o, L.rim_r + 31.0f * s, ang);
        draw_flame_glyph(c, g.x, g.y + 9.0f * s, 19.0f * s, a.lokum_flame_lit ? a.lokum_flame_color : ui_brass_aged,
                         a.lokum_flame_lit, al);
    }

    // the selector: a brass ring around the sky hand (Gök) or an owned socket
    {
        float target_ang = astrolabe_angle_deg(sky_h);
        float target_mix = 0.0f;
        if (a.selected >= 0 && static_cast<std::size_t>(a.selected) < a.sockets.size()) {
            target_ang = astrolabe_angle_deg(a.sockets[static_cast<std::size_t>(a.selected)].hour);
            target_mix = 1.0f;
        }
        const float ang = selector_angle_deg >= 0.0f ? selector_angle_deg : target_ang;
        const float mix = selector_radius >= 0.0f ? clamp01(selector_radius) : target_mix;
        const Vec2 p = polar(o, lerp(L.arc_r, L.rim_r, mix), ang);
        ring(c, p.x, p.y, L.selector_r, ui_fade(ui_brass_bright, 0.95f * al), 1.6f);
        for (std::int32_t i = 0; i < 4; ++i) {
            const float d = static_cast<float>(i) * 90.0f + 45.0f;
            const Vec2 q0 = polar(p, L.selector_r + 2.0f, d);
            const Vec2 q1 = polar(p, L.selector_r + 5.5f, d);
            ui_line(*c.out, q0.x, q0.y, q1.x, q1.y, 1.2f, ui_fade(ui_brass_bright, 0.8f * al));
        }
    }

    if (a.show_selector_glyph) {
        const GlyphSpec g = ui_glyph_spec(UiAction::ChooseLight, c.device);
        const float x = o.x + L.rim_r + 54.0f * s;
        const float breathe = 0.75f + 0.25f * std::sin(c.time * two_pi_f / 2.4f);
        draw_glyph(c, g, x, o.y - 6.0f, 28.0f, ui_brass, al * breathe, -1.0f);
    }
}

// ================================================================ the notebook page

float notebook_line_ink(float page_t, float at, float ink_s) {
    if (!is_finite(page_t) || !is_finite(at)) return 0.0f;
    if (page_t < at) return 0.0f;
    if (!(ink_s > 0.0f) || !is_finite(ink_s)) return 1.0f;
    return clamp01((page_t - at) / ink_s);
}

float notebook_subtitle_alpha(float page_t, float at) {
    if (!is_finite(page_t) || !is_finite(at) || page_t < at) return 0.0f;
    return ease(Ease::InOutSine, clamp01((page_t - at) / 0.4f));
}

bool notebook_needs_subtitle(const Settings& s) { return s.subtitles && s.voice_language != s.language; }

void notebook_voice_sound(std::string_view stem, std::string_view voice_language, const std::function<bool(std::string_view)>& has_sound,
                          std::string& out) {
    out.clear();
    if (stem.empty()) return;
    out.append(stem.data(), stem.size());
    out.push_back('_');
    out.append(voice_language.data(), voice_language.size());
    if (voice_language != "tr" && has_sound && !has_sound(out)) {
        out.assign(stem.data(), stem.size());
        out.append("_tr");
    }
}

namespace {

struct PageGeom {
    float x, y, w, h;
};

void draw_paper(UiCtx& c, const PageGeom& g, std::string_view seed, float a, bool gutter_left) {
    // shadow under the page, the sheet, laid lines, chain lines, the gutter, foxing, the edge
    for (std::int32_t i = 0; i < 4; ++i) {
        const float k = static_cast<float>(i + 1) * 4.0f;
        ui_round_rect(*c.out, g.x - k * 0.5f, g.y - k * 0.25f + 6.0f, g.w + k, g.h + k * 0.5f, k, ui_fade(ui_shadow, 0.07f * a), 0.0f);
    }
    if (image_ok(c, "notebook_page")) {
        image(c, "notebook_page", g.x, g.y, g.w, g.h, ui_fade(Color{1.0f, 1.0f, 1.0f, 1.0f}, a));
        return;
    }
    ui_rect(*c.out, g.x, g.y, g.w, g.h, ui_fade(ui_paper, a));
    const Color fibre = ui_fade(Color{0.55f, 0.48f, 0.38f, 1.0f}, 0.045f * a);
    for (float y = g.y + 5.0f; y < g.y + g.h; y += 6.0f) ui_line(*c.out, g.x, y, g.x + g.w, y, 1.0f, fibre);
    for (float x = g.x + 30.0f; x < g.x + g.w; x += 62.0f) ui_line(*c.out, x, g.y, x, g.y + g.h, 1.0f, ui_fade(fibre, 0.8f));
    // the gutter: a soft shade along the bound edge
    for (std::int32_t i = 0; i < 14; ++i) {
        const float k = static_cast<float>(i);
        const float x = gutter_left ? g.x + k * 3.0f : g.x + g.w - k * 3.0f - 3.0f;
        ui_rect(*c.out, x, g.y, 3.0f, g.h, ui_fade(Color{0.33f, 0.26f, 0.18f, 1.0f}, 0.11f * (1.0f - k / 14.0f) * a));
    }
    // foxing: age spots, stable per page
    Rng rng(hash32(seed), 77u);
    const std::int32_t spots = 9 + static_cast<std::int32_t>(rng.below(6u));
    for (std::int32_t i = 0; i < spots; ++i) {
        const float fx = g.x + rng.range(0.04f, 0.96f) * g.w;
        const float fy = g.y + rng.range(0.04f, 0.96f) * g.h;
        const float fr = rng.range(1.5f, 7.0f);
        ui_circle(*c.out, fx, fy, fr * 2.2f, ui_fade(Color{0.62f, 0.47f, 0.27f, 1.0f}, 0.035f * a), 0.0f);
        ui_circle(*c.out, fx, fy, fr, ui_fade(Color{0.56f, 0.40f, 0.22f, 1.0f}, 0.08f * a), 0.0f);
    }
    // darker, worn edges
    for (std::int32_t i = 0; i < 3; ++i) {
        const float k = static_cast<float>(i) * 1.5f;
        ui_rect_outline(*c.out, g.x + k, g.y + k, g.w - 2.0f * k, g.h - 2.0f * k, ui_fade(Color{0.45f, 0.36f, 0.25f, 1.0f}, (0.16f - 0.045f * static_cast<float>(i)) * a), 1.5f);
    }
}

// Writes the first `ink` part of a line: whole code points, the next one fading in.
void ink_text(UiCtx& c, std::string_view s, FontId font, float size, float x, float y, Color col, float ink) {
    if (ink >= 1.0f) {
        ui_text(*c.out, s, font, size, x, y, UiAlign::Left, col, 0.0f);
        return;
    }
    const std::size_t n = utf8_count(s);
    const float shown = ink * static_cast<float>(n);
    const std::size_t whole = static_cast<std::size_t>(shown);
    const std::size_t bytes = utf8_prefix_bytes(s, whole);
    if (bytes > 0) ui_text(*c.out, s.substr(0, bytes), font, size, x, y, UiAlign::Left, col, 0.0f);
    if (whole < n) {
        const std::size_t next = utf8_prefix_bytes(s, whole + 1);
        const float frac = shown - static_cast<float>(whole);
        const float px = x + text_w(c, font, size, s.substr(0, bytes), 0.0f);
        ui_text(*c.out, s.substr(bytes, next - bytes), font, size, px, y, UiAlign::Left, ui_fade(col, frac), 0.0f);
    }
}

}  // namespace

void draw_notebook(UiCtx& c, const UiNotebook& n) {
    if (!n.visible || n.alpha <= 0.0f) return;
    const float a = clamp01(n.alpha);
    // the world steps back a little: a full-screen dim, never a box
    ui_rect(*c.out, 0.0f, 0.0f, ui_width, ui_height, ui_fade(ui_shadow, 0.42f * a));
    const float h = ui_height * 0.6f;
    const float w = n.lale_hand ? 860.0f : 1120.0f;
    const PageGeom g{(ui_width - w) * 0.5f, (ui_height - h) * 0.5f - 34.0f, w, h};
    draw_paper(c, g, n.page_id.empty() ? std::string_view("page") : std::string_view(n.page_id), a, true);

    const Color ink = n.lale_hand ? ui_ink_lale : ui_ink;
    const FontId hand = n.lale_hand ? FontId::HandLale : FontId::Hand;
    const TextMeasurer fallback;
    const TextMeasurer& m = c.measure != nullptr ? *c.measure : fallback;
    const float margin = 74.0f;
    float text_x = g.x + margin;
    float y = g.y + 58.0f;
    float col_w = g.w - 2.0f * margin;

    if (!n.lale_hand && !n.heading.empty()) {
        // his ledger heading, and the printed double rule under it
        ui_text(*c.out, n.heading, FontId::Hand, 31.0f, text_x, y, UiAlign::Left, ui_fade(ink, 0.92f * a), 0.0f);
        y += 56.0f;
        ui_line(*c.out, g.x + 40.0f, y, g.x + g.w - 40.0f, y, 1.0f, ui_fade(Color{0.45f, 0.36f, 0.27f, 1.0f}, 0.55f * a));
        ui_line(*c.out, g.x + 40.0f, y + 4.0f, g.x + g.w - 40.0f, y + 4.0f, 1.0f, ui_fade(Color{0.45f, 0.36f, 0.27f, 1.0f}, 0.4f * a));
        y += 34.0f;
    }
    // the sketch sits at the right; the lines take the rest
    const bool sketch = !n.lale_hand && image_ok(c, n.sketch);
    if (sketch) {
        const float sw = 250.0f;
        const float sh = 198.0f;
        const float sx = g.x + g.w - margin - sw + 24.0f;
        const float sy = y + 4.0f;
        image(c, n.sketch, sx, sy, sw, sh, ui_fade(Color{1.0f, 1.0f, 1.0f, 1.0f}, 0.92f * a));
        col_w -= sw + 10.0f;
    }
    if (n.lale_hand) {
        // her line sits low on the page, under a pencil rule: written at the end of a night
        y = g.y + g.h * 0.46f;
        ui_line(*c.out, g.x + margin, y - 26.0f, g.x + margin + 180.0f, y - 30.0f, 1.0f, ui_fade(ui_graphite, 0.45f * a));
        text_x = g.x + margin + 10.0f;
    }

    // The whole page is laid out once from ALL its lines (not yet written ones included), so
    // nothing moves while the lines appear; the hand shrinks a little if a page is long.
    std::vector<TextLine> fit_local;
    std::vector<TextLine>& fit = c.lines != nullptr ? *c.lines : fit_local;
    const float room = g.y + g.h - 70.0f - y;
    float size = n.lale_hand ? 46.0f : 33.0f;
    const float min_size = n.lale_hand ? 34.0f : 24.0f;
    for (;;) {
        const float lh_try = m.line_height(hand, size);
        float need = 0.0f;
        for (const UiNotebookLine& line : n.lines) {
            if (!line.image.empty() && image_ok(c, line.image)) {
                need += lh_try * 1.4f;
                continue;
            }
            wrap_text(m, hand, size, 0.0f, line.text, col_w, fit);
            need += lh_try * 0.86f * static_cast<float>(max_of<std::size_t>(fit.size(), 1)) + lh_try * 0.36f;
        }
        if (need <= room || size <= min_size) break;
        size = max_of(min_size, size - 1.0f);
    }
    const float lh = m.line_height(hand, size);

    std::vector<TextLine> local;
    std::vector<TextLine>& wrapped = c.lines != nullptr ? *c.lines : local;
    for (const UiNotebookLine& line : n.lines) {
        if (line.ink <= 0.0f) continue;
        if (!line.image.empty() && image_ok(c, line.image)) {
            const float ih = lh * 1.1f;
            image(c, line.image, text_x, y, col_w, ih, ui_fade(Color{1.0f, 1.0f, 1.0f, 1.0f}, ease(Ease::InOutSine, line.ink) * a));
            y += ih + lh * 0.3f;
            continue;
        }
        wrap_text(m, hand, size, 0.0f, line.text, col_w, wrapped);
        // ink runs through the wrapped pieces in order
        const std::size_t total = utf8_count(line.text);
        std::size_t done = 0;
        for (const TextLine& tl : wrapped) {
            const std::string_view piece = std::string_view(line.text).substr(tl.offset, tl.length);
            const std::size_t pn = utf8_count(piece);
            const float shown = line.ink * static_cast<float>(total) - static_cast<float>(done);
            const float k = pn > 0 ? clamp01(shown / static_cast<float>(pn)) : 1.0f;
            if (k > 0.0f) ink_text(c, piece, hand, size, text_x, y, ui_fade(ink, 0.94f * a), k);
            done += pn + 1;  // the space the wrap removed
            y += lh * 0.86f;  // a wrapped line stays close to its first half
        }
        y += lh * 0.14f;
        y += lh * 0.22f;
    }

    // continue: the interact glyph, in ink, breathing at the page's foot
    if (n.can_close) {
        const float breathe = 0.55f + 0.3f * std::sin(c.time * two_pi_f / 2.6f);
        const GlyphSpec gl = ui_glyph_spec(UiAction::Interact, c.device);
        draw_glyph(c, gl, g.x + g.w - 56.0f, g.y + g.h - 46.0f, 26.0f, ui_ink, a * breathe, -1.0f);
    }

    // the subtitle of the latest line, quietly under the page, in the text language
    for (std::size_t i = n.lines.size(); i > 0; --i) {
        const UiNotebookLine& line = n.lines[i - 1];
        if (line.ink <= 0.0f) continue;
        if (!line.subtitle.empty() && line.subtitle_alpha > 0.0f) {
            ui_text_block(c, line.subtitle, FontId::Ui, 29.0f, ui_width * 0.5f, g.y + g.h + 34.0f, 1200.0f, UiAlign::Center,
                          ui_fade(ui_bone, clamp01(line.subtitle_alpha) * a), 1.0f, 0.0f);
        }
        break;
    }
}

// ================================================================ captions, bubbles, overlays

void draw_caption(UiCtx& c, std::string_view text, float alpha) {
    if (text.empty() || alpha <= 0.0f) return;
    ui_text_block(c, text, FontId::Ui, 30.0f, ui_width * 0.5f, ui_height - 190.0f, 1100.0f, UiAlign::Center,
                  ui_fade(ui_bone, clamp01(alpha)), 1.0f, 0.0f);
}

void draw_bubble(UiCtx& c, const UiInput::Bubble& b) {
    // A small engraved sign: a brass ring holding the pictograms, a hairline down to the speaker.
    if (!(b.alpha > 0.0f) || b.icons.empty() || !on_canvas(b.anchor.x, b.anchor.y)) return;
    const float a = clamp01(b.alpha);
    const float icon = 38.0f;
    const std::size_t n = min_of<std::size_t>(b.icons.size(), 3);
    const float w = static_cast<float>(n) * icon + static_cast<float>(n - 1) * 6.0f + 26.0f;
    const float h = icon + 18.0f;
    const float cy = b.anchor.y - 24.0f - h * 0.5f;
    for (std::int32_t i = 0; i < 3; ++i) {  // a soft shade so the sign reads on a bright sky
        const float g = 4.0f + 5.0f * static_cast<float>(i);
        ui_round_rect(*c.out, b.anchor.x - (w + g) * 0.5f, cy - (h + g) * 0.5f, w + g, h + g, (h + g) * 0.5f, ui_fade(ui_shadow, 0.09f * a), 0.0f);
    }
    pill(c, b.anchor.x, cy, w, h, h * 0.5f, ui_fade(ui_brass, 0.9f * a), 1.4f);
    ui_line(*c.out, b.anchor.x, cy + h * 0.5f, b.anchor.x, b.anchor.y - 4.0f, 1.2f, ui_fade(ui_brass, 0.8f * a));
    float x = b.anchor.x - w * 0.5f + 13.0f;
    for (std::size_t i = 0; i < n; ++i) {
        if (image_ok(c, b.icons[i])) image(c, b.icons[i], x, cy - icon * 0.5f, icon, icon, ui_fade(ui_bone, a));
        x += icon + 6.0f;
    }
}

void draw_letterbox(UiCtx& c, float amount) {
    const float k = clamp01(fin(amount));
    if (k <= 0.0f) return;
    const float bar = ui_height * 0.128f * ease(Ease::InOutSine, k);
    ui_rect(*c.out, 0.0f, 0.0f, ui_width, bar, Color{0.0f, 0.0f, 0.0f, 1.0f});
    ui_rect(*c.out, 0.0f, ui_height - bar, ui_width, bar, Color{0.0f, 0.0f, 0.0f, 1.0f});
}

void draw_debug(UiCtx& c, const std::vector<std::string>& lines) {
    float y = 24.0f;
    for (const std::string& l : lines) {
        ui_text_halo(c, l, FontId::Ui, 22.0f, 28.0f, y, UiAlign::Left, ui_fade(ui_bone, 0.95f), 0.0f, 1.0f);
        y += 27.0f;
        if (y > ui_height - 40.0f) break;
    }
}

}  // namespace st
