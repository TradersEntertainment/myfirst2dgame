#!/usr/bin/env python3
"""gen_validate_fixtures.py - writes the validator's test chapters (M1):
native/tests/fixtures/validate/vNN_pass.json and vNN_fail.json for every hour-light obligation
V1..V18 of docs/DATA_FORMATS.md 6.2. Each pass file must validate with NO error at all; each
fail file must load and produce an error that starts with its code. native/tests/test_validate.cpp
checks both (with the real catalogue plus one test asset "tst_open_flame" tagged open_flame).

    python3 native/tools/gen_validate_fixtures.py [out_dir]
"""
import copy, json, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "..", "tests", "fixtures", "validate")


def base():
    """A small chapter that passes every check: a dawn arc, a flower of the place by a paw mark,
    a latch trigger on its local hour, and a lever that completes once the flower opened."""
    return {
        "format": 1, "id": "vfix", "meta": {"title": "vfix_title"},
        "time": {"mode": "arc", "arc": [5.0, 8.0], "start": 6.0, "goal": 6.0, "astrolabe": True},
        "sky": {},
        "rail": {"nodes": [{"id": "n0", "pos": [0, 0, 0]}, {"id": "n1", "pos": [30, 0, 0]},
                           {"id": "p_flower", "pos": [10, 0, 1.0]}],
                 "segments": [{"id": "s0", "a": "n0", "b": "n1"},
                              {"id": "s_paw", "a": "n0", "b": "p_flower", "who": "companion"}]},
        "start": {"at": "n0", "lokum": "follow", "lokum_flame": False, "matches": True},
        "props": [{"id": "flower", "asset": "tmp_flower", "at": [10, 0, 2.0], "of_place": True,
                   "hour_anchor": [10, 0.5, 2.0],
                   "binds": [{"param": "scale_y", "by": "here", "keys": [[5.5, 0.2], [5.75, 1.0], [8.25, 1.0], [8.5, 0.2]],
                              "interp": "linear"}]}],
        "spots": [{"id": "paw", "kind": "stay", "at": {"seg": "s0", "x": 10.0}, "goal": "p_flower", "icon": "paw"}],
        "vars": {"bloomed": 0, "done_flag": 0},
        "triggers": [
            {"id": "bloom", "when": "hour_at(flower, 5.75, 8.5)", "do": [{"do": "set", "var": "bloomed", "value": 1}]},
            {"id": "fin", "when": "done_flag", "do": [{"do": "complete"}]}],
        "interactables": [{"id": "lever", "at": {"seg": "s0", "x": 2.0}, "if": "bloomed",
                           "do": [{"do": "set", "var": "done_flag", "value": 1}]}],
        "hints": [{"if": "!bloomed", "target": "flower", "spot": "paw"}],
    }


def prop(id_, x, z=2.0, y=0.0, **kw):
    d = {"id": id_, "asset": "tmp_box", "at": [x, y, z]}
    d.update(kw)
    return d


def flower(id_, x, z=2.0):
    return {"id": id_, "asset": "tmp_flower", "at": [x, 0, z], "of_place": True, "hour_anchor": [x, 0.5, z],
            "binds": [{"param": "scale_y", "by": "here", "keys": [[5.5, 0.2], [5.75, 1.0], [8.25, 1.0], [8.5, 0.2]], "interp": "linear"}]}


def when(c, expr):
    c["triggers"][0]["when"] = expr


def fixtures():
    f = {}
    # V1 latches move forward.
    p = base()
    p["interactables"].append({"id": "retry", "at": {"seg": "s0", "x": 4.0}, "once": False,
                               "do": [{"do": "set", "var": "done_flag", "value": 1}]})
    n = base()
    n["interactables"].append({"id": "retry", "at": {"seg": "s0", "x": 4.0}, "once": False,
                               "do": [{"do": "reset", "var": "bloomed"}]})
    f["v01"] = (p, n)
    # V2 local-hour results latch.
    p = base()
    n = base()
    n["triggers"][0]["rearm"] = True
    f["v02"] = (p, n)
    # V3 every player flame can be put out or rekindled.
    p = base()
    p["props"].append(prop("lamp", 25, flame={"point": [0, 2, 0], "reach": 1.0}))
    n = base()
    n["props"].append(prop("lamp", 25, flame={"point": [0, 2, 0], "reach": 1.0, "snuff": "never", "light_by": []}))
    f["v03"] = (p, n)
    # V4 fixed flames never block.
    p = base()
    p["props"].append(prop("lantern", 25, flame={"point": [0, 1.7, 0], "reach": 1.5, "lit": True, "hour": 18.783, "fixed": True}))
    n = base()
    n["props"].append(prop("lantern", 10, z=2.6, flame={"point": [0, 0.5, 0], "reach": 1.5, "lit": True, "hour": 18.783, "fixed": True}))
    f["v04"] = (p, n)
    # V5 Lokum can be rekindled: a matchbox.
    p = base()
    p["start"]["matches"] = False
    p["interactables"].append({"id": "matchbox", "at": {"seg": "s0", "x": 1.0}, "do": [{"do": "set", "var": "lale.matches", "value": 1}]})
    n = base()
    n["start"]["matches"] = False
    f["v05"] = (p, n)
    # V6 witness hours exist.
    p = base()
    n = base()
    when(n, "hour_at(flower, 13.0, 14.0)")
    f["v06"] = (p, n)
    # V7 witness placements exist (Noon only through a lens: Lokum must bring it).
    p = base()
    when(p, "hour_at(flower, 8.5, 15.5)")
    p["triggers"].append({"id": "gift", "when": "t >= 0", "do": [{"do": "lens", "lens": "noon"}]})
    n = copy.deepcopy(p)
    n["spots"] = []
    n["hints"] = [{"if": "!bloomed", "target": "flower"}]
    f["v07"] = (p, n)
    # V8 conjunctions are separable.
    p = base()
    p["props"] = [flower("fa", 5.0), flower("fb", 20.0)]
    p["rail"]["nodes"] += [{"id": "pa", "pos": [5, 0, 1.0]}, {"id": "pb", "pos": [20, 0, 1.0]}]
    p["rail"]["segments"] += [{"id": "s_pa", "a": "n0", "b": "pa", "who": "companion"},
                              {"id": "s_pb", "a": "n0", "b": "pb", "who": "companion"}]
    p["spots"] = [{"id": "paw_a", "kind": "stay", "at": {"seg": "s0", "x": 5.0}, "goal": "pa"},
                  {"id": "paw_b", "kind": "stay", "at": {"seg": "s0", "x": 20.0}, "goal": "pb"}]
    p["hints"] = []
    when(p, "hour_at(fa, 5.75, 8.5) && hour_at(fb, 4.0, 5.75)")
    n = copy.deepcopy(p)
    n["props"] = [flower("fa", 9.6), flower("fb", 10.4)]
    n["spots"] = [{"id": "paw", "kind": "stay", "at": {"seg": "s0", "x": 10.0}, "goal": "p_flower"}]
    f["v08"] = (p, n)
    # V9 lens order: a window only a later chapter's lens reaches.
    p = base()
    when(p, "hour_at(flower, 8.5, 15.5)")
    p["triggers"].append({"id": "gift", "when": "t >= 0", "do": [{"do": "lens", "lens": "noon"}]})
    n = base()
    when(n, "hour_at(flower, 8.5, 15.5)")
    f["v09"] = (p, n)
    # V10 toys never decide.
    p = base()
    p["props"].append(dict(flower("toy", 25.0), lale_shade=True))
    n = base()
    n["props"][0]["lale_shade"] = True
    f["v10"] = (p, n)
    # V11 hour gates are entry-tested and open at some hour.
    p = base()
    p["rail"]["nodes"].append({"id": "n2", "pos": [40, 0, 0]})
    p["rail"]["segments"].append({"id": "s_dawn", "a": "n1", "b": "n2", "open_if": "hour_in(5.75, 8.0)"})
    n = base()
    n["interactables"][0]["if"] = "bloomed && hour_at(flower, 5.75, 8.5)"
    f["v11"] = (p, n)
    # V12 rooms are sane.
    p = base()
    p["zones"] = [{"id": "hall", "box": [[100, -1, -2], [110, 5, 5]], "room": True},
                  {"id": "shed", "box": [[120, -1, -2], [130, 5, 5]], "room": True}]
    n = base()
    n["zones"] = [{"id": "hall", "box": [[100, -1, -2], [110, 5, 5]], "room": True},
                  {"id": "shed", "box": [[105, -1, -2], [130, 5, 5]], "room": True}]
    f["v12"] = (p, n)
    # V13 budget: at most 24 flames that can burn at once.
    p = base()
    p["props"] += [prop("lamp%02d" % i, 40 + i, flame={"point": [0, 2, 0], "reach": 0.5}) for i in range(10)]
    n = base()
    n["props"] += [prop("lamp%02d" % i, 40 + i, flame={"point": [0, 2, 0], "reach": 0.5}) for i in range(24)]
    f["v13"] = (p, n)
    # V14 canonical reset: a lamp that, once lit with the wrong hour, can never change again (no
    # paw mark: a settled Lokum with dawn would out-rank it and reset the puzzle).
    p = base()
    p["spots"] = []
    p["hints"] = []
    p["props"].append(prop("lamp", 10, z=2.4, flame={"point": [0, 1.0, 0], "reach": 1.5, "light_by": ["lokum"],
                                                       "catch_if": "between(kindle_hour, 4.0, 5.74)"}))
    n = copy.deepcopy(p)
    n["props"][-1]["flame"]["snuff"] = "never"
    f["v14"] = (p, n)
    # V15 the glass tells the truth: windows on band edges.
    p = base()
    n = base()
    when(n, "hour_at(flower, 6.0, 8.5)")
    f["v15"] = (p, n)
    # V16 every visible open flame is a flame prop.
    p = base()
    p["props"].append(prop("fire", 25, asset="tst_open_flame", flame={"point": [0, 0.5, 0], "reach": 1.0}))
    n = base()
    n["props"].append(prop("fire", 25, asset="tst_open_flame"))
    f["v16"] = (p, n)
    # V17 beams hit their progress targets at some reachable wheel step.
    p = base()
    p["props"].append(prop("lamp", 28, flame={"point": [0, 2, 0], "reach": 1.0}))
    p["vars"].update({"wheel": 0, "lit_buoy": 0})
    p["puzzles"] = [{"id": "sweep", "kind": "beam", "plane": "xz", "plane_y": 4.0,
                     "source": {"pos": [50, 2], "dir": 45, "dir_var": "wheel", "step": 15},
                     "hour": {"from": "lamp", "half_width": 0.5, "spread": 0.03},
                     "targets": [{"id": "buoy", "pos": [50, 30], "radius": 2.0}], "max_length": 60, "color": "band"}]
    p["interactables"] += [{"id": "turn", "at": {"seg": "s0", "x": 28.0}, "once": False,
                            "do": [{"do": "add", "var": "wheel", "value": 1, "mod": 8}]}]
    p["triggers"].append({"id": "caught", "when": "sweep.buoy", "do": [{"do": "set", "var": "lit_buoy", "value": 1}]})
    p["interactables"][0]["if"] = "bloomed && lit_buoy"
    n = copy.deepcopy(p)
    n["puzzles"][0]["source"]["step"] = 10
    f["v17"] = (p, n)
    # V18 no edge jitter: the settled pool reaches the flower 2.95 m away (reach 3.0).
    p = base()
    n = base()
    n["props"][0]["hour_anchor"] = [10, 0.55, 3.95]
    n["props"][0]["at"] = [10, 0, 3.95]
    f["v18"] = (p, n)
    return f


def main():
    os.makedirs(OUT, exist_ok=True)
    for code, (p, n) in sorted(fixtures().items()):
        for kind, c in (("pass", p), ("fail", n)):
            c = copy.deepcopy(c)
            c["id"] = "%s_%s" % (code, kind)
            with open(os.path.join(OUT, "%s_%s.json" % (code, kind)), "w", encoding="utf-8") as fh:
                json.dump(c, fh, indent=1)
                fh.write("\n")
    print("wrote %d fixture pairs to %s" % (len(fixtures()), OUT))


if __name__ == "__main__":
    main()
