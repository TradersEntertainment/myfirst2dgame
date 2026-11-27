// st_rng.cpp - Owner: ARCH.
#include "st_rng.h"

#include <cmath>
#include <cstdint>

namespace st {

Rng::Rng() { seed(0x853c49e6748fea9bull, 0xda3e39cb94b95bdbull); }
Rng::Rng(std::uint64_t seed_value, std::uint64_t stream) { seed(seed_value, stream); }

void Rng::seed(std::uint64_t seed_value, std::uint64_t stream) {
    state_ = 0u;
    inc_ = (stream << 1u) | 1u;
    next_u32();
    state_ += seed_value;
    next_u32();
}

std::uint32_t Rng::next_u32() {
    const std::uint64_t old = state_;
    state_ = old * 6364136223846793005ull + inc_;
    const std::uint32_t xorshifted = static_cast<std::uint32_t>(((old >> 18u) ^ old) >> 27u);
    const std::uint32_t rot = static_cast<std::uint32_t>(old >> 59u);
    return (xorshifted >> rot) | (xorshifted << ((32u - rot) & 31u));
}

float Rng::next_float() { return static_cast<float>(next_u32() >> 8) * (1.0f / 16777216.0f); }

float Rng::range(float lo, float hi) { return lo + (hi - lo) * next_float(); }

std::uint32_t Rng::below(std::uint32_t n) {
    if (n == 0) return 0;
    const std::uint32_t threshold = (0u - n) % n;
    for (;;) {
        const std::uint32_t r = next_u32();
        if (r >= threshold) return r % n;
    }
}

std::int32_t Rng::range_int(std::int32_t lo, std::int32_t hi) {
    if (hi <= lo) return lo;
    const std::uint32_t span = static_cast<std::uint32_t>(static_cast<std::int64_t>(hi) - lo + 1);
    return static_cast<std::int32_t>(static_cast<std::int64_t>(lo) + below(span));
}

float Rng::signed_unit() { return next_float() * 2.0f - 1.0f; }

void Rng::restore(std::uint64_t state_value, std::uint64_t inc_value) {
    state_ = state_value;
    inc_ = inc_value | 1u;
}

namespace {
float lattice(std::int32_t i, std::uint32_t seed_value) {
    std::uint32_t h = static_cast<std::uint32_t>(i) * 0x27d4eb2du ^ seed_value * 0x165667b1u;
    h ^= h >> 15;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    h ^= h >> 16;
    return static_cast<float>(h >> 8) * (2.0f / 16777216.0f) - 1.0f;
}
}  // namespace

float value_noise_1d(float x, std::uint32_t seed_value) {
    const float fl = std::floor(x);
    const std::int32_t i = static_cast<std::int32_t>(fl);
    const float f = x - fl;
    const float k = f * f * (3.0f - 2.0f * f);
    const float a = lattice(i, seed_value);
    const float b = lattice(i + 1, seed_value);
    return a + (b - a) * k;
}

}  // namespace st
