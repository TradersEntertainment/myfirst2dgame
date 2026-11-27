// test_str.cpp - ASCII helpers, locale-free numbers, UTF-8.
#include <cstdint>
#include <string>
#include <vector>

#include "st_str.h"
#include "st_test.h"

using namespace st;

ST_TEST(str_ascii) {
    ST_EXPECT(ascii_is_alpha('a') && ascii_is_alpha('Z') && !ascii_is_alpha('1'));
    ST_EXPECT(!ascii_is_alpha(static_cast<char>(0xC4)));  // never a letter outside ASCII
    ST_EXPECT_EQ(ascii_lower('I'), 'i');                   // ASCII only: no Turkish dotless i
    ST_EXPECT_EQ(ascii_upper('i'), 'I');
    ST_EXPECT_STR(ascii_lower_str("İSTANBUL Iı"), "İstanbul iı");
    ST_EXPECT(ascii_iequals("Hello", "hELLO"));
    ST_EXPECT(starts_with("chapter_a", "chap") && ends_with("x.json", ".json") && contains("abc", "b"));
    ST_EXPECT_STR(std::string(trim("  a b \n")), "a b");
    std::vector<std::string_view> parts;
    split("a,,b", ',', parts);
    ST_EXPECT_EQ(parts.size(), 3u);
    ST_EXPECT_STR(cat({"a", "-", "b"}), "a-b");
    std::string s = "a.b.c";
    replace_all(s, ".", "::");
    ST_EXPECT_STR(s, "a::b::c");
}

ST_TEST(str_ids) {
    ST_EXPECT(is_valid_id("kap_fairy_chimney_a"));
    ST_EXPECT(is_valid_id("2nd"));
    ST_EXPECT(!is_valid_id("Kap"));
    ST_EXPECT(!is_valid_id(""));
    ST_EXPECT(!is_valid_id("a-b"));
    ST_EXPECT(is_valid_dotted_name("relay.disc"));
    ST_EXPECT(is_valid_dotted_name("gears.peg_a.angle"));
    ST_EXPECT(!is_valid_dotted_name("relay..disc"));
    ST_EXPECT(!is_valid_dotted_name(".a"));
    ST_EXPECT(!is_valid_dotted_name("a."));
    ST_EXPECT(!is_valid_dotted_name("1a"));
}

ST_TEST(str_parse_numbers) {
    double d = 0.0;
    ST_EXPECT(parse_double("0", d) && d == 0.0);
    ST_EXPECT(parse_double("-12.5", d) && d == -12.5);
    ST_EXPECT(parse_double("1e3", d) && d == 1000.0);
    ST_EXPECT(parse_double("2.5E-3", d) && d == 0.0025);
    ST_EXPECT(parse_double("0.1", d) && d == 0.1);
    ST_EXPECT(parse_double("123456789012345678901234567890", d) && d > 1.2e29 && d < 1.24e29);
    ST_EXPECT(parse_double("6.02214076e23", d) && d == 6.02214076e23);
    ST_EXPECT(!parse_double("1,5", d));   // Turkish decimal comma is not a number
    ST_EXPECT(!parse_double("01", d));    // strict: no leading zeros
    ST_EXPECT(!parse_double("1.", d));
    ST_EXPECT(!parse_double(".5", d));
    ST_EXPECT(!parse_double("+1", d));
    ST_EXPECT(!parse_double("1e", d));
    ST_EXPECT(!parse_double("1e999", d));
    ST_EXPECT(!parse_double("nan", d));
    ST_EXPECT(!parse_double("", d));
    ST_EXPECT(parse_double(".5", d, true) && d == 0.5);
    ST_EXPECT(parse_double("5.", d, true) && d == 5.0);
    ST_EXPECT(parse_double("+2", d, true) && d == 2.0);
    float f = 0.0f;
    ST_EXPECT(parse_float("3.25", f) && f == 3.25f);
    ST_EXPECT(!parse_float("1e40", f));
    std::int64_t i = 0;
    ST_EXPECT(parse_int("-9223372036854775808", i) && i == (-9223372036854775807 - 1));
    ST_EXPECT(!parse_int("9223372036854775808", i));
    ST_EXPECT(!parse_int("12a", i));
    std::int32_t i32 = 0;
    ST_EXPECT(parse_int32("-2147483648", i32) && i32 == (-2147483647 - 1));
    ST_EXPECT(!parse_int32("2147483648", i32));
}

ST_TEST(str_format_numbers) {
    ST_EXPECT_STR(fmt_num(0.0), "0");
    ST_EXPECT_STR(fmt_num(-0.0), "0");
    ST_EXPECT_STR(fmt_num(1.5), "1.5");
    ST_EXPECT_STR(fmt_num(-2.25), "-2.25");
    ST_EXPECT_STR(fmt_num(100.0), "100");
    ST_EXPECT_STR(fmt_num(0.1), "0.1");
    ST_EXPECT_STR(fmt_num(1.0 / 3.0, 4), "0.3333");
    ST_EXPECT_STR(fmt_num(2.0 / 3.0, 2), "0.67");
    ST_EXPECT_STR(fmt_num(0.999999999, 3), "1");
    ST_EXPECT_STR(fmt_num(-0.0000004, 3), "-4e-07");
    ST_EXPECT_STR(fmt_num(1.5e20), "1.5e+20");
    ST_EXPECT_STR(fmt_num(123456.789, 2), "123456.79");
    ST_EXPECT_STR(fmt_fixed(1.5, 2), "1.50");
    ST_EXPECT_STR(fmt_fixed(-0.001, 2), "0.00");
    ST_EXPECT_STR(fmt_int(-42), "-42");
    ST_EXPECT_STR(fmt_int(-9223372036854775807 - 1), "-9223372036854775808");
    // Round trip of many values through format + parse.
    for (int k = -2000; k <= 2000; k += 7) {
        const double v = static_cast<double>(k) * 0.0123;
        double back = 0.0;
        ST_EXPECT(parse_double(fmt_num(v, 6), back));
        ST_EXPECT(back > v - 1e-6 && back < v + 1e-6);
    }
}

ST_TEST(str_utf8) {
    const std::string tr = "Gündöndü ğşıİöüç";
    ST_EXPECT(utf8_valid(tr));
    ST_EXPECT_EQ(utf8_count(tr), 16u);
    std::string out;
    std::size_t pos = 0;
    std::uint32_t cp = 0;
    while (pos < tr.size()) {
        ST_EXPECT(utf8_next(tr, pos, cp));
        utf8_append(out, cp);
    }
    ST_EXPECT_STR(out, tr);
    ST_EXPECT(!utf8_valid("\xC0\xAF"));          // overlong
    ST_EXPECT(!utf8_valid("\xED\xA0\x80"));      // surrogate
    ST_EXPECT(!utf8_valid("\xF4\x90\x80\x80"));  // > U+10FFFF
    ST_EXPECT(!utf8_valid("\xE2\x82"));          // truncated
    std::string emoji;
    utf8_append(emoji, 0x1F31Eu);
    ST_EXPECT_EQ(emoji.size(), 4u);
    ST_EXPECT(hash32("abc") == hash32("abc") && hash32("abc") != hash32("abd"));
}
