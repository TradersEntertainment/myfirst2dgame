// st_particles.cpp - Owner: M3. STUB (ARCH).
#include "st_particles.h"

#include <cstdint>
#include <vector>

namespace st {

void ParticleSystem::init(const Chapter& chapter, std::uint64_t seed) {
    chapter_ = &chapter;
    state_ = ParticleSimState{};
    state_.rng.seed(seed, 7u);
}
void ParticleSystem::burst(Index, std::uint32_t) {}
void ParticleSystem::update(float, const std::vector<Vec3>&, const std::vector<std::uint8_t>&, const std::vector<float>&, Vec3) {}
void ParticleSystem::fill(const std::vector<NameId>&, std::vector<EmitterView>& emitters, std::vector<CpuParticle>& particles) const {
    emitters.clear();
    particles.clear();
}

}  // namespace st
