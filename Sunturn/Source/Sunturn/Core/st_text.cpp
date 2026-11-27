// st_text.cpp - Owner: M4. Text measurement (callback or calibrated approximation) and wrapping.
#include "st_text.h"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

#include "st_loc.h"
#include "st_math.h"
#include "st_str.h"

namespace st {

namespace {

// Advance classes of the fallback measurement.
enum class Adv : std::uint8_t { Space, Narrow, Semi, Lower, LowerWide, Upper, UpperWide, Digit, Symbol, Long, Count };

constexpr std::size_t adv_count = static_cast<std::size_t>(Adv::Count);
constexpr std::size_t font_count = static_cast<std::size_t>(FontId::Count);

// em per class, per font (title, ui, hand, hand_lale): averages over the class's letters
// (Turkish ones included) measured with PIL on the fonts in pipeline/ui/fonts.
constexpr float adv_table[font_count][adv_count] = {
    {0.213f, 0.278f, 0.346f, 0.459f, 0.749f, 0.664f, 0.930f, 0.497f, 0.505f, 0.830f},  // title (EB Garamond 500)
    {0.200f, 0.269f, 0.328f, 0.446f, 0.732f, 0.657f, 0.908f, 0.480f, 0.493f, 0.818f},  // ui (EB Garamond 400)
    {0.432f, 0.332f, 0.426f, 0.487f, 0.677f, 0.673f, 1.044f, 0.420f, 0.506f, 0.623f},  // hand (Cedarville Cursive)
    {0.247f, 0.260f, 0.319f, 0.373f, 0.551f, 0.506f, 0.736f, 0.459f, 0.451f, 0.592f},  // hand_lale (Caveat 500)
};

Adv classify(std::uint32_t cp) {
    switch (cp) {
        case 0x20u: case 0xA0u: case 0x09u:
            return Adv::Space;
        case 'i': case 'j': case 'l': case 'I': case 0x130u: case 0x131u: case 0xEDu: case 0xEEu: case 0xECu: case 0xEFu:
        case '!': case '\'': case ',': case '.': case ':': case ';': case '|': case '(': case ')': case '[': case ']':
        case '{': case '}': case '`': case 0x2019u: case 0x2018u:
            return Adv::Narrow;
        case 'f': case 'r': case 't': case '-': case '"': case '/': case 0x201Cu: case 0x201Du:
            return Adv::Semi;
        case 'm': case 'w':
            return Adv::LowerWide;
        case 'M': case 'W':
            return Adv::UpperWide;
        case 0xB7u: case '?': case '*': case '+': case '=': case '#': case '&': case '%': case 0x2013u:
            return Adv::Symbol;
        case 0x2014u: case 0x2026u:
            return Adv::Long;
        default:
            break;
    }
    if (cp >= '0' && cp <= '9') return Adv::Digit;
    if (cp < 0x250u && lower_cp(cp, false) != cp) return Adv::Upper;
    return Adv::Lower;
}

float sanitize_px(float v) { return (is_finite(v) && v > 0.0f) ? v : 0.0f; }

}  // namespace

void TextMeasurer::set_callback(TextMeasure fn) { fn_ = std::move(fn); }

float TextMeasurer::approx_advance_em(FontId font, std::uint32_t cp) {
    std::size_t f = static_cast<std::size_t>(font);
    if (f >= font_count) f = static_cast<std::size_t>(FontId::Ui);
    return adv_table[f][static_cast<std::size_t>(classify(cp))];
}

float TextMeasurer::approx_width(FontId font, float size_px, std::string_view utf8, float letter_spacing_px) {
    const float size = sanitize_px(size_px);
    const float spacing = is_finite(letter_spacing_px) ? letter_spacing_px : 0.0f;
    float em = 0.0f;
    std::size_t n = 0;
    std::size_t pos = 0;
    std::uint32_t cp = 0;
    while (pos < utf8.size()) {
        utf8_next(utf8, pos, cp);
        if (cp == '\n' || cp == '\r') continue;
        em += approx_advance_em(font, cp);
        ++n;
    }
    float w = em * size;
    if (n > 1) w += static_cast<float>(n - 1) * spacing;
    return max_of(w, 0.0f);
}

float TextMeasurer::width(FontId font, float size_px, std::string_view utf8, float letter_spacing_px) const {
    if (utf8.empty()) return 0.0f;
    if (fn_) {
        const float w = fn_(font, size_px, utf8, letter_spacing_px);
        if (is_finite(w) && w >= 0.0f) return w;
    }
    return approx_width(font, size_px, utf8, letter_spacing_px);
}

float TextMeasurer::line_height(FontId font, float size_px) const {
    const float size = sanitize_px(size_px);
    switch (font) {
        case FontId::Title: return size * 1.2f;
        case FontId::Hand:
        case FontId::HandLale: return size * 1.55f;
        case FontId::Ui:
        case FontId::Count: break;
    }
    return size * 1.3f;
}

std::size_t utf8_prefix_bytes(std::string_view s, std::size_t count) {
    std::size_t pos = 0;
    std::uint32_t cp = 0;
    for (std::size_t i = 0; i < count && pos < s.size(); ++i) utf8_next(s, pos, cp);
    return pos;
}

namespace {

void push_line(std::vector<TextLine>& out, std::size_t offset, std::size_t length, float width) {
    TextLine l;
    l.offset = static_cast<std::uint32_t>(offset);
    l.length = static_cast<std::uint32_t>(length);
    l.width = width;
    out.push_back(l);
}

// Breaks one word [start, end) that does not fit on a line into chunks of whole code points;
// returns the start of the last (unfinished) chunk and its width through the out parameters.
void break_long_word(const TextMeasurer& m, FontId font, float size_px, float ls, std::string_view text, std::size_t start,
                     std::size_t end, float max_width, std::vector<TextLine>& out, std::size_t& rest_start, float& rest_width) {
    std::size_t chunk = start;
    while (chunk < end) {
        std::size_t pos = chunk;
        std::uint32_t cp = 0;
        utf8_next(text, pos, cp);  // at least one code point per chunk
        float w = m.width(font, size_px, text.substr(chunk, pos - chunk), ls);
        while (pos < end) {
            std::size_t next = pos;
            utf8_next(text, next, cp);
            if (next > end) next = end;
            const float nw = m.width(font, size_px, text.substr(chunk, next - chunk), ls);
            if (nw > max_width) break;
            pos = next;
            w = nw;
        }
        if (pos >= end) {
            rest_start = chunk;
            rest_width = w;
            return;
        }
        push_line(out, chunk, pos - chunk, w);
        chunk = pos;
    }
    rest_start = end;
    rest_width = 0.0f;
}

}  // namespace

void wrap_text(const TextMeasurer& m, FontId font, float size_px, float letter_spacing_px, std::string_view utf8,
               float max_width, std::vector<TextLine>& out) {
    out.clear();
    if (utf8.empty()) return;
    const bool unlimited = !(is_finite(max_width) && max_width > 0.0f);
    std::size_t para = 0;
    while (para <= utf8.size()) {
        std::size_t para_end = utf8.find('\n', para);
        const bool last = para_end == std::string_view::npos;
        if (last) para_end = utf8.size();
        std::size_t text_end = para_end;
        if (text_end > para && utf8[text_end - 1] == '\r') --text_end;

        std::size_t line_start = para;
        std::size_t line_end = para;  // end of the last word on the line
        float line_w = 0.0f;
        bool line_has_word = false;
        std::size_t i = para;
        while (i < text_end) {
            while (i < text_end && utf8[i] == ' ') ++i;
            if (i >= text_end) break;
            const std::size_t word_start = i;
            while (i < text_end && utf8[i] != ' ') ++i;
            const std::size_t word_end = i;
            if (!line_has_word) {
                line_start = word_start;
                const float w = m.width(font, size_px, utf8.substr(word_start, word_end - word_start), letter_spacing_px);
                if (unlimited || w <= max_width) {
                    line_end = word_end;
                    line_w = w;
                } else {
                    std::size_t rest = word_start;
                    float rest_w = 0.0f;
                    break_long_word(m, font, size_px, letter_spacing_px, utf8, word_start, word_end, max_width, out, rest, rest_w);
                    line_start = rest;
                    line_end = word_end;
                    line_w = rest_w;
                }
                line_has_word = true;
                continue;
            }
            const float w = m.width(font, size_px, utf8.substr(line_start, word_end - line_start), letter_spacing_px);
            if (unlimited || w <= max_width) {
                line_end = word_end;
                line_w = w;
                continue;
            }
            push_line(out, line_start, line_end - line_start, line_w);
            line_has_word = false;
            i = word_start;  // re-run this word on a fresh line
        }
        if (line_has_word) {
            push_line(out, line_start, line_end - line_start, line_w);
        } else {
            push_line(out, para, 0, 0.0f);  // an empty paragraph is an empty line
        }
        if (last) break;
        para = para_end + 1;
    }
}

}  // namespace st
