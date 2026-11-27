// st_audio.cpp - the audio director. Owner: M3. See st_audio.h.
#include "st_audio.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "st_catalog.h"
#include "st_curve.h"

namespace st {

namespace {

AudioBus bus_of(SoundCategory c) {
    switch (c) {
        case SoundCategory::Music: return AudioBus::Music;
        case SoundCategory::Ambience: return AudioBus::Ambience;
        case SoundCategory::Sfx: return AudioBus::Sfx;
        case SoundCategory::Ui: return AudioBus::Ui;
        case SoundCategory::Voice: return AudioBus::Voice;
    }
    return AudioBus::Sfx;
}

bool in_box(Vec3 p, Vec3 lo, Vec3 hi) {
    return p.x >= lo.x && p.x <= hi.x && p.y >= lo.y && p.y <= hi.y && p.z >= lo.z && p.z <= hi.z;
}

constexpr float default_track_s = 90.0f;  // music without a catalogue length

}  // namespace

void AudioDirector::init(const Chapter& chapter, const Catalog* catalog, std::uint64_t seed) {
    chapter_ = &chapter;
    catalog_ = catalog;
    state_ = AudioDirectorState{};
    state_.rng.seed(seed, 11u);
    state_.ambience_gain.assign(chapter.audio.ambience.size(), 0.0f);
    state_.ambience_binds.resize(chapter.audio.ambience.size());
    for (std::size_t i = 0; i < chapter.audio.ambience.size(); ++i) {
        state_.ambience_binds[i].assign(chapter.audio.ambience[i].binds.size(), BindState{});
    }
    state_.emitter_gain.assign(chapter.audio.emitters.size(), 0.0f);
    state_.emitter_pitch.assign(chapter.audio.emitters.size(), 1.0f);
    state_.emitter_pos.assign(chapter.audio.emitters.size(), Vec3{});
    state_.emitter_binds.resize(chapter.audio.emitters.size());
    for (std::size_t i = 0; i < chapter.audio.emitters.size(); ++i) {
        state_.emitter_binds[i].assign(chapter.audio.emitters[i].binds.size(), BindState{});
    }
    out_.reserve(32);
    set_music_state(chapter.audio.music_default);
    state_.music_gain = state_.music_target;
}

void AudioDirector::set_music_state(StrId name) {
    if (chapter_ == nullptr) return;
    Index found = -1;
    for (std::size_t i = 0; i < chapter_->audio.music.size(); ++i) {
        if (chapter_->audio.music[i].name == name) found = static_cast<Index>(i);
    }
    if (found == state_.music_state && !state_.switching) return;
    if (state_.music_track == no_str) {
        start_track(found);
        return;
    }
    // fade the current track out, then start the new state
    state_.pending_state = found;
    state_.switching = true;
    state_.music_target = 0.0f;
}

void AudioDirector::start_track(Index st) {
    state_.music_state = st;
    state_.switching = false;
    state_.pending_state = -1;
    if (st < 0 || chapter_ == nullptr) {
        state_.music_track = no_str;
        state_.music_target = 0.0f;
        state_.music_in_gap = true;
        return;
    }
    const MusicState& m = chapter_->audio.music[static_cast<std::size_t>(st)];
    state_.music_track = m.sound;
    if (m.sound == no_str) {
        state_.music_target = 0.0f;
        state_.music_in_gap = true;
        return;
    }
    ++state_.music_serial;
    state_.music_in_gap = false;
    state_.music_target = m.gain;
    float len = 0.0f;
    if (catalog_ != nullptr) {
        if (const SoundInfo* s = catalog_->sound(str_of(*chapter_, m.sound))) len = s->length_s;
    }
    state_.music_left = len > 0.0f ? len : default_track_s;
}

bool AudioDirector::has_sound(std::string_view sound) const {
    return catalog_ != nullptr && catalog_->sound(sound) != nullptr;
}

void AudioDirector::one_shot(std::string_view sound, bool positional, Vec3 pos, float gain, float pitch) {
    if (sound.empty()) return;
    AudioCmd c;
    c.sound = std::string(sound);
    c.positional = positional;
    c.pos = pos;
    float g = gain;
    float p = pitch;
    if (catalog_ != nullptr) {
        if (const SoundInfo* s = catalog_->sound(sound)) {
            g *= s->gain;
            c.bus = bus_of(s->category);
            if (s->pitch_var > 0.0f) p *= 1.0f + s->pitch_var * state_.rng.signed_unit();
            if (!s->positional) c.positional = false;
        }
    }
    c.gain = is_finite(g) ? max_of(0.0f, g) : 0.0f;
    c.pitch = is_finite(p) && p > 0.0f ? p : 1.0f;
    if (out_.size() < 256) out_.push_back(c);
}

void AudioDirector::update(float dt, const AudioWorldInput& in) {
    if (chapter_ == nullptr || !(dt > 0.0f)) return;
    state_.duck = exp_approach(state_.duck, clamp01(in.duck_target), 4.0f, dt);
    // music
    if (state_.music_state >= 0 || state_.switching) {
        const float fade = (state_.music_state >= 0)
                               ? max_of(0.05f, chapter_->audio.music[static_cast<std::size_t>(state_.music_state)].fade)
                               : 0.5f;
        state_.music_gain = move_toward(state_.music_gain, state_.music_target, dt / fade);
        if (state_.switching) {
            if (state_.music_gain <= 0.0f) start_track(state_.pending_state);
        } else if (state_.music_track != no_str) {
            state_.music_left -= dt;
            if (state_.music_left <= 0.0f) {
                const MusicState& m = chapter_->audio.music[static_cast<std::size_t>(state_.music_state)];
                if (state_.music_in_gap) {
                    start_track(state_.music_state);
                    state_.music_gain = state_.music_target;
                } else {
                    state_.music_in_gap = true;
                    const float lo = min_of(m.gap_lo, m.gap_hi);
                    const float hi = max_of(m.gap_lo, m.gap_hi);
                    state_.music_left = lo + (hi - lo) * state_.rng.next_float();
                    if (state_.music_left <= 0.0f) {
                        start_track(state_.music_state);
                        state_.music_gain = state_.music_target;
                    }
                }
            }
        }
    }
    // ambience layers
    for (std::size_t i = 0; i < chapter_->audio.ambience.size(); ++i) {
        const AmbienceLayer& a = chapter_->audio.ambience[i];
        float params[2] = {a.gain, 1.0f};
        if (in.ctx != nullptr) apply_bindings(a.binds, state_.ambience_binds[i], *chapter_, *in.ctx, dt, params, 2);
        float target = max_of(0.0f, params[0]);
        if (a.zone >= 0 && static_cast<std::size_t>(a.zone) < chapter_->zones.size()) {
            const ZoneSpec& z = chapter_->zones[static_cast<std::size_t>(a.zone)];
            if (!in_box(in.listener, z.lo, z.hi)) target = 0.0f;
        }
        if (a.when != no_expr && in.ctx != nullptr && !truthy(eval_chapter_expr(*chapter_, a.when, *in.ctx, 1.0f))) target = 0.0f;
        target *= state_.duck;
        const float tc = a.smooth > 0.0f ? a.smooth : 0.0f;
        state_.ambience_gain[i] = tc > 0.0f ? exp_approach(state_.ambience_gain[i], target, 1.0f / tc, dt) : target;
    }
    // positional emitters
    float local_builtins[static_cast<std::size_t>(Builtin::Count)] = {};
    for (std::size_t i = 0; i < chapter_->audio.emitters.size(); ++i) {
        const SoundEmitter& e = chapter_->audio.emitters[i];
        float params[2] = {e.gain, e.pitch};
        if (in.ctx != nullptr) {
            EvalContext ctx = *in.ctx;
            if (in.emitter_here != nullptr && i < in.emitter_here->size() && ctx.builtins != nullptr) {
                for (std::size_t k = 0; k < static_cast<std::size_t>(Builtin::Count); ++k) local_builtins[k] = ctx.builtins[k];
                local_builtins[static_cast<std::size_t>(Builtin::Here)] = (*in.emitter_here)[i];
                ctx.builtins = local_builtins;
            }
            apply_bindings(e.binds, state_.emitter_binds[i], *chapter_, ctx, dt, params, 2);
            if (e.when != no_expr && !truthy(eval_chapter_expr(*chapter_, e.when, ctx, 1.0f))) params[0] = 0.0f;
        }
        state_.emitter_gain[i] = max_of(0.0f, params[0]);
        state_.emitter_pitch[i] = params[1] > 0.0f ? params[1] : 1.0f;
        if (in.emitter_pos != nullptr && i < in.emitter_pos->size()) state_.emitter_pos[i] = (*in.emitter_pos)[i];
    }
}

void AudioDirector::drain(std::vector<AudioCmd>& out) {
    out.insert(out.end(), out_.begin(), out_.end());
    out_.clear();
}

}  // namespace st
