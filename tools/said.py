#!/usr/bin/env python3
"""Every make's banners said once, not at every make (Stage 601, docs/TDD_601_SLIMMER_CONTEXT.md).

  said.py [--every S] [--key DIR]   < lines    the lines not said in this worktree (DIR, the current directory's) in the
                                               last S seconds (SAID_S, 3600), to stdout; each kept as said
  said.py --self-test

A session reads what make prints, every line of it, at every make: a banner said at each of some 400 makes a day
(main's verification failed, a list waiting for the user, a sign-off's verdict) was the same line hundreds of times in a
session's context. Now a line is said once a worktree, again only after an hour or when it changes (another failure,
another verdict). BANNERS=all: every line, every time. Kept in ~/Library/Caches/chem-game-v2/said/ (CHEM_SAID).
"""
import hashlib
import json
import os
import sys
import tempfile
import time


def root():
    return os.environ.get("CHEM_SAID") or os.path.expanduser("~/Library/Caches/chem-game-v2/said")


def state_path(key):
    return os.path.join(root(), hashlib.sha1(os.path.realpath(key).encode()).hexdigest()[:16] + ".json")


def filtered(lines, key, every_s, now=None, everything=False):
    """The LINES to say in worktree KEY: those not said there in the last EVERY_S seconds (all: EVERYTHING)."""
    now = time.time() if now is None else now
    p = state_path(key)
    try:
        with open(p) as f:
            said = json.load(f)
    except (OSError, ValueError):
        said = {}
    out = []
    for line in lines:
        if not line.strip():
            continue
        h = hashlib.sha1(line.strip().encode()).hexdigest()[:16]
        if everything or h not in said or now - said[h] >= every_s:
            out.append(line)
            said[h] = now
    said = {h: t for h, t in said.items() if now - t < max(every_s, 1) * 24}  # (old lines forgotten)
    try:
        os.makedirs(root(), exist_ok=True)
        with open(p + ".tmp", "w") as f:
            json.dump(said, f)
        os.replace(p + ".tmp", p)
    except OSError:
        pass
    return out


def self_test():
    with tempfile.TemporaryDirectory() as d:
        os.environ["CHEM_SAID"] = d
        a, b = "!! main's verification failed at 1234", "!! approvals: 1 list waits"
        assert filtered([a, b, ""], "/w1", 3600, now=1000) == [a, b]
        assert filtered([a, b], "/w1", 3600, now=1100) == []                    # said: not again
        assert filtered([a, "!! main's verification failed at 5678"], "/w1", 3600, now=1200) == [
            "!! main's verification failed at 5678"]                             # changed: said
        assert filtered([a, b], "/w2", 3600, now=1300) == [a, b]                 # another worktree: its own
        assert filtered([a], "/w1", 3600, now=1000 + 3600) == [a]                # an hour on: again
        assert filtered([b], "/w1", 3600, now=1400, everything=True) == [b]      # BANNERS=all
        del os.environ["CHEM_SAID"]
    print("said: self-test ok")
    return 0


def main(argv):
    if "--self-test" in argv:
        return self_test()
    every = float(argv[argv.index("--every") + 1]) if "--every" in argv else float(os.environ.get("SAID_S", 3600))
    key = argv[argv.index("--key") + 1] if "--key" in argv else os.getcwd()
    for line in filtered(sys.stdin.read().splitlines(), key, every, everything=os.environ.get("BANNERS") == "all"):
        print(line)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
