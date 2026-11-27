// st_loc.cpp - Owner: M4. STUB (ARCH): every lookup returns "[key]".
#include "st_loc.h"

#include <string>
#include <string_view>
#include <vector>

namespace st {

bool Loc::load(std::string_view, std::string_view file_name, std::string_view, std::vector<std::string>& errors) {
    errors.push_back(std::string(file_name) + ": not implemented yet (M4 stub)");
    return false;
}
void Loc::set_language(std::string_view lang) { lang_.assign(lang.data(), lang.size()); }
std::string_view Loc::get(std::string_view key) const {
    fallback_ = "[";
    fallback_.append(key);
    fallback_.push_back(']');
    return fallback_;
}
bool Loc::has(std::string_view, std::string_view) const { return false; }
std::vector<std::string> Loc::missing_keys() const { return {}; }
const Loc::Table* Loc::table(std::string_view) const { return nullptr; }

}  // namespace st
