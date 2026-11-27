// test_json.cpp - strict JSON parser, writer, diagnostics and field reader.
#include <string>
#include <vector>

#include "st_json.h"
#include "st_test.h"

using namespace st;

namespace {
bool parses(const std::string& s) {
    json::Value v;
    json::ParseError e;
    return json::parse(s, v, e);
}
json::ParseError error_of(const std::string& s) {
    json::Value v;
    json::ParseError e;
    json::parse(s, v, e);
    return e;
}
}  // namespace

ST_TEST(json_parse_basics) {
    json::Value v;
    json::ParseError e;
    ST_EXPECT(json::parse("{\"a\": [1, 2.5, -3e2], \"b\": {\"c\": true, \"d\": null}, \"s\": \"x\\ny\"}", v, e));
    ST_EXPECT(v.is_object());
    const json::Value* a = v.find("a");
    ST_EXPECT(a != nullptr && a->size() == 3);
    ST_EXPECT_NEAR(a->at(2).as_double(0), -300.0, 0);
    ST_EXPECT(v.find("b")->find("c")->as_bool(false));
    ST_EXPECT(v.find("b")->find("d")->is_null());
    ST_EXPECT_STR(std::string(v.find("s")->as_string()), "x\ny");
    ST_EXPECT(v.find("zzz") == nullptr);
    ST_EXPECT(parses("  42 "));
    ST_EXPECT(parses("\"just a string\""));
    ST_EXPECT(parses("[]") && parses("{}"));
}

ST_TEST(json_strictness) {
    ST_EXPECT(!parses(""));
    ST_EXPECT(!parses("[1, 2,]"));
    ST_EXPECT(!parses("{\"a\": 1,}"));
    ST_EXPECT(!parses("// c\n{}"));
    ST_EXPECT(!parses("{'a': 1}"));
    ST_EXPECT(!parses("[01]"));
    ST_EXPECT(!parses("[1.]"));
    ST_EXPECT(!parses("[NaN]"));
    ST_EXPECT(!parses("[Infinity]"));
    ST_EXPECT(!parses("[1,5]x"));
    ST_EXPECT(!parses("\"tab\there\""));
    ST_EXPECT(!parses("\"bad \\x escape\""));
    ST_EXPECT(!parses("\"\\ud800\""));
    ST_EXPECT(!parses("{\"a\": 1, \"a\": 2}"));
    ST_EXPECT(!parses("[trueish]"));
    ST_EXPECT(!parses("\"\xC3\""));
    ST_EXPECT(!parses("{\"a\" 1}"));
    ST_EXPECT(parses("\xEF\xBB\xBF{}"));  // BOM tolerated
}

ST_TEST(json_error_positions) {
    json::ParseError e = error_of("{\n  \"a\": 1,\n  \"b\": [1, 2,]\n}");
    ST_EXPECT_EQ(e.line, 3u);
    ST_EXPECT_STR(e.message, "trailing comma");
    e = error_of("{\n\"x\": 1,\n\"x\": 2}");
    ST_EXPECT_EQ(e.line, 3u);
    ST_EXPECT_EQ(e.col, 6u);
    ST_EXPECT(e.message.find("duplicate key") != std::string::npos);
    e = error_of("[1, 2, @]");
    ST_EXPECT_EQ(e.line, 1u);
    ST_EXPECT_EQ(e.col, 8u);
    ST_EXPECT_STR(e.format("f.json"), "f.json:1:8: unexpected character");
}

ST_TEST(json_unicode) {
    json::Value v;
    json::ParseError e;
    ST_EXPECT(json::parse("[\"\\u011f\\u015f\\u0131\\u0130\", \"\\ud83c\\udf1e\", \"Gündöndü\"]", v, e));
    ST_EXPECT_STR(std::string(v.at(0).as_string()), "ğşıİ");
    ST_EXPECT_STR(std::string(v.at(1).as_string()), "\xF0\x9F\x8C\x9E");
    ST_EXPECT_STR(std::string(v.at(2).as_string()), "Gündöndü");
}

ST_TEST(json_depth_limit) {
    std::string deep(100000, '[');
    ST_EXPECT(!parses(deep));  // must fail cleanly, not overflow the stack
    std::string ok_depth;
    for (int i = 0; i < 100; ++i) ok_depth += "[";
    for (int i = 0; i < 100; ++i) ok_depth += "]";
    ST_EXPECT(parses(ok_depth));
    ST_EXPECT_STR(error_of(deep).message, "nesting too deep");
}

ST_TEST(json_write_round_trip) {
    json::Value root = json::Value::object();
    root.set("name", json::Value::string("Lale \"the\" girl\n"));
    root.set("hour", json::Value::number(6.0833333));
    json::Value& arr = root.set("pos", json::Value::array());
    arr.push(json::Value::number(1.5));
    arr.push(json::Value::number(-0.0));
    arr.push(json::Value::boolean(true));
    root.set("nested", json::Value::object()).set("x", json::Value::null_value());
    const std::string pretty = json::write(root);
    json::WriteOptions compact;
    compact.pretty = false;
    const std::string small_text = json::write(root, compact);
    ST_EXPECT_STR(small_text, "{\"name\":\"Lale \\\"the\\\" girl\\n\",\"hour\":6.083333,\"pos\":[1.5,0,true],\"nested\":{\"x\":null}}");
    json::Value back;
    json::ParseError e;
    ST_EXPECT(json::parse(pretty, back, e));
    ST_EXPECT_STR(json::write(back, compact), small_text);
    // replace existing key
    root.set("hour", json::Value::number(7.0));
    ST_EXPECT_NEAR(root.find("hour")->as_double(0), 7.0, 0);
    ST_EXPECT_EQ(root.size(), 4u);
}

ST_TEST(json_streaming_writer) {
    std::string out;
    json::Writer w(out, 3);
    w.begin_object();
    w.kv("a", 1.23456);
    w.key("list");
    w.begin_array();
    w.value_int(1);
    w.value_str("x");
    w.begin_object();
    w.kv_bool("t", true);
    w.end_object();
    w.end_array();
    const float f3[3] = {1.0f, 2.5f, -3.0f};
    w.kv_floats("v", f3, 3);
    w.end_object();
    ST_EXPECT_STR(out, "{\"a\":1.235,\"list\":[1,\"x\",{\"t\":true}],\"v\":[1,2.5,-3]}");
    ST_EXPECT(parses(out));
}

ST_TEST(json_fields_reader) {
    json::Value v;
    json::ParseError e;
    ST_EXPECT(json::parse("{\"id\": \"lamp_1\", \"cd\": 20, \"radious\": 3, \"pos\": [1,2,3], \"kind\": \"spot\", \"bad\": \"Bad-Id\"}", v, e));
    json::Diag d("ch.json");
    json::Fields f(v, d, "light");
    ST_EXPECT_STR(f.id("id"), "lamp_1");
    ST_EXPECT_NEAR(f.num("cd", 1.0f), 20.0f, 0);
    ST_EXPECT_NEAR(f.num("radius", 8.0f), 8.0f, 0);
    float p[3] = {0, 0, 0};
    ST_EXPECT(f.floats("pos", p, 3, true));
    ST_EXPECT_NEAR(p[2], 3.0f, 0);
    ST_EXPECT_EQ(f.choice("kind", {"point", "spot"}, 0), 1);
    ST_EXPECT_STR(f.id("bad"), "");
    f.finish();
    ST_EXPECT(!d.ok());
    ST_EXPECT_EQ(d.errors().size(), 2u);  // bad id + unknown field "radious"
    bool saw_unknown = false;
    for (const std::string& s : d.errors()) {
        if (s.find("unknown field \"radious\"") != std::string::npos && s.find("ch.json:1:") == 0) saw_unknown = true;
    }
    ST_EXPECT(saw_unknown);
    json::Diag d2("x.json");
    json::Fields g(json::Value::number(3), d2, "thing");
    ST_EXPECT(!g.valid());
    ST_EXPECT(!d2.ok());
}
