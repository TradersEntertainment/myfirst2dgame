// test_rng.cpp - PCG32 reference values and helpers.
#include <cstdint>

#include "st_rng.h"
#include "st_test.h"

using namespace st;

ST_TEST(rng_pcg32_reference) {
    // Reference output of pcg32 (pcg-c-basic demo) for seed 42, sequence 54.
    Rng r(42u, 54u);
    const std::uint32_t expect[6] = {0xa15c02b7u, 0x7b47f409u, 0xba1d3330u, 0x83d2f293u, 0xbfa4784bu, 0xcbed606eu};
    for (std::uint32_t e : expect) ST_EXPECT_EQ(r.next_u32(), e);
}

ST_TEST(rng_ranges_and_determinism) {
    Rng a(7u, 1u);
    Rng b(7u, 1u);
    for (int i = 0; i < 1000; ++i) {
        const float f = a.next_float();
        ST_EXPECT(f >= 0.0f && f < 1.0f);
        ST_EXPECT_EQ(b.next_float(), f);
        const std::int32_t k = a.range_int(-3, 3);
        b.range_int(-3, 3);
        ST_EXPECT(k >= -3 && k <= 3);
        ST_EXPECT(a.below(10u) < 10u);
        b.below(10u);
    }
    Rng c;
    c.restore(a.state(), a.increment());
    ST_EXPECT_EQ(c.next_u32(), a.next_u32());
}

ST_TEST(rng_value_noise) {
    for (int i = 0; i < 200; ++i) {
        const float x = static_cast<float>(i) * 0.137f;
        const float n = value_noise_1d(x, 5u);
        ST_EXPECT(n >= -1.0f && n <= 1.0f);
        ST_EXPECT_EQ(n, value_noise_1d(x, 5u));
    }
    ST_EXPECT_NEAR(value_noise_1d(3.0f, 1u), value_noise_1d(2.9999f, 1u), 1e-3);
}
