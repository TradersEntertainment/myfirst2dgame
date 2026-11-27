// st_particles.h - particle emitter states for the platform plus a small deterministic CPU
// particle simulation for the fallback renderer (at most particle_budget particles). Owner: M3.
#pragma once

#include <cstdint>
#include <vector>

#include "st_bind.h"
#include "st_chapter.h"
#include "st_frame.h"
#include "st_rng.h"

namespace st {

constexpr std::uint32_t particle_budget = 512;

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
    std::vector<std::uint32_t> pending_burst;
    std::vector<std::vector<BindState>> binds;
    Rng rng;
};

class ParticleSystem {
public:
    void init(const Chapter& chapter, std::uint64_t seed);
    void burst(Index emitter, std::uint32_t count);
    // Positions of anchors are resolved by the world (emitter_centers, same order as chapter
    // emitters). wind from SkyView. enabled from each emitter's "if".
    void update(float dt, const std::vector<Vec3>& emitter_centers, const std::vector<std::uint8_t>& enabled,
                const std::vector<float>& rate_scale, Vec3 wind);
    void fill(const std::vector<NameId>& kind_names, std::vector<EmitterView>& emitters,
              std::vector<CpuParticle>& particles) const;

private:
    const Chapter* chapter_ = nullptr;
    ParticleSimState state_;
    std::vector<Vec3> centers_;
    std::vector<std::uint8_t> enabled_;
    std::vector<float> rate_scale_;
};

}  // namespace st
