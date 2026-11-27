// st_world.cpp - Owner: M3. STUB (ARCH): holds state, does nothing.
#include "st_world.h"

#include <cstdint>
#include <vector>

#include "st_catalog.h"

namespace st {

World::World() = default;
World::~World() = default;

bool World::init(const Chapter& c, const Catalog& catalog, Log& log, std::uint64_t seed) {
    chapter = &c;
    catalog_ = &catalog;
    log_ = &log;
    rail.init(c);
    rules.init(c, log);
    puzzles.init(c);
    camera.init(c);
    particles.init(c, seed);
    time.t = c.time.start;
    return true;
}

void World::step(float, const InputState&, bool) {}

void World::fill_frame(FrameView& out) {
    out.t = time.t;
    out.hour = hour_of(time.t);
    camera.fill(out.camera);
}

void World::drain_audio(std::vector<AudioCmd>& out) {
    out.insert(out.end(), audio_out_.begin(), audio_out_.end());
    audio_out_.clear();
}

std::uint32_t World::start_action(const Action&) { return 0; }
bool World::task_running(std::uint32_t) const { return false; }
void World::cancel_task(std::uint32_t) {}
float World::query(Func, EntityRef, EntityRef, StrId, const float*, std::uint8_t) const { return 0.0f; }

}  // namespace st
