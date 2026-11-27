// st_save.cpp - Owner: M4. STUB (ARCH): writes a minimal valid save; reading keeps defaults.
#include "st_save.h"

#include <string>
#include <string_view>
#include <vector>

namespace st {

std::string save_to_text(const SaveData& s) {
    json::Value root = json::Value::object();
    root.set("format", json::Value::number(static_cast<double>(s.format)));
    root.set("chapter", json::Value::string(s.chapter));
    return json::write(root);
}

bool save_from_text(std::string_view, SaveData& out, std::vector<std::string>& errors) {
    out = SaveData{};
    errors.push_back("save parsing not implemented yet (M4 stub)");
    return false;
}

}  // namespace st
