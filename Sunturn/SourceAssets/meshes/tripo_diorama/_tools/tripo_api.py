"""The Tripo OpenAPI v3 calls of this round (used after the Studio MCP's billing service failed).

    python -I tripo_api.py check                          # request texts of _cfg/prompts_api.json: lengths, banned words
    python -I tripo_api.py balance [--save]               # the wallet; --save appends the reading to _work/api_balance_log.json
    python -I tripo_api.py usage [--save] [--rows N]      # the account's task list; --save keeps it in _work/api_usage_<UTC>.json
    python -I tripo_api.py submit <building id>           # dry run: prints what would be sent, sends nothing
    python -I tripo_api.py submit <building id> --paid    # ONE paid call (--again: one more for a building that has its file)
    python -I tripo_api.py wait <task id> <building id>   # polls, then downloads to _raw/<id>/.<id>_tripo_raw.glb
    python -I tripo_api.py settle <n> --task <task id>    # after a look-up: the open call n did make this task
    python -I tripo_api.py settle <n> --no-task "<note>"  # after a look-up: the open call n made no task

Money.  'submit --paid' reads ..\\manifest.json first and refuses when the order's call cap is reached
(len(paid_calls) >= order.call_cap), when an earlier call is still open ("pending" or "unknown": look that task
up first; "submitted": fetch it with 'wait' first, one task at a time), when the building already has a
successful call whose raw file exists (unless --again), or when a request text is too long or holds a banned
word (prompt_rules.py).  It writes the call into paid_calls as "pending" BEFORE the POST, and the task id with
"submitted" straight after it.  Whenever the answer is not a plain acceptance with a task id (no connection, a
timeout, an answer that is not JSON or names no task id, any HTTP error) the call is recorded as "unknown" and
the exit code is 3: do NOT send it again; look the task up ('usage --rows 10' or the Tripo console), then
'settle'.  Every entry stays on record and counts against the cap.

Files.  'wait' takes only a task that manifest.json lists for that building (--force: any task), downloads to
<file>.part, checks the GLB magic and length, and only then renames.  An existing raw file stops it unless
--replace, and then the old file is kept beside the new one: no paid download is ever destroyed.  The raw
file's name starts with a dot because the project's editor setup imports every *.glb under SourceAssets/meshes
whose name does not.

The key.  Taken from the environment variable TRIPO_API_KEY, or else from the file named in TRIPO_API_KEY_FILE.
This script never prints it, never writes it and never puts it on a command line; it goes to the API host only
(not to a redirect target, not with the model download).  Signed download addresses are not printed either.
Of an error answer only the HTTP code and its "code" / "message" fields are shown, of a task that ended badly
only its status, error_code and error_message; a task record is never dumped, and every text of the service
is scrubbed of addresses and key-shaped words before it is shown or stored.

Exit codes: 0 done, 1 refused or failed, 2 wrong arguments, 3 the outcome of a paid call is unknown.
Docs read on 2026-11-30: https://developers.tripo3d.ai/en/docs (generation-text-to-model/standard,
task-query, account).
"""
import argparse
import contextlib
import hashlib
import http.client
import importlib.util
import json
import math
import os
import re
import struct
import sys
import time
import urllib.error
import urllib.request

BASE = "https://openapi.tripo3d.ai/v3"
HERE = os.path.dirname(os.path.abspath(__file__))
ROUND = os.path.dirname(HERE)
TOOL = "Tripo OpenAPI v3 POST /generation/text-to-model"
CLOCK = "this PC's clock, UTC (submitted_utc, finished_utc, settled_utc)"
POLL_SECONDS = 6
POST_TIMEOUT_S = 120
# Only test code sets this, from inside Python, to talk to a server on 127.0.0.1.  There is no option and no
# environment variable for it: outside a test the key and the download travel over https or not at all.
ALLOW_PLAIN_HTTP = False
OPEN = ("pending", "unknown")                   # a paid call whose outcome nobody has looked up yet
IN_FLIGHT = "submitted"                         # sent, has its task id, not fetched yet
ENDED_BADLY = ("failed", "cancelled", "banned", "expired")
TASK_ID = re.compile(r"[A-Za-z0-9][A-Za-z0-9._\-]{3,127}")
BUILDING_ID = re.compile(r"[a-z][a-z0-9_]{2,63}")
# The key order of a paid_calls entry, as the first six records have it; "request" (the long texts) goes last.
CALL_KEYS = ("n", "via", "building", "tool", "idempotency_key", "task_id", "model_id", "submitted_utc",
             "finished_utc", "clock", "status", "error", "credits", "raw_file", "raw_bytes", "raw_sha1",
             "service_created_at", "service_completed_at", "settled_utc", "settled_note")


def load_beside(name):
    """Import a module that lies beside this file by its path ('python -I' leaves the script's folder out of
    sys.path).  No __pycache__ is left in the round folder."""
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    keep = sys.dont_write_bytecode
    sys.dont_write_bytecode = True
    try:
        spec.loader.exec_module(mod)
    finally:
        sys.dont_write_bytecode = keep
    return mod


rules = load_beside("prompt_rules")
PROMPT_LIMIT = rules.API_PROMPT_LIMIT
NEGATIVE_LIMIT = rules.API_NEGATIVE_LIMIT
_key_seen = ""


def utc_now():
    return time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime())


def rel(path):
    return os.path.relpath(path, ROUND).replace(os.sep, "/")


def sha1_of(path):
    h = hashlib.sha1()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def number(value):
    """A credit figure of the service as a number (whole when it is whole), or None."""
    if isinstance(value, bool) or not isinstance(value, (int, float, str)):
        return None
    try:
        value = round(float(value), 2)
    except (ValueError, OverflowError):
        return None
    if not math.isfinite(value):
        return None
    return int(value) if value.is_integer() else value


# --------------------------------------------------------------------------------------------
# the key and the HTTP calls
# --------------------------------------------------------------------------------------------
def key():
    """The API key: TRIPO_API_KEY, or else the file named in TRIPO_API_KEY_FILE.  Never shown, never stored."""
    global _key_seen
    value = os.environ.get("TRIPO_API_KEY", "").strip()
    if not value:
        path = os.environ.get("TRIPO_API_KEY_FILE", "")
        if not path:
            raise SystemExit("no API key: set TRIPO_API_KEY, or TRIPO_API_KEY_FILE to a one-line file outside the repository")
        if not os.path.isfile(path):
            raise SystemExit("TRIPO_API_KEY_FILE names a file that does not exist")
        try:
            with open(path, "r", encoding="utf-8-sig") as fh:
                value = fh.read().strip()
        except (OSError, UnicodeError):
            raise SystemExit("the file named in TRIPO_API_KEY_FILE cannot be read as plain text") from None
    # A space or a line break inside the value would make the HTTP library quote the whole header in its error text.
    if not re.fullmatch(r"[\x21-\x7e]{8,512}", value):
        raise SystemExit("the API key is too short or holds spaces, line breaks or non-ASCII characters (it is not shown)")
    _key_seen = value
    return value


def scrub(text, limit=300):
    """A text that came from the service, made safe to show or to store: no key, no address, nothing unprintable."""
    text = str(text)
    if _key_seen:
        text = text.replace(_key_seen, "<key>")
    text = re.sub(r"tsk_[A-Za-z0-9_\-]+", "tsk_<hidden>", text)
    text = re.sub(r"[A-Za-z][A-Za-z0-9+.\-]*://\S+", "<address>", text)
    text = "".join(c if c.isprintable() else " " for c in text)
    return text[:limit]


def plain(value):
    """A time or id field of the service as it may be stored: a number, a short scrubbed text, or None."""
    if isinstance(value, bool) or value is None:
        return None
    if isinstance(value, (int, float)):
        return value
    return scrub(value, 60) if isinstance(value, str) and value.strip() else None


def why_failed(exc):
    """A short reason for a failed transfer that cannot hold an address or the key: the kind of the error only.
    urllib wraps what goes wrong while connecting or sending in a URLError; that is said, because then the
    request most likely never arrived."""
    if isinstance(exc, urllib.error.HTTPError):
        return f"HTTP {exc.code}"
    wrapped = isinstance(exc, urllib.error.URLError)
    inner = exc.reason if wrapped and isinstance(exc.reason, BaseException) else exc
    name = "timeout" if isinstance(inner, TimeoutError) else type(inner).__name__
    return name + " while connecting or sending" if wrapped else name


def address_allowed(url):
    return isinstance(url, str) and (url.startswith("https://") or (ALLOW_PLAIN_HTTP and url.startswith("http://")))


class NoAnswer(Exception):
    """No complete HTTP answer came back; the request may or may not have reached the service."""


class _NoRedirect(urllib.request.HTTPRedirectHandler):
    """For the paid POST: a redirect is not followed, it surfaces as its 30x status."""

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


class _DownloadRedirect(urllib.request.HTTPRedirectHandler):
    """For the model download: a redirect is followed only to an address that would be accepted itself."""

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if not address_allowed(newurl):
            return None
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def request(method, path, body=None, timeout=60, follow=True):
    """One call to the API.  Returns (HTTP status, raw answer), also for an error status; raises NoAnswer when
    no complete answer came back."""
    if not address_allowed(BASE):
        raise SystemExit("BASE is not an https address: the key is not sent")
    data = json.dumps(body).encode("utf-8") if body is not None else None
    req = urllib.request.Request(BASE + path, data=data, method=method)
    # Unredirected: urllib does not copy such a header to a redirect target, so the key stays with the API host.
    req.add_unredirected_header("Authorization", "Bearer " + key())
    if data is not None:
        req.add_header("Content-Type", "application/json")
    opener = urllib.request.build_opener() if follow else urllib.request.build_opener(_NoRedirect)
    try:
        with opener.open(req, timeout=timeout) as resp:
            return resp.status, resp.read()
    except urllib.error.HTTPError as exc:
        try:
            raw = exc.read()
        except (OSError, http.client.HTTPException):
            raw = b""
        return exc.code, raw
    except (OSError, http.client.HTTPException) as exc:
        raise NoAnswer(why_failed(exc)) from None


def as_json(raw):
    try:
        return json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, ValueError):
        return None


def error_text(http, raw):
    """What may be shown of an answer that is not a plain success: the HTTP code and the answer's own "code" and
    "message" fields.  Never the answer itself (a task record can hold a signed address)."""
    parts = [f"HTTP {http}"]
    js = as_json(raw)
    if isinstance(js, dict):
        if isinstance(js.get("code"), (int, str)) and not isinstance(js.get("code"), bool):
            parts.append("code " + scrub(js["code"], 40))
        if isinstance(js.get("message"), str) and js["message"].strip():
            parts.append(scrub(js["message"]))
    elif http == 200:
        parts.append(f"the answer is not a JSON object ({len(raw)} bytes)")
    return ", ".join(parts)


def api(method, path, body=None, timeout=60):
    """A free call (a read).  Returns the parsed answer, or stops with what may be shown of the failure."""
    try:
        http, raw = request(method, path, body, timeout)
    except NoAnswer as exc:
        raise SystemExit(f"{method} {path}: no answer ({exc})") from None
    js = as_json(raw)
    if http != 200 or not isinstance(js, dict) or js.get("code") != 0:
        raise SystemExit(f"{method} {path}: {error_text(http, raw)}")
    return js


# --------------------------------------------------------------------------------------------
# manifest.json (the call list) and the files
# --------------------------------------------------------------------------------------------
def manifest_path():
    return os.path.join(ROUND, "manifest.json")


def load_manifest():
    try:
        with open(manifest_path(), "r", encoding="utf-8") as fh:
            man = json.load(fh)
    except (OSError, ValueError) as exc:
        raise SystemExit(f"manifest.json cannot be read ({type(exc).__name__}); stopped") from None
    if not isinstance(man, dict):
        raise SystemExit("manifest.json is not a JSON object; stopped")
    return man


def paid_calls(man):
    calls = man.get("paid_calls")
    return [c for c in calls if isinstance(c, dict)] if isinstance(calls, list) else []


def write_json(path, value):
    """The format manifest_merge.py writes (indent 2, letters as they are, one line break at the end), through a
    temporary file so that a crash cannot leave half a file."""
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8") as fh:
        json.dump(value, fh, indent=2, ensure_ascii=False)
        fh.write("\n")
    for attempt in range(10):           # on Windows a scanner or an editor can hold the old file for a moment
        try:
            os.replace(tmp, path)
            return
        except PermissionError:
            if attempt == 9:
                raise
            time.sleep(0.3)


def in_order(call):
    """The entry with its keys in the order of CALL_KEYS, any other key after them and "request" last."""
    head = {k: call[k] for k in CALL_KEYS if k in call}
    rest = {k: v for k, v in call.items() if k not in CALL_KEYS and k != "request"}
    tail = {"request": call["request"]} if "request" in call else {}
    return {**head, **rest, **tail}


def save_call(entry):
    """Put a call of this run into a freshly read manifest.json (another tool may have written the file since):
    its own earlier state is replaced; if that is gone, the entry is appended again."""
    man = load_manifest()
    calls = man.setdefault("paid_calls", [])
    entry = in_order(entry)
    for i, c in enumerate(calls):
        if isinstance(c, dict) and c.get("n") == entry["n"] and c.get("submitted_utc") == entry["submitted_utc"]:
            calls[i] = entry
            break
    else:
        calls.append(entry)
    write_json(manifest_path(), man)


def update_call(n, fields, drop=()):
    """Set fields of paid call n in a freshly read manifest.json (and take the keys in 'drop' out).  Returns the
    entry, or None when it is gone."""
    man = load_manifest()
    calls = man.get("paid_calls")
    for i, c in enumerate(calls if isinstance(calls, list) else []):
        if isinstance(c, dict) and c.get("n") == n:
            c.update(fields)
            for k in drop:
                c.pop(k, None)
            calls[i] = in_order(c)
            write_json(manifest_path(), man)
            return calls[i]
    return None


@contextlib.contextmanager
def call_list_lock():
    """Held while 'submit' checks the call list and appends to it, so that two submits started in the same
    moment cannot both pass the checks."""
    path = manifest_path() + ".lock"
    try:
        os.close(os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY))
    except FileExistsError:
        raise SystemExit("manifest.json.lock exists: another tripo_api.py is writing the call list right now; nothing was "
                         "sent.  If none is running, look at paid_calls, delete that file and run again") from None
    try:
        yield
    finally:
        os.remove(path)


def requests_from_cfg():
    """building id -> (params, prompt, negative prompt) of _cfg/prompts_api.json."""
    with open(os.path.join(ROUND, "_cfg", "prompts_api.json"), "r", encoding="utf-8") as fh:
        cfg = json.load(fh)
    return {bid: (dict(cfg["params"]),) + rules.compose(cfg, b) for bid, b in cfg["buildings"].items()}


def raw_path(bid):
    return os.path.join(ROUND, "_raw", bid, "." + bid + "_tripo_raw.glb")


def old_raw_path(bid):
    return os.path.join(ROUND, "_raw", bid, bid + "_tripo_raw.glb")     # the name of the round's first five downloads


def raw_on_disk(bid, call=None):
    """The raw download of a building, if one exists: the file a call names, else the dot name, else the old name."""
    named = call.get("raw_file") if call else None
    paths = [os.path.join(ROUND, *named.split("/"))] if isinstance(named, str) and named else []
    for path in paths + [raw_path(bid), old_raw_path(bid)]:
        if os.path.isfile(path):
            return path
    return None


def refusals(man, bid, again):
    """Why a paid call for this building must not be sent now (an empty list: nothing stands in the way), and
    what the person should know before paying."""
    calls = man.get("paid_calls")
    cap = man["order"].get("call_cap") if isinstance(man.get("order"), dict) else None
    if not isinstance(calls, list) or not isinstance(cap, int) or isinstance(cap, bool):
        return ["manifest.json has no paid_calls list or no whole number in order.call_cap: the cap cannot be checked"], []
    why, notes = [], []
    if len(calls) >= cap:
        why.append(f"the cap of {cap} paid calls is reached ({len(calls)} on record)")
    for c in paid_calls(man):
        who = f"paid call n={c.get('n')} ({c.get('building')})"
        if c.get("status") in OPEN:
            why.append(f"{who} is recorded as \"{c.get('status')}\": look that task up first ('usage --rows 10' or the "
                       f"Tripo console), then 'settle {c.get('n')} ...'")
        elif c.get("status") == IN_FLIGHT:
            why.append(f"{who} is \"{IN_FLIGHT}\" and not fetched yet: finish it first with "
                       f"'wait {c.get('task_id')} {c.get('building')}' (one task at a time)")
    done = [c for c in paid_calls(man) if c.get("building") == bid and c.get("status") == "success"]
    held = next((c for c in reversed(done) if raw_on_disk(bid, c)), None)
    if held and not again:
        why.append(f"{bid} already has a successful call (n={held.get('n')}) and its file "
                   f"{rel(raw_on_disk(bid, held))}: --again pays for one more")
    elif done and not held:
        notes.append(f"{bid} has a successful call (n={done[-1].get('n')}) whose file is not on disk: "
                     f"'wait {done[-1].get('task_id')} {bid}' fetches it again without a new paid call, as long as the service keeps it")
    return why, notes


# --------------------------------------------------------------------------------------------
# the commands
# --------------------------------------------------------------------------------------------
def cmd_check():
    ok = True
    for bid, (_params, prompt, negative) in requests_from_cfg().items():
        found = rules.problems(prompt, negative, PROMPT_LIMIT, NEGATIVE_LIMIT)
        ok = ok and not found
        print(f"{bid}: prompt {len(prompt)}/{PROMPT_LIMIT}, negative {len(negative)}/{NEGATIVE_LIMIT} -> "
              + ("OK" if not found else "PROBLEMS: " + "; ".join(found)))
    print(rules.account_note())
    return 0 if ok else 1


def cmd_balance(save):
    read_utc = utc_now()
    d = api("GET", "/account/balance").get("data")
    balance, frozen = (number(d.get("balance")), number(d.get("frozen"))) if isinstance(d, dict) else (None, None)
    if balance is None or frozen is None:
        raise SystemExit("GET /account/balance: the answer holds no balance / frozen figures")
    print(f"balance={balance} frozen={frozen} read_utc={read_utc}")
    if save:
        path = os.path.join(ROUND, "_work", "api_balance_log.json")
        log = []
        if os.path.exists(path):
            try:
                with open(path, "r", encoding="utf-8") as fh:
                    log = json.load(fh)
            except (OSError, ValueError):
                log = None
            if not isinstance(log, list):
                raise SystemExit(f"{rel(path)} is not a JSON list: left as it is, the reading was NOT saved")
        log.append({"read_utc": read_utc, "balance": balance, "frozen": frozen})
        os.makedirs(os.path.dirname(path), exist_ok=True)
        write_json(path, log)
        print(f"saved: {rel(path)} ({len(log)} reading(s); read_utc is this PC's clock)")
    return 0


def without_secrets(value):
    """A copy of a JSON value in which every text that holds an address or a key-shaped word is scrubbed.
    Returns (copy, number of texts changed)."""
    if isinstance(value, str):
        safe = scrub(value, len(value))
        return safe, int(safe != value)
    if isinstance(value, list):
        pairs = [without_secrets(v) for v in value]
        return [p[0] for p in pairs], sum(p[1] for p in pairs)
    if isinstance(value, dict):
        pairs = {k: without_secrets(v) for k, v in value.items()}
        return {k: p[0] for k, p in pairs.items()}, sum(p[1] for p in pairs.values())
    return value, 0


def cmd_usage(save, rows):
    now = time.gmtime()
    read_utc = time.strftime("%Y-%m-%dT%H:%M:%SZ", now)
    data = api("GET", "/account/usage").get("data")
    if not isinstance(data, list):
        raise SystemExit("GET /account/usage: the answer holds no list of rows")
    listed = [r for r in data if isinstance(r, dict)]
    credits = [number(r.get("credits_consumed")) or 0 for r in listed]
    total = number(sum(credits))
    per_type = {}
    for r, c in zip(listed, credits):
        slot = per_type.setdefault(scrub(r.get("type"), 40), [0, 0])
        slot[0] += 1
        slot[1] += c
    times = sorted(r["created_at"] for r in listed if isinstance(r.get("created_at"), str))
    newest, oldest = (plain(times[-1]), plain(times[0])) if times else (None, None)
    print(f"rows={len(data)} credits_total={total} read_utc={read_utc}")
    print("per type: " + (", ".join(f"{t}={n} ({number(c)} credits)" for t, (n, c) in sorted(per_type.items())) or "-"))
    print(f"newest created_at={newest} oldest created_at={oldest}")
    try:
        ours = {c.get("task_id") for c in paid_calls(load_manifest())} - {None}
        mine = [c for r, c in zip(listed, credits) if r.get("task_id") in ours]
        print(f"of these, paid calls of this round (task ids of manifest.json): {len(mine)} row(s), {number(sum(mine))} credits; "
              f"other use of the wallet: {len(listed) - len(mine)} row(s), {number(sum(credits) - sum(mine))} credits")
    except SystemExit:
        print("manifest.json could not be read: the rows were not matched against this round's calls")
    if rows > 0:
        print(f"the first {min(rows, len(listed))} row(s) as returned (newest first): created_at, type, status, credits, task id")
        for r in listed[:rows]:
            print("  " + "  ".join(scrub(r.get(k), 40) for k in ("created_at", "type", "status", "credits_consumed", "task_id")))
    if save:
        kept, changed = without_secrets(data)
        doc = {"read_utc": read_utc, "clock": "this PC's clock, UTC", "source": "GET /account/usage of " + BASE,
               "row_count": len(data), "credits_total": total,
               "per_type": {t: {"rows": n, "credits": number(c)} for t, (n, c) in sorted(per_type.items())},
               "newest_created_at": newest, "oldest_created_at": oldest, "rows": kept}
        if changed:
            doc["note"] = f"{changed} text(s) in the rows held an address or a key-shaped word and were replaced before saving"
        folder = os.path.join(ROUND, "_work")
        os.makedirs(folder, exist_ok=True)
        stem = os.path.join(folder, "api_usage_" + time.strftime("%Y%m%dT%H%M%SZ", now))
        path, k = stem + ".json", 1
        while os.path.exists(path):
            k += 1
            path = f"{stem}_{k}.json"
        write_json(path, doc)
        print(f"saved: {rel(path)} ({len(data)} rows as returned, plus the read time)")
    return 0


def outcome_unknown(entry, what):
    """The POST went out and no clear answer came back: the call stays on record as "unknown" and nothing is
    sent again by this tool until someone has looked the task up."""
    entry.update(status="unknown", error=what)
    try:
        save_call(entry)
    finally:
        sys.stdout.flush()
        print(f"paid call n={entry['n']} ({entry['building']}): {what}", file=sys.stderr)
        print("outcome unknown: do NOT resubmit; look the task up in the Tripo console first", file=sys.stderr)
        print(f"(or: python -I tripo_api.py usage --rows 10), then: python -I tripo_api.py settle {entry['n']} --task <task id>"
              f"   or   settle {entry['n']} --no-task \"<what the look-up showed>\"", file=sys.stderr)
    return 3


def cmd_submit(bid, paid, again):
    reqs = requests_from_cfg()
    if bid not in reqs:
        raise SystemExit(f"no request for {bid} in _cfg/prompts_api.json (it holds: {', '.join(reqs) or 'none'})")
    params, prompt, negative = reqs[bid]
    body = dict(params)
    body["prompt"] = prompt
    body["negative_prompt"] = negative
    bad_text = rules.problems(prompt, negative, PROMPT_LIMIT, NEGATIVE_LIMIT)
    if not paid:
        man = load_manifest()
        why, notes = refusals(man, bid, again)
        print("DRY RUN: nothing is sent.  With --paid, POST /generation/text-to-model would carry:")
        print(json.dumps(body, indent=2, ensure_ascii=False))
        print(f"prompt {len(prompt)}/{PROMPT_LIMIT} characters, negative {len(negative)}/{NEGATIVE_LIMIT}")
        for note in notes:
            print("note: " + note)
        if bad_text or why:
            print("it would be REFUSED:")
            for reason in bad_text + why:
                print("  - " + reason)
            return 1
        print(f"it would be paid call {len(man['paid_calls']) + 1} of the cap of {man['order']['call_cap']}")
        return 0
    if bad_text:
        raise SystemExit(f"{bid}: not sent, the request text has a problem: " + "; ".join(bad_text))
    key()                                           # stop here, before anything is recorded, when there is no key
    if not address_allowed(BASE):
        raise SystemExit("BASE is not an https address: nothing is sent")
    with call_list_lock():
        man = load_manifest()
        why, notes = refusals(man, bid, again)
        if why:
            raise SystemExit(f"{bid}: not sent:\n" + "\n".join("  - " + reason for reason in why))
        cap = man["order"]["call_cap"]
        entry = {"n": max([c.get("n") for c in paid_calls(man) if isinstance(c.get("n"), int)] + [0]) + 1,
                 "via": "api", "building": bid, "tool": TOOL, "status": "pending", "submitted_utc": utc_now(),
                 "clock": CLOCK, "request": {"params": params, "prompt_text": prompt, "negative_prompt": negative}}
        man["paid_calls"].append(in_order(entry))
        write_json(manifest_path(), man)
    for note in notes:
        print("note: " + note)
    print(f"paid call n={entry['n']} ({len(man['paid_calls'])} of the cap of {cap}) is recorded as pending; sending the POST",
          flush=True)
    try:
        http, raw = request("POST", "/generation/text-to-model", body, timeout=POST_TIMEOUT_S, follow=False)
    except NoAnswer as exc:
        return outcome_unknown(entry, f"no answer to the POST ({exc})")
    except KeyboardInterrupt:
        return outcome_unknown(entry, "stopped by hand before an answer to the POST came")
    js = as_json(raw)
    data = js.get("data") if isinstance(js, dict) else None
    task_id = data.get("task_id") if isinstance(data, dict) else None
    code = js.get("code") if isinstance(js, dict) else None
    accepted = 200 <= http < 300 and code == 0 and not isinstance(code, bool)
    if accepted and isinstance(task_id, str) and TASK_ID.fullmatch(task_id):
        print("task_id=" + task_id, flush=True)     # shown before the file is touched again: it must not get lost
        entry.update(task_id=task_id, status=IN_FLIGHT)
        try:
            save_call(entry)
        except (OSError, SystemExit) as exc:
            cause = exc.code if isinstance(exc, SystemExit) else type(exc).__name__
            raise SystemExit(f"paid call n={entry['n']} WAS accepted (task {task_id}), but manifest.json could not be written "
                             f"({cause}): it still says \"pending\" there.  Once the file can be written again, run: "
                             f"settle {entry['n']} --task {task_id}") from None
        print(f"paid call n={entry['n']} is recorded as submitted.  Next: python -I tripo_api.py wait {task_id} {bid}")
        return 0
    # Anything else counts as unknown, an error answer of the service too: this tool does not decide by itself
    # that a call it has sent made no task.  The answer's code and message go into the record for the look-up.
    what = error_text(http, raw)
    if accepted:
        what += ", but no usable task id in the answer"
    if isinstance(task_id, str) and task_id.strip():
        what += f" (it names \"{scrub(task_id, 80)}\")"
    return outcome_unknown(entry, what)


def task_record(task_id):
    """The "data" of GET /tasks/<id>, or None when no usable answer came this time (worth another try).
    A clear refusal (an HTTP 4xx, or an answer with an error code of its own) stops the run."""
    path = "/tasks/" + task_id
    try:
        http, raw = request("GET", path)
    except NoAnswer:
        return None
    js = as_json(raw)
    if http >= 500 or (http == 200 and not isinstance(js, dict)):
        return None
    if http != 200 or js.get("code") != 0:
        raise SystemExit(f"GET {path}: {error_text(http, raw)}")
    if not isinstance(js.get("data"), dict):
        raise SystemExit(f"GET {path}: the answer holds no task data")
    return js["data"]


def poll(task_id, entry, limit_s):
    """Ask for the task until it has succeeded; returns its data.  A task that ended badly is written into its
    paid call with the status the service reports, and the run stops."""
    started = time.time()
    shown = None
    misses = 0
    while True:
        d = task_record(task_id)
        if d is None:
            misses += 1
            if misses >= 4:
                raise SystemExit(f"task {task_id}: no usable answer four times in a row; nothing fetched, run 'wait' again")
        else:
            misses = 0
            status = d.get("status")
            progress = d.get("progress")
            state = (scrub(status, 30), progress if isinstance(progress, (int, float)) else None)
            if state != shown:
                print(f"[{int(time.time() - started):4d} s] status={state[0]} progress={state[1]}", flush=True)
                shown = state
            if status == "success":
                return d
            if status in ENDED_BADLY:
                detail = ", ".join(scrub(d[k], 200) for k in ("error_code", "error_message")
                                   if isinstance(d.get(k), (int, str)) and not isinstance(d.get(k), bool) and str(d[k]).strip())
                noted = ""
                if entry is not None:
                    fields = {"status": status, "finished_utc": utc_now()}
                    if number(d.get("credits_consumed")) is not None:
                        fields["credits"] = number(d["credits_consumed"])
                    if detail:
                        fields["error"] = detail
                    if update_call(entry["n"], fields) is not None:
                        noted = f"; paid call n={entry['n']} now says \"{status}\""
                raise SystemExit(f"task {task_id} ended as {status}" + (f" ({detail})" if detail else "") + noted)
        if time.time() - started > limit_s:
            raise SystemExit(f"task {task_id} has not succeeded after {limit_s} s: nothing fetched, run 'wait' again")
        time.sleep(POLL_SECONDS)


def fetch(url, part, bid):
    """Download the model file to 'part' and check it.  A request of its own: it carries no Authorization header.
    Returns (bytes, sha1).  On any failure the .part file is removed and the run stops."""
    os.makedirs(os.path.dirname(part), exist_ok=True)
    problem = None
    size = 0
    digest = hashlib.sha1()
    try:
        opener = urllib.request.build_opener(_DownloadRedirect)
        with opener.open(urllib.request.Request(url, method="GET"), timeout=300) as resp, open(part, "wb") as fh:
            declared = resp.headers.get("Content-Length")
            while True:
                chunk = resp.read(1 << 20)
                if not chunk:
                    break
                fh.write(chunk)
                digest.update(chunk)
                size += len(chunk)
        with open(part, "rb") as fh:
            head = fh.read(12)
        if len(head) < 12 or head[:4] != b"glTF":
            problem = f"what came ({size} bytes) does not start with 'glTF'"
        elif struct.unpack("<I", head[8:12])[0] != size:
            problem = f"the GLB header says {struct.unpack('<I', head[8:12])[0]} bytes, {size} came"
        elif declared is not None and declared.strip().isdigit() and int(declared) != size:
            problem = f"the server announced {int(declared)} bytes, {size} came"
    except KeyboardInterrupt:
        problem = "stopped by hand"
    except Exception as exc:        # whatever it is, its own text may hold the signed address: only its kind is shown
        problem = f"the transfer failed ({why_failed(exc)})"
    if problem:
        if os.path.exists(part):
            os.remove(part)
        raise SystemExit(f"{bid}: the download was not accepted: {problem}.  The .part file is removed and nothing was "
                         "replaced; run 'wait' again")
    return size, digest.hexdigest()


def put_in_place(bid, final, digest, replace):
    """Give the checked .part file the raw file's name.  An older raw file is never destroyed: with --replace it is
    kept beside the new one under a name that carries its own sha1.  Returns (kept path or None, sha1 of the old file)."""
    part = final + ".part"
    kept = old = None
    if os.path.isfile(final):
        if not replace:                 # it appeared while the task was running
            os.remove(part)
            raise SystemExit(f"{rel(final)} exists now: nothing was replaced (the .part file is removed)")
        old = sha1_of(final)
        if old != digest:
            kept = os.path.join(os.path.dirname(final), f".{bid}_tripo_raw.old_{old[:10]}.glb")
            if not os.path.isfile(kept):
                os.replace(final, kept)
            elif sha1_of(kept) != old:
                os.remove(part)
                raise SystemExit(f"{rel(kept)} exists with other content: the old raw file cannot be kept, nothing was replaced")
    os.replace(part, final)
    return kept, old


def repoint_old_call(bid, final, kept, old, skip_n):
    """After --replace: the paid call that made the old file now names the kept copy.  That call is the one whose
    raw_file was the replaced name, else the one buildings.<id>.source records for a file of that sha1."""
    man = load_manifest()
    calls = [c for c in paid_calls(man) if c.get("n") != skip_n]
    target = next((c for c in calls if c.get("raw_file") == rel(final)), None)
    if target is None:
        building = man["buildings"].get(bid) if isinstance(man.get("buildings"), dict) else None
        source = building.get("source") if isinstance(building, dict) else None
        if isinstance(source, dict) and source.get("sha1") == old:
            target = next((c for c in calls if c.get("n") == source.get("paid_call") and c.get("building") == bid), None)
    if target is None:
        return None
    done = update_call(target["n"], {"raw_file": rel(kept), "raw_bytes": os.path.getsize(kept), "raw_sha1": old})
    return done["n"] if done else None


def cmd_wait(task_id, bid, force, replace, limit_s):
    if not TASK_ID.fullmatch(task_id) or not BUILDING_ID.fullmatch(bid):
        raise SystemExit("wait <task id> <building id>: one of the two does not look like what it should be (the task id comes first)")
    calls = paid_calls(load_manifest())
    entry = next((c for c in calls if c.get("task_id") == task_id and c.get("building") == bid), None)
    if entry is None:
        other = next((c for c in calls if c.get("task_id") == task_id), None)
        what = (f"task {task_id} is paid call n={other.get('n')} of {other.get('building')}, not of {bid}" if other
                else f"manifest.json lists no paid call with task {task_id}")
        if not force:
            raise SystemExit(f"{what}: nothing fetched (--force fetches it for {bid} anyway and ties it to no paid call)")
        print(f"{what}; --force: fetching it for {bid}, no paid call will be updated", flush=True)
    final = raw_path(bid)
    there = [p for p in (final, old_raw_path(bid)) if os.path.isfile(p)]
    if there and not replace:
        raise SystemExit(f"{bid} already has a raw download ({rel(there[0])}): nothing fetched.  --replace fetches again and "
                         "keeps the old file beside the new one")
    d = poll(task_id, entry, limit_s)
    output = d.get("output")
    url = output.get("model_url") if isinstance(output, dict) else None
    if not isinstance(url, str) or not url:
        raise SystemExit(f"task {task_id} is \"success\" but its answer names no model_url: nothing fetched")
    if not address_allowed(url):
        raise SystemExit(f"task {task_id}: the model address is not an https address: refused, nothing fetched")
    size, digest = fetch(url, final + ".part", bid)
    kept, old = put_in_place(bid, final, digest, replace)
    credits = number(d.get("credits_consumed"))
    print(json.dumps({"building": bid, "task_id": task_id, "status": "success", "credits_consumed": credits,
                      "created_at": plain(d.get("created_at")), "completed_at": plain(d.get("completed_at")),
                      "file": rel(final), "bytes": size, "sha1": digest}), flush=True)
    if kept:
        moved = repoint_old_call(bid, final, kept, old, entry["n"] if entry else None)
        print(f"the earlier download is kept as {rel(kept)} (sha1 {old})"
              + (f"; paid call n={moved} now names it" if moved is not None else "; no paid call named it, note it in the ledger"))
        print(f"buildings.{bid} in manifest.json still describes the earlier file until the split and collect_building.py have run again")
    if entry is None:
        print("no paid call was updated: the task is not on record for this building.  collect_building.py would file this "
              "download under the building's last successful call, so put the right call into manifest.json first")
        return 0
    fields = {"status": "success", "raw_file": rel(final), "raw_bytes": size, "raw_sha1": digest}
    if entry.get("status") != "success" or "finished_utc" not in entry:
        fields["finished_utc"] = utc_now()
        fields["clock"] = entry.get("clock") or "this PC's clock, UTC (finished_utc)"
    if credits is not None or "credits" not in entry:
        fields["credits"] = credits
    for theirs, ours in (("created_at", "service_created_at"), ("completed_at", "service_completed_at")):
        if plain(d.get(theirs)) is not None:
            fields[ours] = plain(d[theirs])
    if update_call(entry["n"], fields) is None:
        print(f"WARNING: paid call n={entry['n']} is no longer in manifest.json; enter the line above by hand", file=sys.stderr)
        return 1
    print(f"paid call n={entry['n']} in manifest.json: success, credits {credits}, {rel(final)}")
    return 0


def cmd_settle(n, task_id, note):
    calls = paid_calls(load_manifest())
    call = next((c for c in calls if c.get("n") == n), None)
    if call is None:
        raise SystemExit(f"manifest.json has no paid call n={n}")
    if call.get("via") != "api" or call.get("status") not in OPEN:
        raise SystemExit(f"paid call n={n} is not an open call of this tool (via {call.get('via')}, status "
                         f"\"{scrub(call.get('status'), 40)}\"): left as it is")
    if task_id is not None:
        if not TASK_ID.fullmatch(task_id):
            raise SystemExit("that does not look like a task id")
        twin = next((c for c in calls if c.get("task_id") == task_id), None)
        if twin is not None:
            raise SystemExit(f"task {task_id} is already paid call n={twin.get('n')}: left as it is")
        if not isinstance(api("GET", "/tasks/" + task_id).get("data"), dict):      # a free read: the service must know the task
            raise SystemExit(f"GET /tasks/{task_id}: the answer holds no task data; left as it is")
        # What the POST had ended with moves into the note: an "error" beside a later "success" would mislead.
        before = f" (the POST had ended with: {call['error']})" if isinstance(call.get("error"), str) else ""
        fields = {"task_id": task_id, "status": IN_FLIGHT, "settled_utc": utc_now(),
                  "settled_note": "task id entered by hand after a look-up; the service knows the task" + before}
        drop = ("error",)
        done = f"task {task_id} entered, status submitted.  Next: python -I tripo_api.py wait {task_id} {call.get('building')}"
    else:
        note = scrub(" ".join(note.split()), 300)
        if len(note) < 8:
            raise SystemExit("say in a few words what the look-up showed (it goes into the record)")
        fields = {"status": "no task", "settled_utc": utc_now(), "settled_note": note}
        drop = ()
        done = "closed as \"no task\".  It stays on record and counts against the cap"
    if update_call(n, fields, drop) is None:
        raise SystemExit(f"paid call n={n} is no longer in manifest.json: nothing was changed")
    print(f"paid call n={n}: {done}")
    return 0


def main(argv=None):
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8", errors="replace")      # the console is cp1254
    argv = sys.argv[1:] if argv is None else argv
    if not argv:
        print(__doc__)
        return 2
    ap = argparse.ArgumentParser(prog="tripo_api.py", allow_abbrev=False,
                                 description="The Tripo OpenAPI v3 calls of this round; run it without arguments for the full text.")
    sub = ap.add_subparsers(dest="cmd", required=True)

    def add(name, text):
        return sub.add_parser(name, help=text, description=text, allow_abbrev=False)

    add("check", "request texts of _cfg/prompts_api.json: lengths and banned words")
    p = add("balance", "read the wallet (free)")
    p.add_argument("--save", action="store_true", help="append the reading to _work/api_balance_log.json")
    p = add("usage", "read the account's task list (free)")
    p.add_argument("--save", action="store_true", help="keep the rows in _work/api_usage_<UTC stamp>.json")
    p.add_argument("--rows", type=int, default=0, metavar="N", help="also print the newest N rows")
    p = add("submit", "one text-to-model call; without --paid a dry run that sends nothing")
    p.add_argument("building")
    p.add_argument("--paid", action="store_true", help="really send it: ONE paid call")
    p.add_argument("--again", action="store_true", help="pay for one more although the building has its raw file")
    p = add("wait", "poll a task of manifest.json, then download and check its GLB (free)")
    p.add_argument("task_id")
    p.add_argument("building")
    p.add_argument("--force", action="store_true", help="fetch a task that manifest.json does not list for the building")
    p.add_argument("--replace", action="store_true", help="fetch although a raw file exists; the old one is kept beside it")
    p.add_argument("--limit", type=int, default=900, metavar="SECONDS", help="how long to poll (default 900)")
    p = add("settle", "close a pending / unknown call after its task was looked up")
    p.add_argument("n", type=int)
    how = p.add_mutually_exclusive_group(required=True)
    how.add_argument("--task", metavar="TASK_ID", help="the call did make this task")
    how.add_argument("--no-task", dest="note", metavar="NOTE", help="the call made no task; say what the look-up showed")
    a = ap.parse_args(argv)
    if a.cmd == "check":
        return cmd_check()
    if a.cmd == "balance":
        return cmd_balance(a.save)
    if a.cmd == "usage":
        return cmd_usage(a.save, a.rows)
    if a.cmd == "submit":
        return cmd_submit(a.building, a.paid, a.again)
    if a.cmd == "wait":
        return cmd_wait(a.task_id, a.building, a.force, a.replace, a.limit)
    return cmd_settle(a.n, a.task, a.note)


if __name__ == "__main__":
    sys.exit(main())
