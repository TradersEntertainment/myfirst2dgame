// st_lab_wear.cpp - see st_lab_wear.h.
#include "st_lab_wear.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "Core/st_json.h"  // lint-allow(header): body.json is read with the core's reader, as probe_feel.json
#include "Core/st_str.h"  // lint-allow(header): locale-free number text for the log lines
#include "st_lab_body.h"

namespace stdemo {

namespace {

std::string field_text(const st::json::Value& root, std::string_view key) {
    const st::json::Value* v = root.find(key);
    if (v == nullptr || !v->is_string()) {
        return std::string();
    }
    return std::string(v->as_string());
}

}  // namespace

bool parse_lab_wear(std::string_view text, LabWear& out, std::vector<std::string>& messages) {
    out = LabWear();
    st::json::Value root;
    st::json::ParseError err;
    if (!st::json::parse(text, root, err)) {
        messages.push_back("body.json: " + err.format("body.json"));
        return false;
    }
    if (!root.is_object()) {
        messages.push_back("body.json: not an object");
        return false;
    }
    if (field_text(root, "format") != "sunturn-body/1") {
        messages.push_back("body.json: format is not sunturn-body/1");
        return false;
    }
    out.tag = field_text(root, "tag");
    out.asset = field_text(root, "asset");
    out.rest = field_text(root, "rest");
    out.rest_source = field_text(root, "rest_source");
    bool ok = true;
    for (const char* key : {"tag", "asset", "rest"}) {
        if (field_text(root, key).empty()) {
            messages.push_back(std::string("body.json: \"") + key + "\" missing or empty");
            ok = false;
        }
    }
    return ok;
}

bool lab_wear_body(FeelLab& lab, bool wear_ok, const LabWear& wear, std::string_view rest_text, bool asset_present,
                   std::vector<std::string>& messages) {
    std::string why;
    std::string unused;
    if (!wear_ok) {
        lab.set_body(nullptr, unused);
        messages.push_back("body: no figure named (Data/body.json missing or broken): the capsule figure, pass O's measures");
        return false;
    }
    if (!asset_present) {
        lab.set_body(nullptr, unused);
        messages.push_back("body: " + wear.asset + " is not imported (gen_manifest.json \"skeletal\" does not list it): the capsule figure, pass O's measures");
        return false;
    }
    BodyRest rest;
    std::vector<std::string> rest_messages;
    if (rest_text.empty() || !parse_body_rest(rest_text, rest, rest_messages)) {
        lab.set_body(nullptr, unused);
        messages.push_back("body: the rest file " + wear.rest + " is missing or broken: the capsule figure, pass O's measures");
        for (const std::string& m : rest_messages) {
            messages.push_back("body: " + wear.rest + ": " + m);
        }
        return false;
    }
    if (!lab.set_body(&rest, why)) {
        lab.set_body(nullptr, unused);
        messages.push_back("body: " + wear.rest + ": " + why + ": the capsule figure, pass O's measures");
        return false;
    }
    messages.push_back("body: the lab wears " + wear.tag + " (" + wear.asset + ", " + st::fmt_int(static_cast<std::int64_t>(rest.bones.size())) + " bones, skirt " +
                       (rest.skirt.present ? "yes" : "no") + ", braid bones " + st::fmt_int(rest.hair.count) + "); her measures in the lab");
    return true;
}

bool lab_part_drawn_with_body(const LabPart& part) {
    return part.kit < 0 && (part.tint == LabTint::Pole || part.tint == LabTint::Brass);
}

}  // namespace stdemo
