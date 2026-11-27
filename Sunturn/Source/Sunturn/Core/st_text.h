// st_text.h - text measurement and line breaking for the UI. Owner: M4.
// Uses the platform's TextMeasure callback when present, else a deterministic approximation:
// per code point an advance class (space, narrow, lower, wide, capital, digit ...) times a
// per-font table calibrated on the proposed UI fonts (pipeline/ui/fonts: EB Garamond, Cedarville
// Cursive, Caveat; within about 5 % on running text), so layout is testable natively and stable.
// Layouts keep 15 % slack for the difference to the real fonts.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_platform.h"

namespace st {

class TextMeasurer {
public:
    void set_callback(TextMeasure fn);
    bool has_callback() const { return static_cast<bool>(fn_); }
    // Width in virtual px of a single line (no newlines). Letter spacing is added between
    // glyphs (n - 1 times). Never negative, never NaN.
    float width(FontId font, float size_px, std::string_view utf8, float letter_spacing_px) const;
    // Line height in virtual px (title 1.2 x size, ui 1.3, the hands 1.55: generous leading).
    float line_height(FontId font, float size_px) const;
    // Deterministic fallback, exposed for tests.
    static float approx_width(FontId font, float size_px, std::string_view utf8, float letter_spacing_px);
    // Advance of one code point in em (fallback table).
    static float approx_advance_em(FontId font, std::uint32_t cp);

private:
    TextMeasure fn_;
};

struct TextLine {
    std::uint32_t offset = 0;   // byte range in the source string (trailing spaces excluded)
    std::uint32_t length = 0;
    float width = 0.0f;
};

// Greedy word wrap at spaces (and explicit \n, which always breaks; "\r\n" counts as one).
// Words longer than max_width are broken at code point boundaries; a line always holds at
// least one code point, so the loop always advances. Never splits a UTF-8 sequence. An empty
// text gives no lines; "a\n" gives two lines (the second empty). max_width <= 0 or NaN means
// "no limit". out is cleared first (capacity kept: no allocation in steady state).
void wrap_text(const TextMeasurer& m, FontId font, float size_px, float letter_spacing_px, std::string_view utf8,
               float max_width, std::vector<TextLine>& out);

// Byte length of the first `count` code points of s (whole string when it has fewer).
std::size_t utf8_prefix_bytes(std::string_view s, std::size_t count);

}  // namespace st
