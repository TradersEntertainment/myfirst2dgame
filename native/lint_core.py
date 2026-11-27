#!/usr/bin/env python3
"""lint_core.py - mechanical enforcement of TECH_SPEC 4.1 on the portable core.

Usage:
    python3 lint_core.py [CORE_DIR ...]     lint every .h/.cpp (default: the core directory)
    python3 lint_core.py --self-test        prove every rule fires on a known-bad snippet
    python3 lint_core.py --rules            list rule ids

Suppression (use sparingly, always with a reason of at least 8 characters):
    some_code();  // lint-allow(rule-id): why this is safe on MSVC/Unreal
or the same comment alone on the line directly above. Several ids: lint-allow(a,b): reason.

Rules (ids):
  banned-ident   identifiers that collide with Windows/Unreal macros or are banned by the spec
  all-caps       ALL_CAPS identifiers (2+ chars) - Windows/Unreal define hundreds of macros
  preprocessor   any directive other than #include and #pragma once (no macros, no #if)
  exceptions     try / catch / throw / typeid / dynamic_cast / std::any / std::variant
  locale         locale-dependent or nondeterministic C/C++ functions (strtod, printf, isalpha, rand...)
  header         includes outside the allowed std list, non-core includes, path includes
  iwyu           a std:: symbol used without directly including its header in the same file
  unknown-std    a std:: symbol missing from the lint table (add it to STD_SYMBOLS)
  bare-std       size_t / uint32_t / ... used without std:: (MSVC does not guarantee them)
  long           the 'long' type (use std::int64_t), wchar_t, char8_t
  u8-literal     u8"..." literals (change type under C++20)
  global-init    file-scope objects that need dynamic initialisation (std::string, std::vector ...)
  using-std      'using namespace std'
  pragma-once    headers must start with #pragma once
  whitespace     tabs, trailing spaces, missing final newline, CR line endings
"""
from __future__ import annotations

import os
import re
import sys

RULES = [
    "banned-ident", "all-caps", "preprocessor", "exceptions", "locale", "header", "iwyu",
    "unknown-std", "bare-std", "long", "u8-literal", "global-init", "using-std", "pragma-once",
    "whitespace", "adl-std", "assign-in-cond", "unsigned-neg",
]

# std algorithms and <cmath> functions that must be called qualified: an unqualified call finds
# them only by ADL through libstdc++'s transitive includes, which MSVC's STL does not provide
# (and the iwyu rule only sees std::-qualified tokens). Review finding, 2026-11-27. Generic names
# the core defines itself (st::rotate, ...) are deliberately not listed.
ADL_STD_CALLS = {
    "sort", "stable_sort", "partial_sort", "nth_element", "lower_bound", "upper_bound", "equal_range",
    "binary_search", "accumulate", "iota", "min_element",
    "max_element", "minmax_element", "any_of", "all_of", "none_of", "find_if", "find_if_not", "count_if",
    "remove_if", "replace_if", "for_each", "copy_if", "fill_n",
    "sqrt", "sqrtf", "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "pow", "exp", "log", "log2",
    "log10", "floor", "ceil", "fabs", "fmod", "round", "trunc", "hypot", "isnan", "isfinite", "isinf",
    "lround", "copysign", "cbrt",
}
ADL_DECL_BEFORE = re.compile(r"(\b(float|double|int|bool|void|auto|inline|constexpr|static|char|unsigned)|[\w>]\s*[*&]?)\s+$")
# if ((x = y)) / while ((x = y)): MSVC C4706 under /W4 (gcc and clang accept the extra parentheses)
ASSIGN_IN_COND = re.compile(r"\b(if|while)\s*\(\s*\(([^()]*)\)\s*\)")
# unary minus on an unsigned operand: MSVC C4146 (an error under /sdl)
UNSIGNED_NEG = re.compile(r"(^|[=(,?:!&|<>+*/%\[{]|\breturn)\s*-\s*(static_cast\s*<\s*(std::)?(uint(8|16|32|64)_t|size_t|unsigned)\b|[0-9][0-9a-fA-FxX]*[uU]+[lL]*\b)")

# Identifiers banned anywhere (TECH_SPEC 4.1 list + common Windows lowercase/CamelCase macros).
BANNED_IDENTS = {
    # TECH_SPEC 4.1
    "check", "verify", "ensure", "near", "far", "small", "min", "max", "interface", "PI", "TEXT",
    "IN", "OUT", "ERROR", "DELETE", "TRUE", "FALSE", "NULL", "BOOL", "unix", "linux",
    # rpcndr.h / windef.h lowercase macros
    "hyper", "cdecl", "pascal", "FAR", "NEAR", "CONST", "VOID",
    # Windows A/W function macros that would rename CamelCase types or enumerators
    "DrawText", "LoadImage", "PlaySound", "GetObject", "CreateFont", "GetMessage", "SendMessage",
    "PostMessage", "CreateWindow", "DeleteFile", "CopyFile", "MoveFile", "GetCurrentTime", "Yield",
    "CreateDirectory", "RemoveDirectory", "GetClassName", "FindText", "GetUserName", "GetCommandLine",
    "OpenFile", "CreateEvent", "CreateMutex", "CreateFile", "GetFileAttributes", "LoadString",
    "GetTempPath", "ReportEvent", "SetPort", "GetProp", "SetProp", "RemoveProp", "EnumFonts",
    "DrawState", "MessageBox", "LoadIcon", "LoadCursor", "LoadBitmap", "GetTextMetrics",
    "UpdateResource", "CreateMetaFile", "StartDoc", "GetObjectType",
    # deprecated / dangerous
    "assert", "offsetof", "alloca", "goto",
}

EXCEPTION_TOKENS = {"try", "catch", "throw", "typeid", "dynamic_cast"}
EXCEPTION_QUALIFIED = {"any", "any_cast", "variant", "bad_variant_access", "exception", "runtime_error",
                       "logic_error", "bad_alloc", "type_info", "visit"}

LOCALE_FUNCS = {
    "strtod", "strtof", "strtold", "atof", "atoi", "atol", "atoll", "strtol", "strtoul", "strtoll",
    "strtoull", "stod", "stof", "stold", "stoi", "stol", "stoul", "stoll", "stoull", "to_string",
    "to_wstring", "sscanf", "scanf", "fscanf", "printf", "fprintf", "sprintf", "snprintf", "vsnprintf",
    "vsprintf", "vprintf", "vfprintf", "puts", "fputs", "tolower", "toupper", "isalpha", "isdigit",
    "isspace", "isalnum", "isupper", "islower", "isxdigit", "ispunct", "isprint", "iscntrl", "isgraph",
    "isblank", "setlocale", "localeconv", "strftime", "strcoll", "strxfrm", "mbstowcs", "wcstombs",
    "stringstream", "istringstream", "ostringstream", "locale", "srand", "rand", "random_device",
    "mt19937", "getenv", "system", "fopen", "freopen", "cout", "cerr", "cin", "endl", "from_chars",
    "to_chars",
}
# only flagged when called (followed by '('), they are also common field names
LOCALE_CALL_ONLY = {"time", "clock"}

ALLOWED_STD_HEADERS = {
    "algorithm", "array", "cmath", "cstddef", "cstdint", "cstring", "cstdlib", "functional",
    "initializer_list", "limits", "memory", "string", "string_view", "utility", "vector", "optional",
    "type_traits", "numeric", "iterator", "tuple", "map", "unordered_map", "set", "cfloat", "climits",
    "new",
}

# std symbol -> acceptable headers (any one of them must be included directly).
STD_SYMBOLS: dict[str, tuple[str, ...]] = {}


def _table(headers, names):
    for n in names.split():
        STD_SYMBOLS[n] = tuple(headers.split())


_table("string", "string basic_string char_traits getline stoi")
_table("string_view", "string_view basic_string_view")
_table("vector", "vector")
_table("array", "array")
_table("utility", "pair make_pair move forward exchange declval index_sequence make_index_sequence as_const piecewise_construct in_place integer_sequence")
_table("utility algorithm", "swap")
_table("memory", "unique_ptr make_unique shared_ptr make_shared weak_ptr addressof allocator default_delete")
_table("functional", "function hash equal_to less greater reference_wrapper ref cref invoke")
_table("initializer_list", "initializer_list")
_table("cstdint", "int8_t int16_t int32_t int64_t uint8_t uint16_t uint32_t uint64_t intptr_t uintptr_t intmax_t uintmax_t int_least8_t int_least16_t int_least32_t int_least64_t uint_least8_t uint_least16_t uint_least32_t uint_least64_t int_fast8_t int_fast16_t int_fast32_t int_fast64_t uint_fast8_t uint_fast16_t uint_fast32_t uint_fast64_t")
_table("cstddef cstring cstdlib", "size_t")
_table("cstddef", "ptrdiff_t nullptr_t byte max_align_t")
_table("cstring", "memcpy memset memmove memcmp memchr strlen strcmp strncmp strchr strrchr strstr strcpy strncpy strcat")
_table("cmath", "sqrt sin cos tan asin acos atan atan2 pow exp exp2 log log10 log2 floor ceil round fmod fabs isfinite isnan isinf hypot trunc copysign lround nearbyint cbrt modf frexp ldexp fmin fmax signbit sinh cosh tanh expm1 log1p remainder")
_table("cmath cstdlib", "abs")
_table("cstdlib", "exit abort malloc free calloc realloc div qsort bsearch")
_table("algorithm", "sort stable_sort lower_bound upper_bound equal_range binary_search find find_if find_if_not fill fill_n copy copy_n copy_if reverse min_element max_element minmax_element unique remove remove_if count count_if any_of all_of none_of equal rotate clamp partition nth_element transform for_each replace replace_if mismatch search includes merge heapsort push_heap pop_heap make_heap sort_heap lexicographical_compare is_sorted generate")
_table("limits", "numeric_limits")
_table("optional", "optional nullopt nullopt_t make_optional")
_table("tuple", "tuple tie make_tuple tuple_size tuple_element get apply forward_as_tuple")
_table("numeric", "accumulate iota inner_product partial_sum gcd lcm reduce")
_table("map", "map multimap")
_table("unordered_map", "unordered_map unordered_multimap")
_table("set", "set multiset")
_table("type_traits", "is_same is_same_v enable_if enable_if_t decay decay_t remove_reference remove_reference_t is_integral is_integral_v is_floating_point is_floating_point_v conditional conditional_t is_enum underlying_type underlying_type_t integral_constant true_type false_type is_trivially_copyable is_pointer remove_cv remove_cv_t is_signed is_unsigned make_unsigned make_signed is_void")
_table("iterator", "begin end cbegin cend rbegin rend distance advance next prev back_inserter iterator_traits reverse_iterator size data empty ssize")
_table("new", "nothrow launder")

BARE_STD = {"size_t", "ptrdiff_t", "int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t",
            "uint32_t", "uint64_t", "intptr_t", "uintptr_t", "nullptr_t"}

GLOBAL_INIT_TYPES = re.compile(r"\b(?:std::(?:string|vector|map|unordered_map|set|function|shared_ptr|unique_ptr|optional|basic_string|array\s*<[^;]*std::string))\b")

SUPPRESS_RE = re.compile(r"//\s*lint-allow\(([a-z0-9,\- ]+)\)\s*:\s*(.*)$")
IDENT_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]')
DIRECTIVE_RE = re.compile(r"^\s*#\s*([a-z_]+)(.*)$")


class Finding:
    def __init__(self, path, line, col, rule, msg):
        self.path, self.line, self.col, self.rule, self.msg = path, line, col, rule, msg

    def __str__(self):
        return f"{self.path}:{self.line}:{self.col}: [{self.rule}] {self.msg}"


def strip_code(text: str):
    """Returns (code, comments): code has comments and string/char literal *contents* blanked
    (newlines kept so positions stay valid); comments maps line -> comment text."""
    out = []
    comments: dict[int, str] = {}
    i, n, line = 0, len(text), 1
    while i < n:
        c = text[i]
        if c == "\n":
            out.append(c)
            line += 1
            i += 1
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            comments[line] = comments.get(line, "") + text[i:j]
            out.append(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            seg = text[i:j]
            for k, part in enumerate(seg.split("\n")):
                comments[line + k] = comments.get(line + k, "") + part
            out.append("".join(ch if ch == "\n" else " " for ch in seg))
            line += seg.count("\n")
            i = j
        elif c == "R" and text.startswith('R"', i) and (i == 0 or not (text[i - 1].isalnum() or text[i - 1] == "_") or text[i - 2:i] == "u8"):
            m = re.match(r'R"([^(\s]*)\(', text[i:])
            if not m:
                out.append(c)
                i += 1
                continue
            end = text.find(")" + m.group(1) + '"', i)
            end = n if end < 0 else end + len(m.group(1)) + 2
            seg = text[i:end]
            out.append('R"' + "".join(ch if ch == "\n" else " " for ch in seg[2:-1]) + '"')
            line += seg.count("\n")
            i = end
        elif c == '"' or (c == "'" and not (i > 0 and text[i - 1].isalnum() and text[i - 1] not in "uUL")):
            # string or char literal (a ' after a digit is a digit separator - not used here)
            q = c
            j = i + 1
            while j < n and text[j] != q and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            out.append(q + " " * max(0, j - i - 2) + q)
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out), comments


def suppressed(rule: str, line: int, comments: dict[int, str], findings_bad: list, path: str) -> bool:
    for ln in (line, line - 1):
        com = comments.get(ln)
        if not com:
            continue
        m = SUPPRESS_RE.search(com)
        if not m:
            continue
        rules = [r.strip() for r in m.group(1).split(",")]
        if rule in rules:
            if len(m.group(2).strip()) < 8:
                findings_bad.append(Finding(path, ln, 1, "suppression", "lint-allow needs a reason (8+ chars)"))
                return False
            return True
    return False


def lint_text(path: str, text: str, is_header: bool) -> list[Finding]:
    found: list[Finding] = []
    extra: list[Finding] = []

    def add(line, col, rule, msg):
        found.append(Finding(path, line, col, rule, msg))

    # ---- whitespace on raw text
    if "\r" in text:
        add(1, 1, "whitespace", "CR characters (use LF line endings)")
    if text and not text.endswith("\n"):
        add(text.count("\n") + 1, 1, "whitespace", "file must end with a newline")
    for ln, raw in enumerate(text.split("\n"), 1):
        if "\t" in raw:
            add(ln, raw.index("\t") + 1, "whitespace", "tab character")
        if raw.rstrip(" ") != raw:
            add(ln, len(raw.rstrip(" ")) + 1, "whitespace", "trailing spaces")
    # ---- u8 literals (before stripping)
    for m in re.finditer(r'(?<![A-Za-z0-9_])u8(R?)"', text):
        ln = text.count("\n", 0, m.start()) + 1
        add(ln, m.start() - text.rfind("\n", 0, m.start()), "u8-literal", "u8 string literals change type in C++20")

    code, comments = strip_code(text)
    lines = code.split("\n")

    # ---- preprocessor and includes
    includes: set[str] = set()
    first_code_line = None
    for ln, l in enumerate(lines, 1):
        s = l.strip()
        if not s:
            continue
        if first_code_line is None:
            first_code_line = (ln, s)
        m = DIRECTIVE_RE.match(l)
        if not m:
            continue
        d, rest = m.group(1), m.group(2).strip()
        if d == "include":
            im = INCLUDE_RE.match(l)
            raw_inc = INCLUDE_RE.match(text.split("\n")[ln - 1])
            if not raw_inc:
                add(ln, 1, "header", "malformed #include")
                continue
            kind, name = raw_inc.group(1), raw_inc.group(2)
            if kind == "<":
                if name not in ALLOWED_STD_HEADERS:
                    add(ln, 1, "header", f"<{name}> is not on the allowed std header list")
                includes.add(name)
            else:
                if "/" in name or "\\" in name or not re.fullmatch(r"st_[a-z0-9_]+\.h", name):
                    add(ln, 1, "header", f'"{name}": core files include only "st_*.h" from the same directory')
                elif not os.path.exists(os.path.join(os.path.dirname(path) or ".", name)):
                    add(ln, 1, "header", f'"{name}" does not exist in the core directory')
            del im
        elif d == "pragma" and rest == "once":
            continue
        else:
            if d in ("if", "elif") and re.search(r"\b[A-Za-z_][A-Za-z0-9_]*\b", rest):
                add(ln, 1, "preprocessor", f"#{d} on a macro that may be undefined (-Wundef); no conditional compilation in the core")
            else:
                add(ln, 1, "preprocessor", f"#{d} is not allowed in the core (only #include and #pragma once)")
    if is_header and (first_code_line is None or first_code_line[1] != "#pragma once"):
        add(first_code_line[0] if first_code_line else 1, 1, "pragma-once", "header must start with #pragma once")

    # ---- token checks
    for ln, l in enumerate(lines, 1):
        if DIRECTIVE_RE.match(l):
            continue
        for m in IDENT_RE.finditer(l):
            tok = m.group(0)
            col = m.start() + 1
            before = l[:m.start()]
            after = l[m.end():]
            qualified_std = before.rstrip().endswith("std::")
            if before.endswith("::") and not qualified_std and tok in ("min", "max"):
                pass  # still banned below (std::numeric_limits<...>::max breaks with windows.h)
            if tok in BANNED_IDENTS:
                add(ln, col, "banned-ident", f"'{tok}' is banned (Windows/Unreal macro clash or spec rule)"
                    + (" - use st::min_of / st::max_of" if tok in ("min", "max") else ""))
                continue
            if tok in EXCEPTION_TOKENS:
                add(ln, col, "exceptions", f"'{tok}' is banned (no exceptions, no RTTI)")
                continue
            if qualified_std and tok in EXCEPTION_QUALIFIED:
                add(ln, col, "exceptions", f"std::{tok} is banned (exceptions / RTTI)")
                continue
            if tok in LOCALE_FUNCS:
                add(ln, col, "locale", f"'{tok}' is locale-dependent, nondeterministic or does I/O; use st_str.h / platform callbacks")
                continue
            if tok in LOCALE_CALL_ONLY and re.match(r"\s*\(", after) and (qualified_std or not before.rstrip().endswith((".", "->", "::"))):
                if not re.search(r"(float|double|int|bool|auto|void|std::\w+)\s*$", before) and not before.rstrip().endswith("."):
                    add(ln, col, "locale", f"'{tok}()' is nondeterministic")
                    continue
            if tok in ("long", "wchar_t", "char8_t"):
                add(ln, col, "long", f"'{tok}' is banned (use std::int64_t / UTF-8 std::string)")
                continue
            if tok in BARE_STD and not qualified_std:
                add(ln, col, "bare-std", f"use std::{tok} (MSVC does not guarantee the global name)")
                continue
            if len(tok) >= 2 and re.fullmatch(r"[A-Z][A-Z0-9_]*", tok) and re.search(r"[A-Z].*[A-Z]|[A-Z]_|_", tok) and tok.upper() == tok:
                add(ln, col, "all-caps", f"ALL_CAPS identifier '{tok}' (macro clash risk)")
                continue
            if qualified_std:
                hdrs = STD_SYMBOLS.get(tok)
                if hdrs is None:
                    if tok not in EXCEPTION_QUALIFIED and tok not in LOCALE_FUNCS:
                        add(ln, col, "unknown-std", f"std::{tok} is not in the lint table; add it to STD_SYMBOLS with its header")
                elif not any(h in includes for h in hdrs):
                    add(ln, col, "iwyu", f"std::{tok} needs a direct #include <{hdrs[0]}>"
                        + (f" (or {', '.join('<'+h+'>' for h in hdrs[1:])})" if len(hdrs) > 1 else ""))
        if re.search(r"\busing\s+namespace\s+std\b", l):
            add(ln, 1, "using-std", "'using namespace std' is banned")
        # ---- unqualified std algorithm / cmath calls (ADL), C4706, C4146
        for m in re.finditer(r"(?<![\w.:>])([a-z_][a-z0-9_]*)\s*\(", l):
            name = m.group(1)
            if name not in ADL_STD_CALLS:
                continue
            before = l[:m.start(1)]
            keyword_before = re.search(r"\b(return|case|else|do|co_return)\s*$", before)
            if before.rstrip().endswith(("->", ".", "::")) or (ADL_DECL_BEFORE.search(before) and not keyword_before):
                continue
            add(ln, m.start(1) + 1, "adl-std", f"unqualified call '{name}(': write std::{name} (MSVC does not find it by ADL)")
        for m in ASSIGN_IN_COND.finditer(l):
            if re.search(r"(?<![=!<>])=(?!=)", m.group(2)):
                add(ln, m.start() + 1, "assign-in-cond", f"assignment inside {m.group(1)} ((...)): MSVC C4706; assign first, then test")
        for m in UNSIGNED_NEG.finditer(l):
            add(ln, m.start(2) + 1, "unsigned-neg", "unary minus on an unsigned value: MSVC C4146; write 0u - x or use a signed type")

    # ---- file-scope dynamic initialisation
    depth_kinds: list[str] = []  # 'ns' or 'other'
    pending = ""
    for ln, l in enumerate(lines, 1):
        at_ns_scope = all(k == "ns" for k in depth_kinds)
        stripped = l.strip()
        if at_ns_scope and stripped and not DIRECTIVE_RE.match(l):
            if GLOBAL_INIT_TYPES.search(stripped) and not stripped.startswith(("using ", "typedef ", "struct ", "class ", "enum ", "template", "//")) \
               and "constexpr" not in stripped and "(" not in stripped.split("=")[0] and re.search(r"[A-Za-z_]\w*\s*(=|;|\{|\[)", stripped) \
               and not stripped.endswith(","):
                if not re.match(r"^(extern\s+)?[\w:<>,\s*&]+\s+[\w:]+\s*\(.*", stripped):
                    add(ln, 1, "global-init", "file-scope object with dynamic initialisation (no global constructors)")
        for ch in l:
            if ch == "{":
                depth_kinds.append("ns" if re.search(r"\bnamespace\b[^;{}]*$", pending) else "other")
                pending = ""
            elif ch == "}":
                if depth_kinds:
                    depth_kinds.pop()
                pending = ""
            elif ch == ";":
                pending = ""
            else:
                pending += ch
        pending += " "

    result = []
    for f in found:
        if not suppressed(f.rule, f.line, comments, extra, path):
            result.append(f)
    return result + extra


def lint_paths(paths: list[str]) -> list[Finding]:
    files = []
    for p in paths:
        if os.path.isdir(p):
            for name in sorted(os.listdir(p)):
                if name.endswith((".h", ".cpp")):
                    files.append(os.path.join(p, name))
        else:
            files.append(p)
    out = []
    for f in files:
        with open(f, "r", encoding="utf-8", newline="") as fh:
            text = fh.read()
        out.extend(lint_text(f, text, f.endswith(".h")))
    return out


# ---------------------------------------------------------------- self test

SELF_TESTS = [
    # (rule expected, snippet). Each snippet is a whole .cpp file in a temp core dir.
    ("banned-ident", "int f(int a, int b) { return min(a, b); }\n"),
    ("banned-ident", "#include <algorithm>\nint f(int a, int b) { return std::max(a, b); }\n"),
    ("banned-ident", "float near = 1.0f;\n"),
    ("banned-ident", "struct S { int small; };\n"),
    ("banned-ident", "void check();\n"),
    ("banned-ident", "struct DrawText {};\n"),
    ("banned-ident", "#include <limits>\nfloat x = std::numeric_limits<float>::max();\n"),
    ("all-caps", "enum class E { RED, Green };\n"),
    ("all-caps", "constexpr int MAX_COUNT = 3;\n"),
    ("preprocessor", "#define X 1\n"),
    ("preprocessor", "#ifdef _WIN32\n#endif\n"),
    ("preprocessor", "#if SOME_FLAG\n#endif\n"),
    ("preprocessor", "#pragma warning(disable: 4100)\n"),
    ("exceptions", "void f() { try { } catch (...) { } }\n"),
    ("exceptions", "void f() { throw 1; }\n"),
    ("exceptions", "struct B { virtual ~B(); }; struct D : B {}; D* f(B* b) { return dynamic_cast<D*>(b); }\n"),
    ("exceptions", "#include <typeinfo>\nconst char* f() { return typeid(int).name(); }\n"),
    ("exceptions", "#include <any>\nstd::any a;\n"),
    ("locale", "#include <cstdlib>\ndouble f(const char* s) { return strtod(s, nullptr); }\n"),
    ("locale", "#include <string>\nstd::string f(float x) { return std::to_string(x); }\n"),
    ("locale", "bool f(char c) { return isalpha(c); }\n"),
    ("locale", "int f() { return rand(); }\n"),
    ("locale", "void f() { printf(\"%f\", 1.0); }\n"),
    ("header", "#include <iostream>\n"),
    ("header", "#include <regex>\n"),
    ("header", "#include <locale>\n"),
    ("header", "#include \"CoreMinimal.h\"\n"),
    ("header", "#include \"../Shell/thing.h\"\n"),
    ("iwyu", "std::string s;\n"),
    ("iwyu", "#include <vector>\nstd::vector<std::uint32_t> v;\n"),
    ("iwyu", "float f(float x) { return std::sqrt(x); }\n"),
    ("unknown-std", "#include <vector>\nint f() { return std::mystery_thing(); }\n"),
    ("bare-std", "#include <cstddef>\nsize_t n = 0;\n"),
    ("long", "long x = 0;\n"),
    ("long", "wchar_t c = 0;\n"),
    ("u8-literal", "const char* s = u8\"x\";\n"),
    ("global-init", "#include <string>\nnamespace st {\nstd::string g_name = \"x\";\n}\n"),
    ("global-init", "#include <vector>\nstatic std::vector<int> table;\n"),
    ("using-std", "using namespace std;\n"),
    ("whitespace", "int a;\t\n"),
    ("whitespace", "int a; \n"),
    ("whitespace", "int a;"),
    ("adl-std", "#include <algorithm>\n#include <vector>\nvoid f(std::vector<int>& v) { sort(v.begin(), v.end()); }\n"),
    ("adl-std", "#include <cmath>\nfloat f(float x) { return floor(x); }\n"),
    ("assign-in-cond", "int f(int y) { int x = 0; if ((x = y)) return 1; return x; }\n"),
    ("assign-in-cond", "int f(int y) { int x = 0; while ((x = y - 1)) y = x; return y; }\n"),
    ("unsigned-neg", "#include <cstdint>\nstd::uint32_t f(std::int32_t u) { std::uint32_t w = -static_cast<std::uint32_t>(u); return w; }\n"),
    ("unsigned-neg", "unsigned f() { return -1u; }\n"),
]

SELF_CLEAN = [
    # must produce no findings
    "#include <cstdint>\n#include <string>\nnamespace st {\nstd::int32_t f(const std::string& s) { return static_cast<std::int32_t>(s.size()); }\n}  // namespace st\n",
    "// min max check near TEXT in a comment are fine\nconst char* s = \"min(max) check printf %f\";\n",
    "#include <cstdint>\nstruct A { float time = 0.0f; };\nfloat g(A a) { return a.time; }\n",
    "int f(int x) { return x; }  // lint-allow(banned-ident): demonstration of suppression syntax\n",
    "namespace st {\nconstexpr float pi_f = 3.14f;\nconst char* const names[] = {\"a\", \"b\"};\n}  // namespace st\n",
    "#include <algorithm>\n#include <cmath>\n#include <vector>\nstruct C { void sort(); float floor(float x) const; };\n"
    "float g(C& c, std::vector<int>& v, float x) { c.sort(); std::sort(v.begin(), v.end()); return c.floor(x) + std::floor(x); }\n",
    "int f(int x, int y) { if ((x == y)) return 1; if ((x <= y)) return 2; return x - 1 - y; }\n",
    "#include <cstdint>\nstd::int32_t f(std::int32_t a, std::uint32_t b) { return a - static_cast<std::int32_t>(b - 1u) + -static_cast<std::int32_t>(b); }\n",
]


def self_test() -> int:
    import tempfile
    failures = 0
    with tempfile.TemporaryDirectory() as d:
        for i, (rule, snippet) in enumerate(SELF_TESTS):
            p = os.path.join(d, f"st_case{i}.cpp")
            got = {f.rule for f in lint_text(p, snippet, False)}
            if rule not in got:
                failures += 1
                print(f"self-test MISSED [{rule}] in: {snippet!r} (got {sorted(got)})")
        for i, snippet in enumerate(SELF_CLEAN):
            p = os.path.join(d, f"st_clean{i}.cpp")
            got = lint_text(p, snippet, False)
            if got:
                failures += 1
                print(f"self-test FALSE POSITIVE in: {snippet!r}: " + "; ".join(str(g) for g in got))
        hdr = os.path.join(d, "st_hdr.h")
        if "pragma-once" not in {f.rule for f in lint_text(hdr, "int x;\n", True)}:
            failures += 1
            print("self-test MISSED [pragma-once]")
        if lint_text(hdr, "// comment\n#pragma once\nint x;\n", True):
            failures += 1
            print("self-test FALSE POSITIVE on a good header")
        bad = lint_text(os.path.join(d, "st_s.cpp"), "int max_v = 0; int g(int a) { return min(a, 1); }  // lint-allow(banned-ident): x\n", False)
        if not any(f.rule == "suppression" for f in bad):
            failures += 1
            print("self-test: a suppression without a real reason must be rejected")
    total = len(SELF_TESTS) + len(SELF_CLEAN) + 3
    print(f"lint self-test: {total - failures}/{total} passed")
    return 1 if failures else 0


def main(argv: list[str]) -> int:
    if "--rules" in argv:
        print("\n".join(RULES))
        return 0
    if "--self-test" in argv:
        return self_test()
    paths = [a for a in argv[1:] if not a.startswith("--")] or [os.path.join(os.path.dirname(__file__), "..", "Sunturn", "Source", "Sunturn", "Core")]
    rc = self_test()
    if rc:
        print("lint: self-test failed; fix lint_core.py before trusting it")
        return rc
    findings = lint_paths(paths)
    for f in findings:
        print(f)
    nfiles = sum(len([n for n in os.listdir(p) if n.endswith((".h", ".cpp"))]) if os.path.isdir(p) else 1 for p in paths)
    print(f"lint: {nfiles} files, {len(findings)} findings")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
