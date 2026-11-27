// test_math.cpp - math and coordinate conversions (TECH_SPEC 3) against the matrix form.
#include "st_coords.h"
#include "st_math.h"
#include "st_rng.h"
#include "st_test.h"

using namespace st;

ST_TEST(math_scalar) {
    ST_EXPECT_EQ(min_of(3, 5), 3);
    ST_EXPECT_EQ(max_of(3, 5), 5);
    ST_EXPECT_EQ(clamp_of(7, 0, 5), 5);
    ST_EXPECT_NEAR(lerp(1.0f, 3.0f, 0.25f), 1.5f, 1e-6);
    ST_EXPECT_NEAR(inverse_lerp(2.0f, 2.0f, 5.0f), 0.0f, 0);
    ST_EXPECT_NEAR(wrap(-1.0f, 24.0f), 23.0f, 1e-5);
    ST_EXPECT_NEAR(wrap(49.5f, 24.0f), 1.5f, 1e-5);
    ST_EXPECT(wrap(-1e-9f, 24.0f) < 24.0f);
    ST_EXPECT_NEAR(wrap_deg(190.0f), -170.0f, 1e-4);
    ST_EXPECT_NEAR(wrap_deg(-180.0f), 180.0f, 1e-4);
    ST_EXPECT_NEAR(move_toward(0.0f, 1.0f, 0.3f), 0.3f, 1e-6);
    ST_EXPECT_EQ(mod_pos(-1, 8), 7);
}

ST_TEST(math_hours_wrap) {
    ST_EXPECT_NEAR(hour_of(25.5f), 1.5f, 1e-5);
    ST_EXPECT_NEAR(hour_delta(23.0f, 1.0f), 2.0f, 1e-5);
    ST_EXPECT_NEAR(hour_delta(1.0f, 23.0f), -2.0f, 1e-5);
    // Plain interval.
    ST_EXPECT(hour_between(6.0f, 5.9f, 6.6f));
    ST_EXPECT(!hour_between(7.0f, 5.9f, 6.6f));
    // Across midnight, both notations.
    ST_EXPECT(hour_between(23.0f, 22.5f, 1.5f));
    ST_EXPECT(hour_between(0.5f, 22.5f, 1.5f));
    ST_EXPECT(!hour_between(12.0f, 22.5f, 1.5f));
    ST_EXPECT(hour_between(0.5f, 22.5f, 25.5f));
    ST_EXPECT(hour_between(hour_of(24.7f), 22.5f, 25.5f));
    ST_EXPECT(!hour_between(2.0f, 22.5f, 25.5f));
    // Whole day.
    ST_EXPECT(hour_between(13.0f, 0.0f, 24.0f));
    ST_EXPECT(hour_between(13.0f, 5.0f, 29.0f));
}

ST_TEST(math_quat_basics) {
    const Quat q = quat_axis_angle({0.0f, 1.0f, 0.0f}, pi_f * 0.5f);
    const Vec3 r = rotate(q, {1.0f, 0.0f, 0.0f});
    ST_EXPECT(approx_eq(r, Vec3{0.0f, 0.0f, -1.0f}, 1e-5f));
    // Composition order: (a*b) v = a (b v)
    const Quat a = quat_axis_angle({0.0f, 0.0f, 1.0f}, 0.3f);
    const Quat b = quat_axis_angle({1.0f, 0.0f, 0.0f}, 1.1f);
    const Vec3 v = {0.3f, -0.7f, 0.2f};
    ST_EXPECT(approx_eq(rotate(a * b, v), rotate(a, rotate(b, v)), 1e-5f));
    // Matrix round trip.
    const Quat c = normalized(Quat{0.2f, -0.4f, 0.1f, 0.85f});
    ST_EXPECT(approx_same_rotation(quat_from_mat3(to_mat3(c)), c, 1e-5f));
    ST_EXPECT(approx_eq(to_mat3(c) * v, rotate(c, v), 1e-5f));
    ST_EXPECT_NEAR(determinant(to_mat3(c)), 1.0f, 1e-5);
    // slerp endpoints
    ST_EXPECT(approx_same_rotation(slerp(a, b, 0.0f), a, 1e-5f));
    ST_EXPECT(approx_same_rotation(slerp(a, b, 1.0f), b, 1e-5f));
    // from_to
    const Quat ft = quat_from_to({1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f});
    ST_EXPECT(approx_eq(rotate(ft, {1.0f, 0.0f, 0.0f}), Vec3{0.0f, 1.0f, 0.0f}, 1e-5f));
    const Quat opp = quat_from_to({1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f});
    ST_EXPECT(approx_eq(rotate(opp, {1.0f, 0.0f, 0.0f}), Vec3{-1.0f, 0.0f, 0.0f}, 1e-5f));
}

ST_TEST(math_scene_yaw_convention) {
    // Positive yaw turns the front (-Z) toward +X (screen right).
    const Vec3 front = {0.0f, 0.0f, -1.0f};
    ST_EXPECT(approx_eq(rotate(quat_from_yaw_deg(90.0f), front), Vec3{1.0f, 0.0f, 0.0f}, 1e-5f));
    ST_EXPECT(approx_eq(rotate(quat_from_yaw_deg(-90.0f), front), Vec3{-1.0f, 0.0f, 0.0f}, 1e-5f));
    ST_EXPECT_NEAR(yaw_deg_of(quat_from_yaw_deg(37.0f)), 37.0f, 1e-3);
    ST_EXPECT_NEAR(yaw_deg_of(quat_from_yaw_deg(-120.0f)), -120.0f, 1e-3);
    // Roll: +X toward +Y.
    ST_EXPECT(approx_eq(rotate(quat_from_roll_deg(90.0f), {1.0f, 0.0f, 0.0f}), Vec3{0.0f, 1.0f, 0.0f}, 1e-5f));
    // Pitch: +Y toward +Z.
    ST_EXPECT(approx_eq(rotate(quat_from_pitch_deg(90.0f), {0.0f, 1.0f, 0.0f}), Vec3{0.0f, 0.0f, 1.0f}, 1e-5f));
}

ST_TEST(math_xform) {
    Xform parent;
    parent.pos = {1.0f, 2.0f, 3.0f};
    parent.rot = quat_from_yaw_deg(90.0f);
    parent.scale = {2.0f, 2.0f, 2.0f};
    Xform child;
    child.pos = {0.0f, 0.0f, -1.0f};
    const Xform w = compose(parent, child);
    ST_EXPECT(approx_eq(w.pos, Vec3{3.0f, 2.0f, 3.0f}, 1e-5f));
    const Vec3 p = {0.5f, -0.25f, 2.0f};
    ST_EXPECT(approx_eq(apply_point(inverse(parent), apply_point(parent, p)), p, 1e-4f));
}

ST_TEST(math_color) {
    ST_EXPECT_NEAR(linear_to_srgb(srgb_to_linear(0.5f)), 0.5f, 1e-5);
    Color c;
    ST_EXPECT(parse_hex_color("#ff8000", c));
    ST_EXPECT_NEAR(c.r, 1.0f, 1e-6);
    ST_EXPECT_NEAR(c.g, 128.0f / 255.0f, 1e-6);
    ST_EXPECT(parse_hex_color("#00000080", c));
    ST_EXPECT_NEAR(c.a, 128.0f / 255.0f, 1e-6);
    ST_EXPECT(!parse_hex_color("ff8000", c));
    ST_EXPECT(!parse_hex_color("#ff80zz", c));
}

namespace {
Vec3 random_vec(Rng& r) { return {r.range(-5.0f, 5.0f), r.range(-5.0f, 5.0f), r.range(-5.0f, 5.0f)}; }
Quat random_quat(Rng& r) { return normalized(Quat{r.signed_unit(), r.signed_unit(), r.signed_unit(), r.signed_unit()}); }
}  // namespace

ST_TEST(coords_unreal_matrix_form) {
    const Mat3 m = ue_basis();
    ST_EXPECT_NEAR(determinant(m), 1.0f, 1e-6);
    Rng rng(12345u, 1u);
    for (int i = 0; i < 200; ++i) {
        const Vec3 v = random_vec(rng);
        const Quat q = random_quat(rng);
        ST_EXPECT(approx_eq(to_ue_pos(v), (m * v) * 100.0f, 1e-3f));
        ST_EXPECT(approx_eq(to_ue_dir(v), m * v, 1e-5f));
        ST_EXPECT(approx_eq(from_ue_pos(to_ue_pos(v)), v, 1e-4f));
        // Rotation maps: R_U = M R_S M^T, and q_U must represent it.
        ST_EXPECT(approx_eq(rotate(to_ue_quat(q), m * v), m * rotate(q, v), 1e-4f));
        const Mat3 ru = m * to_mat3(q) * transpose(m);
        ST_EXPECT(approx_same_rotation(quat_from_mat3(ru), to_ue_quat(q), 1e-4f));
        ST_EXPECT(approx_same_rotation(from_ue_quat(to_ue_quat(q)), q, 1e-6f));
    }
    // Explicit spec values: U = 100 (x, -z, y).
    ST_EXPECT(approx_eq(to_ue_pos({1.0f, 2.0f, 3.0f}), Vec3{100.0f, -300.0f, 200.0f}, 1e-4f));
    ST_EXPECT(approx_eq(to_ue_scale({1.0f, 2.0f, 3.0f}), Vec3{1.0f, 3.0f, 2.0f}, 1e-6f));
    // The camera sits at -Z in S, i.e. +U.Y; an asset's front (-Z) faces +U.Y (the camera).
    ST_EXPECT(approx_eq(to_ue_dir({0.0f, 0.0f, -1.0f}), Vec3{0.0f, 1.0f, 0.0f}, 1e-6f));
    // Yaw-only: FRotator(0, -theta, 0) is a right-hand rotation about +U.Z by -theta.
    for (float th : {-135.0f, -30.0f, 0.0f, 45.0f, 90.0f, 170.0f}) {
        const Quat qu = to_ue_quat(quat_from_yaw_deg(th));
        const Quat expect = quat_axis_angle({0.0f, 0.0f, 1.0f}, to_ue_yaw_deg(th) * deg_to_rad);
        ST_EXPECT(approx_same_rotation(qu, expect, 1e-5f));
        // FRotator yaw maps +X to (cos Y, sin Y, 0)
        const float y = to_ue_yaw_deg(th) * deg_to_rad;
        ST_EXPECT(approx_eq(rotate(qu, {1.0f, 0.0f, 0.0f}), Vec3{std::cos(y), std::sin(y), 0.0f}, 1e-5f));
    }
}

ST_TEST(coords_blender_matrix_form) {
    const Mat3 m = blender_basis();
    ST_EXPECT_NEAR(determinant(m), -1.0f, 1e-6);
    Rng rng(999u, 3u);
    for (int i = 0; i < 200; ++i) {
        const Vec3 v = random_vec(rng);
        const Quat q = random_quat(rng);
        ST_EXPECT(approx_eq(to_blender_pos(v), m * v, 1e-5f));
        ST_EXPECT(approx_eq(from_blender_pos(to_blender_pos(v)), v, 1e-5f));
        // Conjugation by a reflection: R_B = M R_S M^T.
        ST_EXPECT(approx_eq(rotate(to_blender_quat(q), m * v), m * rotate(q, v), 1e-4f));
        const Mat3 rb = m * to_mat3(q) * transpose(m);
        ST_EXPECT(approx_same_rotation(quat_from_mat3(rb), to_blender_quat(q), 1e-4f));
        ST_EXPECT(approx_same_rotation(from_blender_quat(to_blender_quat(q)), q, 1e-6f));
    }
    ST_EXPECT(approx_eq(to_blender_pos({1.0f, 2.0f, 3.0f}), Vec3{1.0f, 3.0f, 2.0f}, 1e-6f));
    // Asset front: -Z in S is -Y in B.
    ST_EXPECT(approx_eq(to_blender_dir({0.0f, 0.0f, -1.0f}), Vec3{0.0f, -1.0f, 0.0f}, 1e-6f));
    // Yaw: rotation_euler.z = +theta (right-hand about +Z_B).
    for (float th : {-90.0f, 15.0f, 90.0f, 179.0f}) {
        const Quat qb = to_blender_quat(quat_from_yaw_deg(th));
        const Quat expect = quat_axis_angle({0.0f, 0.0f, 1.0f}, to_blender_yaw_rad(th));
        ST_EXPECT(approx_same_rotation(qb, expect, 1e-5f));
    }
}
