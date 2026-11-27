// st_text.h - text measurement and line breaking for the UI. Owner: M4.
// Uses the platform's TextMeasure callback when present, else a deterministic approximation
// (per-codepoint advance classes x size, so layout is testable natively and stable).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_platform.h"

namespace st {

class TextMeasurer {
public:
    void set_callback(TextMeasure fn);
    // Width in virtual px of a single line (no newlines).
    float width(FontId font, float size_px, std::string_view utf8, float letter_spacing_px) const;
    // Line height in virtual px (approximation: 1.25 x size; title font 1.2).
    float line_height(FontId font, float size_px) const;
    // Deterministic fallback, exposed for tests.
    static float approx_width(FontId font, float size_px, std::string_view utf8, float letter_spacing_px);

private:
    TextMeasure fn_;
};

struct TextLine {
    std::uint32_t offset = 0;   // byte range in the source string
    std::uint32_t length = 0;
    float width = 0.0f;
};

// Greedy word wrap at spaces (and explicit \n). Words longer than max_width are broken at
// code point boundaries. Never splits a UTF-8 sequence.
void wrap_text(const TextMeasurer& m, FontId font, float size_px, float letter_spacing_px, std::string_view utf8,
               float max_width, std::vector<TextLine>& out);

}  // namespace st
