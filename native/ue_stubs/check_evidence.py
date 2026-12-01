#!/usr/bin/env python3
"""check_evidence.py - are the build-evidence lines in docs/ue_api_facts.json true?

Since PC round 9 a facts note may say that a real build compiled a call, in this grammar:

    ... in PC round <N>, commit <hash>, Shell/<File>.cpp:<line>[ and :<line>]...[ (<remark>)][ and Shell/<Other>.cpp:<line>...]

For every such site this script reads the file AS IT IS IN THAT COMMIT (git show <hash>:Sunturn/Source/Sunturn/Shell/...)
and requires the cited line to contain the member's name (for a constructor that is the class name, for an operator
its symbol, for a class note the class name). A commit never changes, so a true evidence line stays true however the
shell moves on; a line written from memory, or with a slipped number, is caught here.

  ERROR  the commit is in this repository, but the file is not in it, the line does not exist, or the name is not on
         that line: the evidence line is false.
  WARN   the commit is not in this repository (a shallow clone, rewritten history): that line cannot be checked.
  When the folder is not a git checkout at all (tools/ci/gate.sh --head runs in an extract) nothing can be checked:
  one summary line, exit 0.

It does NOT prove that the build happened or succeeded (that is the PC report's word), only that the cited line of
the cited commit really holds the call. uht_lint.py runs it as the check "facts-evidence".

Usage: check_evidence.py [--repo DIR] [--facts FILE] [--quiet]
Exit status 1 when any ERROR was reported.
"""

import argparse
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
SHELL_PREFIX = "Sunturn/Source/Sunturn/"

FILE_SITES = r"Shell/[A-Za-z0-9_./]+\.(?:cpp|h):\d+(?: and :\d+)*"
CLAUSE_RE = re.compile(r"commit ([0-9a-f]{7,40}), (%s(?:(?: \([^()]*\))? and %s)*)" % (FILE_SITES, FILE_SITES))
FILE_RE = re.compile(r"(Shell/[A-Za-z0-9_./]+\.(?:cpp|h)):(\d+(?: and :\d+)*)")


def sites_of(note):
    """[(commit, file, line)] cited by a note in the grammar above."""
    out = []
    for clause in CLAUSE_RE.finditer(note or ""):
        commit = clause.group(1)
        for f in FILE_RE.finditer(clause.group(2)):
            for line in re.findall(r"\d+", f.group(2)):
                out.append((commit, f.group(1), int(line)))
    return out


def token_of_member(member):
    name = member.get("name", "")
    if name.startswith("operator") and len(name) > len("operator"):
        symbol = name[len("operator"):]
        # A subscript is called as X[i], never written "[]": its line must hold the opening bracket (FString's
        # operator[], v1.0 sprint). Every other operator is written as its symbol.
        return "[" if symbol == "[]" else symbol
    return name.split("::")[-1]


class Git:
    def __init__(self, repo):
        self.repo = repo
        self.files = {}
        self.commits = {}
        self.ok = self.run("rev-parse", "--is-inside-work-tree")[0] == 0

    def run(self, *args):
        try:
            res = subprocess.run(["git", "-C", self.repo] + list(args), capture_output=True)
        except OSError:
            return 1, b""
        return res.returncode, res.stdout

    def has_commit(self, commit):
        if commit not in self.commits:
            self.commits[commit] = self.run("cat-file", "-e", commit + "^{commit}")[0] == 0
        return self.commits[commit]

    def lines(self, commit, path):
        key = (commit, path)
        if key not in self.files:
            rc, out = self.run("show", "%s:%s%s" % (commit, SHELL_PREFIX, path))
            self.files[key] = out.decode("utf-8", "replace").split("\n") if rc == 0 else None
        return self.files[key]


def check(repo, facts):
    """Returns (errors, warns, summary): errors / warns are lists of (where, message)."""
    git = Git(repo)
    cited = []
    for c in facts.get("classes", []):
        for site in sites_of(c.get("note")):
            cited.append(("%s (class note)" % c["name"], c["name"].split(".")[-1].split(" ")[0], site))
        for m in c.get("members", []):
            for site in sites_of(m.get("note")):
                cited.append(("%s :: %s" % (c["name"], m["cpp"]), token_of_member(m), site))
    if not git.ok:
        return [], [], "facts-evidence: not a git checkout, %d evidence site(s) not checked" % len(cited)
    errors, warns, checked, missing_commits = [], [], 0, set()
    for where, token, (commit, path, line) in cited:
        if not git.has_commit(commit):
            if commit not in missing_commits:
                missing_commits.add(commit)
                warns.append((where, "commit %s is not in this repository: its evidence lines cannot be checked" % commit))
            continue
        text = git.lines(commit, path)
        if text is None:
            errors.append((where, "commit %s has no file %s%s" % (commit, SHELL_PREFIX, path)))
            continue
        if line < 1 or line > len(text):
            errors.append((where, "commit %s, %s has no line %d" % (commit, path, line)))
            continue
        checked += 1
        if token not in text[line - 1]:
            errors.append((where, "commit %s, %s:%d does not contain '%s' (the line reads: %s)"
                           % (commit, path, line, token, text[line - 1].strip()[:90])))
    notes = len({w for w, _t, _s in cited})
    return errors, warns, ("facts-evidence: %d evidence site(s) of %d note(s) checked against git history, %d false, "
                           "%d commit(s) not in this repository" % (checked, notes, len(errors), len(missing_commits)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", default=DEFAULT_REPO)
    ap.add_argument("--facts", default=None)
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args()
    path = a.facts or os.path.join(a.repo, "docs", "ue_api_facts.json")
    with open(path, encoding="utf-8") as fh:
        facts = json.load(fh)
    errors, warns, summary = check(a.repo, facts)
    for where, msg in warns:
        print("WARN  [facts-evidence] %s: %s" % (where, msg))
    for where, msg in errors:
        print("ERROR [facts-evidence] %s: %s" % (where, msg))
    if not a.quiet or errors:
        print(summary)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
