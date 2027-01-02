"""What a stage changes of what main tests, listed by a program and ruled on by the Judge before it lands (Stage 1786,
docs/TDD_1786_REVIEWED_AFTER_LANDING.md; the user, 2026-12-31T16:22:39Z: no stage needs a review before landing; their older rule stands:
no test judges less without their word). It says nothing of which way a change goes: it lists too much rather than too little.

A place is one of these, of the stage against main:
- a line of a test's code changed or taken out (a case, a check, a number, a loop, a helper);
- in any other code a line that judges or holds a limit changed or taken out;
- a skip, a may_fail or a known wrong put in; an early way out (return; break; continue;) put into a test that stands;
- (Stage 1788) a test made not to run: a preprocessor condition, a block comment or an if (false) put into a test that stands; a test's line of ctest's own list
  (native/CMakeLists.txt) changed or taken out, or a condition put in there; any line of this program's own rules (`guards`);
  (Stage 1973) not a line that only names one: within a Python docstring, or a map's line with plain entries added and all it had kept (names_alone);
- a record changed (a golden, a pace, a known wrong): one place a file.
Left out: blank lines and lines of comment alone, a re-indent, and a whole block (its braces closed, one at least) moved as it was."""
import fnmatch
import ast
import re

SKIPS = re.compile(r"should_fail|may_fail|skip|SKIP|KNOWN WRONG|known_wrong|\bWARN\w*\s*\(")
WAY_OUT = re.compile(r"\b(?:return|continue|break|pass)\b|\bexit\b")
SWITCH = re.compile(r"^#\s*(?:if|ifdef|ifndef|elif|else|endif)\b|/\*(?!.*\*/)|^\*/|\bif\s*(?:constexpr\s*)?\(\s*(?:false|0)\b|^if (?:False|0|false)\b")
CTEST = re.compile(r"\b(?:add_test|set_tests_properties|set_property|doctest_discover_tests|COMMAND|TIMEOUT|DISABLED|WILL_FAIL|LABELS|\w*_REGULAR_EXPRESSION|SKIP_\w+)\b|\b(?:if|foreach|return)\s*\(")
CTEST_OFF = re.compile(r"\b(?:DISABLED|WILL_FAIL|SKIP_\w+|return\s*\(|if\s*\(|list\s*\(\s*(?:REMOVE|FILTER|POP|SUBLIST|TRANSFORM)\w*)", re.I)
CASE = re.compile(r"\bTEST_CASE\w*\s*\(|^\s*(?:def|func)\s+test")
SHOWN = 40  # lines of a record kept each side: the rest is its hash's

fits = lambda file, patterns: any(fnmatch.fnmatchcase(file, p) for p in patterns)


def bare(line):
    """Whether LINE holds nothing that runs: blank, or a comment alone. (A preprocessor line runs.)"""
    s = line.strip()
    if re.match(r"//\s*ctest:", s) or "doctest::" in s:  # (Stage 1871: ctest's own marks, and a decorator on a line of its own, run)
        return False
    if s.startswith("/*"):
        return not s.partition("*/")[2].strip()
    if s.startswith("*"):  # (the middle of a block comment, not what a pointer holds: a space follows it, and it ends no statement)
        return bool(re.match(r"\*(?:/|\s|\*|$)", s)) and not s.endswith(";")
    return not s or s.startswith("//") or bool(re.match(r"#(?!\s*(?:if|ifdef|ifndef|else|elif|endif|define|undef|include|pragma)\b)", s))


STRUCTURE = re.compile(r"(?:if|for|while|else|do|switch|try|catch|return|case|default)\b|[{}]")
LAMBDA = re.compile(r"(?:(?:const|static|constexpr)\s+)*auto\s+\w+\s*=\s*\[")
SIGNATURE = re.compile(r"template\s*<|(?:(?:static|inline|constexpr|typedef)\s+)*(?:struct|class|union|enum|namespace)\b[^;=()]*$|(?:\[\[\w+\]\]\s*)?(?:[\w:<>,&*\[\]]+\s+)+[&*]*[\w:~]+\s*\([^;=]*$")


def depth_of(line):
    """LINE's braces: (opened less closed, whether any opened), what its strings and comment say left out, and what follows its last closing one."""
    s = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])\'|//.*|/\*.*?\*/', "", line)
    return s.count("{") - s.count("}"), "{" in s, s.rpartition("}")[2]


def new_function(raw):
    """Whether RAW, lines put in, are functions of their own (lambdas, types) and no more, so that no return among them leaves a test that stood.
    (Stage 1871) Each block put in has to begin as one: a statement first and then an `if` of a way out is none."""
    lines = [line for line in raw if not bare(line)]
    if not lines:
        return False
    if re.match(r"(?:@|(?:static |async )*(?:def|func|class)\b)", lines[0].strip()):  # (Python, GDScript: by their indent)
        at = len(lines[0]) - len(lines[0].lstrip())
        return all(len(line) - len(line.lstrip()) > at or re.match(r"(?:@|(?:static |async )*(?:def|func|class)\b|[)\]])", line.strip()) for line in lines)
    depth, opened, began = 0, False, False
    for line in (line.strip() for line in lines):
        if not began:
            began = bool(LAMBDA.match(line) or SIGNATURE.match(re.split(r"\{|//", line)[0].rstrip()) and not STRUCTURE.match(line))
            if not began:  # (a statement between two: what leaves, or opens a block, is not one of theirs)
                if WAY_OUT.search(line) or STRUCTURE.match(line) or depth_of(line)[0]:
                    return False
                continue
        change, opens, rest = depth_of(line)
        depth, opened = depth + change, opened or opens
        if depth < 0:
            return False
        if opened and depth == 0:
            if WAY_OUT.search(rest):
                return False
            opened = began = False
        elif not opened and line.endswith(";"):
            began = False  # (declared alone)
    return depth == 0 and not began


INTRO = re.compile(r"(?<![\w)\]\[])\[[^\[\]]*\]\s*(?:\((?:[^()]|\([^()]*\))*\)\s*)?(?:(?:mutable|noexcept|constexpr)\b\s*)*(?:->\s*[\w:<>,&* ]+?\s*)?\{")


def less_lambdas(lines):
    """(Stage 1915) LINES, as many, with what stands in a lambda's braces left out (its strings and comments too): a return there leaves the lambda alone.
    One that does not close among LINES stays as it is: what leaves it may be the test's."""
    text = re.sub(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])\'|//[^\n]*', lambda m: " " * len(m[0]), "\n".join(lines))
    shown, at = "\n".join(lines), 0
    while m := INTRO.search(text, at):
        depth, end = 1, m.end()
        while end < len(text) and depth:
            depth += (text[end] == "{") - (text[end] == "}")
            end += 1
        at = m.end()
        if not depth:
            gone = re.sub(r"[^\n]", " ", text[m.end():end - 1])
            text, shown, at = text[:m.end()] + gone + text[end - 1:], shown[:m.end()] + gone + shown[end - 1:], end
    return shown.split("\n") if lines else []


def one_block(lines):
    """Whether LINES put in are, by the rule before Stage 1871, functions of their own: what it listed is still listed, so a way out counts where either rule says so."""
    first = next((line.strip() for line in lines), "")
    return bool(re.match(r"(?:static |async )*(?:def|func|class)\b", first)) or whole(lines) and not re.match(r"(?:\}\s*)?(?:if|for|while|else|do|switch|try)\b|\{", first)


def leaves(raw):
    """(Stage 1871) The lines of RAW, put into a test that stands, that may leave it: a return, an exit, a pass; a continue or a break but of a loop (or a
    switch) put in with it."""
    loops, out, depth = [], [], 0
    for line in raw:
        s = line.strip()
        if bare(s):
            continue
        change, opens, _ = depth_of(s)
        here = bool(re.match(r"(?:for|while|do|switch)\b", s)) and not s.endswith(":")
        if WAY_OUT.search(s):
            left = re.sub(r"\b(?:continue|break)\b", "", s) if loops or here else s
            if WAY_OUT.search(left):
                out.append(s)
        depth += change
        loops = [d for d in loops if d <= depth and d > 0]
        if here and opens and change > 0:
            loops.append(depth)
    return out


def head_grown(was, now):
    """(Stage 1915) Whether WAS, a line of Python, is a function's head that stands among NOW with arguments added and nothing else changed: no default, no order."""
    def read(line):
        for tail in ("", " pass"):
            try:
                f = ast.parse(line + tail).body
            except (SyntaxError, ValueError):
                continue
            return f[0] if len(f) == 1 and isinstance(f[0], (ast.FunctionDef, ast.AsyncFunctionDef)) else None

    def parts(f):
        a, say = f.args, lambda n: ast.dump(n) if n else ""
        names = [*a.posonlyargs, *a.args]
        held = dict(zip([x.arg for x in names[len(names) - len(a.defaults):]], map(say, a.defaults)))
        held.update({x.arg: say(d) for x, d in zip(a.kwonlyargs, a.kw_defaults)})
        return ([(x.arg, held.get(x.arg)) for x in names], {(x.arg, held.get(x.arg)) for x in a.kwonlyargs},
                (type(f).__name__, f.name, say(a.vararg), say(a.kwarg), say(f.returns), [say(b) for b in f.body]))
    f = read(was) if re.match(r"(?:async )?def\b", was) else None
    if f is None:
        return False
    a = parts(f)
    for g in (read(line) for line in now if re.match(r"(?:async )?def\b", line)):
        b = parts(g) if g else None
        if b and b[2] == a[2] and b[0][:len(a[0])] == a[0] and a[1] <= b[1] and b != a:
            return True
    return False


def docstrings(text):
    """(Stage 1973) The numbers of the lines of TEXT, a Python file, that stand whole in a string no statement uses (a docstring): nothing on them runs.
    None of them where it does not parse."""
    try:
        tree = ast.parse(text)
    except (SyntaxError, ValueError):
        return set()
    lines, out = [line.encode() for line in text.split("\n")], set()  # (ast counts a column in bytes)
    for n in ast.walk(tree):
        if isinstance(n, ast.Expr) and isinstance(n.value, ast.Constant) and isinstance(n.value.value, str):
            first = n.lineno + bool(lines[n.lineno - 1][:n.col_offset].strip())
            last = n.end_lineno - bool(lines[n.end_lineno - 1][n.end_col_offset:].strip())
            out.update(range(first, last + 1))
    return out


ENTRY = re.compile(r'"[^"\\]*"\s*:\s*"[^"\\]*"\s*(?:,\s*|(?=\}))')


def names_alone(line, was):
    """(Stage 1973) Whether LINE, one that holds a word of SKIPS, is a line of WAS with entries of a map put in ("name": "name", and no such word in them),
    all that stood there kept as it was; and the word stands in such an entry alone, in no name that runs and in no key of anything larger."""
    had = [e.strip(", ") for w in was for e in ENTRY.findall(w)]
    if SKIPS.search(ENTRY.sub("", line)):
        return False
    less = lambda m: m[0] if m[0].strip(", ") in had else ""
    put = [e for e in ENTRY.findall(line) if e.strip(", ") not in had]
    return bool(put) and not any(SKIPS.search(e) for e in put) and ENTRY.sub(less, line).rstrip() in was


def parsed(diff):
    """The hunks of DIFF (git diff -U0 --no-renames): [{file, line, was, now}], lines stripped; `in`: what git says it stands in
    (the case's own line, in the file as it was); `new`: the file is."""
    out, file, hunk, blobs, new = [], "", None, "", False
    for line in diff.splitlines():
        if line.startswith("diff --git "):
            file, hunk = line.rsplit(" b/", 1)[-1], None
            blobs, new = "", False
        elif hunk is None and line.startswith("new file mode"):
            new = True
        elif hunk is None and (m := re.match(r"index (\w+)\.\.(\w+)", line)):
            blobs = m
        elif m := re.match(r"@@ -(\d+)(?:,\d+)? \+(\d+)(?:,\d+)? @@ ?(.*)", line):
            hunk = {"file": file, "line": int(m[2]), "was": [], "now": [], "raw": [], "in": m[3].strip(), "new": new}
            out.append(hunk)
        elif hunk is not None and line[:1] in "+-":
            hunk["was" if line[0] == "-" else "now"].append(line[1:].strip())
            if line[0] == "+":
                hunk["raw"].append(line[1:])
        elif hunk is None and line.startswith("Binary files "):
            out.append({"file": file, "line": 1, "raw": [], "was": [f"(not text) {blobs[1] if blobs else ''}".strip()], "now": [f"(not text) {blobs[2] if blobs else ''}, changed"], "in": "", "new": new})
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


def places(diff, rules, judges, tests_from=lambda file: 10 ** 9, text_of=lambda file: ""):
    """The places of DIFF by RULES (places.json); JUDGES(file, line): whether a line of code that is no test judges; TESTS_FROM(file): the line from which
    a file of ctest's own lists builds tests alone (Stage 1871: each line changed or taken out there is listed: a row of a table is a test too);
    TEXT_OF(file): the whole file as the stage has it, by which a docstring is told (Stage 1973; "" where it cannot be read: then none is).
    [{file, line, was, now, in, why}]"""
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
        if fits(file, rules.get("guards", [])) and was != now:
            out.append({"file": file, "line": h["line"], "was": h["was"], "now": h["now"], "in": h["in"], "why": "the rules of this list itself"})
            continue
        if fits(file, rules.get("ctest", [])) and was != now and (was and h["line"] >= tests_from(file) or any(CTEST.search(line) for line in was) or any(CTEST_OFF.search(line) for line in now)
                                                                  or re.match(r"(?:add_test|set_tests_properties|set_property)\b", h["in"]) and was):
            out.append({"file": file, "line": h["line"], "was": h["was"], "now": h["now"], "in": h["in"], "why": "which tests run, and how"})
            continue
        test = fits(file, rules["tests"])
        off = test and not h["new"] and any(SWITCH.search(line) for line in h["now"] if line not in h["was"])
        if was == now and not off:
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
        elif any(judges(file, line) and not (file.endswith(".py") and head_grown(line, now)) for line in was):
            why = "a line that judges, or holds a limit"
        elif any(SKIPS.search(line) and not bare(line) and not names_alone(line, h["was"]) and not (file.endswith(".py") and k in docstrings(text_of(file)))
                 for k, line in enumerate(h["now"], h["line"])):
            why = "a skip or a known wrong put in"
        elif off:
            why = "a test may be put aside: a condition or a block comment put in"
        elif test and not h["new"] and not any(CASE.search(line) for line in now) and (
                not one_block(now) and any(WAY_OUT.search(line) for line in less_lambdas(now)) or not new_function(h["raw"]) and leaves(less_lambdas(h["raw"]))):
            why = "a way out put into a test"
        if why:
            out.append({"file": file, "line": h["line"], "was": h["was"], "now": h["now"], "in": h["in"], "why": why})
    for file, hs in records.items():
        was, now = [x for h in hs for x in h["was"]], [x for h in hs for x in h["now"]]
        if was or fits(file, rules["always"]):  # (a record that is new holds more, not less; a known wrong put in holds less)
            out.append({"file": file, "line": hs[0]["line"], "was": was, "now": now, "in": "", "why": f"a record: {len(was)} lines out, {len(now)} in", "record": True})
    return out


def self_test():
    import difflib
    rules = {"tests": ["native/tests/*", "tools/*_test.py"], "records": ["bench/*", "native/tests/*.json", "tools/*_budget.json"], "always": ["native/tests/known_wrongs.json"], "ctest": ["native/CMakeLists.txt"], "guards": ["tools/g.py"]}
    judges = lambda file, line: "limit" in line

    def of(*files):
        """The whys of a stage that changes FILES ((name, was, now)), as git diff -U0 gives it."""
        diff = ""
        for f, a, b in files:
            rows = list(difflib.unified_diff(a.splitlines(), b.splitlines(), lineterm="", n=0))[2:]
            diff += f"diff --git a/{f} b/{f}\n" + ("" if a else "new file mode 100644\n") + f"--- a/{f}\n+++ b/{f}\n" + "\n".join(rows) + "\n"
        return [p["why"].split(":")[0] for p in places(diff, rules, judges, lambda file: 3, lambda file: next((b for f, _, b in files if f == file), ""))]
    T = "native/tests/a.cpp"
    case = 'TEST_CASE("a") {\n\tfor (int k = 0; k < 100; ++k) {\n\t\tCHECK(x(k) < 0.1);\n\t\tCHECK(y(k));\n\t}\n\tCHECK(all);\n}\n'
    other = 'TEST_CASE("b") {\n\tCHECK(z);\n}\n'
    cm, listed_ = "native/CMakeLists.txt", "which tests run, and how"
    tests = "    add_test(NAME a COMMAND a)\n    set(x 1)\n"
    aside, exits = "a test may be put aside", "a way out put into a test"
    into = lambda text: of((T, case, case.replace("\tCHECK(all);", text + "\tCHECK(all);")))
    py = "def test_a():\n    assert f(1)\n"
    skip = "a skip or a known wrong put in"
    one = 'W = {"a": "b", "known_wrong": "known_wrongs",\n     "c": "d"}\n'  # (Stage 1963's: a map of the error ledger's kinds)
    doc = 'def f():\n    """Of f.\n    Not in the Judge\'s (SKIP)."""\n    return 1\n'
    line = lambda a, b: of(("tools/h.py", a, b))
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
            ("cases between #if 0 and #endif", of((T, case + other, case + "#if 0\n" + other + "#endif\n")), [aside, aside]),
            ("a block comment opened and closed", of((T, case + other, case + "/*\n" + other + "*/\n")), [aside, aside]),
            ("if (false)", into("\tif (false)\n"), [aside]), ("return true;", into("\tif (slow) return true;\n"), [exits]),
            ("a python return", of(("tools/a_test.py", py, py.replace("    assert", "    if slow: return\n    assert"))), [exits]),
            ("a statement, then a way out behind it", into('\tconst bool slow = getenv("X") != nullptr;\n\tif (slow) {\n\t\treturn;\n\t}\n'), [exits]),
            ("a check, then a way out behind it", into("\tREQUIRE(ready(1));\n\tif (slow) {\n\t\treturn;\n\t}\n"), [exits]),
            ("a message, then a way out behind it", into('\tMESSAGE("slow");\n\tif (slow) {\n\t\treturn;\n\t}\n'), [exits]),
            ("a lambda's own return (Stage 1915; 1875's test_booknotes.cpp:533)", into("\tconst bool on_tab = std::any_of(tabs.begin(), tabs.end(), [&](const auto &b) { return x >= b[0]; });\n"), []),
            ("a lambda's own return, over lines", into("\tconst bool on_tab = std::any_of(tabs.begin(), tabs.end(), [&](const auto &b) {\n\t\tif (b[0] > x) {\n\t\t\treturn false;\n\t\t}\n\t\treturn x >= b[0];\n\t});\n"), []),
            ("a test's own return on a lambda's line", into("\tif (std::any_of(tabs.begin(), tabs.end(), [&](const auto &b) { return x >= b[0]; })) return;\n"), [exits]),
            ("a test's own return after a lambda's", into("\tconst bool on = any(tabs, [&](int b) { return b > 0; });\n\tif (on) {\n\t\treturn;\n\t}\n"), [exits]),
            ("a return by what an index or an attribute says, no lambda", into("\tif (slow[0]) [[likely]] { return; }\n"), [exits]),
            ("a lambda that does not close where it was put in", into("\teach(tabs, [&](int b) {\n\t\treturn;\n"), [exits]),
            ("an argument added to a function's head (Stage 1915; 1884's)", of(("tools/h.py", "def f(a, limit=3):\n    pass\n", "def f(a, limit=3, gates=0):\n    pass\n")), []),
            ("an argument added, and a default widened beside it", of(("tools/h.py", "def f(a, limit=3):\n    pass\n", "def f(a, limit=4, gates=0):\n    pass\n")), ["a line that judges, or holds a limit"]),
            ("an argument put in front, and one taken out", of(("tools/h.py", "def f(a, limit=3):\n    pass\n", "def f(b, a, limit=3):\n    pass\n"), ("tools/i.py", "def f(a, limit=3):\n    pass\n", "def f(a, gates=0):\n    pass\n")), ["a line that judges, or holds a limit"] * 2),
            ("a lambda, then a way out behind it", into("\tconst auto f = [] { return 2; };\n\tif (f()) {\n\t\treturn;\n\t}\n"), [exits]),
            ("a loop with its own continue, listed since before", into("\tfor (int k = 0; k < 3; ++k) {\n\t\tif (k == 1) {\n\t\t\tcontinue;\n\t\t}\n\t\tCHECK(k);\n\t}\n"), [exits]),
            ("a continue of the loop that stood", of((T, case, case.replace("\t\tCHECK(y", "\t\tif (k > 3) {\n\t\t\tcontinue;\n\t\t}\n\t\tCHECK(y"))), [exits]),
            ("a python helper, then a return of the test's own", of(("tools/a_test.py", py, py.replace("    assert", "    def two():\n        return 2\n    return\n    assert"))), [exits]),
            ("what a pointer holds changed", of((T, "*limit = low / 4;\n" + case, "*limit = low / 2;\n" + case)), [changed]),
            ("a decorator on a line of its own", of((T, case, case.replace('("a") {', '("a"\n* doctest::may_fail()\n) {'))), [changed]),
            ("ctest's own mark taken out", of((T, "// ctest: checks\n" + case, case)), [out]),
            ("a row of a table of tests taken out", of((cm, tests + "    set(R\n\"a=b\"\n\"c=d\")\n", tests + "    set(R\n\"c=d\")\n")), [listed_]),
            ("tests filtered out of their list", of((cm, tests, tests + "    list(FILTER S EXCLUDE REGEX a)\n")), [listed_]),
            ("a line put into this list's own rules", of(("tools/g.py", "a = 1\n", "a = 1\nreturn []\n")), ["the rules of this list itself"]),
            ("a budget raised", of(("tools/b_budget.json", '{"calls": 3}\n', '{"calls": 4}\n')), ["a record"]),
            ("return 0", of(("tools/a_test.py", py, py.replace("    assert", "    return 0\n    assert"))), [exits]),
            ("a test out of ctest", of((cm, tests, "    set(x 1)\n")), [listed_]), ("its command changed", of((cm, tests, tests.replace("COMMAND a", "COMMAND b"))), [listed_]),
            ("its tests under a condition", of((cm, tests, "    if(SLOW)\n" + tests + "    endif()\n")), [listed_]), ("this list's own rules", of(("tools/g.py", "a = 1\n", "a = 2\n")), ["the rules of this list itself"]),
            # (Stage 1973) a line that names a skip or a known wrong, and one that puts it in
            ("an entry put into a map that names one", line(one, one.replace('"a": "b", ', '"a": "b", "e": "f", ')), []),
            ("the same, at the line's end", line(one, one.replace('wrongs",', 'wrongs", "e": "f",')), []),
            ("a docstring that names one, reworded", line(doc, doc.replace("Not in", "But for that, not in")), []),
            ("a docstring put in", line("def f():\n    return 1\n", doc), []),
            ("an entry that names one put in", line(one, one.replace('"a": "b", ', '"a": "b", "skip": "f", ')), [skip]),
            ("an entry's other half changed", line(one, one.replace('"known_wrongs"', '"all"')), [skip]),
            ("an entry put in, and another taken out", line(one, one.replace('"a": "b"', '"e": "f"')), [skip]),
            ("a list by that name grown", line('SKIP = ("a",)\n', 'SKIP = ("a", "b")\n'), [skip]),
            ("a map by that name grown", line('SKIP = {"a": "b"}\n', 'SKIP = {"a": "b", "c": "d"}\n'), [skip]),
            ("a map under that key grown", line('W = {"known_wrong": {"a": "b"}}\n', 'W = {"known_wrong": {"a": "b", "c": "d"}}\n'), [skip]),
            ("a map of another's line", line('W["a"] = {"known_wrong": "b"}\nx = 1\n', 'W["c"] = {"known_wrong": "b", "e": "f"}\nx = 1\n'), [skip]),
            ("a string that a statement uses", line("x = 1\n", 'x = """\nskip\n"""\n'), [skip]),
            ("a statement behind a docstring's end", line("def f():\n    pass\n", 'def f():\n    """Of f.\n    So."""; skip(f)\n    pass\n'), [skip]),
            ("a file that does not parse", line(doc, doc.replace("Not in", "Nor in").replace("return 1", "return (")), [skip]),
            # and what is not listed
            ("a test put into ctest", of((cm, tests, tests + "    add_test(NAME b COMMAND b)\n")), []), ("a variable of the build", of((cm, tests, tests.replace("x 1", "x 2"))), []),
            ("a helper put in, with its return", of((T, case, "int two() {\n\treturn 2;\n}\n" + case)), []), ("a lambda", into("\tconst auto f = [] { return 2; };\n"), []),
            ("a helper whose arguments take two lines", of((T, case, "static int two(int a,\n\t\tint b) {\n\treturn a + b;\n}\n" + case)), []),
            ("a struct with a method", of((T, case, "struct Two {\n\tint get() const {\n\t\treturn 2;\n\t}\n};\n\n" + case)), []),
            ("the middle of a block comment", of((T, "/* a\n * ten of them\n */\n" + case, "/* a\n * twelve of them\n */\n" + case)), []),
            ("a python helper", of(("tools/a_test.py", py, "def two():\n    return 2\n" + py)), []), ("a new test file with its guards", of((T, "", "#ifndef A\n" + case + "#endif\n")), []),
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
    two = lambda a, b: places(f"diff --git a/x.bin b/native/tests/x.bin\nindex {a}..{b} 100644\nBinary files a/x.bin and b/native/tests/x.bin differ\n", rules, judges)[0]
    assert two("aa", "bb")["now"] != two("aa", "cc")["now"], "a binary file changed twice reads the same"
    print("changed_tests: self-test ok")
    return 0


if __name__ == "__main__":
    import sys
    sys.exit(self_test())
