// st_ui.cpp - Owner: M4. STUB (ARCH): primitive helpers work; build() draws only the fade.
#include "st_ui.h"

#include <cstdint>
#include <functional>
#include <string_view>

namespace st {

void Ui::init(const Loc* loc, const TextMeasurer* measurer) {
    loc_ = loc;
    measurer_ = measurer;
    cursor_ = 0;
    journal_tab_ = 0;
    menu_alpha_ = 0.0f;
    prompt_alpha_ = 0.0f;
    astrolabe_needle_ = 0.0f;
}

void Ui::open(MenuScreen s) { screen_ = s; }

void Ui::build(const UiInput& in, UiList& out, UiOutput& result, const std::function<NameId(std::string_view)>&) {
    out.cmds.clear();
    out.text.clear();
    result = UiOutput{};
    result.settings = in.settings;
    if (in.fade > 0.0f) {
        Color c = in.fade_color;
        c.a = in.fade;
        ui_rect(out, 0.0f, 0.0f, ui_width, ui_height, c);
    }
}

namespace {
UiCmd& push(UiList& out, UiKind k) {
    out.cmds.emplace_back();
    out.cmds.back().kind = k;
    return out.cmds.back();
}
}  // namespace

void ui_rect(UiList& out, float x, float y, float w, float h, Color c) {
    UiCmd& cmd = push(out, UiKind::Rect);
    cmd.x = x;
    cmd.y = y;
    cmd.w = w;
    cmd.h = h;
    cmd.color = c;
}
void ui_round_rect(UiList& out, float x, float y, float w, float h, float radius, Color c, float thickness) {
    UiCmd& cmd = push(out, UiKind::RoundRect);
    cmd.x = x;
    cmd.y = y;
    cmd.w = w;
    cmd.h = h;
    cmd.radius = radius;
    cmd.color = c;
    cmd.thickness = thickness;
}
void ui_line(UiList& out, float x0, float y0, float x1, float y1, float thickness, Color c) {
    UiCmd& cmd = push(out, UiKind::Line);
    cmd.x = x0;
    cmd.y = y0;
    cmd.x2 = x1;
    cmd.y2 = y1;
    cmd.thickness = thickness;
    cmd.color = c;
}
void ui_arc(UiList& out, float cx, float cy, float radius, float a0, float a1, float thickness, Color c) {
    UiCmd& cmd = push(out, UiKind::Arc);
    cmd.x = cx;
    cmd.y = cy;
    cmd.radius = radius;
    cmd.a0 = a0;
    cmd.a1 = a1;
    cmd.thickness = thickness;
    cmd.color = c;
}
void ui_circle(UiList& out, float cx, float cy, float radius, Color c, float thickness) {
    UiCmd& cmd = push(out, UiKind::Circle);
    cmd.x = cx;
    cmd.y = cy;
    cmd.radius = radius;
    cmd.color = c;
    cmd.thickness = thickness;
}
void ui_image(UiList& out, NameId image, float x, float y, float w, float h, Color tint, float angle_deg) {
    UiCmd& cmd = push(out, UiKind::Image);
    cmd.image = image;
    cmd.x = x;
    cmd.y = y;
    cmd.w = w;
    cmd.h = h;
    cmd.color = tint;
    cmd.angle_deg = angle_deg;
}
void ui_text(UiList& out, std::string_view utf8, FontId font, float size_px, float x, float y, UiAlign align, Color c,
             float letter_spacing_px) {
    UiCmd& cmd = push(out, UiKind::Text);
    cmd.text_offset = static_cast<std::uint32_t>(out.text.size());
    cmd.text_length = static_cast<std::uint32_t>(utf8.size());
    out.text.append(utf8.data(), utf8.size());
    cmd.font = font;
    cmd.size_px = size_px;
    cmd.x = x;
    cmd.y = y;
    cmd.align = align;
    cmd.color = c;
    cmd.letter_spacing_px = letter_spacing_px;
}

}  // namespace st
