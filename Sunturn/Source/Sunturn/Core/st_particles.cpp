// st_particles.cpp - emitter states and the deterministic CPU particle list. Owner: M3.
#include "st_particles.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace st {

void ParticleSystem::init(const Chapter& chapter, std::uint64_t seed) {
    chapter_ = &chapter;
    state_ = ParticleSimState{};
    state_.rng.seed(seed, 7u);
    state_.particles.reserve(particle_budget);
    state_.spawn_accum.assign(chapter.emitters.size(), 0.0f);
    state_.pending_burst.assign(chapter.emitters.size(), 0u);
    state_.frame_burst.assign(chapter.emitters.size(), 0u);
}

void ParticleSystem::burst(Index emitter, std::uint32_t count) {
    if (emitter < 0 || static_cast<std::size_t>(emitter) >= state_.pending_burst.size()) return;
    std::uint32_t& b = state_.pending_burst[static_cast<std::size_t>(emitter)];
    b = min_of(b + count, particle_budget);
}

void ParticleSystem::spawn(std::uint32_t e, const EmitterLive& l) {
    if (state_.particles.size() >= particle_budget || chapter_ == nullptr) return;
    const EmitterSpec& spec = chapter_->emitters[e];
    ParticleSimState::P p;
    p.emitter = e;
    p.pos = {l.center.x + spec.half_extent.x * state_.rng.signed_unit(),
             l.center.y + spec.half_extent.y * state_.rng.signed_unit(),
             l.center.z + spec.half_extent.z * state_.rng.signed_unit()};
    const float jitter = 0.15f;
    p.vel = {l.velocity.x * (1.0f + jitter * state_.rng.signed_unit()), l.velocity.y * (1.0f + jitter * state_.rng.signed_unit()),
             l.velocity.z * (1.0f + jitter * state_.rng.signed_unit())};
    p.life = max_of(0.05f, spec.lifetime * (0.75f + 0.5f * state_.rng.next_float()));
    p.age = 0.0f;
    state_.particles.push_back(p);
}

void ParticleSystem::clear_bursts() {
    for (std::uint32_t& b : state_.frame_burst) b = 0;
}

void ParticleSystem::update(float dt, const std::vector<EmitterLive>& live, Vec3 wind) {
    if (chapter_ == nullptr || !(dt > 0.0f) || !is_finite(dt)) return;
    const std::size_t n = min_of(live.size(), chapter_->emitters.size());
    // age and move; retire in place (stable order)
    std::size_t w = 0;
    for (std::size_t i = 0; i < state_.particles.size(); ++i) {
        ParticleSimState::P p = state_.particles[i];
        p.age += dt;
        if (p.age >= p.life) continue;
        const float resp = p.emitter < chapter_->emitters.size() ? chapter_->emitters[p.emitter].wind : 0.0f;
        p.pos += (p.vel + wind * resp) * dt;
        if (!is_finite(p.pos.x) || !is_finite(p.pos.y) || !is_finite(p.pos.z)) continue;
        state_.particles[w++] = p;
    }
    state_.particles.resize(w);
    for (std::size_t e = 0; e < n; ++e) {
        const EmitterLive& l = live[e];
        std::uint32_t& burst = state_.pending_burst[e];
        state_.frame_burst[e] += burst;
        for (std::uint32_t k = 0; k < burst; ++k) spawn(static_cast<std::uint32_t>(e), l);
        burst = 0;
        if (!l.enabled || !(l.rate > 0.0f) || !is_finite(l.rate)) {
            state_.spawn_accum[e] = 0.0f;
            continue;
        }
        state_.spawn_accum[e] += l.rate * dt;
        std::int32_t guard = 0;
        while (state_.spawn_accum[e] >= 1.0f && guard < 64) {
            state_.spawn_accum[e] -= 1.0f;
            spawn(static_cast<std::uint32_t>(e), l);
            ++guard;
        }
        if (state_.spawn_accum[e] > 4.0f) state_.spawn_accum[e] = 0.0f;
    }
}

void ParticleSystem::fill(const std::vector<EmitterLive>& live, const std::vector<NameId>& kind_names, std::vector<EmitterView>& emitters, std::vector<CpuParticle>& particles) const {
    emitters.clear();
    particles.clear();
    if (chapter_ == nullptr) return;
    const std::size_t n = min_of(live.size(), chapter_->emitters.size());
    for (std::size_t e = 0; e < n; ++e) {
        const EmitterSpec& s = chapter_->emitters[e];
        const EmitterLive& l = live[e];
        EmitterView v;
        v.id = static_cast<std::uint32_t>(e) + 1u;
        v.kind = e < kind_names.size() ? kind_names[e] : -1;
        v.center = l.center;
        v.half_extent = s.half_extent;
        v.rate = l.enabled ? max_of(0.0f, l.rate) : 0.0f;
        v.lifetime_s = s.lifetime;
        v.size_m = l.size;
        v.color = s.color;
        v.color.a = clamp01(s.color.a * l.opacity);
        v.emissive = l.emissive;
        v.velocity = l.velocity;
        v.wind_response = s.wind;
        v.burst = state_.frame_burst[e];
        emitters.push_back(v);
    }
    for (const ParticleSimState::P& p : state_.particles) {
        if (p.emitter >= n) continue;
        const EmitterLive& l = live[p.emitter];
        const EmitterSpec& s = chapter_->emitters[p.emitter];
        CpuParticle c;
        c.emitter = p.emitter + 1u;
        c.pos = p.pos;
        c.size_m = l.size;
        c.color = s.color;
        const float k = p.life > 0.0f ? p.age / p.life : 1.0f;
        const float fade = k < 0.2f ? k / 0.2f : (k > 0.7f ? (1.0f - k) / 0.3f : 1.0f);
        c.color.a = clamp01(s.color.a * l.opacity * fade);
        particles.push_back(c);
    }
}

}  // namespace st
