// m3_fixtures.h - shared helpers for M3's tests (world, game facade, st_sim runner): a Game on
// the sample data, script fragments played through the real solution-script runner, and a
// second, trivial PlayerBody used only in tests (a point that teleports between the chapter's
// authored stand points) to prove nothing else in the core knows about the rail.
#pragma once

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "../sim/st_sol.h"
#include "m1_fixtures.h"
#include "st_game.h"
#include "st_player.h"
#include "st_validate.h"

namespace m3 {

inline bool make_game(st::Game& g, std::uint64_t seed = 1, float hour = -1.0f, const std::string& save = "") {
    st::PlatformHooks hooks;
    hooks.load_file = m1::data_loader();
    hooks.log = [](st::LogLevel level, std::string_view msg) {
        if (level == st::LogLevel::Error) std::fprintf(stderr, "  [core error] %.*s\n", static_cast<int>(msg.size()), msg.data());
    };
    st::LaunchOptions launch;
    launch.seed = seed;
    launch.hour = hour;
    const std::string text = save.empty() ? std::string("{\"format\": 1, \"language_chosen\": true}") : save;
    if (!g.init(hooks, st::Settings{}, text, launch)) return false;
    g.set_auto_next(false);
    return true;
}

// Plays script commands (a fragment: no chapter / end lines needed) through the runner.
inline bool play(st::Game& g, const std::string& script, std::string* error = nullptr, sol::Options opt = sol::Options{}) {
    std::vector<sol::Command> cmds;
    std::vector<std::string> errors;
    if (!sol::parse("fragment", script, cmds, errors, true)) {
        if (error != nullptr) *error = errors.empty() ? "parse" : errors.front();
        return false;
    }
    sol::Runner r(g, opt);
    const bool ok = r.run(cmds);
    if (!ok && error != nullptr) *error = r.error();
    if (!ok) std::fprintf(stderr, "%s", r.timeline().c_str());
    return ok;
}

inline bool solve_file(st::Game& g, const std::string& chapter, std::string* error = nullptr, double* seconds = nullptr) {
    std::string text;
    if (!m1::read_file(m1::data_root() + "/solutions/" + chapter + ".sol", text)) {
        if (error != nullptr) *error = "no .sol";
        return false;
    }
    std::vector<sol::Command> cmds;
    std::vector<std::string> errors;
    if (!sol::parse(chapter + ".sol", text, cmds, errors)) {
        if (error != nullptr) *error = errors.empty() ? "parse" : errors.front();
        return false;
    }
    sol::Runner r(g, sol::Options{});
    const bool ok = r.run(cmds);
    if (!ok && error != nullptr) *error = r.error();
    if (!ok) std::fprintf(stderr, "%s", r.timeline().c_str());
    if (seconds != nullptr) *seconds = r.sim_seconds();
    return ok;
}

inline float eval(st::Game& g, const std::string& expr) {
    bool ok = false;
    std::string err;
    const float v = g.eval(expr, &ok, &err);
    if (!ok) std::fprintf(stderr, "  eval '%s': %s\n", expr.c_str(), err.c_str());
    return v;
}

inline void frames(st::Game& g, int n, st::InputState in = st::InputState{}) {
    for (int i = 0; i < n; ++i) {
        g.update(1.0f / 60.0f, in);
        g.frame();
    }
}

// A point that teleports between authored standables (the validator's stand set): it never
// walks, never knows segments, gates or junctions. Used only by the readiness test.
class TeleportBody final : public st::PlayerBody {
public:
    explicit TeleportBody(const st::Chapter& c) { stand_ = st::rail_stand_set(c, 0.25f); }
    void init(const st::Chapter&) override {}
    void place(st::Vec3 p, float face) override {
        pos_ = snap(p);
        facing_ = face < 0.0f ? -1.0f : 1.0f;
        attached_ = false;
    }
    void step(const st::BodyIntent& in, float, const std::vector<std::uint8_t>&) override {
        if (in.move_x > 0.1f) facing_ = 1.0f;
        if (in.move_x < -0.1f) facing_ = -1.0f;
    }
    void attach(st::Vec3 p, float face) override {
        attached_ = true;
        pos_ = p;
        if (face != 0.0f) facing_ = face;
    }
    void detach() override {
        attached_ = false;
        pos_ = snap(pos_);
    }
    bool navigate(st::Vec3 target, float, const std::vector<std::uint8_t>&, st::BodyIntent& out) override {
        out = st::BodyIntent{};
        if (attached_) return false;
        const st::Vec3 to = snap(target);
        if (to.x != pos_.x) facing_ = to.x > pos_.x ? 1.0f : -1.0f;
        pos_ = to;
        ++teleports;
        return true;
    }
    st::Vec3 position() const override { return pos_; }
    st::Vec3 velocity() const override { return st::Vec3{}; }
    bool grounded() const override { return true; }
    float facing() const override { return facing_; }
    st::StandState stand() const override { return attached_ ? st::StandState::Attached : st::StandState::Standing; }
    int teleports = 0;

private:
    st::Vec3 snap(st::Vec3 p) const {
        st::Vec3 best = p;
        float bd = 1.0e30f;
        for (const st::StandPoint& sp : stand_.points) {
            if (sp.region_open < 0) continue;
            const float d = st::distance(sp.pos, p);
            if (d < bd) {
                bd = d;
                best = sp.pos;
            }
        }
        return best;
    }
    st::StandSet stand_;
    st::Vec3 pos_;
    float facing_ = 1.0f;
    bool attached_ = false;
};

}  // namespace m3
