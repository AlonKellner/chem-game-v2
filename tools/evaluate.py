#!/usr/bin/env python3
"""The engine's evaluation: its scorer (Stage 690; docs/EVALUATION.md §4 to §7, docs/TDD_690_EVALUATION_SCORER.md).

A case's run is a file of docs/evaluation/runs/ (chem-evaluation-run/1): the session that plays it (chem-session/1, its
bench beside it), what is read and how it is worked out from the instruments' readings, what was measured and its U95,
the published conditions' ends, and the plain textbook result (the baseline), all written from the paper before the
case is first run. Or, in place of the session, the gap that stops it (§5).

  evaluate.py freeze CASE... [--runs DIR] [--again WHY]   each run's files hashed into DIR's frozen.json, before its first run
  evaluate.py freeze CASE --harness WHY --e-before E      a read validation case's workings mended (Stage 831), both scores logged
  evaluate.py freeze CASE --setup WHY --e-before E        a read validation case's setup mended to the paper's (Stage 844), both logged
                                                          (a gap closed since has no score: no --e-before, Stage 1112)
  evaluate.py check [--runs DIR]                         every run's file well formed, and frozen as it is
  evaluate.py score [CASE...] [--runs DIR] [--cases FILE] [--tool CHEM_TOOL] [--set development|validation|test] [--json]

A run is played by `chem_tool converge SESSION 0` (the lab's own guided steps), again at each condition's ends, and
again at half the guide's limits. No share is printed for the development set (§4); the test set prints its total
alone (§7).
"""
import argparse
import ast
import datetime
import hashlib
import json
import math
import operator
import os
import re
import statistics
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNS = os.path.join(ROOT, "docs", "evaluation", "runs")
CASES = os.path.join(ROOT, "docs", "evaluation", "cases.json")
TOOL = os.path.join(ROOT, "native", "build-core", "chem_tool")
FORMAT = "chem-evaluation-run/1"
GAP_KINDS = ("species", "reaction", "process", "instrument", "range")
# §4: what the 60 do not cover, said beside the headline wherever it is printed
NOT_COVERED = ("Not covered by the 60: optical rotation, refraction, surface tension, density, radioactivity, "
               "and nearly all adsorption. Leaving them out flatters the engine.")
# the guide's limits (lab.hpp, set_guide_limits): the lab's own, and halved for §4's half step
GUIDE = {"CHEM_GUIDE_K": 0.5, "CHEM_GUIDE_HIDDEN_K": 0.03, "CHEM_GUIDE_SHARE": 0.02, "CHEM_GUIDE_HIDDEN_SHARE": 0.01}


class Refused(Exception):
    pass


# ---- a reading's expression: numbers, the instruments' readings in braces, + - * / ** and a few functions

_OPS = {ast.Add: operator.add, ast.Sub: operator.sub, ast.Mult: operator.mul, ast.Div: operator.truediv, ast.Pow: operator.pow}
_FUNCS = {"log10": math.log10, "ln": math.log, "exp": math.exp, "sqrt": math.sqrt, "abs": abs}


def worked_out(expression, readings, other=None):
    """`expression` with each {item what} the reading of that name after its command (`readings`), and each
    {item what @ note} the reading after the command so noted (`other(note)`, its table)."""
    names = {}

    def name(m):
        key = m.group(1).strip()
        table = readings
        if "@" in key:
            key, note = (x.strip() for x in key.rsplit("@", 1))
            if other is None:
                raise Refused("no other command's readings here: " + m.group(0))
            table = other(note)
        if key not in table:
            raise Refused("no reading \"%s\" (there are %d, e.g. %s)" % (key, len(table), ", ".join(sorted(table)[:6])))
        names["r%d" % len(names)] = table[key]
        return "r%d" % (len(names) - 1)

    tree = ast.parse(re.sub(r"\{([^{}]+)\}", name, expression), mode="eval")

    def ev(n):
        if isinstance(n, ast.Expression):
            return ev(n.body)
        if isinstance(n, ast.Constant) and isinstance(n.value, (int, float)):
            return float(n.value)
        if isinstance(n, ast.Name) and n.id in names:
            return names[n.id]
        if isinstance(n, ast.BinOp) and type(n.op) in _OPS:
            return _OPS[type(n.op)](ev(n.left), ev(n.right))
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, ast.USub):
            return -ev(n.operand)
        if isinstance(n, ast.Call) and isinstance(n.func, ast.Name) and n.func.id in _FUNCS and len(n.args) == 1:
            return _FUNCS[n.func.id](ev(n.args[0]))
        raise Refused("not an expression of readings: %s" % expression)

    return ev(tree)


# ---- the numbers of §4

def wilson(k, n, z=1.959963984540054):
    """The 95 % interval of a share k/n (Wilson)."""
    if n == 0:
        return (0.0, 1.0)
    p = k / n
    d = 1 + z * z / n
    c = (p + z * z / (2 * n)) / d
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return (max(0.0, c - h), min(1.0, c + h))


def e_of(engine, measured, u, u_c):
    return (engine - measured) / math.sqrt(u * u + u_c * u_c)


def case_e(es):
    """A case's E: its one reading's, or the root mean square of several's (its sign: the mean's)."""
    if len(es) == 1:
        return es[0]
    rms = math.sqrt(sum(e * e for e in es) / len(es))
    return math.copysign(rms, sum(es))


# ---- the runs' files

def load(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def run_files(runs):
    return sorted(f for f in os.listdir(runs) if f.endswith(".json") and f != "frozen.json" and not f.endswith(".session.json") and not f.endswith(".bench.json"))


def files_of(runs, run):
    """The files a run is played from, by name: itself, its session and the session's bench."""
    out = [run["_file"]]
    if run.get("session"):
        session_path = os.path.join(runs, run["session"])
        out.append(os.path.relpath(session_path, runs))
        session = load(session_path)
        out.append(os.path.relpath(os.path.normpath(os.path.join(os.path.dirname(session_path), session["bench"])), runs))
    return out


def digest(runs, run):
    h = hashlib.sha256()
    for name in files_of(runs, run):
        with open(os.path.join(runs, name), "rb") as f:
            data = f.read()
        h.update(name.encode() + b"\0" + str(len(data)).encode() + b"\0" + data)
    return h.hexdigest()


def parts(runs, run):
    """(Stage 831) What a harness mend may not change: the run's file with each reading's working left out, and its
    session's and bench's files; and the workings themselves."""
    with open(os.path.join(runs, run["_file"]), encoding="utf-8") as f:
        own = json.load(f)
    values = [r.get("value") for r in own.get("readings", [])]
    for r in own.get("readings", []):
        r.pop("value", None)
    frame = hashlib.sha256(json.dumps(own, sort_keys=True).encode()).hexdigest()
    h = hashlib.sha256()
    for name in files_of(runs, run)[1:]:
        with open(os.path.join(runs, name), "rb") as f:
            data = f.read()
        h.update(name.encode() + b"\0" + str(len(data)).encode() + b"\0" + data)
    return {"frame": frame, "rest": h.hexdigest()}, values


def well_formed(run, cases):
    why = []
    if run.get("format") != FORMAT:
        why.append("format is not %s" % FORMAT)
    if run.get("case") not in cases:
        why.append("case \"%s\" is not in the list" % run.get("case"))
    gap = run.get("gap")
    if gap is not None:
        if gap.get("kind") not in GAP_KINDS or not gap.get("what"):
            why.append("a gap is {kind: one of %s, what}" % ", ".join(GAP_KINDS))
        if run.get("session"):
            why.append("a gap is not run: no session")
    else:
        if not run.get("session"):
            why.append("no session and no gap")
        reads = run.get("readings") or []
        if not reads:
            why.append("nothing read")
        for r in reads:
            for k in ("name", "after", "value", "measured", "U95"):
                if k not in r:
                    why.append("reading \"%s\" has no %s" % (r.get("name"), k))
            if not (isinstance(r.get("U95"), (int, float)) and r["U95"] > 0):
                why.append("reading \"%s\": U95 > 0" % r.get("name"))
        baseline = run.get("baseline") or {}
        if len(baseline.get("values") or []) != len(reads) or not baseline.get("how"):
            why.append("the baseline is {values: one a reading, how}, written before the first run")
        for c in run.get("conditions") or []:
            if not c.get("what") or not c.get("set") or "low" not in c or "high" not in c:
                why.append("a condition is {what, set: [{file: bench|session, pointer}], low, high}")
    return why


def frozen_of(runs):
    path = os.path.join(runs, "frozen.json")
    return load(path) if os.path.exists(path) else {"format": "chem-evaluation-frozen/1", "cases": {}}


# ---- a run played

def pointer_set(doc, pointer, value):
    parts = [p.replace("~1", "/").replace("~0", "~") for p in pointer.split("/")[1:]]
    at = doc
    for p in parts[:-1]:
        at = at[int(p)] if isinstance(at, list) else at[p]
    last = parts[-1]
    if isinstance(at, list):
        at[int(last)] = value
    else:
        at[last] = value


def opens(tool, session_path):
    """Whether the run's bench opens, and its script reads as commands: nothing of it played (§4: before its first run)."""
    play(tool, session_path, {}, script=[])


def play(tool, session_path, env_extra, changes=(), script=None):
    """`chem_tool converge SESSION 0`, its readings after each command: [ {key: value} ], one table a command."""
    session = load(session_path)
    if script is not None:
        session["script"] = script
    bench_path = os.path.normpath(os.path.join(os.path.dirname(session_path), session["bench"]))
    bench = load(bench_path)
    with tempfile.TemporaryDirectory() as d:
        for c in changes:
            pointer_set(bench if c["file"] == "bench" else session, c["pointer"], c["value"])
        with open(os.path.join(d, "bench.json"), "w") as f:
            json.dump(bench, f)
        session["bench"] = "bench.json"
        with open(os.path.join(d, "session.json"), "w") as f:
            json.dump(session, f)
        env = dict(os.environ, CHEM_CONVERGE_SHOW="*", **{k: str(v) for k, v in env_extra.items()})
        r = subprocess.run([tool, "converge", os.path.join(d, "session.json"), "0"], capture_output=True, text=True, env=env, stdin=subprocess.DEVNULL)
    if r.returncode != 0 or "failed:" in r.stdout:
        raise Refused("the run failed: " + (r.stdout + r.stderr).strip()[-400:])
    tables = [{} for _ in session["script"]]
    for line in r.stdout.splitlines():
        m = re.match(r"\s+\S+\s+command (\d+)\s+(.*?)\s+(\S+)$", line)
        if m:
            tables[int(m.group(1))][m.group(2)] = float(m.group(3))
    return session["script"], tables


def after_index(script, after):
    if isinstance(after, int):
        return after if after >= 0 else len(script) + after
    for k, c in enumerate(script):
        if c.get("note") == after:
            return k
    raise Refused("no command noted \"%s\"" % after)


def values_of(run, script, tables):
    return [worked_out(r["value"], tables[after_index(script, r["after"])], lambda note: tables[after_index(script, note)]) for r in run["readings"]]


def score_run(tool, runs, run):
    """A run's numbers, §4: the engine's value of each reading, U_c, E, the baseline's E, and the half step's move."""
    if run.get("gap"):
        return {"case": run["case"], "gap": run["gap"], "reproduced": False}
    session_path = os.path.join(runs, run["session"])
    script, tables = play(tool, session_path, {})
    engine = values_of(run, script, tables)
    spread = [0.0] * len(engine)
    for c in run.get("conditions") or []:
        worst = [0.0] * len(engine)
        for end in ("low", "high"):
            changes = [dict(s, value=c[end]) for s in c["set"]]
            _, t = play(tool, session_path, {}, changes)
            for i, v in enumerate(values_of(run, script, t)):
                worst[i] = max(worst[i], abs(v - engine[i]))
        spread = [math.hypot(a, b) for a, b in zip(spread, worst)]
    _, t_half = play(tool, session_path, {k: v / 2 for k, v in GUIDE.items()})
    half = values_of(run, script, t_half)
    out = {"case": run["case"], "readings": []}
    es, bs, faults = [], [], []
    for i, r in enumerate(run["readings"]):
        u, u_c = r["U95"], spread[i]
        e = e_of(engine[i], r["measured"], u, u_c)
        b = e_of(run["baseline"]["values"][i], r["measured"], u, u_c)
        moved = abs(half[i] - engine[i])
        if moved > u / 3:
            faults.append("%s moved %.4g at half the step (U/3 = %.4g)" % (r["name"], moved, u / 3))
        es.append(e)
        bs.append(b)
        out["readings"].append({"name": r["name"], "engine": engine[i], "measured": r["measured"], "U95": u, "U_c": u_c, "E": e,
                                "baseline": run["baseline"]["values"][i], "E_baseline": b, "half_step": half[i]})
    out["E"] = case_e(es)
    out["E_baseline"] = case_e(bs)
    out["reproduced"] = abs(out["E"]) <= 1.0
    out["baseline_reproduced"] = abs(out["E_baseline"]) <= 1.0
    out["faults"] = faults
    out["U_T"] = statistics.median(math.hypot(x["U95"], x["U_c"]) / abs(x["measured"]) if x["measured"] else float("inf") for x in out["readings"])
    out["within"] = all(abs(x["engine"] - x["measured"]) <= max(math.hypot(x["U95"], x["U_c"]), 0.05 * abs(x["measured"])) for x in out["readings"])
    return out


def summary(results):
    """§4's numbers of a set (validation or test): never asked of the development set."""
    n = len(results)
    k = sum(1 for r in results if r["reproduced"])
    ran = [r for r in results if not r.get("gap")]
    lo, hi = wilson(k, n)
    return {
        "cases": n, "reproduced": k, "share": k / n if n else 0.0, "interval95": [lo, hi],
        "ran": len(ran), "share_of_ran": (sum(1 for r in ran if r["reproduced"]) / len(ran)) if ran else 0.0,
        "share_within_U_or_5pc": (sum(1 for r in ran if r["within"]) / n) if n else 0.0,
        "median_abs_E": statistics.median(abs(r["E"]) for r in ran) if ran else None,
        "median_U_T": statistics.median(r["U_T"] for r in ran) if ran else None,
        "baseline_reproduced": sum(1 for r in ran if r["baseline_reproduced"]),
        "not_covered": NOT_COVERED,
    }


def summary_lines(s, name):
    lo, hi = s["interval95"]
    out = ["%s: %d of %d reproduced, %.0f %% (95 %%: %.0f to %.0f %%)" % (name, s["reproduced"], s["cases"], 100 * s["share"], 100 * lo, 100 * hi),
           "  " + s["not_covered"],
           "  of the %d it could run: %.0f %%; within U or 5 %%: %.0f %%; median |E| %s; median U_T %s; the baseline reproduced %d" % (
               s["ran"], 100 * s["share_of_ran"], 100 * s["share_within_U_or_5pc"],
               "-" if s["median_abs_E"] is None else "%.2f" % s["median_abs_E"],
               "-" if s["median_U_T"] is None else "%.1f %%" % (100 * s["median_U_T"]), s["baseline_reproduced"])]
    return out


# ---- the commands

def read_runs(runs, names, cases):
    out = []
    for f in run_files(runs):
        run = load(os.path.join(runs, f))
        run["_file"] = f
        if names and run.get("case") not in names:
            continue
        out.append(run)
    missing = set(names) - {r.get("case") for r in out}
    if missing:
        raise Refused("no run for: " + ", ".join(sorted(missing)))
    return out


def cmd_freeze(a, cases):
    frozen = frozen_of(a.runs)
    for run in read_runs(a.runs, a.case, cases):
        why = well_formed(run, cases)
        if why:
            raise Refused("%s: %s" % (run.get("case"), "; ".join(why)))
        name = run["case"]
        if run.get("session"):
            opens(a.tool, os.path.join(a.runs, run["session"]))  # (a bench that does not open is found here, not at its first run)
        sha = digest(a.runs, run)
        was = frozen["cases"].get(name)
        held, values = parts(a.runs, run)
        if was and was["sha256"] == sha:
            if "parts" not in was:  # (Stage 831) kept beside the whole's hash, from the files as they were frozen
                was["parts"], was["values"] = held, values
            print("%s: frozen already" % name)
            continue
        if was and a.setup:
            # (Stage 844; the user, 2026-12-22) a validation case's setup that does not match the paper's apparatus or
            # procedure, or has a bug (its or the engine's), mended after its reading: never a value set to the
            # experiment's own number. Its session, bench and workings may change; both setups' hashes and scores kept.
            if cases[name] != "validation":
                raise Refused("%s: --setup is for a validation case alone (a %s case is frozen once, §4)" % (name, cases[name]))
            # (Stage 1112) a gap the engine has since closed: its run was the gap alone, never played, so it has no score
            opened = not was.get("values") and len(was.get("files") or []) == 1
            if a.e_before is None and not opened:
                raise Refused("%s: --setup WHY needs --e-before E, the case's score before the mend" % name)
            if a.harness:
                raise Refused("%s: --setup or --harness, not both" % name)
            frozen["cases"][name] = dict(was, sha256=sha, at=datetime.date.today().isoformat(), files=files_of(a.runs, run),
                                         parts=held, values=values, history=was.get("history", []) + [{
                                             "sha256": was["sha256"], "at": was["at"], "why": "setup: " + a.setup,
                                             "read": was.get("read"), "parts_before": was.get("parts"), "parts_after": held,
                                             "values_before": was.get("values"), "values_after": values, "E_before": a.e_before}])
            frozen["cases"][name].pop("read", None)
            print("%s: its setup mended, frozen %s" % (name, sha[:12]))
            continue
        if was and a.harness:
            # (Stage 831; the user, 2026-12-22, the inbox's question 421: A) a validation case's harness error, a reading
            # taken at the wrong moment or of the wrong quantity, mended after its reading: its workings alone change
            if cases[name] != "validation":
                raise Refused("%s: --harness is for a validation case alone (a %s case is frozen once, §4)" % (name, cases[name]))
            if a.e_before is None:
                raise Refused("%s: --harness WHY needs --e-before E, the case's score before the mend" % name)
            if was.get("parts") != held:
                raise Refused("%s: --harness mends a reading's working alone; its setup, session, bench or what was "
                              "measured changed too (or its parts were never kept: freeze it unchanged first)" % name)
            frozen["cases"][name] = dict(was, sha256=sha, at=datetime.date.today().isoformat(), values=values,
                                         history=was.get("history", []) + [{
                                             "sha256": was["sha256"], "at": was["at"], "why": "harness: " + a.harness,
                                             "read": was.get("read"), "values_before": was.get("values"),
                                             "values_after": values, "E_before": a.e_before}])
            frozen["cases"][name].pop("read", None)
            print("%s: its harness mended, frozen %s" % (name, sha[:12]))
            continue
        if was and cases[name] != "development" and (was.get("read") or not a.again):
            # (Stage 707, the inbox's request 192) a case written wrong is mended, its reason kept, only before any reading
            raise Refused("%s: a %s case is frozen once (§4): its files changed since %s%s" % (name, cases[name], was["at"],
                          "; it was read on %s" % was["read"] if was.get("read") else "; --again WHY only before any reading of it"))
        if was and not a.again:
            raise Refused("%s: frozen at %s and changed since: --again WHY (a development case's fault of the method)" % (name, was["at"]))
        entry = {"sha256": sha, "at": datetime.date.today().isoformat(), "files": files_of(a.runs, run), "history": (was or {}).get("history", []),
                 "parts": held, "values": values}
        if was:
            entry["history"].append({"sha256": was["sha256"], "at": was["at"], "why": a.again})
        frozen["cases"][name] = entry
        print("%s: frozen %s" % (name, sha[:12]))
    with open(os.path.join(a.runs, "frozen.json"), "w", encoding="utf-8") as f:
        json.dump(frozen, f, indent=1, sort_keys=True)
        f.write("\n")
    return 0


def cmd_check(a, cases):
    frozen = frozen_of(a.runs)
    bad = 0
    for run in read_runs(a.runs, [], cases):
        why = well_formed(run, cases)
        was = frozen["cases"].get(run.get("case"))
        if not why and (was is None or was["sha256"] != digest(a.runs, run)):
            why.append("not frozen as it is (evaluate.py freeze)")
        if why:
            bad += 1
            print("%s: %s" % (run.get("case"), "; ".join(why)))
    print("%d runs, %d refused" % (len(run_files(a.runs)), bad))
    return 1 if bad else 0


def cmd_score(a, cases):
    frozen = frozen_of(a.runs)
    runs = read_runs(a.runs, a.case, cases)
    sets = {cases[r["case"]] for r in runs}
    if a.set:
        runs = [r for r in runs if cases[r["case"]] == a.set]
        sets = {a.set}
    results = []
    for run in runs:
        why = well_formed(run, cases)
        was = frozen["cases"].get(run["case"])
        if was is None or was["sha256"] != digest(a.runs, run):
            why.append("not frozen as it is: freeze it before its first run (§4)")
        if why:
            raise Refused("%s: %s" % (run["case"], "; ".join(why)))
        result = score_run(a.tool, a.runs, run)
        if cases[run["case"]] != "development" and not was.get("read"):
            was["read"] = datetime.date.today().isoformat()  # (Stage 707) read: never frozen again
            last = (was.get("history") or [{}])[-1]
            if last.get("why", "").startswith(("harness: ", "setup: ")) and "E_after" not in last:
                last["E_after"] = result.get("E")  # (Stage 831) both scores beside the mend
            with open(os.path.join(a.runs, "frozen.json"), "w", encoding="utf-8") as f:
                json.dump(frozen, f, indent=1, sort_keys=True)
                f.write("\n")
        results.append(dict(result, set=cases[run["case"]]))
    test = sets == {"test"}
    if a.json:
        out = {"results": [] if test else results}
        if sets <= {"validation"} or test:
            out["summary"] = summary(results)
        json.dump(out, sys.stdout, indent=1)
        print()
        return 0
    if not test:
        for r in results:
            if r.get("gap"):
                print("%-48s gap (%s): %s" % (r["case"], r["gap"]["kind"], r["gap"]["what"]))
                continue
            print("%-48s E %+.2f %s; the baseline's E %+.2f%s" % (r["case"], r["E"], "reproduced" if r["reproduced"] else "not reproduced", r["E_baseline"],
                                                                   "; FAULT: " + "; ".join(r["faults"]) if r["faults"] else ""))
            for x in r["readings"]:
                print("    %-40s engine %.6g, measured %.6g (U95 %.3g, U_c %.3g), E %+.2f; half the step %.6g" % (
                    x["name"], x["engine"], x["measured"], x["U95"], x["U_c"], x["E"], x["half_step"]))
    if sets == {"development"} or len(sets) > 1:
        print("(no share for the development set, §4)" if sets == {"development"} else "(sets mixed: no share; --set validation|test)")
    else:
        for line in summary_lines(summary(results), sets.pop()):
            print(line)
    return 0


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("command", choices=("freeze", "check", "score"))
    p.add_argument("case", nargs="*")
    p.add_argument("--runs", default=RUNS)
    p.add_argument("--cases", default=CASES, help="chem-evaluation-cases/1 (the sealed test set's own, where it is scored)")
    p.add_argument("--tool", default=TOOL)
    p.add_argument("--set", choices=("development", "validation", "test"))
    p.add_argument("--again", help="why a frozen case's files changed (a validation or test case only before any reading of it)")
    p.add_argument("--harness", help="(Stage 831) why a read validation case's reading was taken wrong: its workings alone mended")
    p.add_argument("--setup", help="(Stage 844) why a read validation case's setup did not match the paper's (or had a bug): its setup mended, never fitted")
    p.add_argument("--e-before", type=float, help="with --harness or --setup: the case's E before the mend")
    p.add_argument("--json", action="store_true")
    a = p.parse_args(argv)
    cases = {c["name"]: c["set"] for c in load(a.cases)["cases"]}
    try:
        return {"freeze": cmd_freeze, "check": cmd_check, "score": cmd_score}[a.command](a, cases)
    except Refused as e:
        print("evaluate: " + str(e), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
