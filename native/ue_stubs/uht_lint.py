#!/usr/bin/env python3
"""uht_lint.py - a small UHT / UBT-ish lint for the Unreal shell (Sunturn/Source/Sunturn/Shell/).

Checks (ERROR = the real toolchain or our policy rejects it; WARN = review it):
  generated-include  X.generated.h is the LAST #include of a header that declares UCLASS/USTRUCT,
                     and its name matches the header.
  generated-body     every UCLASS/USTRUCT has GENERATED_BODY() as the first line of its body.
  prefix             class-name prefix matches the base (A actors, U objects, F structs, E enums).
  uproperty-type     UPROPERTY only on types UHT supports; never std:: types; no nested containers.
  gc-safety          every UObject pointer member of a UCLASS is a UPROPERTY (WARN for raw UObject
                     pointers kept in plain structs).
  uht-syntax         no brace-initialised arrays (or other brace initialisers of arrays) in UCLASS bodies.
  self-contained     each shell header compiles when included first (against the stubs).
  own-header-first   X.cpp includes "Shell/X.h" first when X.h exists.
  monolithic         no Engine.h / EngineMinimal.h / UnrealEd.h.
  stub-internal      shell code never includes _stub/... (stub-only helpers).
  uproject           Sunturn.uproject is valid JSON and lists the module.
  build-modules      Build.cs dependency modules cover the module of every engine header included
                     (include -> module map from docs/ue_api_facts.json); a module in REACHED_THROUGH that a
                     listed module depends on publicly is a WARN instead (header-only use, unverified), and
                     only when every include of that module sits inside a #if __has_include(...) block (a
                     guarded, optional include); an unguarded include of it is still an ERROR.
  result-include     a shell file that dereferences (->) the result of an engine getter whose header only
                     forward-declares the returned type includes that type's header too (facts members with
                     "result_include"; Round 7 lesson: UAnimationAsset::GetSkeleton() -> USkeleton needs
                     Animation/Skeleton.h, the real build failed with C2027 without it).
  ini                the ini files parse and every key is in the facts ini table (a value that differs from
                     the table is a WARN, except for keys marked "engine_serialised": written by the editor).
  ascii              every file under Shell/ is pure ASCII.
  facts-evidence     every build-evidence line in docs/ue_api_facts.json ("... commit <hash>, Shell/<file>:<line>")
                     is true in git history: that line of that commit holds the member's name (check_evidence.py).
                     A commit that is not in this repository is a WARN; outside a git checkout the check is skipped.
  retired-sound      every sound id a shell .cpp names (TEXT("sfx_...") and the tun_, ui_, amb_, mus_, loop_, fol_ ids)
                     is an active entry of Sunturn/SourceAssets/audio/audio_manifest.json, never a retired or held
                     one (docs/design/REWORK_2026_12.md ruling 32; docs/audio/TRIAGE.md). A variant id "<base>_NN"
                     counts by its base. A catalogue that cannot be read (or has no "sounds") is an ERROR, never a
                     silent pass (tools/ci/gate.sh --head extracts it beside the shell).
  comma-list         a command-line switch whose value is a comma-separated list (the FString that FParse::Value fills
                     is split on TEXT(",") afterwards) passes false as FParse::Value's fourth argument: by default the
                     value ends at the first comma (Misc/Parse.h:71; seen in PC round 9).
  progress-order     the calls that guard the owner's progress file come first: the director tells the probe that a
                     replay was asked for before the probe's first load (a load can write the file), and the lab's load
                     reads the gear before it can remember the chapter played (a write that dropped the gear erased it).
  glyph              the player's text keeps the owner's glyph rule (ruling 36): a TEXT("...") literal of a shell .cpp
                     escapes only Turkish and English Latin letters and the middle dot, the em dash, the ellipsis and
                     the curly double quotes (the files are ASCII: every other letter is written as a backslash-u escape).
  name-collision     our members / locals / parameters must not reuse a member name of an engine
                     base class (MSVC C4458/C4456 are errors in Unreal; UHT rejects a UPROPERTY that
                     shadows an inherited one). Names come from Epic's Python reference pages, cached in
                     native/ue_stubs/inherited_names.json (refresh with --refresh-names).

Usage: uht_lint.py [--src DIR] [--repo DIR] [--refresh-names] [--no-compile]
Exit status 1 when any ERROR was reported.
"""

import argparse
import configparser
import html
import json
import os
import re
import subprocess
import sys
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
NAMES_JSON = os.path.join(HERE, "inherited_names.json")
PAGE_CACHE = "/tmp/sunturn-stubs/pages"
PY_URL = "https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/%s"

# Engine base classes our classes may derive from -> their Python page names (base chain included).
ENGINE_CHAINS = {
    "UObject": ["Object", "_ObjectBase"],
    "AActor": ["Actor", "Object", "_ObjectBase"],
    "AInfo": ["Info", "Actor", "Object", "_ObjectBase"],
    "AGameModeBase": ["GameModeBase", "Info", "Actor", "Object", "_ObjectBase"],
    "AController": ["Controller", "Actor", "Object", "_ObjectBase"],
    "APlayerController": ["PlayerController", "Controller", "Actor", "Object", "_ObjectBase"],
    "AHUD": ["HUD", "Actor", "Object", "_ObjectBase"],
}

# Modules the shell may reach WITHOUT listing them in Sunturn.Build.cs, because a listed module depends on them
# publicly (their include paths come along) and the shell only uses their headers: plain structs, inline code and
# pure virtual calls, no linked symbol. A use is a WARN, never silent; add the module to Build.cs if the PC build
# says otherwise. ApplicationCore (feel lab phase 0, force-feedback candidate (b): GenericPlatform/IInputInterface.h,
# GenericPlatform/GenericApplication.h) is believed to be a public dependency of Engine and SlateCore: from memory
# of the engine's Build.cs files, UNVERIFIED. The downgrade applies only to includes inside a __has_include block
# (SunturnPlayerController.cpp's two); remove the entry once PC round 0 item 13 has read Engine.Build.cs and
# SlateCore.Build.cs (docs/handoff/briefs/feel_lab_pc_round0.md).
REACHED_THROUGH = {
    "ApplicationCore": ("Engine", "SlateCore"),
}

# Includes that are not a facts class's "include" but whose module is certain.
EXTRA_INCLUDE_MODULES = {
    "CoreMinimal.h": "Core",
}

UHT_SCALARS = {"bool", "int8", "uint8", "int16", "uint16", "int32", "uint32", "int64", "uint64", "float", "double",
               "FString", "FName", "FText"}
UHT_TEMPLATES = {"TObjectPtr", "TArray", "TMap", "TSet", "TSubclassOf", "TWeakObjectPtr", "TSoftObjectPtr",
                 "TSoftClassPtr", "TEnumAsByte"}
CONTAINERS = {"TArray", "TMap", "TSet"}


class Lint:
    @staticmethod
    def has_include_guarded_lines(path):
        """Line numbers (1-based) inside a #if / #elif branch whose condition uses __has_include."""
        out = set()
        stack = []   # per open #if: is the current branch a __has_include branch?
        try:
            with open(path, encoding="utf-8", errors="replace") as fh:
                lines = fh.read().split("\n")
        except OSError:
            return out
        for n, line in enumerate(lines, 1):
            t = line.strip()
            if t.startswith("#"):
                d = t[1:].strip()
                if d.startswith(("if ", "if(", "ifdef", "ifndef")):
                    stack.append("__has_include" in d)
                    continue
                if d.startswith("elif") and stack:
                    stack[-1] = "__has_include" in d
                    continue
                if d.startswith("else") and stack:
                    stack[-1] = False
                    continue
                if d.startswith("endif") and stack:
                    stack.pop()
                    continue
            if any(stack):
                out.add(n)
        return out

    def __init__(self, repo, src, compile_headers=True):
        self.repo = repo
        self.src = src
        self.shell = os.path.join(src, "Shell")
        self.compile_headers = compile_headers
        self.errors = []
        self.warns = []
        self.notes = []   # plain information lines (not counted)
        with open(os.path.join(repo, "docs", "ue_api_facts.json"), encoding="utf-8") as fh:
            self.facts = json.load(fh)

    def err(self, check, where, msg):
        self.errors.append("ERROR [%s] %s: %s" % (check, where, msg))

    def warn(self, check, where, msg):
        self.warns.append("WARN  [%s] %s: %s" % (check, where, msg))

    def rel(self, path):
        return os.path.relpath(path, self.repo) if path.startswith(self.repo) else path

    def files(self, ext):
        return sorted(os.path.join(self.shell, f) for f in os.listdir(self.shell) if f.endswith(ext))

    @staticmethod
    def read(path):
        with open(path, "rb") as fh:
            return fh.read()

    @staticmethod
    def strip_comments(text, strings=True):
        # keep line structure: drop comments; blank string literals (except in #include lines)
        out = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)
        out = re.sub(r"//[^\n]*", "", out)
        if strings:
            out = "\n".join(l if re.match(r"^\s*#\s*include", l) else re.sub(r'"(?:\\.|[^"\\])*"', '""', l)
                            for l in out.split("\n"))
        return out

    # ------------------------------------------------------------------------------------------
    def check_ascii(self):
        for root, _d, files in os.walk(self.shell):
            for f in files:
                p = os.path.join(root, f)
                data = self.read(p)
                for i, line in enumerate(data.split(b"\n"), 1):
                    if any(b > 127 for b in line):
                        self.err("ascii", "%s:%d" % (self.rel(p), i), "non-ASCII byte")
                        break

    def parse_utypes(self, path):
        """[(kind, name, base, decl_line, body_first_line_text, body_lines(list of (lineno, text)))]"""
        text = self.strip_comments(self.read(path).decode("utf-8", "replace"))
        lines = text.split("\n")
        out = []
        i = 0
        while i < len(lines):
            m = re.match(r"^\s*(UCLASS|USTRUCT)\s*\(", lines[i])
            if not m:
                i += 1
                continue
            kind = m.group(1)
            j = i + 1
            while j < len(lines) and not re.match(r"^\s*(class|struct)\b", lines[j]):
                j += 1
            if j >= len(lines):
                break
            d = re.match(r"^\s*(class|struct)\s+(?:\w+_API\s+)?(\w+)\s*(?::\s*public\s+(\w+))?", lines[j])
            name, base = d.group(2), d.group(3)
            # body
            depth, k, body, started = 0, j, [], False
            while k < len(lines):
                for ch in lines[k]:
                    if ch == "{":
                        depth += 1
                        started = True
                    elif ch == "}":
                        depth -= 1
                body.append((k + 1, lines[k]))
                if started and depth == 0:
                    break
                k += 1
            out.append((kind, name, base, j + 1, body))
            i = k + 1
        return out

    def check_headers(self):
        for h in self.files(".h"):
            r = self.rel(h)
            raw = self.read(h).decode("utf-8", "replace")
            text = self.strip_comments(raw)
            incs = [(i, m.group(1)) for i, l in enumerate(text.split("\n"), 1)
                    for m in [re.match(r'^\s*#\s*include\s+[<"]([^>"]+)[>"]', l)] if m]
            utypes = self.parse_utypes(h)
            base = os.path.basename(h)[:-2]
            gen = [(i, inc) for i, inc in incs if inc.endswith(".generated.h")]
            if utypes:
                if not gen:
                    self.err("generated-include", r, "declares %s but does not include %s.generated.h" % (utypes[0][0], base))
                else:
                    gi, ginc = gen[-1]
                    if ginc != base + ".generated.h":
                        self.err("generated-include", "%s:%d" % (r, gi), "includes %s, expected %s.generated.h" % (ginc, base))
                    if incs[-1][1] != ginc:
                        self.err("generated-include", "%s:%d" % (r, gi), "%s is not the last #include" % ginc)
            elif gen:
                self.err("generated-include", r, "includes a .generated.h but declares no UCLASS/USTRUCT")
            for kind, name, cbase, line, body in utypes:
                where = "%s:%d" % (r, line)
                # generated body first
                first = None
                for ln, t in body:
                    s = t.strip()
                    if s.startswith(("class", "struct")) or s in ("{", ""):
                        if "{" in s and s != "{":
                            pass
                        continue
                    first = (ln, s)
                    break
                if not any("GENERATED_BODY" in t for _ln, t in body):
                    self.err("generated-body", where, "%s %s has no GENERATED_BODY()" % (kind, name))
                elif first and "GENERATED_BODY" not in first[1]:
                    self.err("generated-body", "%s:%d" % (r, first[0]), "GENERATED_BODY() is not the first line of %s" % name)
                # prefixes
                if kind == "USTRUCT" and not name.startswith("F"):
                    self.err("prefix", where, "USTRUCT %s must start with F" % name)
                if kind == "UCLASS":
                    want = None
                    if cbase:
                        if cbase.startswith("A"):
                            want = "A"
                        elif cbase.startswith("U"):
                            want = "U"
                    if want and not name.startswith(want):
                        self.err("prefix", where, "UCLASS %s derives from %s and must start with %s" % (name, cbase, want))
                self.check_class_body(r, name, kind, body)
            # plain structs / classes holding raw UObject pointers (GC risk)
            for i, l in enumerate(text.split("\n"), 1):
                m = re.match(r"^\s*(?:const\s+)?([UA][A-Z]\w*)\s*\*\s*(\w+)\s*(=[^;]*)?;", l)
                if m and not self.inside_utype(i, utypes):
                    self.warn("gc-safety", "%s:%d" % (r, i),
                              "raw %s* member '%s' in a plain struct/class is invisible to the GC: only keep it for "
                              "the duration of a call, or own the object through a UPROPERTY elsewhere" % (m.group(1), m.group(2)))

    @staticmethod
    def inside_utype(line, utypes):
        for _k, _n, _b, _l, body in utypes:
            if body and body[0][0] <= line <= body[-1][0]:
                return True
        return False

    def check_class_body(self, r, name, kind, body):
        prev_uprop = False
        pending_uprop_line = None
        depth = 0
        big_plain = None     # the first plain member that holds project state by value: (line, declaration)
        for ln, t in body:
            s = t.strip()
            d0 = depth
            depth += t.count("{") - t.count("}")
            if d0 != 1:      # only direct members (depth 1 inside the class braces)
                continue
            if s.startswith("UPROPERTY"):
                if big_plain is not None:
                    # PC round M (2026-11-29): C4309 in SunturnDirector.gen.cpp. UHT keeps a property's offset in
                    # 16 bits; the probe's plain state before four UPROPERTY containers grew past 65535 bytes.
                    # The mock compile cannot see generated code, so the order itself is the rule.
                    self.err("uht-offset", "%s:%d" % (r, ln), "UPROPERTY() after the plain member '%s' (line %d): a reflected "
                             "property's offset must fit in 16 bits and project state held by value before it can push it "
                             "past 65535; declare every UPROPERTY before the plain C++ state" % (big_plain[1][:60], big_plain[0]))
                prev_uprop = True
                pending_uprop_line = ln
                continue
            if not s or s.startswith(("public:", "protected:", "private:", "GENERATED_BODY", "UFUNCTION")):
                continue
            is_member = s.endswith(";") and "(" not in s.split("=")[0] and not s.startswith(("using", "friend", "typedef", "static_assert", "enum", "struct", "class"))
            if re.search(r"\[[^\]]*\]\s*(=\s*)?\{", s):
                self.err("uht-syntax", "%s:%d" % (r, ln), "brace-initialised array inside a %s body (UHT): initialise it in the constructor" % kind)
            if prev_uprop:
                prev_uprop = False
                if not is_member:
                    self.err("uproperty-type", "%s:%d" % (r, pending_uprop_line), "UPROPERTY() not followed by a member declaration")
                    continue
                self.check_uprop_type(r, ln, s)
                continue
            if is_member:
                decl = s.split("=")[0].rstrip(";").strip()
                if big_plain is None and not decl.startswith("static") and \
                        re.match(r"^(const\s+)?(FSunturn\w+|st::\w+|stdemo::\w+|std::\w+)\b[^*&]*$", decl):
                    big_plain = (ln, decl)
                if re.search(r"\bTObjectPtr\s*<", decl) or re.match(r"^(const\s+)?[UA][A-Z]\w*\s*\*", decl) or \
                        re.search(r"<\s*[UA][A-Z]\w*\s*\*", decl):
                    if not decl.startswith("static"):
                        self.err("gc-safety", "%s:%d" % (r, ln), "UObject pointer member without UPROPERTY(): %s" % decl)

    def check_uprop_type(self, r, ln, s):
        decl = s.split("=")[0].rstrip(";").strip()
        m = re.match(r"^(.*?)([A-Za-z_]\w*)\s*(\[[^\]]*\])?$", decl)
        typ = m.group(1).strip() if m else decl
        where = "%s:%d" % (r, ln)
        if "std::" in typ or typ.startswith(("std", "::std")):
            self.err("uproperty-type", where, "UPROPERTY on a std type: %s" % typ)
            return
        names = re.findall(r"[A-Za-z_]\w*", typ)
        for n in names:
            if n in ("const",):
                continue
            if n in UHT_SCALARS or n in UHT_TEMPLATES:
                continue
            if re.match(r"^[UAFE][A-Z]\w*$", n):
                continue
            self.err("uproperty-type", where, "type '%s' is not a type UHT supports (%s)" % (n, typ))
        # nested containers: a container inside the template arguments of a container
        inner = re.findall(r"\b(TArray|TMap|TSet)\s*<", typ)
        if len(inner) > 1:
            self.err("uproperty-type", where, "nested containers are not supported by UHT: %s" % typ)
        if re.search(r"\b(unsigned|long|short|char|int)\b", typ):
            self.err("uproperty-type", where, "use Unreal sized types (int32, uint8 ...) in UPROPERTY: %s" % typ)

    # ------------------------------------------------------------------------------------------
    def includes_of(self, path):
        text = self.strip_comments(self.read(path).decode("utf-8", "replace"))
        return [(i, m.group(1)) for i, l in enumerate(text.split("\n"), 1)
                for m in [re.match(r'^\s*#\s*include\s+([<"][^>"]+[>"])', l)] if m]

    def check_cpp_and_modules(self):
        inc_module = dict(EXTRA_INCLUDE_MODULES)
        for c in self.facts["classes"]:
            if c.get("side") != "cpp":
                continue
            inc = (c.get("include") or "").split(" ")[0]
            if inc.endswith(".h"):
                inc_module.setdefault(inc, c.get("module"))
        build = os.path.join(self.src, "Sunturn.Build.cs")
        btxt = self.strip_comments(self.read(build).decode("utf-8", "replace"), strings=False) if os.path.exists(build) else ""
        deps = set()
        for m in re.finditer(r"(Public|Private)DependencyModuleNames\.Add(?:Range)?\s*\(([^;]*)\)\s*;", btxt, re.S):
            deps.update(re.findall(r'"(\w+)"', m.group(2)))
        if not os.path.exists(build):
            self.err("build-modules", "Sunturn.Build.cs", "missing")
        used_modules = {}
        unguarded_modules = set()
        for p in self.files(".h") + self.files(".cpp"):
            r = self.rel(p)
            guarded = self.has_include_guarded_lines(p)
            for i, inc in self.includes_of(p):
                name = inc[1:-1]
                where = "%s:%d" % (r, i)
                if inc.startswith("<"):
                    if name not in ("cmath", "cstddef", "cstdint", "cstring", "cstdlib", "algorithm", "limits", "string_view",
                                    "utility", "type_traits"):
                        self.warn("build-modules", where, "system header <%s> (only portable C/C++ headers are expected)" % name)
                    continue
                if name.startswith("_stub/"):
                    self.err("stub-internal", where, "includes a mock-compile helper %s" % name)
                    continue
                if os.path.basename(name) in ("Engine.h", "EngineMinimal.h", "UnrealEd.h") and "/" not in name:
                    self.err("monolithic", where, "monolithic include %s" % name)
                    continue
                if name.endswith(".generated.h") or name.startswith(("Shell/", "Core/")):
                    continue
                mod = inc_module.get(name)
                if mod is None:
                    self.err("build-modules", where, "engine header %s is not the include of any facts entry (unknown module)" % name)
                    continue
                used_modules.setdefault(mod, []).append(where)
                if i not in guarded:
                    unguarded_modules.add(mod)
        for mod, wheres in sorted(used_modules.items()):
            via = [m for m in REACHED_THROUGH.get(mod, ()) if m in deps]
            if mod in unguarded_modules:
                via = []   # an include outside a __has_include block: the module must be a dependency
            if mod not in deps and via:
                self.warn("build-modules", "Sunturn.Build.cs", "module %s (needed by %s) is not a dependency; reached "
                          "through the public dependencies of %s (UNVERIFIED, header-only use)" % (
                              mod, ", ".join(wheres[:3]), " / ".join(via)))
            elif mod not in deps:
                self.err("build-modules", "Sunturn.Build.cs", "module %s (needed by %s) is not a dependency" % (mod, ", ".join(wheres[:3])))
        for mod in sorted(deps - set(used_modules)):
            self.warn("build-modules", "Sunturn.Build.cs", "dependency module %s is listed but no shell include needs it" % mod)
        # own header first
        for p in self.files(".cpp"):
            base = os.path.basename(p)[:-4]
            incs = self.includes_of(p)
            if os.path.exists(os.path.join(self.shell, base + ".h")):
                if not incs or incs[0][1] != '"Shell/%s.h"' % base:
                    self.err("own-header-first", self.rel(p), 'first #include must be "Shell/%s.h"' % base)

    def check_result_includes(self):
        """Getter results whose type the getter's header only forward-declares (facts "result_include")."""
        rules = []
        for c in self.facts["classes"]:
            if c.get("side") != "cpp":
                continue
            for m in c["members"]:
                inc = m.get("result_include")
                if inc and m.get("confidence") != "UNSURE":
                    typ = re.match(r"^(?:virtual\s+|static\s+)?(?:const\s+)?(\w+)", m["cpp"]).group(1)
                    rules.append((c["name"], m["name"], typ, inc))
        for p in self.files(".h") + self.files(".cpp"):
            text = self.strip_comments(self.read(p).decode("utf-8", "replace"))
            included = {inc[1:-1] for _i, inc in self.includes_of(p)}
            for cname, mname, typ, inc in rules:
                if inc in included:
                    continue
                for mm in re.finditer(r"\b%s\s*\([^()]*\)\s*->" % re.escape(mname), text):
                    line = text.count("\n", 0, mm.start()) + 1
                    self.err("result-include", "%s:%d" % (self.rel(p), line),
                             "%s::%s() returns %s*, which its header only forward-declares: #include \"%s\" to use it "
                             "(C2027 'use of undefined type' in the real build)" % (cname, mname, typ, inc))
                    break

    def check_facts_evidence(self):
        """The facts' "compiled in PC round N, commit <hash>, Shell/<file>:<line>" lines against git history."""
        try:
            sys.path.insert(0, HERE)
            import check_evidence
        except ImportError:
            self.err("facts-evidence", "native/ue_stubs/check_evidence.py", "missing (it belongs next to uht_lint.py)")
            return
        errors, warns, summary = check_evidence.check(self.repo, self.facts)
        for where, msg in warns:
            self.warn("facts-evidence", "docs/ue_api_facts.json, %s" % where, msg)
        for where, msg in errors:
            self.err("facts-evidence", "docs/ue_api_facts.json, %s" % where, msg)
        self.notes.append(summary)

    def check_self_contained(self):
        if not self.compile_headers:
            return
        tmp = "/tmp/sunturn-stubs/selfcontained"
        os.makedirs(tmp, exist_ok=True)
        for h in self.files(".h"):
            base = os.path.basename(h)
            tu = os.path.join(tmp, base + ".cpp")
            with open(tu, "w") as fh:
                fh.write('#include "Shell/%s"\n' % base)
            cmd = ["clang++", "-std=c++20", "-fsyntax-only", "-fno-exceptions", "-fno-rtti",
                   "-I", os.path.join(HERE, "include"), "-I", os.path.join(HERE, "include", "uht"), "-I", self.src,
                   "-Werror", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Wshadow", "-Wundef", tu]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode != 0:
                first = [l for l in res.stderr.split("\n") if "error" in l][:2]
                self.err("self-contained", self.rel(h), "does not compile when included first: %s" % " | ".join(first))

    # ------------------------------------------------------------------------------------------
    def check_uproject(self):
        p = os.path.join(os.path.dirname(os.path.dirname(self.src)), "..", "Sunturn.uproject")
        p = os.path.normpath(os.path.join(self.repo, "Sunturn", "Sunturn.uproject"))
        try:
            with open(p, encoding="utf-8") as fh:
                d = json.load(fh)
        except Exception as e:  # noqa: BLE001 - report any parse problem
            self.err("uproject", self.rel(p), "not valid JSON: %s" % e)
            return
        mods = [m for m in d.get("Modules", []) if m.get("Name") == "Sunturn"]
        if not mods:
            self.err("uproject", self.rel(p), "module Sunturn is not listed in Modules")
        elif mods[0].get("Type") != "Runtime":
            self.err("uproject", self.rel(p), "module Sunturn is not Type Runtime")
        if d.get("FileVersion") != 3:
            self.err("uproject", self.rel(p), "FileVersion is not 3")

    def check_ini(self):
        cfg = os.path.join(self.repo, "Sunturn", "Config")
        table = {}
        for k in self.facts.get("ini_keys", []):
            line = k["line"]
            key = line.split("=", 1)[0].strip()
            table.setdefault((k["file"], k["section"]), {}).setdefault(key.lstrip("+-"), []).append(
                (line, k["confidence"], bool(k.get("engine_serialised"))))
        for f in sorted(os.listdir(cfg)) if os.path.isdir(cfg) else []:
            if not f.endswith(".ini"):
                continue
            p = os.path.join(cfg, f)
            r = self.rel(p)
            txt = self.read(p).decode("utf-8", "replace")
            cp = configparser.ConfigParser(strict=False, interpolation=None, comment_prefixes=(";", "#"),
                                           allow_no_value=True, delimiters=("=",))
            cp.optionxform = str
            try:
                cp.read_string(txt)
            except configparser.Error as e:
                self.err("ini", r, "does not parse: %s" % str(e).split("\n")[0])
                continue
            section = None
            for i, l in enumerate(txt.split("\n"), 1):
                s = l.strip()
                if not s or s.startswith((";", "#")):
                    continue
                m = re.match(r"^\[(.+)\]$", s)
                if m:
                    section = m.group(1)
                    continue
                if "=" not in s:
                    self.err("ini", "%s:%d" % (r, i), "not a key=value line: %s" % s)
                    continue
                key = s.split("=", 1)[0].strip()
                known = table.get((f, section), {})
                entries = known.get(key.lstrip("+-"))
                if not entries:
                    self.err("ini", "%s:%d" % (r, i), "key not in the facts ini table: [%s] %s" % (section, s))
                    continue
                exact = [e for e in entries if e[0] == s]
                if not exact and any(e[2] for e in entries):
                    # "engine_serialised": the editor itself wrote this key (values are the editor's).
                    continue
                if not exact:
                    self.warn("ini", "%s:%d" % (r, i), "value differs from the facts table: %s (facts: %s)"
                              % (s, " / ".join(e[0] for e in entries)))
                elif exact[0][1] == "UNSURE":
                    self.warn("ini", "%s:%d" % (r, i), "line is UNSURE in the facts: %s" % s)

    # ------------------------------------------------------------------------------------------
    @staticmethod
    def snake_to_cpp(n):
        parts = [p for p in n.split("_") if p]
        out = []
        for p in parts:
            if re.match(r"^k2$", p):
                out.append("K2_")
            else:
                out.append(p[:1].upper() + p[1:])
        return "".join(out).replace("K2_", "K2_")

    def load_names(self, refresh):
        if os.path.exists(NAMES_JSON) and not refresh:
            with open(NAMES_JSON, encoding="utf-8") as fh:
                return json.load(fh)
        os.makedirs(PAGE_CACHE, exist_ok=True)
        pages = sorted({p for chain in ENGINE_CHAINS.values() for p in chain})
        data = {"source": PY_URL % "<Name>", "note": "reflected property and method names (Python spelling) "
                "extracted by native/ue_stubs/uht_lint.py --refresh-names; cpp = CamelCase guess "
                "(bool properties also with a b prefix, K2_ methods also without it)", "classes": {}}
        for p in pages:
            path = os.path.join(PAGE_CACHE, p + ".html")
            if not os.path.exists(path) or os.path.getsize(path) < 1000:
                req = urllib.request.Request(PY_URL % p, headers={"User-Agent": "sunturn-lint"})
                with urllib.request.urlopen(req, timeout=60) as resp, open(path, "wb") as fh:
                    fh.write(resp.read())
            t = open(path, encoding="utf-8").read()
            ids = set(re.findall(r'id="unreal\.%s\.([a-z0-9_]+)"' % re.escape(p), t))
            props = {}
            for m in re.finditer(r'<span class="pre">([a-z0-9_]+)</span></code>\s*\(([^)]*)\)', t):
                props[m.group(1)] = html.unescape(m.group(2))
            names = sorted(ids | set(props))
            cpp = set()
            for n in names:
                c = self.snake_to_cpp(n)
                cpp.add(c)
                if props.get(n, "").strip() == "bool":
                    cpp.add("b" + c)
                if c.startswith("K2_"):
                    cpp.add(c[3:])
            data["classes"][p] = {"python": names, "cpp": sorted(cpp)}
        with open(NAMES_JSON, "w", encoding="utf-8") as fh:
            json.dump(data, fh, indent=1, sort_keys=True)
            fh.write("\n")
        return data

    def check_names(self, refresh):
        try:
            data = self.load_names(refresh)
        except Exception as e:  # noqa: BLE001
            self.err("name-collision", NAMES_JSON, "inherited names unavailable (offline and no cache?): %s" % e)
            return
        # facts C++ member names of the chain (exact spelling) as a second source
        facts_names = {}
        for c in self.facts["classes"]:
            if c.get("side") == "cpp":
                facts_names[c["name"]] = {m["name"] for m in c["members"] if m.get("kind") in ("property", "method", "static")}
        for h in self.files(".h"):
            for kind, name, cbase, line, body in self.parse_utypes(h):
                if kind != "UCLASS" or cbase not in ENGINE_CHAINS:
                    continue
                inherited = {}
                for page in ENGINE_CHAINS[cbase]:
                    for n in data["classes"].get(page, {}).get("cpp", []):
                        inherited.setdefault(n.lower(), "%s (Python %s)" % (n, page))
                for fcls in ("UObject", "AActor", cbase):
                    for n in facts_names.get(fcls, ()):
                        inherited.setdefault(n.lower(), "%s (facts %s)" % (n, fcls))
                # our members
                own_methods = set()
                depth = 0
                for ln, t in body:
                    d0 = depth
                    depth += t.count("{") - t.count("}")
                    if d0 != 1:
                        continue
                    s = t.strip()
                    mm = re.match(r"^(?:virtual\s+|static\s+)?[\w:<>,\s\*&]+?\b(\w+)\s*\(", s)
                    if mm:
                        own_methods.add(mm.group(1))
                        continue
                    mv = re.match(r"^(?:const\s+)?[\w:<>,\s\*&]+?\b(\w+)\s*(\[[^\]]*\])?\s*(=[^;]*)?;$", s)
                    if mv and not s.startswith(("using", "friend", "typedef", "return")):
                        self.flag_name(h, ln, mv.group(1), "member of %s" % name, inherited)
                cpp = h[:-2] + ".cpp"
                if os.path.exists(cpp):
                    self.check_cpp_names(cpp, name, inherited, own_methods)

    def flag_name(self, path, ln, ident, what, inherited):
        hit = inherited.get(ident.lower())
        if not hit:
            return
        exact = hit.split(" ")[0] == ident
        msg = "%s '%s' reuses inherited engine member %s" % (what, ident, hit)
        if exact:
            self.err("name-collision", "%s:%d" % (self.rel(path), ln), msg + " (C4458/C4456 or UHT shadowing error)")
        else:
            self.warn("name-collision", "%s:%d" % (self.rel(path), ln), msg + " (differs only in case: legal C++, confusing)")

    def check_cpp_names(self, cpp, cname, inherited, own_methods):
        text = self.strip_comments(self.read(cpp).decode("utf-8", "replace"))
        lines = text.split("\n")
        for m in re.finditer(r"\b%s::(\w+)\s*\(" % re.escape(cname), text):
            start = text.count("\n", 0, m.start()) + 1
            # params
            i = m.end()
            depth, j = 1, i
            while j < len(text) and depth:
                depth += {"(": 1, ")": -1}.get(text[j], 0)
                j += 1
            params = text[i:j - 1]
            k = j
            while k < len(text) and text[k] not in "{;":
                k += 1
            if k >= len(text) or text[k] != "{":
                continue
            for p in re.split(r",(?![^<]*>)", params):
                p = p.split("=")[0].strip()
                pm = re.search(r"(\w+)\s*(\[[^\]]*\])?$", p)
                if pm and p != pm.group(1):
                    self.flag_name(cpp, start, pm.group(1), "parameter of %s::%s" % (cname, m.group(1)), inherited)
            depth, e = 0, k
            while e < len(text):
                if text[e] == "{":
                    depth += 1
                elif text[e] == "}":
                    depth -= 1
                    if depth == 0:
                        break
                e += 1
            body_start_line = text.count("\n", 0, k) + 1
            for off, l in enumerate(text[k:e].split("\n")):
                for dm in re.finditer(r"(?:^|[;{(]|\bfor\s*\()\s*(?:const\s+|static\s+)*(?!return\b|else\b|delete\b|new\b|case\b|goto\b|using\b|throw\b)"
                                      r"([A-Za-z_][\w:]*(?:\s*<[^;()]*?>)?)(?:\s*[\*&]+\s*|\s+)([A-Za-z_]\w*)\s*(=|;|\(|\{|\[|:(?!:))", l):
                    typ, ident = dm.group(1), dm.group(2)
                    if typ in ("return", "else", "delete", "new", "case", "goto", "using", "throw", "co_return"):
                        continue
                    self.flag_name(cpp, body_start_line + off, ident, "local in %s::%s" % (cname, m.group(1)), inherited)

    # ------------------------------------------------------------------------------------------
    # ------------------------------------------------------------------------------------------
    SOUND_RE = re.compile(r'TEXT\("((?:sfx|tun|ui|amb|mus|loop|fol)_[a-z0-9_]+)"\)')
    TEXT_RE = re.compile(r'TEXT\("((?:\\.|[^"\\])*)"\)')
    # ruling 36: Turkish and English Latin (ASCII; c g i I o s u with their marks; a i u with a circumflex) and
    # the middle dot, the em dash, the ellipsis and the curly double quotes
    GLYPHS = set(range(0x20, 0x7F)) | {0xE7, 0xC7, 0x11F, 0x11E, 0x131, 0x130, 0xF6, 0xD6, 0x15F, 0x15E, 0xFC, 0xDC,
                                       0xE2, 0xC2, 0xEE, 0xCE, 0xFB, 0xDB, 0xB7, 0x2014, 0x2026, 0x201C, 0x201D}

    def check_sounds(self):
        path = os.path.join(self.repo, "Sunturn", "SourceAssets", "audio", "audio_manifest.json")
        try:
            with open(path, encoding="utf-8") as fh:
                manifest = json.load(fh)
        except (OSError, ValueError) as e:
            # never a silent pass (the repair after the integration's review, item 14: the gate's extract of a commit left
            # the catalogue out, this check passed with nothing checked and its self-test case was missed)
            self.err("retired-sound", self.rel(path),
                     "the audio catalogue could not be read (%s): the shell's sound ids cannot be checked against it (a "
                     "tree without Sunturn/SourceAssets/audio needs at least its audio_manifest.json)" % e)
            return
        if not isinstance(manifest, dict) or not isinstance(manifest.get("sounds"), list) or not manifest.get("sounds"):
            self.err("retired-sound", self.rel(path), "the audio catalogue has no \"sounds\" list: nothing to check the "
                     "shell's sound ids against")
            return
        active = {e.get("id") for e in manifest.get("sounds", []) if e.get("status") != "held"}
        for cpp in self.files(".cpp"):
            text = self.strip_comments(self.read(cpp).decode("utf-8", "replace"), strings=False)
            for n, line in enumerate(text.split("\n"), 1):
                for m in self.SOUND_RE.finditer(line):
                    sid = m.group(1)
                    if sid not in active and re.sub(r"_\d+$", "", sid) not in active:
                        self.err("retired-sound", "%s:%d" % (self.rel(cpp), n),
                                 "%s is not an active sound of the catalogue (retired or held; ruling 32)" % sid)

    def check_glyphs(self):
        for cpp in self.files(".cpp"):
            text = self.strip_comments(self.read(cpp).decode("utf-8", "replace"), strings=False)
            for n, line in enumerate(text.split("\n"), 1):
                for m in self.TEXT_RE.finditer(line):
                    for u in re.findall(r"\\u([0-9A-Fa-f]{4})", m.group(1)):
                        if int(u, 16) not in self.GLYPHS:
                            self.err("glyph", "%s:%d" % (self.rel(cpp), n),
                                     "U+%s is outside the owner's glyph rule (ruling 36: Turkish and English Latin and "
                                     "the middle dot, the em dash, the ellipsis, the curly double quotes)" % u.upper())

    # ------------------------------------------------------------------------------------------
    # comma-list and progress-order (the repair after the integration's review, findings 1 and 3)
    # ------------------------------------------------------------------------------------------
    FPARSE_VALUE_RE = re.compile(r"\bFParse::Value\s*\(")

    @staticmethod
    def call_args(text, start):
        """The top-level arguments of the call whose '(' ends just before `start`, and the index after its ')'."""
        args, depth, cur, i, quote = [], 1, [], start, False
        while i < len(text) and depth:
            c = text[i]
            if quote:
                cur.append(c)
                if c == "\\" and i + 1 < len(text):
                    cur.append(text[i + 1])
                    i += 1
                elif c == '"':
                    quote = False
            elif c == '"':
                quote = True
                cur.append(c)
            elif c in "([{":
                depth += 1
                cur.append(c)
            elif c in ")]}":
                depth -= 1
                if depth:
                    cur.append(c)
            elif c == "," and depth == 1:
                args.append("".join(cur).strip())
                cur = []
            else:
                cur.append(c)
            i += 1
        args.append("".join(cur).strip())
        return args, i

    @staticmethod
    def block_rest(text, start):
        """From `start` to the end of the block that holds it (the first '}' that closes a brace opened before)."""
        depth, i = 0, start
        while i < len(text):
            if text[i] == "{":
                depth += 1
            elif text[i] == "}":
                depth -= 1
                if depth < 0:
                    break
            i += 1
        return text[start:i]

    def check_comma_lists(self):
        for cpp in self.files(".cpp"):
            text = self.strip_comments(self.read(cpp).decode("utf-8", "replace"), strings=False)
            for m in self.FPARSE_VALUE_RE.finditer(text):
                args, end = self.call_args(text, m.end())
                if len(args) < 3 or not re.match(r"^[A-Za-z_]\w*$", args[2]):
                    continue
                if len(args) >= 4 and args[3] == "false":
                    continue   # the whole value, commas included
                # the value is split on commas later in the same block: a list that the default cuts at its first comma
                split = re.compile(r"\b%s\b(?:\s*\.\s*\w+\s*\(\s*\))*\s*\.\s*ParseIntoArray\s*\([^;]*TEXT\(\",\"\)"
                                   % re.escape(args[2]))
                if not split.search(self.block_rest(text, end)):
                    continue
                switch = re.search(r'TEXT\("([^"]*)"\)', args[1])
                self.err("comma-list", "%s:%d" % (self.rel(cpp), text.count("\n", 0, m.start()) + 1),
                         "-%s is a comma-separated list, but FParse::Value ends a value at its first comma unless its "
                         "fourth argument is false (Misc/Parse.h:71; PC round 9: -SunturnKf1Rayleigh=0.373,0.493,1.0 "
                         "arrived as 0.373): pass false" % (switch.group(1) if switch else args[1]))

    # (file, function, the call that must come first, the call it must come before, why)
    PROGRESS_ORDER = (
        ("SunturnDirector.cpp", "ASunturnDirector::BeginPlay", "Probe.SetReplayRequested(", "Probe.Load(",
         "the probe must know that a replay was asked for before its first load: a load can write the owner's progress "
         "file, and a replay run writes nothing (8.4)"),
        ("SunturnProbeDemo.cpp", "FSunturnProbe::LoadFeelLab", "LoadFeelGearOnce(", "RememberPlayedChapter(",
         "the gear must be read before the chapter played is remembered: that write keeps the gear only when it was "
         "read (a write without it erased the owner's gear)"),
    )

    def check_progress_order(self):
        for name, func, first, then, why in self.PROGRESS_ORDER:
            path = os.path.join(self.shell, name)
            if not os.path.exists(path):
                continue
            text = self.strip_comments(self.read(path).decode("utf-8", "replace"))
            head = re.search(r"\b%s\s*\([^;{]*\)\s*(?:const\s*)?\{" % re.escape(func), text)
            if head is None:
                self.err("progress-order", self.rel(path), "%s not found (%s)" % (func, why))
                continue
            body = self.block_rest(text, head.end())
            line0 = text.count("\n", 0, head.end()) + 1
            a = body.find(first)
            b = body.find(then)
            if a < 0:
                self.err("progress-order", "%s:%d" % (self.rel(path), line0),
                         "%s never calls %s...): %s" % (func, first, why))
            elif 0 <= b < a:
                self.err("progress-order", "%s:%d" % (self.rel(path), line0 + body.count("\n", 0, b)),
                         "%s calls %s...) before %s...): %s" % (func, then, first, why))

    def run(self, refresh):
        self.check_ascii()
        self.check_sounds()
        self.check_glyphs()
        self.check_comma_lists()
        self.check_progress_order()
        self.check_headers()
        self.check_cpp_and_modules()
        self.check_result_includes()
        self.check_self_contained()
        self.check_uproject()
        self.check_ini()
        self.check_names(refresh)
        self.check_facts_evidence()
        for w in self.warns:
            print(w)
        for e in self.errors:
            print(e)
        for n in self.notes:
            print(n)
        print("uht_lint: %d error(s), %d warning(s)" % (len(self.errors), len(self.warns)))
        return 1 if self.errors else 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=DEFAULT_REPO)
    ap.add_argument("--src", default=None)
    ap.add_argument("--refresh-names", action="store_true")
    ap.add_argument("--no-compile", action="store_true")
    a = ap.parse_args()
    src = a.src or os.path.join(a.repo, "Sunturn", "Source", "Sunturn")
    return Lint(a.repo, src, not a.no_compile).run(a.refresh_names)


if __name__ == "__main__":
    sys.exit(main())
