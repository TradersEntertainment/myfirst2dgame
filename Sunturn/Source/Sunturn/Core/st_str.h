// st_str.h - locale-independent ASCII helpers, UTF-8 helpers, number parsing and formatting.
// Owner: ARCH. Never use <cctype>, strtod, printf, std::to_string or streams in the core:
// the owner's PC runs a Turkish locale (decimal comma, dotless i). Use these instead.
#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

namespace st {

// ---- ASCII classification (bytes >= 0x80 are never letters/digits/space) ----
bool ascii_is_digit(char c);
bool ascii_is_alpha(char c);
bool ascii_is_alnum(char c);
bool ascii_is_space(char c);  // ' ', \t, \n, \r, \f, \v
bool ascii_is_upper(char c);
bool ascii_is_lower(char c);
bool ascii_is_hex(char c);
char ascii_lower(char c);     // only A-Z change
char ascii_upper(char c);     // only a-z change
std::string ascii_lower_str(std::string_view s);
bool ascii_iequals(std::string_view a, std::string_view b);

bool starts_with(std::string_view s, std::string_view prefix);
bool ends_with(std::string_view s, std::string_view suffix);
bool contains(std::string_view s, std::string_view needle);
std::string_view trim(std::string_view s);
// Splits on sep; empty fields are kept. Views point into s.
void split(std::string_view s, char sep, std::vector<std::string_view>& out);
std::string join(const std::vector<std::string>& parts, std::string_view sep);
// Concatenates views: cat({"a", b, "c"}). For numbers use fmt_num / fmt_int.
std::string cat(std::initializer_list<std::string_view> parts);
void replace_all(std::string& s, std::string_view from, std::string_view to);

// Data ids: lowercase ASCII [a-z0-9_]+ (TECH_SPEC 5).
bool is_valid_id(std::string_view s);
// Dotted names used by rule variables: id ("." id)*, first char a letter or '_'.
bool is_valid_dotted_name(std::string_view s);

// ---- Numbers (locale-free) ----
// Grammar: [-+]? digits [. digits]? ([eE] [-+]? digits)?  Also accepts ".5" and "5." when
// lenient is true (expression language); JSON uses the strict form.
// Returns false (and leaves out untouched) on any error, overflow to inf, or trailing garbage.
bool parse_double(std::string_view s, double& out, bool lenient = false);
bool parse_float(std::string_view s, float& out, bool lenient = false);
bool parse_int(std::string_view s, std::int64_t& out);  // [-+]?digits, no overflow
bool parse_int32(std::string_view s, std::int32_t& out);

// Formats with at most max_decimals fractional digits, trailing zeros removed, '.' decimal
// point, "-0" printed as "0". |v| >= 1e15 or tiny non-zero values use exponent form (1.5e-07).
// NaN prints "nan", infinities "inf" / "-inf" (callers that write JSON must avoid them).
void append_num(std::string& out, double v, std::int32_t max_decimals = 6);
std::string fmt_num(double v, std::int32_t max_decimals = 6);
void append_int(std::string& out, std::int64_t v);
std::string fmt_int(std::int64_t v);
// Fixed number of decimals (no trimming): fmt_fixed(1.5, 2) == "1.50".
std::string fmt_fixed(double v, std::int32_t decimals);

// ---- UTF-8 ----
// Decodes one code point at pos and advances pos. On invalid input (overlong, surrogate,
// > U+10FFFF, truncated) returns false, sets cp to U+FFFD and advances by one byte.
bool utf8_next(std::string_view s, std::size_t& pos, std::uint32_t& cp);
void utf8_append(std::string& out, std::uint32_t cp);
bool utf8_valid(std::string_view s);
std::size_t utf8_count(std::string_view s);

// Stable 32-bit FNV-1a hash (for seeds and quick lookups; never for security).
std::uint32_t hash32(std::string_view s);

}  // namespace st
