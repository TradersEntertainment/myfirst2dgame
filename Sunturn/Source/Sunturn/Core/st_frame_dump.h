// st_frame_dump.h - JSON dumps of a FrameView (Blender previz, tests) and of the UI draw list
// (PIL rasteriser). Owner: ARCH. Formats: DATA_FORMATS.md "FrameView dump" / "UI dump".
#pragma once

#include <cstdint>
#include <string>

#include "st_frame.h"

namespace st {

struct DumpOptions {
    bool include_statics = true;     // statics are large; previz needs them once
    bool include_ui = true;
    bool include_particles = true;
    std::int32_t decimals = 5;
};

// Appends one compact JSON object (no trailing newline).
void dump_frame_json(const FrameView& f, const DumpOptions& opt, std::string& out);
// {"format":1,"canvas":[1920,1080],"names":[...],"cmds":[...]}
void dump_ui_json(const FrameView& f, std::string& out);

}  // namespace st
