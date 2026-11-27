// st_rig.cpp - Owner: M2. STUB (ARCH): lookups work; parsers are placeholders.
#include "st_rig.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace st {

Index Rig::joint_index(std::string_view name) const {
    for (std::size_t i = 0; i < joints.size(); ++i) {
        if (joints[i].name == name) return static_cast<Index>(i);
    }
    return no_index;
}

Index Rig::socket_index(std::string_view name) const {
    for (std::size_t i = 0; i < sockets.size(); ++i) {
        if (sockets[i].name == name) return static_cast<Index>(i);
    }
    return no_index;
}

const Clip* ClipSet::find(std::string_view name, std::string_view variant) const {
    if (!variant.empty()) {
        std::string v(name);
        v.push_back('_');
        v.append(variant);
        for (const Clip& c : clips) {
            if (c.name == v) return &c;
        }
    }
    for (const Clip& c : clips) {
        if (c.name == name) return &c;
    }
    return nullptr;
}

bool parse_rig_json(std::string_view file_name, std::string_view, Rig&, std::vector<std::string>& errors) {
    errors.push_back(std::string(file_name) + ": not implemented yet (M2 stub)");
    return false;
}

bool parse_clips_json(std::string_view file_name, std::string_view, const Rig&, ClipSet&, std::vector<std::string>& errors) {
    errors.push_back(std::string(file_name) + ": not implemented yet (M2 stub)");
    return false;
}

}  // namespace st
