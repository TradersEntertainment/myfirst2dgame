// st_json.h - strict JSON DOM parser and writer, plus a field reader for data loaders.
// Owner: ARCH.
//
// Parser: RFC 8259 strict (no comments, no trailing commas, no NaN/Infinity, no leading zeros,
// no control characters in strings, duplicate keys rejected). UTF-8 is validated; \u escapes
// (including surrogate pairs) are decoded to UTF-8. A leading UTF-8 BOM is skipped. The parser
// is iterative (explicit stack) and nesting is limited (default 128) so neither parsing nor the
// recursive destructor can exhaust the native stack. Every Value remembers the line and column
// (1-based, column counted in bytes) where it started, for error messages in loaders.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace st {
namespace json {

enum class Type : std::uint8_t { Null, Bool, Number, String, Array, Object };

struct Member;

class Value {
public:
    Value();
    static Value null_value();
    static Value boolean(bool v);
    static Value number(double v);
    static Value string(std::string_view v);
    static Value array();
    static Value object();

    Type type() const { return type_; }
    bool is_null() const { return type_ == Type::Null; }
    bool is_bool() const { return type_ == Type::Bool; }
    bool is_number() const { return type_ == Type::Number; }
    bool is_string() const { return type_ == Type::String; }
    bool is_array() const { return type_ == Type::Array; }
    bool is_object() const { return type_ == Type::Object; }

    // Typed access with a fallback when the type does not match.
    bool as_bool(bool fallback) const;
    double as_double(double fallback) const;
    float as_float(float fallback) const;
    std::string_view as_string() const;  // empty view unless String

    // Arrays and objects. size() is 0 for scalars.
    std::size_t size() const;
    const Value& at(std::size_t i) const;           // array element (precondition: i < size)
    const Member& member(std::size_t i) const;      // object member in file order
    const Value* find(std::string_view key) const;  // object lookup, nullptr if absent

    // Building (used by the writer side: save files, FrameView dumps, tests).
    Value& push(Value v);                           // array append; returns the new element
    Value& set(std::string_view key, Value v);      // object insert or replace
    std::vector<Value>& items() { return arr_; }
    std::vector<Member>& members() { return obj_; }

    std::uint32_t line = 0;
    std::uint32_t col = 0;

private:
    friend class Parser;
    Type type_ = Type::Null;
    bool bool_ = false;
    double num_ = 0.0;
    std::string str_;
    std::vector<Value> arr_;
    std::vector<Member> obj_;
};

struct Member {
    std::string key;
    Value value;
};

std::string_view type_name(Type t);

struct ParseOptions {
    std::uint32_t max_depth = 128;
};

struct ParseError {
    std::string message;
    std::uint32_t line = 0;
    std::uint32_t col = 0;
    // "file:line:col: message"
    std::string format(std::string_view file) const;
};

// Parses a whole document. On failure out is left as null and err describes the first error.
bool parse(std::string_view text, Value& out, ParseError& err, const ParseOptions& opt = ParseOptions{});

struct WriteOptions {
    bool pretty = true;
    std::int32_t indent = 2;
    std::int32_t max_decimals = 6;
    // In pretty mode, arrays whose elements are all numbers/bools/null are written on one line.
    bool compact_scalar_arrays = true;
};

// Serialises a DOM. Non-finite numbers are written as null (and are a caller bug).
std::string write(const Value& v, const WriteOptions& opt = WriteOptions{});
void write_to(std::string& out, const Value& v, const WriteOptions& opt = WriteOptions{});
// Appends s as a JSON string literal (quotes included, escapes applied).
void append_quoted(std::string& out, std::string_view s);

// Streaming writer for large outputs (FrameView dumps) without building a DOM. Produces
// compact JSON. The caller is responsible for well-formed nesting.
class Writer {
public:
    explicit Writer(std::string& out, std::int32_t max_decimals = 5);
    void begin_object();
    void end_object();
    void begin_array();
    void end_array();
    void key(std::string_view k);
    void value(double v);
    void value_int(std::int64_t v);
    void value_bool(bool v);
    void value_str(std::string_view v);
    void value_null();
    // Convenience: key followed by value.
    void kv(std::string_view k, double v);
    void kv_int(std::string_view k, std::int64_t v);
    void kv_bool(std::string_view k, bool v);
    void kv_str(std::string_view k, std::string_view v);
    // Array of numbers on one line: "k":[a,b,c].
    void kv_floats(std::string_view k, const float* values, std::size_t count);

private:
    void comma();
    std::string& out_;
    std::int32_t decimals_;
    std::vector<std::uint8_t> first_;  // per nesting level: 1 = no element written yet
    bool after_key_ = false;
};

// ---- Diagnostics and field reading for data loaders ----

// Collects "file:line:col: message" lines. Loaders keep going after an error to report as many
// problems as possible in one run, then fail.
class Diag {
public:
    explicit Diag(std::string file_name);
    void error(const Value& at, std::string_view message);
    void error_at(std::uint32_t line, std::uint32_t col, std::string_view message);
    void warn(const Value& at, std::string_view message);
    bool ok() const { return errors_.empty(); }
    const std::vector<std::string>& errors() const { return errors_; }
    const std::vector<std::string>& warnings() const { return warnings_; }
    const std::string& file() const { return file_; }

private:
    std::string file_;
    std::vector<std::string> errors_;
    std::vector<std::string> warnings_;
};

// Reads the members of one JSON object, remembering which keys were consumed, so finish() can
// report unknown keys (catches typos like "radious"). Typical use:
//   Fields f(v, diag, "light");
//   float cd = f.num("cd", 10.0f);
//   std::string id = f.id("id");
//   f.finish();
class Fields {
public:
    Fields(const Value& obj, Diag& diag, std::string_view what);
    bool valid() const { return obj_ != nullptr; }
    const Value* opt(std::string_view key);  // nullptr if absent
    const Value* req(std::string_view key);  // reports an error if absent
    bool has(std::string_view key) const;
    float num(std::string_view key, float fallback);
    float req_num(std::string_view key);
    std::int32_t int32(std::string_view key, std::int32_t fallback);
    bool flag(std::string_view key, bool fallback);
    std::string str(std::string_view key, std::string_view fallback);
    std::string req_str(std::string_view key);
    // Like str but validates the [a-z0-9_]+ id rule; empty if absent and not required.
    std::string id(std::string_view key, bool required = true);
    // Reads an array of exactly n numbers. Returns false (and reports) on mismatch.
    bool floats(std::string_view key, float* out, std::size_t n, bool required);
    // Enumerated string: returns the index into options, or fallback when absent.
    std::int32_t choice(std::string_view key, const std::vector<std::string_view>& options, std::int32_t fallback);
    // Reports every member that was never read through this object.
    void finish();
    const Value& value() const;
    Diag& diag() { return diag_; }

private:
    const Value* obj_;
    Diag& diag_;
    std::string what_;
    std::vector<std::uint8_t> used_;
};

// Reads n numbers from an array value. Reports through diag when given.
bool read_floats(const Value& v, float* out, std::size_t n, Diag* diag);

}  // namespace json
}  // namespace st
