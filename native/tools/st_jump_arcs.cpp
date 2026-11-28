// st_jump_arcs.cpp - dumps the body's real jump arcs (Core/st_body, no copy of its physics) as CSV for the
// pass J picture previews/feel_lab/jump_old_vs_new.png (native/tools/draw_jump_old_vs_new.py builds it, and
// this tool, and runs both). Usage: st_jump_arcs <feel.json> <label> >> arcs.csv
// Rows: label,kind,step,x,y  (kind: run = a running jump held, from full run speed; stand = a standing jump
// held; stand_assist = a standing jump with the stick held (the standstill assist); tap = a standing tap
// (pressed and released on one step); run_tap = a running tap). step 0 is the take-off step's start; x is
// metres from the take-off point, y the feet above the floor; the last row of each kind is the landing.
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "Core/st_body.h"
#include "Core/st_feel.h"

namespace {

st::Collision flat_floor() {
    st::Collision c;
    st::CollisionSegment g;
    g.a = st::Vec2{-50.0f, 0.0f};
    g.b = st::Vec2{200.0f, 0.0f};
    g.safe = true;
    c.segments.push_back(g);
    return c;
}

void dump(const st::BodyTuning& t, const char* label, const char* kind, std::int32_t run_steps, float move,
          std::int32_t hold_steps) {
    const st::Collision c = flat_floor();
    st::BodyMotion b;
    st::place_body(b, st::Vec2{0.0f, 0.0f}, t, c);
    st::BodyEvents ev;
    st::BodyInput in;
    for (std::int32_t i = 0; i < run_steps; ++i) {
        in.move = 1.0f;
        st::step_body(b, in, t, c, ev);
    }
    const float x0 = b.pos.x;
    std::printf("%s,%s,0,0,0\n", label, kind);
    for (std::int32_t i = 0; i < 400; ++i) {
        in.move = move;
        in.jump_pressed = i == 0;
        in.jump_held = i < hold_steps;
        st::step_body(b, in, t, c, ev);
        std::printf("%s,%s,%d,%.4f,%.4f\n", label, kind, i + 1, static_cast<double>(b.pos.x - x0), static_cast<double>(b.pos.y));
        for (std::int32_t k = 0; k < ev.count; ++k) {
            if (ev.items[static_cast<std::size_t>(k)].kind == st::BodyEventKind::Landed) return;
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: st_jump_arcs <feel.json> <label>\n");
        return 2;
    }
    std::ifstream f(argv[1]);
    std::stringstream ss;
    ss << f.rdbuf();
    st::Feel feel;
    st::FeelReport rep;
    if (!st::parse_feel(ss.str(), "", feel, rep)) {
        for (const std::string& e : rep.errors) std::fprintf(stderr, "%s\n", e.c_str());
        return 1;
    }
    const st::BodyTuning t = st::derive_body_tuning(feel.body);
    dump(t, argv[2], "run", 120, 1.0f, 400);
    dump(t, argv[2], "stand", 0, 0.0f, 400);
    dump(t, argv[2], "stand_assist", 0, 1.0f, 400);
    dump(t, argv[2], "tap", 0, 0.0f, 1);
    dump(t, argv[2], "run_tap", 120, 1.0f, 1);
    return 0;
}
