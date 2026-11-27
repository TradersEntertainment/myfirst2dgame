// st_particles.h - particle emitter states for the platform plus a small deterministic CPU
// particle simulation for the fallback renderer (at most particle_budget particles). Owner: M3.
// The world resolves each emitter's live parameters every step (anchor, "if", visibility,
// EmitterParam bindings, R6 here bindings) into EmitterLive; the system spawns from a seeded
// Rng (st_rng.h), integrates velocity + wind * wind_response, ages and retires particles. When
// the budget is full new spawns are skipped (deterministically). No allocation in steady state.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "st_chapter.h"
#include "st_frame.h"
#include "st_rng.h"

namespace st {

constexpr std::uint32_t particle_budget = 512;

// Live parameters of one emitter for this step (same order as Chapter::emitters).
struct EmitterLive {
    Vec3 center;
    bool enabled = true;
    float rate = 0.0f;             // spawns per second
    float size = 0.02f;
    float opacity = 1.0f;          // multiplies the colour's alpha
    float emissive = 0.0f;
    Vec3 velocity;
};

struct ParticleSimState {
    struct P {
        std::uint32_t emitter = 0;
        Vec3 pos;
        Vec3 vel;
        float age = 0.0f;
        float life = 1.0f;
    };
    std::vector<P> particles;            // reserved to particle_budget at load
    std::vector<float> spawn_accum;      // per emitter
    std::vector<std::uint32_t> pending_burst;   // queued by burst(), spawned on the next update
    std::vector<std::uint32_t> frame_burst;     // reported once in EmitterView::burst
    Rng rng;
};

class ParticleSystem {
public:
    void init(const Chapter& chapter, std::uint64_t seed);
    void burst(Index emitter, std::uint32_t count);
    void update(float dt, const std::vector<EmitterLive>& live, Vec3 wind);
    // Emitter states for the platform and the CPU particles; kind_names[i] = NameId of emitter
    // i's kind. No side effects (frame() may be called twice).
    void fill(const std::vector<EmitterLive>& live, const std::vector<NameId>& kind_names,
              std::vector<EmitterView>& emitters, std::vector<CpuParticle>& particles) const;
    void clear_bursts();             // start of each Game::update: bursts were reported once
    std::size_t count() const { return state_.particles.size(); }

private:
    void spawn(std::uint32_t e, const EmitterLive& l);
    const Chapter* chapter_ = nullptr;
    ParticleSimState state_;
};

}  // namespace st
