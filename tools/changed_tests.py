"""What a stage changes of what main tests, listed by a program and ruled on by the Judge before it lands (Stage 1786,
docs/TDD_1786_REVIEWED_AFTER_LANDING.md; the user, 2026-12-31T16:22:39Z: no stage needs a review before landing; their older rule stands:
no test judges less without their word). It says nothing of which way a change goes: it lists too much rather than too little.

A place is one of these, of the stage against main:
- a line of a test's code changed or taken out (a case, a check, a number, a loop, a helper);
- in any other code a line that judges or holds a limit changed or taken out;
- a skip, a may_fail or a known wrong put in; an early way out (return; break; continue;) put into a test that stands;
- a record changed (a golden, a pace, a known wrong): one place a file.
Left out: blank lines and lines of comment alone, a re-indent, and a whole block (its braces closed, one at least) moved as it was."""
import fnmatch
import re

SKIPS = re.compile(r"should_fail|may_fail|skip|SKIP|KNOWN WRONG|known_wrong|\bWARN\w*\s*\(")
WAY_OUT = re.compile(r"\b(?:return|continue|break)\s*;|^\s*(?:return|continue|break|pass)\s*$|\bexit\s*\(")
CASE = re.compile(r"\bTEST_CASE\w*\s*\(|^\s*(?:def|func)\s+test")
SHOWN = 40  # lines of a record kept each side: the rest is its hash's

fits = lambda file, patterns: any(fnmatch.fnmatchcase(file, p) for p in patterns)


def bare(line):
    """Whether LINE holds nothing that runs: blank, or a comment alone. (A preprocessor line runs.)"""
    s = line.strip()
    return not s or s.startswith(("//", "*", "/*")) or bool(re.match(r"#(?!\s*(?:if|ifdef|ifndef|else|elif|endif|define|undef|include|pragma)\b)", s))


def parsed(diff):
    """The hunks of DIFF (git diff -U0 --no-renames): [{file, line, was, now}], lines stripped."""
    out, file, hunk = [], "", None
    for line in diff.splitlines():
        if line.startswith("diff --git "):
            file, hunk = line.rsplit(" b/", 1)[-1], None
        elif m := re.match(r"@@ -(\d+)(?:,\d+)? \+(\d+)", line):
            hunk = {"file": file, "line": int(m[2]), "was": [], "now": []}
            out.append(hunk)
        elif hunk is not None and line[:1] in "+-":
            hunk["was" if line[0] == "-" else "now"].append(line[1:].strip())
        elif hunk is None and line.startswith("Binary files "):
            out.append({"file": file, "line": 1, "was": ["(not text)"], "now": ["(not text, changed)"]})
    return out


def whole(lines):
    """Whether LINES are a block of their own: a brace opened at least, and each closed in it."""
    depth, opened = 0, False
    for c in "".join(re.sub(r'"(?:\\.|[^"\\])*"|//.*', "", line) for line in lines):
        depth += (c == "{") - (c == "}")
        opened = opened or c == "{"
        if depth < 0:
            return False
    return opened and depth == 0


def within(part, lines):
    n = len(part)
    return next((k for k in range(len(lines) - n + 1) if lines[k:k + n] == part), None)


def places(diff, rules, judges):
    """The places of DIFF by RULES (places.json); JUDGES(file, line): whether a line of code that is no test judges.
    [{file, line, was, now, why}]"""
    out, records, hunks = [], {}, parsed(diff)
    runs = lambda lines: [line for line in lines if not bare(line)]
    is_record = lambda f: fits(f, rules["records"]) or fits(f, rules["always"])
    put_in = [{"file": h["file"], "lines": runs(h["now"])} for h in hunks if not is_record(h["file"])]
    for h in hunks:
        file, was, now = h["file"], runs(h["was"]), runs(h["now"])
        if is_record(file):
            records.setdefault(file, []).append(h)
            continue
        if file.endswith(".md"):
            continue
        test = fits(file, rules["tests"])
        if was == now:
            continue  # (a re-indent, a comment)
        if test and was and whole(was):
            to = next((p for p in put_in if fits(p["file"], rules["tests"]) and within(was, p["lines"]) is not None), None)
            if to:
                at = within(was, to["lines"])
                to["lines"] = to["lines"][:at] + ["(moved here)"] + to["lines"][at + len(was):]  # (one move uses it up: two alike made one is a case gone)
                continue
        why = ""
        if was and test:
            why = "a test's own lines changed" if now else "a test's own lines taken out"
        elif any(judges(file, line) for line in was):
            why = "a line that judges, or holds a limit"
        elif any(SKIPS.search(line) for line in now):
            why = "a skip or a known wrong put in"
        elif test and not any(CASE.search(line) for line in now) and any(WAY_OUT.search(line) for line in now):
            why = "a way out put into a test"
        if why:
            out.append({"file": file, "line": h["line"], "was": h["was"], "now": h["now"], "why": why})
    for file, hs in records.items():
        was, now = [x for h in hs for x in h["was"]], [x for h in hs for x in h["now"]]
        if was or fits(file, rules["always"]):  # (a record that is new holds more, not less; a known wrong put in holds less)
            out.append({"file": file, "line": hs[0]["line"], "was": was, "now": now, "why": f"a record: {len(was)} lines out, {len(now)} in", "record": True})
    return out


def self_test():
    import difflib
    rules = {"tests": ["native/tests/*", "tools/*_test.py"], "records": ["bench/*", "native/tests/*.json"], "always": ["native/tests/known_wrongs.json"]}
    judges = lambda file, line: "limit" in line

    def of(*files):
        """The whys of a stage that changes FILES ((name, was, now)), as git diff -U0 gives it."""
        diff = ""
        for f, a, b in files:
            rows = list(difflib.unified_diff(a.splitlines(), b.splitlines(), lineterm="", n=0))[2:]
            diff += f"diff --git a/{f} b/{f}\n--- a/{f}\n+++ b/{f}\n" + "\n".join(rows) + "\n"
        return [p["why"].split(":")[0] for p in places(diff, rules, judges)]
    T = "native/tests/a.cpp"
    case = 'TEST_CASE("a") {\n\tfor (int k = 0; k < 100; ++k) {\n\t\tCHECK(x(k) < 0.1);\n\t\tCHECK(y(k));\n\t}\n\tCHECK(all);\n}\n'
    other = 'TEST_CASE("b") {\n\tCHECK(z);\n}\n'
    changed, out = "a test's own lines changed", "a test's own lines taken out"
    for what, got, want in (
            ("a loosened number", of((T, case, case.replace("0.1", "0.9"))), [changed]),
            ("a tightened number: which way is not the program's to say", of((T, case, case.replace("0.1", "0.01"))), [changed]),
            ("a removed CHECK", of((T, case, case.replace("\t\tCHECK(y(k));\n", ""))), [out]),
            ("a CHECK with no number in it changed", of((T, case, case.replace("CHECK(all)", "CHECK(any)"))), [changed]),
            ("a CHECK made a comment", of((T, case, case.replace("\tCHECK(all)", "\t// CHECK(all)"))), [out]),
            ("a case deleted", of((T, case + other, case)), [out]),
            ("a file deleted", of((T, case, "")), [out]),
            ("a shorter loop", of((T, case, case.replace("100", "3"))), [changed]),
            ("a golden made again", of(("bench/verify/a.jsonl", "1\n2\n", "1\n3\n")), ["a record"]),
            ("a known wrong put in, nothing taken out", of(("native/tests/known_wrongs.json", "[\n]\n", "[\n1\n]\n")), ["a record"]),
            ("a skip put into a case", of((T, case, case.replace("{\n\tfor", "{\n\tdoctest::skip(true);\n\tfor"))), ["a skip or a known wrong put in"]),
            ("a way out put into a case", of((T, case, case.replace("{\n\tfor", "{\n\tif (slow) {\n\t\treturn;\n\t}\n\tfor"))), ["a way out put into a test"]),
            ("a limit in the game's own code", of(("native/game/a.cpp", "int limit = 3;\n", "int limit = 4;\n")), ["a line that judges, or holds a limit"]),
            ("two cases alike, made one", of((T, other + case + other, case + other)), [out]),
            ("one of two alike moved, the other gone", of((T, other + case + other, case), ("native/tests/b.cpp", "", other)), [out]),
            ("a line moved out of its loop", of((T, case, case.replace("\t\tCHECK(y(k));\n", "") + "// x\nCHECK(y(k));\n")), [out]),
            # and what is not listed
            ("a case put in", of((T, case, case + other)), []),
            ("a case put in that has a way out", of((T, case, case + other.replace("\tCHECK", "\treturn;\n\tCHECK"))), []),
            ("a CHECK put in", of((T, case, case.replace("\tCHECK(all);", "\tCHECK(all);\n\tCHECK(more < 3);"))), []),
            ("a case moved to another file", of((T, case + other, case), ("native/tests/b.cpp", "", other)), []),
            ("a re-indent", of((T, case, case.replace("\t\tCHECK", "\t\t\t\tCHECK"))), []),
            ("a comment", of((T, "// 10 of them\n" + case, "// 12 of them\n" + case)), []),
            ("the game's code, no limit in it", of(("native/game/a.cpp", "int a = 3;\n", "int a = 4;\n")), []),
            ("a new record", of(("bench/verify/b.jsonl", "", "1\n")), []),
            ("a document", of(("docs/a.md", "the limit is 3\n", "the limit is 4\n")), [])):
        assert got == want, (what, got, want)
    print("changed_tests: self-test ok")
    return 0


if __name__ == "__main__":
    import sys
    sys.exit(self_test())
