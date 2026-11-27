// st_str.cpp - Owner: ARCH.
#include "st_str.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

namespace st {

bool ascii_is_digit(char c) { return c >= '0' && c <= '9'; }
bool ascii_is_upper(char c) { return c >= 'A' && c <= 'Z'; }
bool ascii_is_lower(char c) { return c >= 'a' && c <= 'z'; }
bool ascii_is_alpha(char c) { return ascii_is_upper(c) || ascii_is_lower(c); }
bool ascii_is_alnum(char c) { return ascii_is_alpha(c) || ascii_is_digit(c); }
bool ascii_is_space(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }
bool ascii_is_hex(char c) { return ascii_is_digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }
char ascii_lower(char c) { return ascii_is_upper(c) ? static_cast<char>(c - 'A' + 'a') : c; }
char ascii_upper(char c) { return ascii_is_lower(c) ? static_cast<char>(c - 'a' + 'A') : c; }

std::string ascii_lower_str(std::string_view s) {
    std::string r(s);
    for (char& c : r) c = ascii_lower(c);
    return r;
}

bool ascii_iequals(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (ascii_lower(a[i]) != ascii_lower(b[i])) return false;
    }
    return true;
}

bool starts_with(std::string_view s, std::string_view prefix) {
    return s.size() >= prefix.size() && s.substr(0, prefix.size()) == prefix;
}
bool ends_with(std::string_view s, std::string_view suffix) {
    return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}
bool contains(std::string_view s, std::string_view needle) { return s.find(needle) != std::string_view::npos; }

std::string_view trim(std::string_view s) {
    std::size_t b = 0;
    std::size_t e = s.size();
    while (b < e && ascii_is_space(s[b])) ++b;
    while (e > b && ascii_is_space(s[e - 1])) --e;
    return s.substr(b, e - b);
}

void split(std::string_view s, char sep, std::vector<std::string_view>& out) {
    out.clear();
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i) {
        if (i == s.size() || s[i] == sep) {
            out.push_back(s.substr(start, i - start));
            start = i + 1;
        }
    }
}

std::string join(const std::vector<std::string>& parts, std::string_view sep) {
    std::string r;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) r.append(sep);
        r.append(parts[i]);
    }
    return r;
}

std::string cat(std::initializer_list<std::string_view> parts) {
    std::size_t n = 0;
    for (std::string_view p : parts) n += p.size();
    std::string r;
    r.reserve(n);
    for (std::string_view p : parts) r.append(p);
    return r;
}

void replace_all(std::string& s, std::string_view from, std::string_view to) {
    if (from.empty()) return;
    std::size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
}

bool is_valid_id(std::string_view s) {
    if (s.empty()) return false;
    for (char c : s) {
        if (!(ascii_is_lower(c) || ascii_is_digit(c) || c == '_')) return false;
    }
    return true;
}

bool is_valid_dotted_name(std::string_view s) {
    if (s.empty()) return false;
    if (!(ascii_is_lower(s[0]) || s[0] == '_')) return false;
    bool after_dot = false;
    for (char c : s) {
        if (c == '.') {
            if (after_dot) return false;
            after_dot = true;
            continue;
        }
        if (!(ascii_is_lower(c) || ascii_is_digit(c) || c == '_')) return false;
        after_dot = false;
    }
    return !after_dot;
}

// ---- numbers ----
namespace {

double pow10_exact(std::int32_t e) {
    // 10^0 .. 10^22 are exactly representable as doubles.
    double r = 1.0;
    for (std::int32_t i = 0; i < e; ++i) r *= 10.0;
    return r;
}

double scale10(double v, std::int32_t e) {
    // Applies 10^e in chunks of at most 10^22; good to ~1 ulp per chunk.
    while (e > 22) {
        v *= 1e22;
        e -= 22;
        if (std::isinf(v)) return v;
    }
    while (e < -22) {
        v /= 1e22;
        e += 22;
        if (v == 0.0) return v;
    }
    if (e >= 0) return v * pow10_exact(e);
    return v / pow10_exact(-e);
}

}  // namespace

bool parse_double(std::string_view s, double& out, bool lenient) {
    std::size_t i = 0;
    const std::size_t n = s.size();
    if (n == 0) return false;
    bool neg = false;
    if (s[i] == '-' || s[i] == '+') {
        if (s[i] == '+' && !lenient) return false;
        neg = s[i] == '-';
        ++i;
    }
    std::uint64_t mant = 0;
    std::int32_t digits = 0;   // significant digits stored in mant
    std::int32_t exp10 = 0;
    std::int32_t int_digits = 0;
    std::int32_t frac_digits = 0;
    const std::size_t int_start = i;
    while (i < n && ascii_is_digit(s[i])) {
        const std::uint64_t d = static_cast<std::uint64_t>(s[i] - '0');
        if (digits < 19) {
            if (mant != 0 || d != 0) {
                mant = mant * 10u + d;
                ++digits;
            }
        } else {
            ++exp10;  // dropped integer digit
        }
        ++int_digits;
        ++i;
    }
    if (!lenient && int_digits > 1 && s[int_start] == '0') return false;  // no leading zeros
    if (i < n && s[i] == '.') {
        ++i;
        while (i < n && ascii_is_digit(s[i])) {
            const std::uint64_t d = static_cast<std::uint64_t>(s[i] - '0');
            if (digits < 19) {
                if (mant != 0 || d != 0) {
                    mant = mant * 10u + d;
                    ++digits;
                }
                --exp10;
            }
            ++frac_digits;
            ++i;
        }
        if (frac_digits == 0 && !lenient) return false;
    }
    if (int_digits == 0 && frac_digits == 0) return false;
    if (int_digits == 0 && !lenient) return false;
    if (i < n && (s[i] == 'e' || s[i] == 'E')) {
        ++i;
        bool eneg = false;
        if (i < n && (s[i] == '-' || s[i] == '+')) {
            eneg = s[i] == '-';
            ++i;
        }
        std::int32_t e = 0;
        std::int32_t ed = 0;
        while (i < n && ascii_is_digit(s[i])) {
            if (e < 100000) e = e * 10 + (s[i] - '0');
            ++ed;
            ++i;
        }
        if (ed == 0) return false;
        exp10 += eneg ? -e : e;
    }
    if (i != n) return false;
    double v = static_cast<double>(mant);
    if (mant != 0) v = scale10(v, exp10);
    if (std::isinf(v) || std::isnan(v)) return false;
    out = neg ? -v : v;
    return true;
}

bool parse_float(std::string_view s, float& out, bool lenient) {
    double d = 0.0;
    if (!parse_double(s, d, lenient)) return false;
    if (d > 3.4028234e38 || d < -3.4028234e38) return false;
    out = static_cast<float>(d);
    return true;
}

bool parse_int(std::string_view s, std::int64_t& out) {
    std::size_t i = 0;
    if (s.empty()) return false;
    bool neg = false;
    if (s[0] == '-' || s[0] == '+') {
        neg = s[0] == '-';
        ++i;
    }
    if (i == s.size()) return false;
    std::uint64_t v = 0;
    const std::uint64_t lim = neg ? 9223372036854775808ull : 9223372036854775807ull;
    for (; i < s.size(); ++i) {
        if (!ascii_is_digit(s[i])) return false;
        const std::uint64_t d = static_cast<std::uint64_t>(s[i] - '0');
        if (v > (lim - d) / 10u) return false;
        v = v * 10u + d;
    }
    if (neg) {
        out = v == 9223372036854775808ull ? (-9223372036854775807 - 1) : -static_cast<std::int64_t>(v);
    } else {
        out = static_cast<std::int64_t>(v);
    }
    return true;
}

bool parse_int32(std::string_view s, std::int32_t& out) {
    std::int64_t v = 0;
    if (!parse_int(s, v)) return false;
    if (v < -2147483647 - 1 || v > 2147483647) return false;
    out = static_cast<std::int32_t>(v);
    return true;
}

void append_int(std::string& out, std::int64_t v) {
    char buf[24];
    std::int32_t n = 0;
    std::uint64_t u = v < 0 ? static_cast<std::uint64_t>(-(v + 1)) + 1u : static_cast<std::uint64_t>(v);
    do {
        buf[n++] = static_cast<char>('0' + static_cast<std::int32_t>(u % 10u));
        u /= 10u;
    } while (u != 0);
    if (v < 0) out.push_back('-');
    while (n > 0) out.push_back(buf[--n]);
}

std::string fmt_int(std::int64_t v) {
    std::string s;
    append_int(s, v);
    return s;
}

namespace {

void append_uint_padded(std::string& out, std::uint64_t v, std::int32_t width) {
    char buf[24];
    std::int32_t n = 0;
    do {
        buf[n++] = static_cast<char>('0' + static_cast<std::int32_t>(v % 10u));
        v /= 10u;
    } while (v != 0);
    while (n < width) buf[n++] = '0';
    while (n > 0) out.push_back(buf[--n]);
}

std::int32_t clamp_decimals(std::int32_t d) { return d < 0 ? 0 : (d > 9 ? 9 : d); }

std::uint64_t pow10_u(std::int32_t e) {
    std::uint64_t r = 1;
    for (std::int32_t i = 0; i < e; ++i) r *= 10u;
    return r;
}

// Writes |v| (finite, < 1e15) with exactly d decimals into out (no sign). Returns false if the
// scaled value would overflow.
void append_fixed_abs(std::string& out, double av, std::int32_t d, bool trim_zeros) {
    while (d > 0 && av * static_cast<double>(pow10_u(d)) > 9.0e18) --d;
    const double scaled = std::floor(av * static_cast<double>(pow10_u(d)) + 0.5);
    const std::uint64_t u = static_cast<std::uint64_t>(scaled);
    const std::uint64_t p = pow10_u(d);
    const std::uint64_t ip = u / p;
    std::uint64_t fp = u % p;
    append_uint_padded(out, ip, 1);
    if (d == 0) return;
    std::int32_t width = d;
    if (trim_zeros) {
        while (width > 0 && fp % 10u == 0) {
            fp /= 10u;
            --width;
        }
        if (width == 0) return;
    }
    out.push_back('.');
    append_uint_padded(out, fp, width);
}

}  // namespace

void append_num(std::string& out, double v, std::int32_t max_decimals) {
    if (std::isnan(v)) {
        out.append("nan");
        return;
    }
    if (std::isinf(v)) {
        out.append(v < 0 ? "-inf" : "inf");
        return;
    }
    const std::int32_t d = clamp_decimals(max_decimals);
    const double av = v < 0 ? -v : v;
    if (av != 0.0 && (av >= 1e15 || av < 1e-4)) {
        std::int32_t e = static_cast<std::int32_t>(std::floor(std::log10(av)));
        double m = av / scale10(1.0, e);
        if (m >= 10.0) {
            m /= 10.0;
            ++e;
        }
        if (m < 1.0) {
            m *= 10.0;
            --e;
        }
        std::string mant;
        append_fixed_abs(mant, m, 6, true);
        if (mant == "10") {
            mant = "1";
            ++e;
        }
        if (v < 0) out.push_back('-');
        out.append(mant);
        out.push_back('e');
        out.push_back(e < 0 ? '-' : '+');
        append_uint_padded(out, static_cast<std::uint64_t>(e < 0 ? -e : e), 2);
        return;
    }
    std::string body;
    append_fixed_abs(body, av, d, true);
    if (v < 0 && body != "0") out.push_back('-');
    out.append(body);
}

std::string fmt_num(double v, std::int32_t max_decimals) {
    std::string s;
    append_num(s, v, max_decimals);
    return s;
}

std::string fmt_fixed(double v, std::int32_t decimals) {
    std::string s;
    if (std::isnan(v) || std::isinf(v) || v >= 1e15 || v <= -1e15) {
        append_num(s, v, decimals);
        return s;
    }
    const std::int32_t d = clamp_decimals(decimals);
    std::string body;
    append_fixed_abs(body, v < 0 ? -v : v, d, false);
    bool all_zero = true;
    for (char c : body) {
        if (c != '0' && c != '.') all_zero = false;
    }
    if (v < 0 && !all_zero) s.push_back('-');
    s.append(body);
    return s;
}

// ---- UTF-8 ----
bool utf8_next(std::string_view s, std::size_t& pos, std::uint32_t& cp) {
    const std::size_t n = s.size();
    if (pos >= n) {
        cp = 0;
        return false;
    }
    const std::uint32_t b0 = static_cast<std::uint8_t>(s[pos]);
    std::int32_t len = 0;
    std::uint32_t c = 0;
    std::uint32_t lo = 0;
    if (b0 < 0x80u) {
        cp = b0;
        ++pos;
        return true;
    } else if ((b0 & 0xE0u) == 0xC0u) {
        len = 2;
        c = b0 & 0x1Fu;
        lo = 0x80u;
    } else if ((b0 & 0xF0u) == 0xE0u) {
        len = 3;
        c = b0 & 0x0Fu;
        lo = 0x800u;
    } else if ((b0 & 0xF8u) == 0xF0u) {
        len = 4;
        c = b0 & 0x07u;
        lo = 0x10000u;
    } else {
        cp = 0xFFFDu;
        ++pos;
        return false;
    }
    if (pos + static_cast<std::size_t>(len) > n) {
        cp = 0xFFFDu;
        ++pos;
        return false;
    }
    for (std::int32_t k = 1; k < len; ++k) {
        const std::uint32_t b = static_cast<std::uint8_t>(s[pos + static_cast<std::size_t>(k)]);
        if ((b & 0xC0u) != 0x80u) {
            cp = 0xFFFDu;
            ++pos;
            return false;
        }
        c = (c << 6) | (b & 0x3Fu);
    }
    if (c < lo || c > 0x10FFFFu || (c >= 0xD800u && c <= 0xDFFFu)) {
        cp = 0xFFFDu;
        ++pos;
        return false;
    }
    cp = c;
    pos += static_cast<std::size_t>(len);
    return true;
}

void utf8_append(std::string& out, std::uint32_t cp) {
    if (cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) cp = 0xFFFDu;
    if (cp < 0x80u) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800u) {
        out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp < 0x10000u) {
        out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else {
        out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
}

bool utf8_valid(std::string_view s) {
    std::size_t pos = 0;
    std::uint32_t cp = 0;
    while (pos < s.size()) {
        if (!utf8_next(s, pos, cp)) return false;
    }
    return true;
}

std::size_t utf8_count(std::string_view s) {
    std::size_t pos = 0;
    std::size_t count = 0;
    std::uint32_t cp = 0;
    while (pos < s.size()) {
        utf8_next(s, pos, cp);
        ++count;
    }
    return count;
}

std::uint32_t hash32(std::string_view s) {
    std::uint32_t h = 2166136261u;
    for (char c : s) {
        h ^= static_cast<std::uint8_t>(c);
        h *= 16777619u;
    }
    return h;
}

}  // namespace st
