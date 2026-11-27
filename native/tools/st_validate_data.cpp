// st_validate_data.cpp - the static data validator as a command-line tool (M1). Loads the
// catalogue (assets.json, audio.json, game.json, sky_presets.json), then each chapter through the
// real loader (st::load_chapter_json) and the real validator (st::validate_chapter, obligations
// V1..V18 of docs/DATA_FORMATS.md 6), and prints every message. pipeline/validate_data.py wraps it.
//
//   st_validate_data --data DIR [--chapter ID | --file PATH]... [--all] [--json] [--quiet]
//
// --all validates every chapters/*.json under DIR (the default when no chapter is named).
// --file validates a chapter file outside the data root (fixtures). Exit codes: 0 no errors,
// 1 errors, 2 usage or I/O problems.
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "st_catalog.h"
#include "st_chapter.h"
#include "st_json.h"
#include "st_loc.h"
#include "st_validate.h"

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

struct FileReport {
    std::string file;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
};

void usage() {
    std::fprintf(stderr,
                 "usage: st_validate_data --data DIR [--chapter ID | --file PATH]... [--all] [--json] [--quiet]\n"
                 "  validates the catalogue and chapters with the core's loader and validator (V1..V18)\n");
}

}  // namespace

int main(int argc, char** argv) {
    std::string data;
    std::vector<std::string> chapters;
    std::vector<std::string> files;
    bool all = false;
    bool as_json = false;
    bool quiet = false;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        auto next = [&](std::string& out) {
            if (i + 1 >= argc) return false;
            out = argv[++i];
            return true;
        };
        std::string v;
        if (a == "--data" && next(v)) {
            data = v;
        } else if (a == "--chapter" && next(v)) {
            chapters.push_back(v);
        } else if (a == "--file" && next(v)) {
            files.push_back(v);
        } else if (a == "--all") {
            all = true;
        } else if (a == "--json") {
            as_json = true;
        } else if (a == "--quiet") {
            quiet = true;
        } else {
            usage();
            return 2;
        }
    }
    if (data.empty()) {
        usage();
        return 2;
    }
    if (chapters.empty() && files.empty()) all = true;
    std::vector<FileReport> reports;
    st::Catalog catalog;
    {
        FileReport cat;
        cat.file = "(catalogue)";
        const st::FileLoader loader = [&data](std::string_view path, std::string& out) {
            return read_file(data + "/" + std::string(path), out);
        };
        catalog.load(loader, cat.errors, cat.warnings);
        const st::ValidationReport vr = st::validate_catalog(catalog);
        cat.errors.insert(cat.errors.end(), vr.errors.begin(), vr.errors.end());
        cat.warnings.insert(cat.warnings.end(), vr.warnings.begin(), vr.warnings.end());
        reports.push_back(std::move(cat));
    }
    if (all) {
        std::error_code ec;
        std::vector<std::string> found;
        for (const auto& e : std::filesystem::directory_iterator(data + "/chapters", ec)) {
            if (e.path().extension() == ".json") found.push_back(e.path().stem().string());
        }
        if (ec) {
            std::fprintf(stderr, "cannot list %s/chapters: %s\n", data.c_str(), ec.message().c_str());
            return 2;
        }
        std::sort(found.begin(), found.end());
        for (const std::string& id : found) {
            if (std::find(chapters.begin(), chapters.end(), id) == chapters.end()) chapters.push_back(id);
        }
    }
    // loc/tr.json for the reference check (R3)
    st::Loc loc;
    {
        std::string lt;
        std::vector<std::string> le;
        if (read_file(data + "/loc/tr.json", lt)) loc.load("tr", "loc/tr.json", lt, le);
    }
    const st::FileLoader data_loader = [&data](std::string_view path, std::string& out) {
        return read_file(data + "/" + std::string(path), out);
    };
    std::vector<std::pair<std::string, std::string>> inputs;  // display name, path
    for (const std::string& id : chapters) inputs.emplace_back("chapters/" + id + ".json", data + "/chapters/" + id + ".json");
    for (const std::string& f : files) inputs.emplace_back(f, f);
    bool io_problem = false;
    for (const auto& in : inputs) {
        FileReport r;
        r.file = in.first;
        std::string text;
        if (!read_file(in.second, text)) {
            r.errors.push_back(in.first + ": cannot read the file");
            io_problem = true;
            reports.push_back(std::move(r));
            continue;
        }
        st::Chapter chapter;
        const st::LoadResult lr = st::load_chapter_json(in.first, text, catalog, chapter);
        r.errors = lr.errors;
        r.warnings = lr.warnings;
        if (lr.ok) {
            const st::ValidationReport vr = st::validate_chapter(chapter, catalog);
            for (const std::string& e : vr.errors) r.errors.push_back(in.first + ": " + e);
            for (const std::string& w : vr.warnings) r.warnings.push_back(in.first + ": warning: " + w);
            std::vector<std::string> refs;
            st::check_chapter_references(chapter, catalog, data_loader, &loc, refs);
            for (const std::string& w : refs) r.warnings.push_back(in.first + ": warning: " + w);
        }
        reports.push_back(std::move(r));
    }
    std::size_t errors = 0;
    std::size_t warnings = 0;
    for (const FileReport& r : reports) {
        errors += r.errors.size();
        warnings += r.warnings.size();
    }
    if (as_json) {
        st::json::Value root = st::json::Value::object();
        st::json::Value files_v = st::json::Value::array();
        for (const FileReport& r : reports) {
            st::json::Value f = st::json::Value::object();
            f.set("file", st::json::Value::string(r.file));
            st::json::Value e = st::json::Value::array();
            for (const std::string& s : r.errors) e.push(st::json::Value::string(s));
            st::json::Value w = st::json::Value::array();
            for (const std::string& s : r.warnings) w.push(st::json::Value::string(s));
            f.set("errors", e);
            f.set("warnings", w);
            files_v.push(f);
        }
        root.set("files", files_v);
        root.set("errors", st::json::Value::number(static_cast<double>(errors)));
        root.set("warnings", st::json::Value::number(static_cast<double>(warnings)));
        const std::string out = st::json::write(root);
        std::fwrite(out.data(), 1, out.size(), stdout);
        std::fputc('\n', stdout);
    } else {
        for (const FileReport& r : reports) {
            for (const std::string& s : r.errors) std::fprintf(stdout, "ERROR %s\n", s.c_str());
            if (!quiet) {
                for (const std::string& s : r.warnings) std::fprintf(stdout, "WARN  %s\n", s.c_str());
            }
            std::fprintf(stdout, "%-36s %zu error(s), %zu warning(s)\n", r.file.c_str(), r.errors.size(), r.warnings.size());
        }
        std::fprintf(stdout, "total: %zu file(s), %zu error(s), %zu warning(s)\n", reports.size(), errors, warnings);
    }
    if (io_problem) return 2;
    return errors == 0 ? 0 : 1;
}
