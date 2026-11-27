// st_audio.h - audio director: decides WHAT should sound. Owner: M3.
// Music: the active music state plays its track once, then waits a random gap (gap_lo..gap_hi,
// seeded Rng) of silence, then plays again; changing state fades out (fade s) and starts the
// new track after a short gap. Ambience layers: target gain = base * bindings (hour) *
// zone presence * if, smoothed with time constant "smooth". Positional emitters are loops at
// their anchors with gain bindings. One-shots (sound action, footsteps, UI, clip events) become
// AudioCmd events with catalogue gain and pitch variance applied.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "st_bind.h"
#include "st_frame.h"
#include "st_platform.h"
#include "st_rng.h"
#include "st_types.h"

namespace st {

struct AudioDirectorState {
    StrId music_state = no_str;
    NameId music_track = -1;
    std::uint32_t music_serial = 0;
    float music_gain = 0.0f;
    float music_left = 0.0f;        // seconds of track remaining (catalogue length) or gap
    bool music_in_gap = true;
    std::vector<float> ambience_gain;     // smoothed per layer
    std::vector<std::vector<BindState>> ambience_binds;
    std::vector<float> emitter_gain;
    std::vector<std::vector<BindState>> emitter_binds;
    Rng rng;
};

}  // namespace st
