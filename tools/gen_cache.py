#!/usr/bin/env python3
"""(Stage 365) The generators' cache on GitHub (.github/actions/gen-cache): what the directory holds, and whether a
build added to it, so a save happens only where it did.

  gen_cache.py list DIR           its entries' names, one a line (a half-written '.part' is no entry)
  gen_cache.py key DIR BEFORE [PREFIX]
                                  'key=<PREFIX><hash of the entries>' where DIR holds an entry BEFORE's list does not,
                                  else 'key=' (nothing to save); what was added said on stderr. PREFIX: whose entries
                                  (chem-gen-linux-core-, -asan-, -ext-: a restore by prefix takes only the newest)
  gen_cache.py --self-test
"""
import hashlib
import os
import sys
import tempfile

PREFIX = "chem-gen-linux-"


def entries(d):
    """Every entry under D, by its path from D ('/' between), its subdirectories' too (Stage 481: the flame's rungs,
    chem-gen/flame-rungs/<key>.rung); a half-written '.part' is none."""
    if not os.path.isdir(d):
        return []
    out = []
    for top, dirs, files in os.walk(d):
        dirs.sort()
        rel = os.path.relpath(top, d)
        out += [n if rel == "." else f"{rel.replace(os.sep, '/')}/{n}" for n in files if not n.endswith(".part")]
    return sorted(out)


def key_of(now, before, prefix=PREFIX):
    """The cache's key for NOW's entries where any is not in BEFORE, else None."""
    added = [n for n in now if n not in set(before)]
    if not added:
        return None, added
    return prefix + hashlib.sha256("\n".join(now).encode()).hexdigest()[:20], added


def self_test():
    with tempfile.TemporaryDirectory() as t:
        assert entries(os.path.join(t, "none")) == []
        for n in ("aa-flame.inc", "bb-flame.inc", "cc-flame.inc.x1y2.part"):
            open(os.path.join(t, n), "w").write(n)
        os.mkdir(os.path.join(t, "sub"))
        assert entries(t) == ["aa-flame.inc", "bb-flame.inc"], entries(t)
        for n in ("k1.rung", "k2.rung.123.part"):
            open(os.path.join(t, "sub", n), "w").write(n)
        assert entries(t) == ["aa-flame.inc", "bb-flame.inc", "sub/k1.rung"], entries(t)  # (Stage 481: its rungs too)
    k, added = key_of(["a", "b"], ["a"])
    assert k and k.startswith(PREFIX) and added == ["b"]
    assert key_of(["a", "b"], ["b", "a"]) == (None, [])
    assert key_of(["a"], ["a", "b"]) == (None, [])  # (one dropped, the oldest past KEEP: nothing new to keep)
    assert key_of([], []) == (None, [])
    assert key_of(["a", "b"], [])[0] == key_of(["a", "b"], ["a"])[0]  # (the key is what it holds)
    assert key_of(["a", "c"], ["a"])[0] != key_of(["a", "b"], ["a"])[0]
    assert key_of(["a"], [], "chem-gen-linux-ext-")[0].startswith("chem-gen-linux-ext-")
    print("ok: gen_cache")


def main(argv):
    if argv[:1] == ["--self-test"]:
        self_test()
        return 0
    if len(argv) == 2 and argv[0] == "list":
        print("\n".join(entries(argv[1])))
        return 0
    if len(argv) in (3, 4) and argv[0] == "key":
        before = open(argv[2]).read().split() if os.path.exists(argv[2]) else []
        k, added = key_of(entries(argv[1]), before, *argv[3:])
        print(f"key={k or ''}")
        said = ", ".join(added[:6]) + (f" and {len(added) - 6} more" if len(added) > 6 else "")
        print(f"gen_cache: {said + ' added: saved as ' + k if k else 'nothing added: nothing saved'}", file=sys.stderr)
        return 0
    print(__doc__, file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
