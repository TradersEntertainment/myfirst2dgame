// st_json.cpp - Owner: ARCH.
#include "st_json.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "st_str.h"

namespace st {
namespace json {

// ---------------------------------------------------------------- Value

Value::Value() = default;
Value Value::null_value() { return Value(); }
Value Value::boolean(bool v) {
    Value r;
    r.type_ = Type::Bool;
    r.bool_ = v;
    return r;
}
Value Value::number(double v) {
    Value r;
    r.type_ = Type::Number;
    r.num_ = v;
    return r;
}
Value Value::string(std::string_view v) {
    Value r;
    r.type_ = Type::String;
    r.str_.assign(v.data(), v.size());
    return r;
}
Value Value::array() {
    Value r;
    r.type_ = Type::Array;
    return r;
}
Value Value::object() {
    Value r;
    r.type_ = Type::Object;
    return r;
}

bool Value::as_bool(bool fallback) const { return type_ == Type::Bool ? bool_ : fallback; }
double Value::as_double(double fallback) const { return type_ == Type::Number ? num_ : fallback; }
float Value::as_float(float fallback) const {
    if (type_ != Type::Number) return fallback;
    if (num_ > 3.0e38 || num_ < -3.0e38) return fallback;
    return static_cast<float>(num_);
}
std::string_view Value::as_string() const {
    if (type_ != Type::String) return std::string_view();
    return std::string_view(str_);
}
std::size_t Value::size() const {
    if (type_ == Type::Array) return arr_.size();
    if (type_ == Type::Object) return obj_.size();
    return 0;
}
const Value& Value::at(std::size_t i) const { return arr_[i]; }
const Member& Value::member(std::size_t i) const { return obj_[i]; }
const Value* Value::find(std::string_view key) const {
    if (type_ != Type::Object) return nullptr;
    for (const Member& m : obj_) {
        if (m.key == key) return &m.value;
    }
    return nullptr;
}
Value& Value::push(Value v) {
    type_ = Type::Array;
    arr_.push_back(std::move(v));
    return arr_.back();
}
Value& Value::set(std::string_view key, Value v) {
    type_ = Type::Object;
    for (Member& m : obj_) {
        if (m.key == key) {
            m.value = std::move(v);
            return m.value;
        }
    }
    obj_.push_back(Member{std::string(key), std::move(v)});
    return obj_.back().value;
}

std::string_view type_name(Type t) {
    switch (t) {
        case Type::Null: return "null";
        case Type::Bool: return "boolean";
        case Type::Number: return "number";
        case Type::String: return "string";
        case Type::Array: return "array";
        case Type::Object: return "object";
    }
    return "?";
}

std::string ParseError::format(std::string_view file) const {
    std::string s(file);
    s.push_back(':');
    append_int(s, line);
    s.push_back(':');
    append_int(s, col);
    s.append(": ");
    s.append(message);
    return s;
}

// ---------------------------------------------------------------- Parser

class Parser {
public:
    Parser(std::string_view text, const ParseOptions& opt) : text_(text), opt_(opt) {}

    bool run(Value& out, ParseError& err) {
        if (starts_with(text_, "\xEF\xBB\xBF")) {
            pos_ = 3;
            line_start_ = 3;
        }
        Value root;
        std::vector<Value*> stack;
        std::vector<std::string> pending_keys;  // parallel to stack for objects
        bool have_root = false;
        skip_ws();
        for (;;) {
            // Expect a value here.
            skip_ws();
            if (pos_ >= text_.size()) return fail(err, have_root ? "unexpected end of input" : "empty document");
            Value v;
            v.line = line_;
            v.col = col();
            const char c = text_[pos_];
            bool container = false;
            if (c == '{') {
                v.type_ = Type::Object;
                ++pos_;
                container = true;
            } else if (c == '[') {
                v.type_ = Type::Array;
                ++pos_;
                container = true;
            } else if (!parse_scalar(v)) {
                return fail(err, msg_);
            }
            if (container && stack.size() + 1 > opt_.max_depth) return fail(err, "nesting too deep");
            // Attach.
            Value* placed = nullptr;
            if (stack.empty()) {
                root = std::move(v);
                placed = &root;
                have_root = true;
            } else {
                Value* parent = stack.back();
                if (parent->type_ == Type::Array) {
                    parent->arr_.push_back(std::move(v));
                    placed = &parent->arr_.back();
                } else {
                    parent->obj_.push_back(Member{std::move(pending_keys.back()), std::move(v)});
                    placed = &parent->obj_.back().value;
                }
            }
            if (container) {
                stack.push_back(placed);
                pending_keys.emplace_back();
                skip_ws();
                const char close = placed->type_ == Type::Object ? '}' : ']';
                if (pos_ < text_.size() && text_[pos_] == close) {
                    ++pos_;
                    stack.pop_back();
                    pending_keys.pop_back();
                } else if (placed->type_ == Type::Object) {
                    if (!read_key(pending_keys.back())) return fail(err, msg_);
                    continue;
                } else {
                    continue;
                }
            }
            // After a complete value: close containers or move to the next element.
            for (;;) {
                if (stack.empty()) {
                    skip_ws();
                    if (pos_ != text_.size()) return fail(err, "unexpected content after the document");
                    out = std::move(root);
                    return true;
                }
                Value* top = stack.back();
                skip_ws();
                if (pos_ >= text_.size()) return fail(err, "unexpected end of input");
                const char d = text_[pos_];
                const char close = top->type_ == Type::Object ? '}' : ']';
                if (d == ',') {
                    ++pos_;
                    skip_ws();
                    if (pos_ < text_.size() && (text_[pos_] == ']' || text_[pos_] == '}')) {
                        return fail(err, "trailing comma");
                    }
                    if (top->type_ == Type::Object) {
                        if (!read_key(pending_keys.back())) return fail(err, msg_);
                    }
                    break;  // parse next value
                }
                if (d == close) {
                    ++pos_;
                    if (top->type_ == Type::Object && !check_duplicates(*top)) return fail_at(err, msg_, dup_line_, dup_col_);
                    stack.pop_back();
                    pending_keys.pop_back();
                    continue;
                }
                return fail(err, top->type_ == Type::Object ? "expected ',' or '}'" : "expected ',' or ']'");
            }
        }
    }

private:
    std::uint32_t col() const { return static_cast<std::uint32_t>(pos_ - line_start_ + 1); }

    bool fail(ParseError& err, std::string_view m) { return fail_at(err, m, line_, col()); }
    bool fail_at(ParseError& err, std::string_view m, std::uint32_t l, std::uint32_t c) {
        err.message.assign(m.data(), m.size());
        err.line = l;
        err.col = c;
        return false;
    }

    void skip_ws() {
        while (pos_ < text_.size()) {
            const char c = text_[pos_];
            if (c == ' ' || c == '\t' || c == '\r') {
                ++pos_;
            } else if (c == '\n') {
                ++pos_;
                ++line_;
                line_start_ = pos_;
            } else {
                break;
            }
        }
    }

    bool read_key(std::string& key) {
        skip_ws();
        if (pos_ >= text_.size() || text_[pos_] != '"') {
            msg_ = "expected a string key";
            return false;
        }
        if (!parse_string(key)) return false;
        skip_ws();
        if (pos_ >= text_.size() || text_[pos_] != ':') {
            msg_ = "expected ':' after key";
            return false;
        }
        ++pos_;
        return true;
    }

    bool check_duplicates(const Value& obj) {
        const std::size_t n = obj.obj_.size();
        if (n < 2) return true;
        std::vector<std::size_t> idx(n);
        for (std::size_t i = 0; i < n; ++i) idx[i] = i;
        std::sort(idx.begin(), idx.end(), [&obj](std::size_t a, std::size_t b) {
            if (obj.obj_[a].key == obj.obj_[b].key) return a < b;
            return obj.obj_[a].key < obj.obj_[b].key;
        });
        for (std::size_t i = 1; i < n; ++i) {
            if (obj.obj_[idx[i]].key == obj.obj_[idx[i - 1]].key) {
                const Value& dup = obj.obj_[idx[i]].value;
                msg_ = cat({"duplicate key \"", obj.obj_[idx[i]].key, "\""});
                dup_line_ = dup.line;
                dup_col_ = dup.col;
                return false;
            }
        }
        return true;
    }

    bool parse_scalar(Value& v) {
        const char c = text_[pos_];
        if (c == '"') {
            v.type_ = Type::String;
            return parse_string(v.str_);
        }
        if (c == 't') return literal("true", v, Type::Bool, true);
        if (c == 'f') return literal("false", v, Type::Bool, false);
        if (c == 'n') return literal("null", v, Type::Null, false);
        if (c == '-' || ascii_is_digit(c)) {
            const std::size_t start = pos_;
            while (pos_ < text_.size()) {
                const char d = text_[pos_];
                if (ascii_is_digit(d) || d == '-' || d == '+' || d == '.' || d == 'e' || d == 'E') {
                    ++pos_;
                } else {
                    break;
                }
            }
            double num = 0.0;
            if (!parse_double(text_.substr(start, pos_ - start), num, false)) {
                pos_ = start;
                msg_ = "invalid number";
                return false;
            }
            v.type_ = Type::Number;
            v.num_ = num;
            return true;
        }
        msg_ = "unexpected character";
        if (c == '/') msg_ = "comments are not allowed in JSON";
        if (c == '\'') msg_ = "strings must use double quotes";
        if (c == ']' || c == '}') msg_ = "unexpected closing bracket";
        return false;
    }

    bool literal(std::string_view word, Value& v, Type t, bool b) {
        if (text_.substr(pos_, word.size()) != word) {
            msg_ = "invalid literal";
            return false;
        }
        pos_ += word.size();
        if (pos_ < text_.size() && ascii_is_alnum(text_[pos_])) {
            msg_ = "invalid literal";
            return false;
        }
        v.type_ = t;
        v.bool_ = b;
        return true;
    }

    bool hex4(std::uint32_t& out) {
        if (pos_ + 4 > text_.size()) return false;
        std::uint32_t r = 0;
        for (std::size_t i = 0; i < 4; ++i) {
            const char c = text_[pos_ + i];
            std::uint32_t d = 0;
            if (c >= '0' && c <= '9') {
                d = static_cast<std::uint32_t>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                d = static_cast<std::uint32_t>(c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
                d = static_cast<std::uint32_t>(c - 'A' + 10);
            } else {
                return false;
            }
            r = r * 16u + d;
        }
        pos_ += 4;
        out = r;
        return true;
    }

    bool parse_string(std::string& out) {
        ++pos_;  // opening quote
        out.clear();
        for (;;) {
            if (pos_ >= text_.size()) {
                msg_ = "unterminated string";
                return false;
            }
            const char c = text_[pos_];
            const std::uint8_t u = static_cast<std::uint8_t>(c);
            if (c == '"') {
                ++pos_;
                return true;
            }
            if (u < 0x20u) {
                msg_ = c == '\n' ? "unterminated string (newline in string)" : "control character in string";
                return false;
            }
            if (c == '\\') {
                ++pos_;
                if (pos_ >= text_.size()) {
                    msg_ = "unterminated escape";
                    return false;
                }
                const char e = text_[pos_++];
                switch (e) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        std::uint32_t cp = 0;
                        if (!hex4(cp)) {
                            msg_ = "bad \\u escape";
                            return false;
                        }
                        if (cp >= 0xD800u && cp <= 0xDBFFu) {
                            std::uint32_t lo = 0;
                            if (pos_ + 2 > text_.size() || text_[pos_] != '\\' || text_[pos_ + 1] != 'u') {
                                msg_ = "unpaired surrogate in \\u escape";
                                return false;
                            }
                            pos_ += 2;
                            if (!hex4(lo) || lo < 0xDC00u || lo > 0xDFFFu) {
                                msg_ = "unpaired surrogate in \\u escape";
                                return false;
                            }
                            cp = 0x10000u + ((cp - 0xD800u) << 10) + (lo - 0xDC00u);
                        } else if (cp >= 0xDC00u && cp <= 0xDFFFu) {
                            msg_ = "unpaired surrogate in \\u escape";
                            return false;
                        }
                        utf8_append(out, cp);
                        break;
                    }
                    default:
                        --pos_;
                        msg_ = "invalid escape";
                        return false;
                }
                continue;
            }
            if (u < 0x80u) {
                out.push_back(c);
                ++pos_;
                continue;
            }
            const std::size_t start = pos_;
            std::uint32_t cp = 0;
            if (!utf8_next(text_, pos_, cp)) {
                pos_ = start;
                msg_ = "invalid UTF-8 in string";
                return false;
            }
            out.append(text_.substr(start, pos_ - start));
        }
    }

    std::string_view text_;
    ParseOptions opt_;
    std::size_t pos_ = 0;
    std::size_t line_start_ = 0;
    std::uint32_t line_ = 1;
    std::uint32_t dup_line_ = 0;
    std::uint32_t dup_col_ = 0;
    std::string msg_;
};

bool parse(std::string_view text, Value& out, ParseError& err, const ParseOptions& opt) {
    out = Value();
    Parser p(text, opt);
    Value tmp;
    if (!p.run(tmp, err)) return false;
    out = std::move(tmp);
    return true;
}

// ---------------------------------------------------------------- Writer (DOM)

void append_quoted(std::string& out, std::string_view s) {
    out.push_back('"');
    for (char c : s) {
        const std::uint8_t u = static_cast<std::uint8_t>(c);
        switch (c) {
            case '"': out.append("\\\""); break;
            case '\\': out.append("\\\\"); break;
            case '\n': out.append("\\n"); break;
            case '\r': out.append("\\r"); break;
            case '\t': out.append("\\t"); break;
            case '\b': out.append("\\b"); break;
            case '\f': out.append("\\f"); break;
            default:
                if (u < 0x20u) {
                    const char* hex = "0123456789abcdef";
                    out.append("\\u00");
                    out.push_back(hex[u >> 4]);
                    out.push_back(hex[u & 15u]);
                } else {
                    out.push_back(c);
                }
        }
    }
    out.push_back('"');
}

namespace {

void append_number(std::string& out, double v, std::int32_t decimals) {
    if (!std::isfinite(v)) {
        out.append("null");
        return;
    }
    append_num(out, v, decimals);
}

bool is_scalar_array(const Value& v) {
    for (std::size_t i = 0; i < v.size(); ++i) {
        const Type t = v.at(i).type();
        if (t == Type::Array || t == Type::Object || t == Type::String) return false;
    }
    return true;
}

void newline(std::string& out, const WriteOptions& opt, std::int32_t depth) {
    if (!opt.pretty) return;
    out.push_back('\n');
    for (std::int32_t i = 0; i < depth * opt.indent; ++i) out.push_back(' ');
}

void write_rec(std::string& out, const Value& v, const WriteOptions& opt, std::int32_t depth) {
    switch (v.type()) {
        case Type::Null: out.append("null"); return;
        case Type::Bool: out.append(v.as_bool(false) ? "true" : "false"); return;
        case Type::Number: append_number(out, v.as_double(0.0), opt.max_decimals); return;
        case Type::String: append_quoted(out, v.as_string()); return;
        case Type::Array: {
            if (v.size() == 0) {
                out.append("[]");
                return;
            }
            const bool one_line = !opt.pretty || (opt.compact_scalar_arrays && is_scalar_array(v));
            out.push_back('[');
            for (std::size_t i = 0; i < v.size(); ++i) {
                if (i > 0) out.append(one_line && opt.pretty ? ", " : ",");
                if (!one_line) newline(out, opt, depth + 1);
                write_rec(out, v.at(i), opt, depth + 1);
            }
            if (!one_line) newline(out, opt, depth);
            out.push_back(']');
            return;
        }
        case Type::Object: {
            if (v.size() == 0) {
                out.append("{}");
                return;
            }
            out.push_back('{');
            for (std::size_t i = 0; i < v.size(); ++i) {
                if (i > 0) out.push_back(',');
                newline(out, opt, depth + 1);
                append_quoted(out, v.member(i).key);
                out.append(opt.pretty ? ": " : ":");
                write_rec(out, v.member(i).value, opt, depth + 1);
            }
            newline(out, opt, depth);
            out.push_back('}');
            return;
        }
    }
}

}  // namespace

void write_to(std::string& out, const Value& v, const WriteOptions& opt) { write_rec(out, v, opt, 0); }

std::string write(const Value& v, const WriteOptions& opt) {
    std::string s;
    write_to(s, v, opt);
    if (opt.pretty) s.push_back('\n');
    return s;
}

// ---------------------------------------------------------------- Writer (streaming)

Writer::Writer(std::string& out, std::int32_t max_decimals) : out_(out), decimals_(max_decimals) {}

void Writer::comma() {
    if (after_key_) {
        after_key_ = false;
        return;
    }
    if (!first_.empty()) {
        if (first_.back() == 0) out_.push_back(',');
        first_.back() = 0;
    }
}
void Writer::begin_object() {
    comma();
    out_.push_back('{');
    first_.push_back(1);
}
void Writer::end_object() {
    out_.push_back('}');
    if (!first_.empty()) first_.pop_back();
}
void Writer::begin_array() {
    comma();
    out_.push_back('[');
    first_.push_back(1);
}
void Writer::end_array() {
    out_.push_back(']');
    if (!first_.empty()) first_.pop_back();
}
void Writer::key(std::string_view k) {
    comma();
    append_quoted(out_, k);
    out_.push_back(':');
    after_key_ = true;
}
void Writer::value(double v) {
    comma();
    append_number(out_, v, decimals_);
}
void Writer::value_int(std::int64_t v) {
    comma();
    append_int(out_, v);
}
void Writer::value_bool(bool v) {
    comma();
    out_.append(v ? "true" : "false");
}
void Writer::value_str(std::string_view v) {
    comma();
    append_quoted(out_, v);
}
void Writer::value_null() {
    comma();
    out_.append("null");
}
void Writer::kv(std::string_view k, double v) {
    key(k);
    value(v);
}
void Writer::kv_int(std::string_view k, std::int64_t v) {
    key(k);
    value_int(v);
}
void Writer::kv_bool(std::string_view k, bool v) {
    key(k);
    value_bool(v);
}
void Writer::kv_str(std::string_view k, std::string_view v) {
    key(k);
    value_str(v);
}
void Writer::kv_floats(std::string_view k, const float* values, std::size_t count) {
    key(k);
    begin_array();
    for (std::size_t i = 0; i < count; ++i) value(static_cast<double>(values[i]));
    end_array();
}

// ---------------------------------------------------------------- Diag / Fields

Diag::Diag(std::string file_name) : file_(std::move(file_name)) {}

void Diag::error_at(std::uint32_t line, std::uint32_t col, std::string_view message) {
    std::string s = file_;
    s.push_back(':');
    append_int(s, line);
    s.push_back(':');
    append_int(s, col);
    s.append(": ");
    s.append(message);
    errors_.push_back(std::move(s));
}
void Diag::error(const Value& at, std::string_view message) { error_at(at.line, at.col, message); }
void Diag::warn(const Value& at, std::string_view message) {
    std::string s = file_;
    s.push_back(':');
    append_int(s, at.line);
    s.push_back(':');
    append_int(s, at.col);
    s.append(": warning: ");
    s.append(message);
    warnings_.push_back(std::move(s));
}

Fields::Fields(const Value& obj, Diag& diag, std::string_view what) : obj_(nullptr), diag_(diag), what_(what) {
    if (!obj.is_object()) {
        diag_.error(obj, cat({what_, " must be an object, found ", type_name(obj.type())}));
        return;
    }
    obj_ = &obj;
    used_.assign(obj.size(), 0);
}

const Value& Fields::value() const { return *obj_; }

bool Fields::has(std::string_view key) const { return obj_ != nullptr && obj_->find(key) != nullptr; }

const Value* Fields::opt(std::string_view key) {
    if (obj_ == nullptr) return nullptr;
    for (std::size_t i = 0; i < obj_->size(); ++i) {
        if (obj_->member(i).key == key) {
            used_[i] = 1;
            return &obj_->member(i).value;
        }
    }
    return nullptr;
}

const Value* Fields::req(std::string_view key) {
    const Value* v = opt(key);
    if (v == nullptr && obj_ != nullptr) diag_.error(*obj_, cat({what_, ": missing required field \"", key, "\""}));
    return v;
}

float Fields::num(std::string_view key, float fallback) {
    const Value* v = opt(key);
    if (v == nullptr) return fallback;
    if (!v->is_number()) {
        diag_.error(*v, cat({what_, ".", key, " must be a number"}));
        return fallback;
    }
    return v->as_float(fallback);
}

float Fields::req_num(std::string_view key) {
    const Value* v = req(key);
    if (v == nullptr) return 0.0f;
    if (!v->is_number()) {
        diag_.error(*v, cat({what_, ".", key, " must be a number"}));
        return 0.0f;
    }
    return v->as_float(0.0f);
}

std::int32_t Fields::int32(std::string_view key, std::int32_t fallback) {
    const Value* v = opt(key);
    if (v == nullptr) return fallback;
    const double d = v->as_double(0.5);
    if (!v->is_number() || d != std::floor(d) || d > 2147483647.0 || d < -2147483648.0) {
        diag_.error(*v, cat({what_, ".", key, " must be an integer"}));
        return fallback;
    }
    return static_cast<std::int32_t>(d);
}

bool Fields::flag(std::string_view key, bool fallback) {
    const Value* v = opt(key);
    if (v == nullptr) return fallback;
    if (!v->is_bool()) {
        diag_.error(*v, cat({what_, ".", key, " must be true or false"}));
        return fallback;
    }
    return v->as_bool(fallback);
}

std::string Fields::str(std::string_view key, std::string_view fallback) {
    const Value* v = opt(key);
    if (v == nullptr) return std::string(fallback);
    if (!v->is_string()) {
        diag_.error(*v, cat({what_, ".", key, " must be a string"}));
        return std::string(fallback);
    }
    return std::string(v->as_string());
}

std::string Fields::req_str(std::string_view key) {
    const Value* v = req(key);
    if (v == nullptr) return std::string();
    if (!v->is_string()) {
        diag_.error(*v, cat({what_, ".", key, " must be a string"}));
        return std::string();
    }
    return std::string(v->as_string());
}

std::string Fields::id(std::string_view key, bool required) {
    const Value* v = required ? req(key) : opt(key);
    if (v == nullptr) return std::string();
    if (!v->is_string() || !is_valid_id(v->as_string())) {
        diag_.error(*v, cat({what_, ".", key, " must be an id: lowercase ASCII letters, digits and _"}));
        return std::string();
    }
    return std::string(v->as_string());
}

bool Fields::floats(std::string_view key, float* out, std::size_t n, bool required) {
    const Value* v = required ? req(key) : opt(key);
    if (v == nullptr) return false;
    return read_floats(*v, out, n, &diag_);
}

std::int32_t Fields::choice(std::string_view key, const std::vector<std::string_view>& options, std::int32_t fallback) {
    const Value* v = opt(key);
    if (v == nullptr) return fallback;
    if (v->is_string()) {
        for (std::size_t i = 0; i < options.size(); ++i) {
            if (options[i] == v->as_string()) return static_cast<std::int32_t>(i);
        }
    }
    std::string list;
    for (std::size_t i = 0; i < options.size(); ++i) {
        if (i > 0) list.append(", ");
        list.append(options[i]);
    }
    diag_.error(*v, cat({what_, ".", key, " must be one of: ", list}));
    return fallback;
}

void Fields::finish() {
    if (obj_ == nullptr) return;
    for (std::size_t i = 0; i < used_.size(); ++i) {
        if (used_[i] == 0) {
            diag_.error(obj_->member(i).value, cat({what_, ": unknown field \"", obj_->member(i).key, "\""}));
        }
    }
}

bool read_floats(const Value& v, float* out, std::size_t n, Diag* diag) {
    if (!v.is_array() || v.size() != n) {
        if (diag != nullptr) diag->error(v, cat({"expected an array of ", fmt_int(static_cast<std::int64_t>(n)), " numbers"}));
        return false;
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (!v.at(i).is_number()) {
            if (diag != nullptr) diag->error(v.at(i), "expected a number");
            return false;
        }
    }
    for (std::size_t i = 0; i < n; ++i) out[i] = v.at(i).as_float(0.0f);
    return true;
}

}  // namespace json
}  // namespace st
