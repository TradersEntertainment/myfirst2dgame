// st_sim.cpp - headless driver for the core. Owner: M3 (skeleton by ARCH).
//
// Implemented now (ARCH): --check-data parses every JSON file under the data root strictly and
// syntax-checks every solution script (*.sol). Solving, soaking and dumping go through
// st::Game and become real when M1/M3 land.
//
//   st_sim --data DIR --check-data
//   st_sim --data DIR --chapter ID --solve [--dump-dir OUT] [--strict]
//   st_sim --data DIR --solve-all
//   st_sim --data DIR --chapter ID --soak SECONDS [--seed N]
//   st_sim --data DIR --chapter ID --dump-at T1,T2,... --dump-dir OUT
//
// Solution script format: docs/DATA_FORMATS.md "Solution scripts".
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "st_game.h"
#include "st_json.h"
#include "st_str.h"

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

// ---------------------------------------------------------------- solution scripts

struct SolCommand {
    std::string verb;
    std::vector<std::string> args;
    std::string expr;          // expression part (until/expect/wait_until)
    float number = 0.0f;
    float timeout = 0.0f;
    int line = 0;
};

const char* const button_words[] = {"left", "right", "up", "down", "hurry", "hop", "interact", "companion",
                                    "astrolabe", "turn_back", "turn_forward", "journal", "pause", "back"};

bool is_button(std::string_view w) {
    for (const char* b : button_words) {
        if (w == b) return true;
    }
    return false;
}

// Splits "expr timeout 12" into expr and timeout.
void split_timeout(std::string_view rest, std::string& expr, float& timeout, bool& ok) {
    const std::size_t k = rest.rfind(" timeout ");
    timeout = 30.0f;
    if (k == std::string_view::npos) {
        expr = std::string(st::trim(rest));
        return;
    }
    expr = std::string(st::trim(rest.substr(0, k)));
    if (!st::parse_float(st::trim(rest.substr(k + 9)), timeout)) ok = false;
}

bool parse_solution(const std::string& file, const std::string& text, std::vector<SolCommand>& out,
                    std::vector<std::string>& errors) {
    std::vector<std::string_view> lines;
    st::split(text, '\n', lines);
    bool have_chapter = false;
    bool have_end = false;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::string_view l = st::trim(lines[i]);
        const int ln = static_cast<int>(i) + 1;
        auto err = [&](const std::string& m) { errors.push_back(file + ":" + std::to_string(ln) + ": " + m); };
        if (l.empty() || l[0] == '#') continue;
        if (have_end) {
            err("commands after 'end'");
            continue;
        }
        const std::size_t sp = l.find(' ');
        SolCommand c;
        c.line = ln;
        c.verb = std::string(l.substr(0, sp));
        const std::string_view rest = sp == std::string_view::npos ? std::string_view() : st::trim(l.substr(sp + 1));
        std::vector<std::string_view> words;
        if (!rest.empty()) st::split(rest, ' ', words);
        bool ok = true;
        if (c.verb == "chapter") {
            ok = words.size() == 1 && st::is_valid_id(words[0]);
            have_chapter = true;
        } else if (c.verb == "seed") {
            std::int64_t v = 0;
            ok = words.size() == 1 && st::parse_int(words[0], v);
        } else if (c.verb == "hour" || c.verb == "wait" || c.verb == "turn_to") {
            ok = !words.empty() && st::parse_float(words[0], c.number);
            if (c.verb == "turn_to" && words.size() == 3) ok = ok && words[1] == "timeout" && st::parse_float(words[2], c.timeout);
            else if (words.size() != 1) ok = false;
        } else if (c.verb == "walk") {
            // walk left|right [hurry] until EXPR [timeout S]
            ok = words.size() >= 3 && (words[0] == "left" || words[0] == "right");
            const std::size_t u = rest.find(" until ");
            ok = ok && u != std::string_view::npos;
            if (ok) split_timeout(rest.substr(u + 7), c.expr, c.timeout, ok);
            ok = ok && !c.expr.empty();
        } else if (c.verb == "goto" || c.verb == "teleport") {
            ok = !words.empty() && st::is_valid_id(words[0]);
            if (words.size() == 3) ok = ok && words[1] == "timeout" && st::parse_float(words[2], c.timeout);
            else if (words.size() != 1) ok = false;
        } else if (c.verb == "press") {
            ok = !words.empty();
            for (std::string_view w : words) ok = ok && is_button(w);
        } else if (c.verb == "hold") {
            // hold BUTTON... for S
            ok = words.size() >= 3 && words[words.size() - 2] == "for" && st::parse_float(words.back(), c.number);
            for (std::size_t k = 0; ok && k + 2 < words.size(); ++k) ok = is_button(words[k]);
        } else if (c.verb == "wait_until" || c.verb == "expect") {
            split_timeout(rest, c.expr, c.timeout, ok);
            ok = ok && !c.expr.empty();
        } else if (c.verb == "select" || c.verb == "kindle") {
            // select sky|<lens>: raise the astrolabe and choose the kindling light (R10).
            // kindle sky|<lens> [timeout S]: walk to within kindle range of Lokum, raise, select,
            // E at Lokum, wait until the kindling beat ended (MECHANIC 2.2). DATA_FORMATS 8.
            ok = !words.empty() && st::is_valid_id(words[0]);
            if (words.size() == 3) ok = ok && words[1] == "timeout" && st::parse_float(words[2], c.timeout);
            else if (words.size() != 1) ok = false;
        } else if (c.verb == "meet" || c.verb == "put_out") {
            // meet <flame>: walk to lokum or a flame prop and press E with the lit hand flame (R2).
            // put_out <flame>: walk there and hold E 0.6 s (the held taper / pole: pinch it).
            ok = !words.empty() && st::is_valid_id(words[0]);
            if (words.size() == 3) ok = ok && words[1] == "timeout" && st::parse_float(words[2], c.timeout);
            else if (words.size() != 1) ok = false;
        } else if (c.verb == "dump") {
            ok = words.size() == 1 && st::is_valid_id(words[0]);
        } else if (c.verb == "end") {
            ok = words.empty();
            have_end = true;
        } else {
            err("unknown command '" + c.verb + "'");
            continue;
        }
        if (!ok) {
            err("malformed '" + c.verb + "' command");
            continue;
        }
        for (std::string_view w : words) c.args.emplace_back(w);
        out.push_back(c);
    }
    if (!have_chapter) errors.push_back(file + ": missing 'chapter <id>' line");
    if (!have_end) errors.push_back(file + ": missing final 'end' line");
    return errors.empty();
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
        } else if (st::ends_with(p, ".sol")) {
            ++files;
            read_file(p, text);
            std::vector<SolCommand> cmds;
            std::vector<std::string> errors;
            if (!parse_solution(p, text, cmds, errors)) {
                for (const std::string& m : errors) std::fprintf(stderr, "%s\n", m.c_str());
                ++bad;
            }
        }
    }
    std::printf("st_sim --check-data: %d files checked, %d with errors\n", files, bad);
    return bad == 0 ? 0 : 1;
}

int solve_stub(const std::string& root, const std::string& chapter) {
    st::Game game;
    st::PlatformHooks hooks;
    hooks.load_file = [root](std::string_view path, std::string& out) { return read_file(root + "/" + std::string(path), out); };
    hooks.log = [](st::LogLevel level, std::string_view msg) {
        std::fprintf(stderr, "[%.*s] %.*s\n", static_cast<int>(st::log_level_name(level).size()),
                     st::log_level_name(level).data(), static_cast<int>(msg.size()), msg.data());
    };
    if (!game.init(hooks, st::Settings{}, "", st::LaunchOptions{})) return 2;
    if (!game.load_chapter(chapter)) {
        std::fprintf(stderr, "st_sim: chapter '%s' did not load (core modules not integrated yet?)\n", chapter.c_str());
        return 1;
    }
    std::fprintf(stderr, "st_sim: solving not implemented yet (M3)\n");
    return 1;
}

void usage() {
    std::fprintf(stderr,
                 "usage: st_sim --data DIR (--check-data | --solve-all | --chapter ID --solve)\n"
                 "see native/sim/st_sim.cpp and docs/DATA_FORMATS.md\n");
}

}  // namespace

int main(int argc, char** argv) {
    std::string data = "../Sunturn/Content/Sunturn/Data";
    std::string chapter;
    bool check = false;
    bool solve = false;
    bool solve_all = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--data" && i + 1 < argc) {
            data = argv[++i];
        } else if (a == "--chapter" && i + 1 < argc) {
            chapter = argv[++i];
        } else if (a == "--check-data") {
            check = true;
        } else if (a == "--solve") {
            solve = true;
        } else if (a == "--solve-all") {
            solve_all = true;
        } else if (a == "--help" || a == "-h") {
            usage();
            return 0;
        } else {
            std::fprintf(stderr, "st_sim: unknown argument %s\n", a.c_str());
            usage();
            return 2;
        }
    }
    if (check) return check_data(data);
    if (solve && !chapter.empty()) return solve_stub(data, chapter);
    if (solve_all) {
        int rc = 0;
        for (const char* c : {"calibration", "sandbox"}) rc |= solve_stub(data, c);
        return rc;
    }
    usage();
    return 2;
}
