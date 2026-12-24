#!/usr/bin/env python3
"""ctest evaluate_scorer (Stage 690, docs/EVALUATION.md §4 to §7): the engine's evaluation's scorer, tools/evaluate.py.

Its numbers (Wilson's interval, E, a case's E of several readings, an expression of readings), and its rules: a run is
scored only frozen as it is; a bench that does not open is not frozen; a validation case is frozen once; the
development set prints no share; a validation set prints its headline with what the 60 do not cover; the test set
prints its total and nothing of a case; a gap counts as not reproduced. One real case is played through chem_tool.

  test_evaluate.py CHEM_TOOL
"""
import contextlib
import io
import json
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import evaluate  # noqa: E402

ROOT = os.path.dirname(HERE)
RUNS = os.path.join(ROOT, "docs", "evaluation", "runs")


def near(a, b, tol):
    assert abs(a - b) <= tol, (a, b)


def refused(f, *args):
    try:
        f(*args)
    except evaluate.Refused as e:
        return str(e)
    raise AssertionError("not refused")


def run_main(argv):
    out, err = io.StringIO(), io.StringIO()
    with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
        code = evaluate.main(argv)
    return code, out.getvalue(), err.getvalue()


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    tool = argv[1]
    # ---- the numbers
    lo, hi = evaluate.wilson(12, 24)
    near(lo, 0.313, 0.002)  # §4: at half reproduced, 31 to 69 %
    near(hi, 0.687, 0.002)
    assert evaluate.wilson(0, 0) == (0.0, 1.0)
    near(evaluate.e_of(1.1, 1.0, 0.06, 0.08), 1.0, 1e-12)
    near(evaluate.case_e([3.0, -4.0]), -(12.5 ** 0.5), 1e-12)  # the root mean square, the mean's sign
    tables = {"a x": 2.0, "b y": 8.0}
    near(evaluate.worked_out("{a x} * 3 + ln(exp({b y}))", tables), 14.0, 1e-12)
    near(evaluate.worked_out("{a x} - {a x @ before}", tables, lambda note: {"a x": 0.5}), 1.5, 1e-12)
    assert "no reading" in refused(evaluate.worked_out, "{c z}", tables)
    assert "not an expression" in refused(evaluate.worked_out, "__import__('os')", tables)
    assert "not an expression" in refused(evaluate.worked_out, "{a x}.real", tables)
    # ---- the rules, on a copy of the runs with a list of cases made for the test
    with tempfile.TemporaryDirectory() as d:
        runs = os.path.join(d, "runs")
        os.mkdir(runs)
        base = "pure-water-conductivity-closed"
        for suffix in (".json", ".session.json", ".bench.json"):
            shutil.copy(os.path.join(RUNS, base + suffix), os.path.join(runs, base + suffix))
        run = json.load(open(os.path.join(runs, base + ".json")))
        cases = {"format": "chem-evaluation-cases/1", "cases": []}

        def case(name, which):
            cases["cases"].append({"name": name, "set": which})

        def as_case(name):
            r = dict(run, case=name)
            json.dump(r, open(os.path.join(runs, name + ".json"), "w"))

        case(base, "development")
        for name, which in (("v1", "validation"), ("v2", "validation"), ("t1", "test")):
            case(name, which)
            as_case(name)
        case("g1", "validation")
        json.dump({"format": evaluate.FORMAT, "case": "g1", "gap": {"kind": "species", "what": "a solvent the lab has not"}}, open(os.path.join(runs, "g1.json"), "w"))
        case("bad", "validation")
        bench = json.load(open(os.path.join(runs, base + ".bench.json")))
        bench["items"][0]["volume_ml"] = 123  # (no such bottle)
        json.dump(bench, open(os.path.join(runs, "bad.bench.json"), "w"))
        json.dump(dict(json.load(open(os.path.join(runs, base + ".session.json"))), bench="bad.bench.json"), open(os.path.join(runs, "bad.session.json"), "w"))
        json.dump(dict(run, case="bad", session="bad.session.json"), open(os.path.join(runs, "bad.json"), "w"))
        cases_path = os.path.join(d, "cases.json")
        json.dump(cases, open(cases_path, "w"))
        common = ["--runs", runs, "--cases", cases_path, "--tool", tool]
        # scored only frozen
        code, out, err = run_main(["score", "v1"] + common)
        assert code == 1 and "freeze it before its first run" in err, err
        # a bench that does not open is not frozen, and nothing of it is played
        code, out, err = run_main(["freeze", "bad"] + common)
        assert code == 1 and "the run failed" in err, err
        os.remove(os.path.join(runs, "bad.json"))
        code, out, err = run_main(["freeze", base, "v1", "v2", "t1", "g1"] + common)
        assert code == 0, err
        code, out, err = run_main(["check"] + common)
        assert code == 0 and "0 refused" in out, out
        # a validation case is frozen once; a development case again with why
        run_v1 = json.load(open(os.path.join(runs, "v1.json")))
        run_v1["readings"][0]["measured"] = 0.056
        json.dump(run_v1, open(os.path.join(runs, "v1.json"), "w"))
        code, out, err = run_main(["freeze", "v1"] + common)
        assert code == 1 and "frozen once" in err, err
        code, out, err = run_main(["score", "v1"] + common)
        assert code == 1 and "not frozen as it is" in err, err
        # (Stage 707) mended before any reading of it, with why; never after
        code, out, err = run_main(["freeze", "v1", "--again", "written wrong"] + common)
        assert code == 0, err
        assert json.load(open(os.path.join(runs, "frozen.json")))["cases"]["v1"]["history"][0]["why"] == "written wrong"
        as_case("v1")
        code, out, err = run_main(["freeze", "v1", "--again", "back as it was"] + common)
        assert code == 0, err
        dev = json.load(open(os.path.join(runs, base + ".json")))
        dev["readings"][0]["measured"] = 0.0551
        json.dump(dev, open(os.path.join(runs, base + ".json"), "w"))
        code, out, err = run_main(["freeze", base] + common)
        assert code == 1 and "--again" in err, err
        code, out, err = run_main(["freeze", base, "--again", "a test"] + common)
        assert code == 0, err
        frozen = json.load(open(os.path.join(runs, "frozen.json")))
        assert frozen["cases"][base]["history"][0]["why"] == "a test"
        # the development set: its cases, no share
        code, out, err = run_main(["score", "--set", "development"] + common)
        assert code == 0, err
        assert base in out and "no share for the development set" in out and "%" not in out, out
        code, out, err = run_main(["score", "--set", "development", "--json"] + common)
        assert code == 0 and "summary" not in json.loads(out), out
        # the validation set: its headline with what the 60 do not cover; a gap counts as not reproduced
        code, out, err = run_main(["score", "--set", "validation"] + common)
        assert json.load(open(os.path.join(runs, "frozen.json")))["cases"]["v1"].get("read"), "a validation case scored is read"
        assert code == 0, err
        assert "validation: 2 of 3 reproduced, 67 %" in out, out
        assert evaluate.NOT_COVERED in out
        assert "g1" in out and "gap (species)" in out
        run_v1 = json.load(open(os.path.join(runs, "v1.json")))
        run_v1["readings"][0]["measured"] = 0.057
        json.dump(run_v1, open(os.path.join(runs, "v1.json"), "w"))
        code, out, err = run_main(["freeze", "v1", "--again", "after its reading"] + common)
        assert code == 1 and "it was read on" in err, err
        as_case("v1")
        # (Stage 831; the user, question 421: A) a read validation case's harness mended: its workings alone, both scores kept
        run_v1 = json.load(open(os.path.join(runs, "v1.json")))
        run_v1["readings"][0]["measured"] = 0.057
        json.dump(run_v1, open(os.path.join(runs, "v1.json"), "w"))
        code, out, err = run_main(["freeze", "v1", "--harness", "what was measured", "--e-before", "0.5"] + common)
        assert code == 1 and "working alone" in err, err
        as_case("v1")
        run_v1 = json.load(open(os.path.join(runs, "v1.json")))
        before = run_v1["readings"][0]["value"]
        run_v1["readings"][0]["value"] = "(" + before + ") * 1"
        json.dump(run_v1, open(os.path.join(runs, "v1.json"), "w"))
        code, out, err = run_main(["freeze", "v1", "--harness", "read at the wrong moment"] + common)
        assert code == 1 and "--e-before" in err, err
        code, out, err = run_main(["freeze", "v1", "--harness", "read at the wrong moment", "--e-before", "0.5"] + common)
        assert code == 0, err
        v1 = json.load(open(os.path.join(runs, "frozen.json")))["cases"]["v1"]
        last = v1["history"][-1]
        assert "read" not in v1 and last["why"] == "harness: read at the wrong moment" and last["read"], v1
        assert last["values_before"] == [before] and last["values_after"] == ["(" + before + ") * 1"] and last["E_before"] == 0.5, last
        code, out, err = run_main(["score", "v1"] + common)
        assert code == 0, err
        v1 = json.load(open(os.path.join(runs, "frozen.json")))["cases"]["v1"]
        assert v1.get("read") and "E_after" in v1["history"][-1], v1
        # (Stage 844; the user, 2026-12-22) a read validation case's setup mended to the paper's: the run's other parts change
        run_v1 = json.load(open(os.path.join(runs, "v1.json")))
        run_v1["simplifications"] = run_v1.get("simplifications", []) + ["closed and insulated, as the paper's"]
        json.dump(run_v1, open(os.path.join(runs, "v1.json"), "w"))
        code, out, err = run_main(["freeze", "v1", "--harness", "a setup", "--e-before", "0.5"] + common)
        assert code == 1 and "working alone" in err, err
        code, out, err = run_main(["freeze", "v1", "--setup", "not the paper's vessel"] + common)
        assert code == 1 and "--e-before" in err, err
        code, out, err = run_main(["freeze", "v1", "--setup", "not the paper's vessel", "--e-before", "0.7"] + common)
        assert code == 0, err
        v1 = json.load(open(os.path.join(runs, "frozen.json")))["cases"]["v1"]
        last = v1["history"][-1]
        assert "read" not in v1 and last["why"] == "setup: not the paper's vessel" and last["read"] and last["E_before"] == 0.7, v1
        assert last["parts_before"] != last["parts_after"] and v1["parts"] == last["parts_after"], last
        code, out, err = run_main(["score", "v1"] + common)
        assert code == 0, err
        v1 = json.load(open(os.path.join(runs, "frozen.json")))["cases"]["v1"]
        assert v1.get("read") and "E_after" in v1["history"][-1], v1
        json.dump(dict(run, case="t1", readings=[dict(run["readings"][0], value="(" + before + ") * 1")] + run["readings"][1:]),
                  open(os.path.join(runs, "t1.json"), "w"))
        code, out, err = run_main(["freeze", "t1", "--harness", "a test case", "--e-before", "0.5"] + common)
        assert code == 1 and "validation case alone" in err, err
        code, out, err = run_main(["freeze", "t1", "--setup", "a test case", "--e-before", "0.5"] + common)
        assert code == 1 and "validation case alone" in err, err
        as_case("t1")
        # (Stage 1112) a read gap the engine has since closed, made a run by --setup: it has no score to give
        json.dump(dict(run, case="g1"), open(os.path.join(runs, "g1.json"), "w"))
        code, out, err = run_main(["freeze", "g1", "--setup", "the engine holds the solvent now"] + common)
        assert code == 0, err
        g1 = json.load(open(os.path.join(runs, "frozen.json")))["cases"]["g1"]
        assert "read" not in g1 and g1["history"][-1]["E_before"] is None, g1
        json.dump({"format": evaluate.FORMAT, "case": "g1", "gap": {"kind": "species", "what": "a solvent the lab has not"}}, open(os.path.join(runs, "g1.json"), "w"))
        code, out, err = run_main(["freeze", "g1", "--setup", "a gap again", "--e-before", "0.5"] + common)
        assert code == 0, err
        # the test set: its total, nothing of a case
        code, out, err = run_main(["score", "--set", "test"] + common)
        assert code == 0, err
        assert "test: 1 of 1 reproduced" in out and "t1" not in out and "conductivity" not in out and evaluate.NOT_COVERED in out, out
        code, out, err = run_main(["score", "--set", "test", "--json"] + common)
        j = json.loads(out)
        assert j["results"] == [] and j["summary"]["cases"] == 1, out
        # mixed sets: no share
        code, out, err = run_main(["score"] + common)
        assert code == 0 and "no share" in out and "reproduced, " not in out, out
    # ---- the published runs: every one well formed and frozen as it is
    code, out, err = run_main(["check", "--tool", tool])
    assert code == 0, out + err
    print("evaluate_scorer: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
