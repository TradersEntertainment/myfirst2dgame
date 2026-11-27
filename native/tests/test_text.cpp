// test_text.cpp - M4: text measurement fallback and word wrapping (determinism, UTF-8 safety,
// long words, explicit breaks, the platform callback).
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_rng.h"
#include "st_str.h"
#include "st_test.h"
#include "st_text.h"

using namespace st;

namespace {
std::string joined(std::string_view s, const std::vector<TextLine>& lines) {
    std::string out;
    for (const TextLine& l : lines) {
        if (!out.empty()) out.push_back('|');
        out.append(s.substr(l.offset, l.length));
    }
    return out;
}
}  // namespace

ST_TEST(text_approx_width_is_deterministic_and_ordered) {
    const float a = TextMeasurer::approx_width(FontId::Ui, 30.0f, "Kule saati", 0.0f);
    ST_EXPECT(a > 0.0f);
    ST_EXPECT_EQ(a, TextMeasurer::approx_width(FontId::Ui, 30.0f, "Kule saati", 0.0f));
    // wider letters measure wider; spacing adds (n - 1) gaps; size scales linearly
    ST_EXPECT(TextMeasurer::approx_width(FontId::Ui, 30.0f, "mmm", 0.0f) > TextMeasurer::approx_width(FontId::Ui, 30.0f, "iii", 0.0f));
    ST_EXPECT_NEAR(TextMeasurer::approx_width(FontId::Ui, 30.0f, "abc", 5.0f) - TextMeasurer::approx_width(FontId::Ui, 30.0f, "abc", 0.0f),
                   10.0f, 1e-3f);
    ST_EXPECT_NEAR(TextMeasurer::approx_width(FontId::Title, 60.0f, "SAATLİ", 0.0f),
                   2.0f * TextMeasurer::approx_width(FontId::Title, 30.0f, "SAATLİ", 0.0f), 1e-3f);
    // Turkish letters are measured like their base letters, capitals as capitals
    ST_EXPECT_NEAR(TextMeasurer::approx_advance_em(FontId::Ui, 0x15Fu), TextMeasurer::approx_advance_em(FontId::Ui, 's'), 1e-6f);
    ST_EXPECT_NEAR(TextMeasurer::approx_advance_em(FontId::Ui, 0x11Eu), TextMeasurer::approx_advance_em(FontId::Ui, 'G'), 1e-6f);
    ST_EXPECT_NEAR(TextMeasurer::approx_advance_em(FontId::Ui, 0x131u), TextMeasurer::approx_advance_em(FontId::Ui, 'i'), 1e-6f);
    // bad input never yields NaN or a negative width
    ST_EXPECT_EQ(TextMeasurer::approx_width(FontId::Ui, -4.0f, "abc", 0.0f), 0.0f);
    ST_EXPECT(TextMeasurer::approx_width(FontId::Count, 20.0f, "abc", 0.0f) > 0.0f);
    ST_EXPECT(TextMeasurer::approx_width(FontId::Ui, 20.0f, std::string_view("\xFF\xFE", 2), 0.0f) >= 0.0f);
}

ST_TEST(text_callback_and_line_height) {
    TextMeasurer m;
    ST_EXPECT(!m.has_callback());
    m.set_callback([](FontId, float size, std::string_view s, float) { return size * static_cast<float>(s.size()); });
    ST_EXPECT_NEAR(m.width(FontId::Ui, 10.0f, "abcd", 0.0f), 40.0f, 1e-4f);
    // a broken callback (negative / NaN) falls back to the approximation
    m.set_callback([](FontId, float, std::string_view, float) { return -1.0f; });
    ST_EXPECT(m.width(FontId::Ui, 10.0f, "abcd", 0.0f) > 0.0f);
    ST_EXPECT(m.line_height(FontId::Hand, 30.0f) > m.line_height(FontId::Ui, 30.0f));  // generous leading in the hand
    ST_EXPECT_EQ(m.width(FontId::Ui, 10.0f, "", 0.0f), 0.0f);
}

ST_TEST(text_wrap_basic) {
    TextMeasurer m;
    m.set_callback([](FontId, float, std::string_view s, float) { return 10.0f * static_cast<float>(utf8_count(s)); });
    std::vector<TextLine> lines;
    const std::string_view s = "aa bb cc dd";
    wrap_text(m, FontId::Ui, 10.0f, 0.0f, s, 55.0f, lines);
    ST_EXPECT_STR(joined(s, lines), "aa bb|cc dd");
    ST_EXPECT_NEAR(lines[0].width, 50.0f, 1e-4f);
    wrap_text(m, FontId::Ui, 10.0f, 0.0f, s, 0.0f, lines);  // no limit
    ST_EXPECT_STR(joined(s, lines), "aa bb cc dd");
    wrap_text(m, FontId::Ui, 10.0f, 0.0f, "", 50.0f, lines);
    ST_EXPECT(lines.empty());
    // explicit breaks, CRLF, empty paragraphs, surplus spaces
    const std::string_view t = "one\r\n\ntwo  three \n";
    wrap_text(m, FontId::Ui, 10.0f, 0.0f, t, 1000.0f, lines);
    ST_EXPECT_STR(joined(t, lines), "one||two  three|");
    ST_EXPECT_EQ(lines.size(), std::size_t(4));
}

ST_TEST(text_wrap_long_words_and_utf8) {
    TextMeasurer m;
    m.set_callback([](FontId, float, std::string_view s, float) { return 10.0f * static_cast<float>(utf8_count(s)); });
    std::vector<TextLine> lines;
    const std::string_view s = "ağarırkenöğüşçİ x";  // 15 code points, many of two bytes
    wrap_text(m, FontId::Ui, 10.0f, 0.0f, s, 40.0f, lines);
    ST_EXPECT_STR(joined(s, lines), "ağar|ırke|nöğü|şçİ|x");
    for (const TextLine& l : lines) ST_EXPECT(utf8_valid(s.substr(l.offset, l.length)));
    // narrower than one code point: still one code point per line, and it terminates
    wrap_text(m, FontId::Ui, 10.0f, 0.0f, "ışık", 1.0f, lines);
    ST_EXPECT_EQ(lines.size(), std::size_t(4));
    ST_EXPECT_EQ(utf8_prefix_bytes("ışık", 2), std::size_t(4));
    ST_EXPECT_EQ(utf8_prefix_bytes("ab", 9), std::size_t(2));
}

ST_TEST(text_wrap_fuzz_never_splits_or_loses_text) {
    TextMeasurer m;
    Rng rng(42u, 7u);
    const char* atoms[] = {"a", "ğ", "İ", " ", " ", "\n", "kelime", "—", "\xF0\x9F\x8C\x99", "ı"};
    std::vector<TextLine> lines;
    for (int round = 0; round < 400; ++round) {
        std::string s;
        const std::uint32_t n = rng.below(40u);
        for (std::uint32_t i = 0; i < n; ++i) s += atoms[rng.below(10u)];
        const float w = rng.range(-10.0f, 300.0f);
        wrap_text(m, FontId::Hand, 20.0f, 0.0f, s, w, lines);
        std::size_t letters = 0;
        for (const TextLine& l : lines) {
            ST_EXPECT(l.offset + l.length <= s.size());
            ST_EXPECT(utf8_valid(std::string_view(s).substr(l.offset, l.length)));
            for (char ch : std::string_view(s).substr(l.offset, l.length)) {
                if (ch != ' ') ++letters;
            }
        }
        std::size_t expected = 0;
        for (char ch : s) {
            if (ch != ' ' && ch != '\n') ++expected;
        }
        ST_EXPECT_EQ(letters, expected);  // nothing lost, nothing duplicated
    }
}
