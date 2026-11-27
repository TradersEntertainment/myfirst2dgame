// st_audio.h - audio director: decides WHAT should sound. Owner: M3.
// Music: the active music state plays its track once, then waits a random gap (gap_lo..gap_hi,
// seeded Rng) of silence, then plays again; changing state fades the old track out (its fade)
// and starts the new one. Ambience layers: target gain = base * bindings (hour) * zone presence
// * if, eased with time constant "smooth". Positional emitters are loops at their anchors with
// gain / pitch bindings and an "if". One-shots (sound action, footsteps, UI, clip events, the
// flame interactions) become AudioCmd events with catalogue gain and pitch variance applied.
// While a notebook page is open the core ducks music and ambience by the page's duck (the Voice
// bus is never ducked). Pool voices (7000 + pool id) are added by the world (st_world.cpp).
// Loop ids: ambience 3000 + layer, emitters 4000 + emitter, pool voices 7000 + pool id (a
// chapter's extra place voice for that band: 100000 * (k + 1) + 7000 + pool id).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_bind.h"
#include "st_chapter.h"
#include "st_frame.h"
#include "st_platform.h"
#include "st_rng.h"
#include "st_types.h"

namespace st {

class Catalog;

struct AudioDirectorState {
    Index music_state = -1;              // index into Chapter::audio.music (-1 = silence)
    StrId music_track = no_str;          // the sound playing (no_str = silence)
    std::uint32_t music_serial = 0;
    float music_gain = 0.0f;             // current (fading) gain
    float music_target = 0.0f;
    float music_left = 0.0f;             // seconds of track remaining, or of the gap
    bool music_in_gap = true;
    Index pending_state = -1;            // waits for the fade out
    bool switching = false;
    std::vector<float> ambience_gain;    // smoothed per layer
    std::vector<std::vector<BindState>> ambience_binds;
    std::vector<float> emitter_gain;
    std::vector<float> emitter_pitch;
    std::vector<Vec3> emitter_pos;
    std::vector<std::vector<BindState>> emitter_binds;
    float duck = 1.0f;                   // current duck factor (smoothed)
    Rng rng;
};

// What the director needs from the world each step.
struct AudioWorldInput {
    const EvalContext* ctx = nullptr;    // variables, builtins, world queries (bindings, "if")
    Vec3 listener;                       // Lale
    float duck_target = 1.0f;            // notebook page duck (1 = none)
    const std::vector<Vec3>* emitter_pos = nullptr;  // resolved emitter anchors (chapter order)
    const std::vector<float>* emitter_here = nullptr;  // local hour per emitter (R6: of_place)
};

class AudioDirector {
public:
    void init(const Chapter& chapter, const Catalog* catalog, std::uint64_t seed);
    void set_music_state(StrId name);    // the music action (unknown names = silence)
    // A one-shot: catalogue gain and pitch variance applied; bus from the category.
    void one_shot(std::string_view sound, bool positional, Vec3 pos, float gain, float pitch);
    bool has_sound(std::string_view sound) const;
    void update(float dt, const AudioWorldInput& in);
    // Appends music, ambience and emitter loops (ids above) to out; intern maps a sound id to
    // a NameId.
    template <typename Intern>
    void fill(AudioView& out, Intern intern) const;
    void drain(std::vector<AudioCmd>& out);
    const AudioDirectorState& state() const { return state_; }
    float duck() const { return state_.duck; }

private:
    void start_track(Index state);
    const Chapter* chapter_ = nullptr;
    const Catalog* catalog_ = nullptr;
    AudioDirectorState state_;
    std::vector<AudioCmd> out_;
};

template <typename Intern>
void AudioDirector::fill(AudioView& out, Intern intern) const {
    out.music = state_.music_track == no_str ? -1 : intern(str_of(*chapter_, state_.music_track));
    out.music_serial = state_.music_serial;
    out.music_gain = state_.music_gain * state_.duck;
    if (chapter_ == nullptr) return;
    for (std::size_t i = 0; i < chapter_->audio.ambience.size(); ++i) {
        const AmbienceLayer& a = chapter_->audio.ambience[i];
        if (a.sound == no_str || i >= state_.ambience_gain.size()) continue;
        AudioLoop l;
        l.id = 3000u + static_cast<std::uint32_t>(i);
        l.sound = intern(str_of(*chapter_, a.sound));
        l.bus = AudioBus::Ambience;
        l.positional = false;
        l.gain = state_.ambience_gain[i];
        out.loops.push_back(l);
    }
    for (std::size_t i = 0; i < chapter_->audio.emitters.size(); ++i) {
        const SoundEmitter& e = chapter_->audio.emitters[i];
        if (e.sound == no_str || i >= state_.emitter_gain.size()) continue;
        AudioLoop l;
        l.id = 4000u + static_cast<std::uint32_t>(i);
        l.sound = intern(str_of(*chapter_, e.sound));
        l.bus = AudioBus::Sfx;
        l.positional = true;
        l.radius_m = e.radius;
        l.gain = state_.emitter_gain[i];
        l.pitch = i < state_.emitter_pitch.size() ? state_.emitter_pitch[i] : e.pitch;
        if (i < state_.emitter_pos.size()) l.pos = state_.emitter_pos[i];
        out.loops.push_back(l);
    }
}

}  // namespace st
