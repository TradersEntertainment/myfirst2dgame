// st_text.cpp - Owner: M4. STUB (ARCH): crude fixed-advance approximation, no wrapping.
#include "st_text.h"

#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "st_str.h"

namespace st {

void TextMeasurer::set_callback(TextMeasure fn) { fn_ = std::move(fn); }

float TextMeasurer::approx_width(FontId, float size_px, std::string_view utf8, float letter_spacing_px) {
    const float n = static_cast<float>(utf8_count(utf8));
    return n * size_px * 0.55f + (n > 0.0f ? (n - 1.0f) * letter_spacing_px : 0.0f);
}

float TextMeasurer::width(FontId font, float size_px, std::string_view utf8, float letter_spacing_px) const {
    if (fn_) return fn_(font, size_px, utf8, letter_spacing_px);
    return approx_width(font, size_px, utf8, letter_spacing_px);
}

float TextMeasurer::line_height(FontId, float size_px) const { return size_px * 1.25f; }

void wrap_text(const TextMeasurer& m, FontId font, float size_px, float letter_spacing_px, std::string_view utf8, float,
               std::vector<TextLine>& out) {
    out.clear();
    TextLine l;
    l.offset = 0;
    l.length = static_cast<std::uint32_t>(utf8.size());
    l.width = m.width(font, size_px, utf8, letter_spacing_px);
    out.push_back(l);
}

}  // namespace st
