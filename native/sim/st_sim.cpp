// st_sim.cpp - headless driver for the core. Owner: M3 (the --check-data skeleton and the
// script parser by ARCH; the parser and the runner now live in st_sol.h).
//
//   st_sim --data DIR --check-data
//   st_sim --data DIR --chapter ID --solve [--script FILE] [--dump-dir OUT] [--layers both]
//          [--debug-anchors] [--strict] [--quiet] [--dump-every FPS --from S --to S]
//   st_sim --data DIR --solve-all
//   st_sim --data DIR --chapter ID --soak SECONDS [--seed N] [--recover]
//   st_sim --data DIR --chapter ID --dump-at T1,T2,... --dump-dir OUT       (no input; sim seconds)
//   st_sim --data DIR --chapter ID --validate
//   st_sim --data DIR --check-clips
//   st_sim --data DIR --chapter ID --bench FRAMES [--solve]
//
// Exit codes: 0 pass, 1 fail, 2 usage or I/O. Solution script format: docs/DATA_FORMATS.md 8.
// Determinism: the same arguments give byte-identical dumps (seeded Rng, fixed steps).
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <new>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "st_catalog.h"
#include "st_chapter.h"
#include "st_frame_dump.h"
#include "st_game.h"
#include "st_json.h"
#include "st_loc.h"
#include "st_player.h"
#include "st_rig.h"
#include "st_rng.h"
#include "st_sol.h"
#include "st_str.h"
#include "st_validate.h"

// Counting allocator (integrator): every global operator new in this tool bumps a counter, so
// --bench can report the steady-state allocations per frame (CORE_ARCHITECTURE 6: none wanted).
// Not under ASan (it owns the allocator; a replacement mixes new/free there): the count is 0.
#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define ST_SIM_NO_COUNTING 1
#endif
#endif
#if defined(__SANITIZE_ADDRESS__)
#define ST_SIM_NO_COUNTING 1
#endif
namespace {
std::uint64_t g_allocations = 0;
}  // namespace
#if !defined(ST_SIM_NO_COUNTING)
void* operator new(std::size_t n) {
    ++g_allocations;
    void* p = std::malloc(n == 0 ? 1 : n);
    if (p == nullptr) std::abort();
    return p;
}
void* operator new[](std::size_t n) {
    ++g_allocations;
    void* p = std::malloc(n == 0 ? 1 : n);
    if (p == nullptr) std::abort();
    return p;
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
#endif

namespace {

bool read_file(const std::string& path, std::string& out) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) return false;
    char buf[65536];
    out.clear();
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        out.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    return true;
}

struct Args {
    std::string data = "../Sunturn/Content/Sunturn/Data";
    std::string chapter;
    std::string script;
    std::string dump_dir;
    std::string dump_at;
    bool check = false, solve = false, solve_all = false, validate = false, check_clips = false;
    bool layers_both = false, debug_anchors = false, strict = false, quiet = false, recover = false;
    float soak = 0.0f;
    std::uint64_t seed = 0;
    bool seed_given = false;
    int bench = 0;
    float dump_every = 0.0f, dump_from = 0.0f, dump_to = 0.0f;
    int log_level = 2;  // 0 debug .. 3 errors only
};

void log_sink(st::LogLevel level, std::string_view msg, int min_level) {
    if (static_cast<int>(level) < min_level) return;
    std::fprintf(stderr, "[%.*s] %.*s\n", static_cast<int>(st::log_level_name(level).size()), st::log_level_name(level).data(),
                 static_cast<int>(msg.size()), msg.data());
}

// A game for tools: the language choice is made (no first-run menu), auto-next off.
bool make_game(st::Game& g, const Args& a, std::uint64_t seed, float hour) {
    st::PlatformHooks hooks;
    const std::string root = a.data;
    hooks.load_file = [root](std::string_view path, std::string& out) { return read_file(root + "/" + std::string(path), out); };
    const int lvl = a.log_level;
    hooks.log = [lvl](st::LogLevel level, std::string_view msg) { log_sink(level, msg, lvl); };
    st::LaunchOptions launch;
    launch.seed = seed;
    launch.hour = hour;
    if (!g.init(hooks, st::Settings{}, "{\"format\": 1, \"language_chosen\": true}", launch)) return false;
    g.set_auto_next(false);
    if (a.debug_anchors) g.set_hour_debug(true);
    return true;
}

bool load_script(const Args& a, const std::string& chapter, std::vector<sol::Command>& cmds, std::string& file) {
    file = a.script.empty() ? a.data + "/solutions/" + chapter + ".sol" : a.script;
    std::string text;
    if (!read_file(file, text)) {
        std::fprintf(stderr, "st_sim: cannot read %s\n", file.c_str());
        return false;
    }
    std::vector<std::string> errors;
    if (!sol::parse(file, text, cmds, errors)) {
        for (const std::string& e : errors) std::fprintf(stderr, "%s\n", e.c_str());
        return false;
    }
    return true;
}

// ---------------------------------------------------------------- --check-data

int check_data(const std::string& root) {
    namespace fs = std::filesystem;
    std::error_code ec;
    int files = 0;
    int bad = 0;
    std::vector<std::string> paths;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        paths.push_back(it->path().string());
    }
    if (ec) {
        std::fprintf(stderr, "st_sim: cannot list %s: %s\n", root.c_str(), ec.message().c_str());
        return 2;
    }
    std::sort(paths.begin(), paths.end());
    for (const std::string& p : paths) {
        std::string text;
        if (st::ends_with(p, ".json")) {
            ++files;
            if (!read_file(p, text)) {
                std::fprintf(stderr, "%s: cannot read\n", p.c_str());
                ++bad;
                continue;
            }
            st::json::Value v;
            st::json::ParseError e;
            if (!st::json::parse(text, v, e)) {
                std::fprintf(stderr, "%s\n", e.format(p).c_str());
                ++bad;
            }
        } else if (st::ends_with(p, ".sol") || st::ends_with(p, ".traps")) {
            ++files;
            read_file(p, text);
            std::vector<sol::Command> cmds;
            std::vector<std::string> errors;
            if (!sol::parse(p, text, cmds, errors, st::ends_with(p, ".traps"))) {
                for (const std::string& m : errors) std::fprintf(stderr, "%s\n", m.c_str());
                ++bad;
            }
        }
    }
    std::printf("st_sim --check-data: %d files checked, %d with errors\n", files, bad);
    return bad == 0 ? 0 : 1;
}

// ---------------------------------------------------------------- --solve

int solve(const Args& a, const std::string& chapter_arg) {
    std::vector<sol::Command> cmds;
    std::string file;
    if (!load_script(a, chapter_arg, cmds, file)) return 2;
    const sol::Header h = sol::header_of(cmds);
    const std::string chapter = h.chapter.empty() ? chapter_arg : h.chapter;
    st::Game g;
    if (!make_game(g, a, a.seed_given ? a.seed : h.seed, h.hour)) return 2;
    if (!g.load_chapter(chapter)) {
        std::fprintf(stderr, "st_sim: chapter '%s' did not load\n", chapter.c_str());
        return 1;
    }
    sol::Options opt;
    opt.dump_dir = a.dump_dir;
    opt.strict = a.strict;
    opt.layer1_variant = a.layers_both;
    opt.echo = !a.quiet;
    if (!a.dump_dir.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(a.dump_dir, ec);
    }
    int every_index = 0;
    if (a.dump_every > 0.0f && !a.dump_dir.empty()) {
        opt.per_frame = [&a, &every_index](st::Game& game, double t, std::string& why) {
            const double step = 1.0 / static_cast<double>(a.dump_every);
            const double next = static_cast<double>(a.dump_from) + step * every_index;
            if (t + 1e-9 >= next && t <= static_cast<double>(a.dump_to) + 1e-9) {
                std::string out;
                st::dump_frame_json(game.frame(), st::DumpOptions{}, out);
                out.push_back('\n');
                char name[64];
                std::snprintf(name, sizeof name, "/frame_%05d.json", every_index);
                if (!sol::write_text_file(a.dump_dir + name, out)) {
                    why = "cannot write a dump";
                    return false;
                }
                ++every_index;
            }
            return true;
        };
    }
    sol::Runner r(g, opt);
    std::printf("st_sim: solving %s with %s\n", chapter.c_str(), file.c_str());
    const bool ok = r.run(cmds);
    if (!ok) {
        if (a.quiet) std::fputs(r.timeline().c_str(), stdout);
        std::printf("st_sim: FAIL %s: %s\n", chapter.c_str(), r.error().c_str());
        return 1;
    }
    std::printf("st_sim: PASS %s (%.1f s of play, %d frames)\n", chapter.c_str(), r.sim_seconds(), r.frames());
    return 0;
}

// ---------------------------------------------------------------- --dump-at (idle)

int dump_at(const Args& a) {
    st::Game g;
    if (!make_game(g, a, a.seed_given ? a.seed : 1, -1.0f)) return 2;
    if (!g.load_chapter(a.chapter)) return 1;
    std::vector<std::string_view> parts;
    st::split(a.dump_at, ',', parts);
    std::vector<float> times;
    for (std::string_view p : parts) {
        float t = 0.0f;
        if (!st::parse_float(st::trim(p), t)) {
            std::fprintf(stderr, "st_sim: bad time '%.*s'\n", static_cast<int>(p.size()), p.data());
            return 2;
        }
        times.push_back(t);
    }
    std::sort(times.begin(), times.end());
    std::error_code ec;
    std::filesystem::create_directories(a.dump_dir, ec);
    sol::Options opt;
    opt.dump_dir = a.dump_dir;
    opt.layer1_variant = a.layers_both;
    sol::Runner r(g, opt);
    for (float t : times) {
        while (r.sim_seconds() + 1e-6 < static_cast<double>(t)) r.frame(st::InputState{});
        const std::string name = "t_" + st::fmt_fixed(static_cast<double>(t), 2);
        std::string nm = name;
        st::replace_all(nm, ".", "_");
        if (!r.dump(nm)) {
            std::fprintf(stderr, "st_sim: %s\n", r.error().c_str());
            return 2;
        }
    }
    std::printf("st_sim: %zu dumps written to %s\n", times.size(), a.dump_dir.c_str());
    return 0;
}

// ---------------------------------------------------------------- --soak

bool finite3(st::Vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }

// Invariants checked every frame of a soak (D2).
bool soak_invariants(st::Game& g, std::string& why) {
    const st::GameProbe p = g.probe();
    if (!std::isfinite(p.t) || !std::isfinite(p.hour) || p.hour < 0.0f || p.hour >= 24.0f) {
        why = "time is not finite / out of range";
        return false;
    }
    if (!finite3(p.lale) || !finite3(p.lokum)) {
        why = "a position is not finite";
        return false;
    }
    if (p.lokum_flame_hour >= 24.0f || (p.lokum_flame_hour < 0.0f && p.lokum_flame_hour != -1.0f)) {
        why = "Lokum's flame hour is out of range";
        return false;
    }
    const st::FrameView& f = g.frame();
    if (!finite3(f.camera.pos) || !finite3(f.camera.target) || !std::isfinite(f.camera.fov_v_deg)) {
        why = "the camera is not finite";
        return false;
    }
    for (const st::HourPoolView& pv : f.hour_pools) {
        if (!finite3(pv.center) || !std::isfinite(pv.hour) || pv.hour < 0.0f || pv.hour >= 24.0f) {
            why = "a pool is not finite";
            return false;
        }
    }
    for (const st::MoteView& m : f.motes) {
        if (!finite3(m.pos)) {
            why = "a mote is not finite";
            return false;
        }
    }
    for (const st::DynamicInstance& d : f.dynamics) {
        if (!finite3(d.xform.pos)) {
            why = "a dynamic instance is not finite";
            return false;
        }
    }
    if (f.motes.size() > 256) {
        why = "more than 256 motes";
        return false;
    }
    return true;
}

int soak(const Args& a) {
    const std::uint64_t seed = a.seed_given ? a.seed : 1;
    st::Game g;
    if (!make_game(g, a, seed, -1.0f)) return 2;
    if (!g.load_chapter(a.chapter)) return 1;
    sol::Options opt;
    opt.per_frame = [](st::Game& game, double, std::string& why) { return soak_invariants(game, why); };
    sol::Runner r(g, opt);
    st::Rng rng(seed, 99u);
    // random tokens (DATA_FORMATS 8): walk, hurry, hop, interact, hold-interact, companion,
    // raise + turn, select, kindle, meet, put-out (hold strike), send
    std::int32_t tokens = 0;
    while (r.sim_seconds() < static_cast<double>(a.soak)) {
        const std::uint32_t k = rng.below(12);
        const int frames = 6 + static_cast<int>(rng.below(90));
        st::InputState base;
        bool ok = true;
        ++tokens;
        switch (k) {
            case 0:
            case 1: {
                const float dir = rng.next_float() < 0.5f ? -1.0f : 1.0f;
                for (int i = 0; ok && i < frames * 2; ++i) {
                    st::InputState in;
                    in.move_x = dir;
                    if (k == 1) in.down |= st::button_bit(st::Button::Hurry);
                    ok = r.frame(in);
                }
                break;
            }
            case 2: base.pressed = base.down = st::button_bit(st::Button::Hop); ok = r.frame(base); break;
            case 3: base.pressed = base.down = st::button_bit(st::Button::Interact); ok = r.frame(base); break;
            case 4:
                for (int i = 0; ok && i < 60; ++i) {
                    st::InputState in;
                    in.down = st::button_bit(st::Button::Interact);
                    if (i == 0) in.pressed = in.down;
                    ok = r.frame(in);
                }
                break;
            case 5: base.pressed = base.down = st::button_bit(st::Button::Companion); ok = r.frame(base); break;
            case 6: {
                const float turn = rng.signed_unit();
                for (int i = 0; ok && i < frames; ++i) {
                    st::InputState in;
                    in.down = st::button_bit(st::Button::Astrolabe);
                    in.turn = turn;
                    ok = r.frame(in);
                }
                break;
            }
            case 7:
                for (int i = 0; ok && i < 20; ++i) {
                    st::InputState in;
                    in.down = st::button_bit(st::Button::Astrolabe);
                    if (i == 10) in.pressed = st::button_bit(st::Button::Up);
                    if (i == 15) in.pressed = st::button_bit(st::Button::Strike);
                    in.down |= in.pressed;
                    ok = r.frame(in);
                }
                break;
            case 8:
            case 9: base.pressed = base.down = st::button_bit(st::Button::Strike); ok = r.frame(base); break;
            case 10:
                for (int i = 0; ok && i < 80; ++i) {
                    st::InputState in;
                    in.down = st::button_bit(st::Button::Strike);
                    if (i == 0) in.pressed = in.down;
                    ok = r.frame(in);
                }
                break;
            default: ok = r.idle_frames(frames); break;
        }
        if (ok) ok = r.idle_frames(2);
        if (!ok) {
            std::printf("st_sim: SOAK FAIL %s seed %llu after %.1f s (%d tokens): %s\n", a.chapter.c_str(),
                        static_cast<unsigned long long>(seed), r.sim_seconds(), tokens, r.error().c_str());
            return 1;
        }
    }
    std::printf("st_sim: soak %s seed %llu: %.1f s, %d tokens, invariants held every frame\n", a.chapter.c_str(),
                static_cast<unsigned long long>(seed), r.sim_seconds(), tokens);
    if (!a.recover) return 0;
    // --recover: the soaked save (progress, settings) is kept; the chapter restarts from its
    // beginning and the solution script must reach its end (the replay-based recovery from the
    // soaked state itself was cut, MECHANIC 11.16). Named trap seeds: solutions/<id>.traps, one
    // fragment per "# trap <name>" block, each played first, then the .sol from its first command.
    std::vector<sol::Command> cmds;
    std::string file;
    if (!load_script(a, a.chapter, cmds, file)) return 2;
    std::vector<std::vector<sol::Command>> traps(1);
    std::vector<std::string> trap_names(1, "none");
    std::string tt;
    if (read_file(a.data + "/solutions/" + a.chapter + ".traps", tt)) {
        std::vector<std::string_view> lines;
        st::split(tt, '\n', lines);
        std::string block;
        std::string name;
        auto flush = [&]() {
            if (name.empty()) return;
            std::vector<sol::Command> frag;
            std::vector<std::string> errors;
            if (!sol::parse(name, block, frag, errors, true)) {
                for (const std::string& e : errors) std::fprintf(stderr, "%s\n", e.c_str());
                return;
            }
            traps.push_back(frag);
            trap_names.push_back(name);
        };
        for (std::string_view l : lines) {
            const std::string_view t = st::trim(l);
            if (st::starts_with(t, "# trap ")) {
                flush();
                name = std::string(t.substr(7));
                block.clear();
            } else {
                block.append(l.data(), l.size());
                block.push_back('\n');
            }
        }
        flush();
    }
    const std::string soaked_save = g.save_text();
    int rc = 0;
    for (std::size_t i = 0; i < traps.size(); ++i) {
        st::Game g2;
        st::PlatformHooks hooks;
        const std::string root = a.data;
        hooks.load_file = [root](std::string_view path, std::string& out) { return read_file(root + "/" + std::string(path), out); };
        const int lvl = a.log_level;
        hooks.log = [lvl](st::LogLevel level, std::string_view msg) { log_sink(level, msg, lvl); };
        st::LaunchOptions launch;
        launch.seed = sol::header_of(cmds).seed;
        std::string save = soaked_save;
        // the soak's checkpoint is not the solution's start: progress and settings stay
        st::json::Value v;
        st::json::ParseError pe;
        if (st::json::parse(save, v, pe) && v.is_object()) {
            v.set("current", st::json::Value::object());
            save = st::json::write(v);
        }
        if (!g2.init(hooks, st::Settings{}, save, launch) || !g2.load_chapter(a.chapter)) return 2;
        g2.set_auto_next(false);
        sol::Runner r2(g2, sol::Options{});
        bool ok = r2.run(traps[i]);
        if (ok) ok = r2.run(cmds);
        std::printf("st_sim: recover [%s] %s%s\n", trap_names[i].c_str(), ok ? "PASS" : "FAIL: ", ok ? "" : r2.error().c_str());
        if (!ok) rc = 1;
    }
    return rc;
}

// ---------------------------------------------------------------- --validate, --check-clips

int validate(const Args& a) {
    st::Catalog catalog;
    std::vector<std::string> errors, warnings;
    const std::string root = a.data;
    catalog.load([root](std::string_view path, std::string& out) { return read_file(root + "/" + std::string(path), out); }, errors,
                 warnings);
    std::string text;
    if (!read_file(a.data + "/chapters/" + a.chapter + ".json", text)) return 2;
    st::Chapter c;
    const st::LoadResult r = st::load_chapter_json("chapters/" + a.chapter + ".json", text, catalog, c);
    for (const std::string& e : r.errors) std::printf("error: %s\n", e.c_str());
    // the loader's own warnings (unknown assets, sounds, surfaces) count too (review: they were dropped)
    for (const std::string& w : r.warnings) std::printf("warning: %s\n", w.c_str());
    if (!r.ok) return 1;
    const st::ValidationReport v = st::validate_chapter(c, catalog);
    for (const std::string& e : v.errors) std::printf("error: %s\n", e.c_str());
    for (const std::string& w : v.warnings) std::printf("warning: %s\n", w.c_str());
    // rigs, clip names and loc keys (R1..R3)
    st::Loc loc;
    {
        std::string lt;
        std::vector<std::string> le;
        if (read_file(a.data + "/loc/tr.json", lt)) loc.load("tr", "loc/tr.json", lt, le);
    }
    std::vector<std::string> refs;
    const st::FileLoader loader = [root](std::string_view path, std::string& out) { return read_file(root + "/" + std::string(path), out); };
    st::check_chapter_references(c, catalog, loader, &loc, refs);
    for (const std::string& w : refs) std::printf("warning: %s\n", w.c_str());
    const std::size_t warn_count = r.warnings.size() + v.warnings.size() + refs.size();
    std::printf("st_sim --validate %s: %zu errors, %zu warnings (%zu loader, %zu validator, %zu references)\n", a.chapter.c_str(),
                v.errors.size(), warn_count, r.warnings.size(), v.warnings.size(), refs.size());
    return v.ok() ? 0 : 1;
}

int check_clips(const Args& a) {
    st::Catalog catalog;
    std::vector<std::string> errors, warnings;
    const std::string root = a.data;
    const st::FileLoader loader = [root](std::string_view path, std::string& out) { return read_file(root + "/" + std::string(path), out); };
    catalog.load(loader, errors, warnings);
    int missing = 0;
    const struct {
        const char* who;
        std::string rig;
        const std::string_view* names;
        std::size_t count;
    } sets[] = {{"lale", catalog.game().player.rig, st::player_clip_names, sizeof(st::player_clip_names) / sizeof(st::player_clip_names[0])},
                {"lokum", catalog.game().companion.rig, st::companion_clip_names,
                 sizeof(st::companion_clip_names) / sizeof(st::companion_clip_names[0])}};
    for (const auto& s : sets) {
        st::Rig rig;
        st::ClipSet clips;
        std::vector<std::string> pe;
        st::load_puppet_data(loader, s.rig, rig, clips, pe);
        std::vector<std::string> out;
        st::missing_clips(clips, s.names, s.count, "", out);
        for (const std::string& m : out) std::printf("%s (rig %s): missing clip %s\n", s.who, s.rig.c_str(), m.c_str());
        missing += static_cast<int>(out.size());
    }
    std::printf("st_sim --check-clips: %d missing\n", missing);
    return missing == 0 ? 0 : 1;
}

// ---------------------------------------------------------------- --bench

int bench(const Args& a) {
    st::Game g;
    if (!make_game(g, a, 1, -1.0f)) return 2;
    if (!g.load_chapter(a.chapter)) return 1;
    // warm up (title card, first allocations), then time update + frame with a walking input
    for (int i = 0; i < 120; ++i) {
        g.update(1.0f / 60.0f, st::InputState{});
        g.frame();
    }
    std::vector<double> us;
    us.reserve(static_cast<std::size_t>(a.bench));
    std::uint64_t allocs = 0;
    std::uint64_t alloc_frames = 0;
    for (int i = 0; i < a.bench; ++i) {
        st::InputState in;
        in.move_x = (i / 240) % 2 == 0 ? 1.0f : -1.0f;
        const std::uint64_t a0 = g_allocations;
        const auto t0 = std::chrono::steady_clock::now();
        g.update(1.0f / 60.0f, in);
        g.frame();
        const auto t1 = std::chrono::steady_clock::now();
        allocs += g_allocations - a0;
        if (g_allocations != a0) ++alloc_frames;
        us.push_back(std::chrono::duration<double, std::micro>(t1 - t0).count());
    }
    std::sort(us.begin(), us.end());
    double sum = 0.0;
    for (double u : us) sum += u;
    const double mean = us.empty() ? 0.0 : sum / static_cast<double>(us.size());
    const double p50 = us.empty() ? 0.0 : us[us.size() / 2];
    const double p99 = us.empty() ? 0.0 : us[us.size() * 99 / 100];
    std::printf("st_sim --bench %s: %d frames of update(1/60 s = 2 sub-steps) + frame(): mean %.1f us, median %.1f us, p99 %.1f us (budget 500 us)\n",
                a.chapter.c_str(), a.bench, mean, p50, p99);
    std::printf("st_sim --bench %s: heap allocations in the timed frames: %llu in %llu of %d frames (%.2f per frame)\n",
                a.chapter.c_str(), static_cast<unsigned long long>(allocs), static_cast<unsigned long long>(alloc_frames), a.bench,
                a.bench > 0 ? static_cast<double>(allocs) / static_cast<double>(a.bench) : 0.0);
    return p50 < 500.0 ? 0 : 1;
}

void usage() {
    std::fprintf(stderr,
                 "usage: st_sim --data DIR (--check-data | --solve-all | --check-clips |\n"
                 "              --chapter ID (--solve | --soak S [--recover] | --dump-at T,.. | --validate | --bench N))\n"
                 "       options: --script FILE --dump-dir DIR --layers both --debug-anchors --strict --quiet --seed N\n"
                 "                --dump-every FPS --from S --to S --log debug|info|warn|error\n"
                 "see native/sim/st_sim.cpp and docs/DATA_FORMATS.md 8\n");
}

}  // namespace

int main(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        const std::string s = argv[i];
        auto next = [&](std::string& out) {
            if (i + 1 >= argc) return false;
            out = argv[++i];
            return true;
        };
        std::string v;
        if (s == "--data" && next(v)) a.data = v;
        else if (s == "--chapter" && next(v)) a.chapter = v;
        else if (s == "--script" && next(v)) a.script = v;
        else if (s == "--dump-dir" && next(v)) a.dump_dir = v;
        else if (s == "--dump-at" && next(v)) a.dump_at = v;
        else if (s == "--layers" && next(v)) a.layers_both = v == "both";
        else if (s == "--seed" && next(v)) {
            std::int64_t n = 0;
            if (!st::parse_int(v, n) || n < 0) return usage(), 2;
            a.seed = static_cast<std::uint64_t>(n);
            a.seed_given = true;
        } else if (s == "--soak" && next(v)) {
            if (!st::parse_float(v, a.soak)) return usage(), 2;
        } else if (s == "--bench" && next(v)) {
            std::int32_t n = 0;
            if (!st::parse_int32(v, n)) return usage(), 2;
            a.bench = n;
        } else if (s == "--dump-every" && next(v)) {
            if (!st::parse_float(v, a.dump_every)) return usage(), 2;
        } else if (s == "--from" && next(v)) {
            if (!st::parse_float(v, a.dump_from)) return usage(), 2;
        } else if (s == "--to" && next(v)) {
            if (!st::parse_float(v, a.dump_to)) return usage(), 2;
        } else if (s == "--log" && next(v)) {
            a.log_level = v == "debug" ? 0 : v == "info" ? 1 : v == "warn" ? 2 : 3;
        } else if (s == "--check-data") a.check = true;
        else if (s == "--solve") a.solve = true;
        else if (s == "--solve-all") a.solve_all = true;
        else if (s == "--validate") a.validate = true;
        else if (s == "--check-clips") a.check_clips = true;
        else if (s == "--debug-anchors") a.debug_anchors = true;
        else if (s == "--strict") a.strict = true;
        else if (s == "--quiet") a.quiet = true;
        else if (s == "--recover") a.recover = true;
        else if (s == "--help" || s == "-h") {
            usage();
            return 0;
        } else {
            std::fprintf(stderr, "st_sim: unknown argument %s\n", s.c_str());
            usage();
            return 2;
        }
    }
    if (a.check) return check_data(a.data);
    if (a.check_clips) return check_clips(a);
    if (a.solve_all) {
        int rc = 0;
        for (const char* c : {"calibration", "sandbox", "sandbox_hour"}) {
            const int r = solve(a, c);
            if (r != 0) rc = r;
        }
        return rc;
    }
    if (a.chapter.empty()) {
        usage();
        return 2;
    }
    if (a.validate) return validate(a);
    if (a.bench > 0) return bench(a);
    if (a.soak > 0.0f) return soak(a);
    if (!a.dump_at.empty()) {
        if (a.dump_dir.empty()) return usage(), 2;
        return dump_at(a);
    }
    if (a.solve) return solve(a, a.chapter);
    usage();
    return 2;
}
