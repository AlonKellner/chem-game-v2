#!/usr/bin/env python3
"""(Stage 643, docs/TDD_643_CHECKOUT_HOLDS_IMPORTS.md) A CI job that checks out part of the repository (actions/checkout's
`sparse-checkout`) must hold every script it runs and every one of tools/ those import, at any depth and wherever in
the script (a function's import too). Stage 626 made tools/commit_gate.py import tools/ci.py, and stage.yml's decide
job checked out commit_gate.py alone: every branch's commit gate failed on CI ("No module named 'ci'").

  workflow_imports.py [REPO]     # every .github/workflows/*.yml: exit 1 and each job's missing files
  workflow_imports.py --self-test
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPT = re.compile(r"\btools/([\w/]+\.py)\b")
IMPORT = re.compile(r"^\s*(?:import\s+([\w.]+(?:\s*,\s*[\w.]+)*)|from\s+([\w.]+)\s+import\b)", re.M)


def jobs(text):
    """A workflow's jobs: [(name, its lines)], by the two-space indentation under `jobs:`."""
    out, inside, name, lines = [], False, None, []
    for line in text.splitlines():
        if re.match(r"^jobs:\s*$", line):
            inside = True
            continue
        if inside and re.match(r"^\S", line):
            break
        m = re.match(r"^  ([\w-]+):\s*$", line) if inside else None
        if m:
            if name:
                out.append((name, lines))
            name, lines = m.group(1), []
        elif name:
            lines.append(line)
    if name:
        out.append((name, lines))
    return out


def sparse(lines):
    """The paths a job's checkout takes: None where it takes the whole tree (no sparse-checkout)."""
    for i, line in enumerate(lines):
        m = re.match(r"^(\s*)sparse-checkout:\s*(.*?)\s*$", line)
        if not m:
            continue
        if m.group(2) and m.group(2) not in ("|", ">"):
            return [m.group(2).strip("'\"")]
        indent, paths = len(m.group(1)), []
        for more in lines[i + 1:]:
            if not more.strip():
                continue
            if len(more) - len(more.lstrip()) <= indent:
                break
            paths.append(more.strip().strip("'\""))
        return paths
    return None


def covered(path, paths):
    """Whether a sparse checkout of PATHS holds PATH (a path named, or one under a directory named)."""
    return any(path == p.rstrip("/") or path.startswith(p.rstrip("/") + "/") for p in paths)


def imports(path, read):
    """The tools/ modules a script imports, at any depth (READ(path): its text, or None where there is none)."""
    seen, todo = set(), [path]
    while todo:
        p = todo.pop()
        if p in seen:
            continue
        seen.add(p)
        text = read(p)
        if text is None:
            continue
        for a, b in IMPORT.findall(text):
            for name in ([n.strip().split(" ")[0] for n in a.split(",")] if a else [b]):
                mod = "tools/" + name.split(".")[0] + ".py"
                if read(mod) is not None:
                    todo.append(mod)
    return seen


def missing(text, read):
    """Each job of a workflow's TEXT that checks out part of the tree: (job, the files it runs or imports and lacks)."""
    out = []
    for name, lines in jobs(text):
        paths = sparse(lines)
        if paths is None:
            continue
        need = set()
        for s in SCRIPT.findall("\n".join(lines)):
            need |= imports("tools/" + s, read)
        lack = sorted(p for p in need if not covered(p, paths))
        if lack:
            out.append((name, lack))
    return out


def check(repo):
    def read(p):
        try:
            return open(os.path.join(repo, p)).read()
        except OSError:
            return None
    d = os.path.join(repo, ".github", "workflows")
    bad = 0
    for f in sorted(os.listdir(d)):
        if not f.endswith((".yml", ".yaml")):
            continue
        for job, lack in missing(open(os.path.join(d, f)).read(), read):
            bad += 1
            print(f"workflow_imports: {f}'s job {job} checks out part of the tree without {', '.join(lack)}: "
                  "add them to its sparse-checkout (or check out tools)", file=sys.stderr)
    if not bad:
        print("workflow_imports: every partial checkout holds what its scripts import")
    return 1 if bad else 0


def self_test():
    files = {
        "tools/commit_gate.py": "import json\n\ndef api():\n    import ci  # (later)\n",
        "tools/ci.py": "import os, sys\nfrom gate_cache import x\n",
        "tools/gate_cache.py": "import json\n",
        "tools/lone.py": "import json\n",
    }
    read = files.get
    flow = """name: x
on: push
jobs:
  decide:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
        with:
          sparse-checkout: tools/commit_gate.py
          sparse-checkout-cone-mode: false
      - run: python3 -I tools/commit_gate.py decide
  whole:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - run: python3 -I tools/commit_gate.py decide
  listed:
    steps:
      - uses: actions/checkout@v4
        with:
          sparse-checkout: |
            .remote
            tools/lone.py
      - run: python3 -I tools/lone.py
"""
    # (a) Stage 626's break: a function's import, and what that imports, named; a whole checkout and a listed one pass
    assert missing(flow, read) == [("decide", ["tools/ci.py", "tools/gate_cache.py"])], missing(flow, read)
    # (b) the fix: the directory checked out
    assert missing(flow.replace("sparse-checkout: tools/commit_gate.py", "sparse-checkout: tools"), read) == []
    assert covered("tools/ci.py", ["tools/"]) and not covered("tools2/ci.py", ["tools"])
    assert sparse(["      with:", "        sparse-checkout: |", "          a", "          b", "      - run: x"]) == ["a", "b"]
    # (c) a script the repository does not hold is no import of its own (the standard library: json, os, sys)
    assert imports("tools/lone.py", read) == {"tools/lone.py"}
    print("workflow_imports: self-test ok")
    return 0


if __name__ == "__main__":
    if sys.argv[1:2] == ["--self-test"]:
        sys.exit(self_test())
    sys.exit(check(sys.argv[1] if len(sys.argv) > 1 else ROOT))
