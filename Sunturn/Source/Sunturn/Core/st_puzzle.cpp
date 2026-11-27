// st_puzzle.cpp - Owner: M1. STUB (ARCH): safe defaults only.
#include "st_puzzle.h"

#include <cstdint>
#include <vector>

#include "st_rules.h"

namespace st {

void Puzzles::init(const Chapter& chapter) {
    chapter_ = &chapter;
    reset();
}
void Puzzles::reset() {
    seq_.clear();
    beams_.clear();
    if (chapter_ == nullptr) return;
    seq_.assign(chapter_->puzzles.size(), SequenceState{});
    beams_.assign(chapter_->puzzles.size(), BeamResult{});
}
void Puzzles::update(float, const PuzzleInputs&, Rules&) {}
void Puzzles::seq_push(Index, StrId, Rules&) {}
void Puzzles::seq_reset(Index, Rules&) {}
void Puzzles::emit_beams(std::vector<BeamView>&) const {}
void Puzzles::emit_gears(std::vector<GearInstance>&) const {}
const SequenceState* Puzzles::sequence(Index) const { return nullptr; }
const BeamResult* Puzzles::beam(Index) const { return nullptr; }

bool shadow_on_plane(Vec3, Vec3, Vec3, Vec3, Vec3&) { return false; }
bool shadow_on_plane_point_light(Vec3, Vec3, Vec3, Vec3, Vec3&) { return false; }
void trace_beam(Vec2, Vec2, const std::vector<Segment2>&, const std::vector<Vec2>&, const std::vector<float>&, std::int32_t,
                float, BeamHit& out) {
    out = BeamHit{};
}
float gear_ratio(const std::vector<Vec2>&, const std::vector<std::int32_t>&, float, float, std::int32_t, std::int32_t) {
    return 0.0f;
}

}  // namespace st
