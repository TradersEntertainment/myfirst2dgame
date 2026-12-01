// st_combat_sandbox.cpp - the command line of the fight sandbox (combat_sandbox.h).
//   build/st_combat_sandbox <script> [--trace] [--data <Content/Sunturn/Data>]
// Prints the trace (with --trace), the marks, the expects, the step count and the digest. Exit 0: the script ran and
// every expect held; 1: an expect failed or a line could not be read; 2: usage or the script file cannot be read.
#include <cstdio>
#include <string>
#include <string_view>

#include "combat_sandbox.h"

int main(int argc, char** argv) {
    stsandbox::SandboxOptions options;
    std::string path;
    for (int i = 1; i < argc; ++i) {
        const std::string_view a = argv[i];
        if (a == "--trace") {
            options.trace = true;
        } else if (a == "--data" && i + 1 < argc) {
            options.data_dir = argv[++i];
        } else if (path.empty() && !a.empty() && a[0] != '-') {
            path = std::string(a);
        } else {
            std::fprintf(stderr, "usage: st_combat_sandbox <script> [--trace] [--data <dir>]\n");
            return 2;
        }
    }
    if (path.empty()) {
        std::fprintf(stderr, "usage: st_combat_sandbox <script> [--trace] [--data <dir>]\n");
        return 2;
    }
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (f == nullptr) {
        std::fprintf(stderr, "st_combat_sandbox: cannot read %s\n", path.c_str());
        return 2;
    }
    std::string script;
    char buf[65536];
    for (;;) {
        const std::size_t n = std::fread(buf, 1, sizeof buf, f);
        script.append(buf, n);
        if (n < sizeof buf) break;
    }
    std::fclose(f);
    stsandbox::SandboxResult r;
    const bool ok = stsandbox::run_sandbox_script(script, options, r);
    std::fwrite(r.text.data(), 1, r.text.size(), stdout);
    if (!ok) {
        std::fprintf(stderr, "st_combat_sandbox: %s\n", r.error.empty() ? "failed" : r.error.c_str());
        return 1;
    }
    return 0;
}
