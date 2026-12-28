#!/usr/bin/env python3
"""(Stage 1443) The living docs cite only tests that exist: a test named in backticks in GAME_SPEC.md, docs/ARCHITECTURE.md,
docs/WORKFLOW.md, docs/DATA_SOURCES.md, docs/SESSIONS.md or docs/roadmap/REQUIREMENTS.md (`prefix: words`, three words at least, the prefix one a
doctest TEST_CASE in native/tests/ has) is the start of a TEST_CASE's name there. A citation may end in "..." or "…" (the
rest left out) or with its "(Stage N)". The TDDs are each a stage's own record and are not read. And the map names every
header: each public header (native/*/include/, native/hosts/*/) is named in docs/ARCHITECTURE.md (its "The map", Stage 601).

    python3 -I tools/check_doc_tests.py              # the ctest doc_test_names
    python3 -I tools/check_doc_tests.py --self-test  # doc_test_names_self_test
"""
import difflib
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DOCS = ["GAME_SPEC.md", "docs/ARCHITECTURE.md", "docs/WORKFLOW.md", "docs/DATA_SOURCES.md", "docs/SESSIONS.md",
        "docs/roadmap/REQUIREMENTS.md"]
TESTS = ["native/tests", "native/tests/game"]
# a backticked span with a test's prefix that is no test's name: what a tool prints, or a file's form
NOT_TESTS = (
    "step cost: N instructions",  # what make step-cost prints (docs/WORKFLOW.md)
)
CASE = re.compile(r'^\s*(?:TEST_CASE|SCENARIO)\s*\(\s*((?:"(?:[^"\\]|\\.)*"\s*)+)', re.M)


def norm(s):
    return re.sub(r"\s+", " ", s).strip()


def names_of(sources):
    """Every TEST_CASE's name in the sources (their texts), its pieces joined."""
    out = []
    for text in sources:
        for m in CASE.finditer(text):
            out.append(norm("".join(re.findall(r'"((?:[^"\\]|\\.)*)"', m.group(1))).replace('\\"', '"')))
    return out


def citations(doc):
    """(line, text) of each backticked span in the doc that reads as `prefix: words`, fenced code left out."""
    out, fenced, para, start = [], False, [], 0
    lines = doc.splitlines() + [""]
    for i, line in enumerate(lines, 1):
        if line.lstrip().startswith("```"):
            fenced = not fenced
            para = []
            continue
        if fenced:
            continue
        if line.strip():
            if not para:
                start = i
            para.append(line)
            continue
        text = " ".join(l.strip() for l in para)
        for m in re.finditer(r"`([a-z][a-z_0-9 ]*: [A-Za-z][^`]*)`", text):
            out.append((start, norm(m.group(1))))
        para = []
    return out


def missing(doc, names):
    """The doc's citations of a test prefix that start no test's name."""
    prefixes = {n.split(":", 1)[0] for n in names if ":" in n}
    bad = []
    for line, c in citations(doc):
        if c.split(":", 1)[0] not in prefixes or c.startswith(NOT_TESTS) or len(c.split(":", 1)[1].split()) < 3:
            continue  # (a field and its value, `debug: false`, is no test's name)
        want = re.split(r"\s*(?:…|\.\.\.)", c, maxsplit=1)[0]
        want = re.sub(r"\s*\(Stages? [^)]*\)$", "", want).rstrip(" ,;")
        if not any(n.startswith(want) for n in names):
            bad.append((line, c))
    return bad


HEADERS = ["native/core/include/chem", "native/game/include/lab", "native/tables/include/chemdata", "native/capi/include",
           "native/hosts/godot", "native/hosts/headless", "native/hosts/chemsim"]


def unmapped(architecture, headers):
    """The headers (paths) whose file name docs/ARCHITECTURE.md never names."""
    return [h for h in headers if not re.search(r"(?<![\w.])" + re.escape(os.path.basename(h)) + r"(?![\w])", architecture)]


def nearest(citation, names):
    """The test whose name is most like the citation (of those with its prefix), for whoever mends it on a train."""
    prefix = citation.split(":", 1)[0] + ":"
    same = [n for n in names if n.startswith(prefix)]
    got = difflib.get_close_matches(citation, [n[: len(citation) + 20] for n in same], n=1, cutoff=0.0)
    return next((n for n in same if got and n.startswith(got[0])), "")


def self_test():
    names = names_of(['TEST_CASE("kinetics: halving the step at least halves the error (Stage 615)") {}',
                      'TEST_CASE("demo: the session reproduces its golden record, "\n\t"and its results (Stage 68)") {}'])
    assert names[1] == "demo: the session reproduces its golden record, and its results (Stage 68)", names
    doc = ("A cited one, `kinetics: halving the step at least halves the error`, and its stage\n"
           "`kinetics: halving the step at least halves the error (Stage 615)`; one cut short\n"
           "`demo: the session reproduces…`, one over two lines `demo: the session reproduces its\n"
           "golden record`.\n\n"
           "A test gone: `kinetics: halving the step halves the error`; one that never was `demo: a lab is a lab`;\n"
           "a form, not a test: `level: {id, sha256}`, a field `demo: false`, and a prefix no test has `nobody: says this`.\n\n"
           "```\n`demo: in a fence is not read`\n```\n")
    bad = missing(doc, names)
    assert [c for _, c in bad] == ["kinetics: halving the step halves the error", "demo: a lab is a lab"], bad
    assert bad[0][0] == 6, bad
    assert nearest(bad[0][1], names).startswith("kinetics: halving the step at least"), nearest(bad[0][1], names)  # (its paragraph's first line)
    assert unmapped("`lab.hpp` (a lab), `ui.hpp`", ["a/lab.hpp", "a/ui.hpp", "a/sublab.hpp", "a/lab.hpp.in"]) == ["a/sublab.hpp", "a/lab.hpp.in"]
    # (Stage 1497) a doc or a folder of its lists that is gone is said by name, not a traceback
    import tempfile
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, "here"))
        open(os.path.join(d, "a.md"), "w").close()
        said = gone(d, ["a.md", "b.md"], ["here", "there"], ["here/inc"])
        assert said == ["b.md (DOCS)", "there (TESTS)", "here/inc (HEADERS)"], said
        assert gone(d, ["a.md"], ["here"], []) == []
    print("doc_test_names: self-test ok")
    return 0


def gone(root, docs, tests, headers):
    """(Stage 1497) The docs and folders this check lists that are not there, each with its list's name: one renamed or
    deleted gave a traceback, whose last line named neither the list nor the fix."""
    return ([f"{p} (DOCS)" for p in docs if not os.path.isfile(os.path.join(root, p))]
            + [f"{p} (TESTS)" for p in tests if not os.path.isdir(os.path.join(root, p))]
            + [f"{p} (HEADERS)" for p in headers if not os.path.isdir(os.path.join(root, p))])


def main(argv):
    if "--self-test" in argv:
        return self_test()
    lost = gone(ROOT, DOCS, TESTS, HEADERS)
    if lost:
        for p in lost:
            print(f"doc_test_names: !! {p.split(' (')[0]} is gone: tools/check_doc_tests.py's {p.split(' (')[1][:-1]} names it; "
                  f"name it as it is now, or take it off that list")
        print(f"doc_test_names: {len(lost)} of the docs and folders it reads are gone: nothing else judged")
        return 1
    sources = []
    for d in TESTS:
        for f in sorted(os.listdir(os.path.join(ROOT, d))):
            if f.endswith(".cpp"):
                with open(os.path.join(ROOT, d, f), encoding="utf-8", errors="replace") as fh:
                    sources.append(fh.read())
    names = names_of(sources)
    failed = 0
    for rel in DOCS:
        with open(os.path.join(ROOT, rel), encoding="utf-8") as fh:
            for line, c in missing(fh.read(), names):
                near = nearest(c, names)
                print(f"{rel}:{line}: no test is named `{c}`" + (f"; the nearest: `{near}`" if near else ""))
                failed += 1
    headers = []
    for d in HEADERS:
        for f in sorted(os.listdir(os.path.join(ROOT, d))):
            if f.endswith((".hpp", ".h")):
                headers.append(f"{d}/{f}")
    with open(os.path.join(ROOT, "docs/ARCHITECTURE.md"), encoding="utf-8") as fh:
        lost = unmapped(fh.read(), headers)
    for h in lost:
        print(f"docs/ARCHITECTURE.md: the map does not name {h}")
    failed += len(lost)
    print(f"doc_test_names: {len(names)} tests, {len(DOCS)} docs, {len(headers)} headers; {failed} citations of no test or headers unnamed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
