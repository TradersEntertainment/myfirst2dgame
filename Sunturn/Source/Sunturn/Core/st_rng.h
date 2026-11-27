// st_rng.h - PCG32 random generator (O'Neill, pcg32 XSH RR). Owner: ARCH.
// All randomness in the core goes through a seeded Rng so runs are reproducible.
#pragma once

#include <cstdint>

namespace st {

class Rng {
public:
    Rng();
    Rng(std::uint64_t seed_value, std::uint64_t stream);
    void seed(std::uint64_t seed_value, std::uint64_t stream);
    std::uint32_t next_u32();
    // Uniform in [0, 1) with 24 bits of precision.
    float next_float();
    // Uniform in [lo, hi).
    float range(float lo, float hi);
    // Uniform integer in [0, n) without modulo bias; n must be > 0.
    std::uint32_t below(std::uint32_t n);
    // Uniform integer in [lo, hi] inclusive.
    std::int32_t range_int(std::int32_t lo, std::int32_t hi);
    // Standard-ish noise helpers.
    float signed_unit();  // [-1, 1)

    std::uint64_t state() const { return state_; }
    std::uint64_t increment() const { return inc_; }
    void restore(std::uint64_t state_value, std::uint64_t inc_value);

private:
    std::uint64_t state_ = 0;
    std::uint64_t inc_ = 1;
};

// Deterministic smooth 1D value noise in [-1, 1] (for gusts, flicker). seed selects the curve.
float value_noise_1d(float x, std::uint32_t seed_value);

}  // namespace st
