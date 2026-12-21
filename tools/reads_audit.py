#!/usr/bin/env python3
"""(Stage 678, docs/TDD_678_WHAT_THE_BUDGET_LEAVES.md) What a cached ctest entry reads of the repository beside what its
key names (tools/gate_cache.py): each entry run under strace, its opens held to its `reads:` labels (a binary's entry:
to gate_cache.DATA and what its test source names). A file it reads and its key does not name can change and leave a stale pass standing. --most S:
an entry stopped after S seconds, what it had opened by then counted (it reads its data at its start). (Stage 687)
--out
names the ones stopped, for a run of them alone with a longer --most; --part K/N: a runner's share of them.

    reads_audit.py BUILD [--regex RE] [--leave RE] [--jobs N] [--most S] [--part K/N] [--out FILE]
                                                        # Linux, with strace
    reads_audit.py --self-test
"""
import argparse
import json
import os
import re
import signal
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OPENED = re.compile(r'open(?:at)?\((?:AT_FDCWD(?:<[^>]*>)?, |\d+(?:<([^>]*)>)?, )?"([^"]*)", [^)]*\)\s*=\s*\d+(?:<([^>]*)>)?')


def opened(text):
    """The files a strace -y log says were opened: each by the path its descriptor names."""
    return {m.group(3) or os.path.join(m.group(1) or "", m.group(2)) for m in OPENED.finditer(text)}


def beside(files, reads, tracked):
    """Of FILES (repo paths), those TRACKED that no path of READS holds (itself, or a directory above it)."""
    return sorted(f for f in files if f in tracked and not any(f == r or f.startswith(r.rstrip("/") + "/") for r in reads))


def audit(entry, build, tracked, data, most=0):
    """(ENTRY's name, its exit code (None: stopped after MOST seconds), the tracked files it opened that its key does not name)."""
    props = {p["name"]: p["value"] for p in entry.get("properties", [])}
    reads = [l[6:] for l in props.get("LABELS") or [] if l.startswith("reads:")]
    env = dict(os.environ)
    for line in props.get("ENVIRONMENT") or []:
        k, _, v = line.partition("=")
        env[k] = v
    with tempfile.TemporaryDirectory() as d:
        log = os.path.join(d, "log")
        p = subprocess.Popen(["strace", "-f", "-y", "--seccomp-bpf", "-e", "trace=open,openat", "-o", log, *entry["command"]],
                             cwd=props.get("WORKING_DIRECTORY") or build, env=env, stdin=subprocess.DEVNULL,
                             stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
        try:
            code = p.wait(most or float(props.get("TIMEOUT") or 600) * 3)
        except subprocess.TimeoutExpired:
            os.killpg(p.pid, signal.SIGKILL)  # (strace alone killed leaves what it traced running)
            p.wait()
            code = None if most else -1
        text = open(log, errors="replace").read() if os.path.exists(log) else ""
    files = {os.path.relpath(p, ROOT) for p in opened(text) if p.startswith(ROOT + os.sep)}
    return entry["name"], code, beside(files, reads or data(entry["name"]), tracked)


def self_test():
    log = ('12 openat(AT_FDCWD</r/b>, "../data/x.json", O_RDONLY|O_CLOEXEC) = 3</r/data/x.json>\n'
           '12 openat(AT_FDCWD</r/b>, "no", O_RDONLY) = -1 ENOENT (No such file)\n'
           '13 openat(4</r/tools>, "y.py", O_RDONLY) = 5</r/tools/y.py>\n')
    assert opened(log) == {"/r/data/x.json", "/r/tools/y.py"}, opened(log)
    assert beside({"data/x.json", "tools/y.py", "tools/y.pyc"}, ["data", "tools/y"], {"data/x.json", "tools/y.py"}) == ["tools/y.py"]
    print("reads_audit: self-test ok")
    return 0


def main():
    if sys.argv[1:] == ["--self-test"]:
        return self_test()
    p = argparse.ArgumentParser()
    p.add_argument("build")
    p.add_argument("--regex", default="")
    p.add_argument("--leave", default="")
    p.add_argument("--jobs", type=int, default=os.cpu_count() or 1)
    p.add_argument("--most", type=float, default=0)
    p.add_argument("--part", default="0/1")
    p.add_argument("--out")
    a = p.parse_args()
    sys.path.insert(0, os.path.join(ROOT, "tools"))
    import gate_cache
    build = os.path.abspath(a.build)
    listing = json.loads(subprocess.run(["ctest", "--test-dir", build, "--show-only=json-v1"], check=True, capture_output=True,
                                        text=True).stdout)["tests"]
    kept = []
    for t in listing:
        labels = next((x["value"] for x in t.get("properties", []) if x["name"] == "LABELS"), []) or []
        cached = any(l.startswith("reads:") for l in labels) or os.path.basename((t.get("command") or ["?"])[0]) in ("chem_tests", "lab_tests")
        if cached and re.search(a.regex, t["name"]) and not (a.leave and re.search(a.leave, t["name"])):
            kept.append(t)
    k, n = map(int, a.part.split("/"))
    kept = kept[k::n]
    tracked = set(subprocess.run(["git", "ls-files"], cwd=ROOT, check=True, capture_output=True, text=True).stdout.splitlines())
    found, failed, stopped = {}, [], []
    with ThreadPoolExecutor(a.jobs) as pool:
        for name, code, more in pool.map(lambda t: audit(t, build, tracked, lambda n: gate_cache.DATA + gate_cache.named_outside(n), a.most), kept):
            if more:
                found[name] = more
                print(f"{name}: {', '.join(more[:12])}" + (f" and {len(more) - 12} more" if len(more) > 12 else ""), flush=True)
            if code is None:
                stopped.append(name)
            if code:
                failed.append(name)
    print(f"reads_audit: {len(kept)} entries run, {len(found)} read files of the repository their keys do not name; "
          f"{len(stopped)} stopped after {a.most:g} s; {len(failed)} did not pass under strace: {', '.join(failed[:20])}")
    if a.out:
        json.dump({"found": found, "failed": failed, "stopped": stopped}, open(a.out, "w"), indent=1)
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
