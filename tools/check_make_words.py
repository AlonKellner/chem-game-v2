#!/usr/bin/env python3
"""A person's words given to make reach the tool as written (Stage 1481, docs/TDD_1481_EACH_PART_OF_A_FILTER.md).

make reads `$|`, `$)` and `$5` in a variable's value as its own variables: `make remote-check RE='^a$|^b$'` sent
`--regex '^a^b'`, and an ask that said "$5" lost it. Each target here is printed by `make -n` with words that hold a
dollar, an apostrophe and quotes, and each word must come out as the argument it was. It reads make's own output, so
the fault put back fails it (a test of the tools alone would not).

  check_make_words.py        (ctest make_passes_words)
"""
import os
import shlex
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORD = """^a$|b$) it's "q" $5 $(X) $$y"""
# (target, {variable: its word}, [(the flag or tool word before the argument, the variable)])
CASES = [
    ("remote-check", {"RE": WORD}, [("--regex", "RE")]),
    ("remote-check", {"LTC": WORD, "LSF": "test_$a.cpp"}, [("--ltc", "LTC"), ("--lsf", "LSF")]),
    ("remote-check", {"TC": WORD}, [("--tc", "TC")]),
    ("impact-map", {"IMPACT_RE": WORD}, [("--regex", "IMPACT_RE")]),
    ("land-out", {"B": "stage-1", "WHY": WORD, "WHO": "QA"}, [("QA", "WHY")]),
    ("gpu-study", {"RUN": "echo $HOME; " + WORD}, [("-c", "RUN")]),
    ("claim", {"TOPIC": WORD}, [("--topic", "TOPIC")]),
    ("ask", {"SUMMARY": WORD, "LOOK": "$5 a", "QUESTION": "it's $|?", "EVIDENCE": "$(x)"},
     [("--summary", "SUMMARY"), ("--look", "LOOK"), ("--question", "QUESTION"), ("--evidence", "EVIDENCE")]),
]


def printed(target, words):
    """The words of the commands `make -n TARGET` prints with WORDS given, as the shell would split them."""
    args = ["make", "-n", "-s", "--no-print-directory", "-C", ROOT, target] + [f"{k}={v}" for k, v in words.items()]
    done = subprocess.run(args, capture_output=True, text=True, timeout=60)
    text = done.stdout.replace("\\\n", " ")
    out = []
    for line in text.splitlines():
        try:
            out.append(shlex.split(line))
        except ValueError:
            out.append(line.split())
    return out


def check(cases=CASES, show=printed):
    bad = []
    for target, words, wants in cases:
        lines = show(target, words)
        for before, var in wants:
            got = [ws[i + 1] for ws in lines for i, w in enumerate(ws[:-1]) if w == before]
            if words[var] not in got:
                bad.append(f"make {target} {var}={words[var]!r}: after {before} it came out as {got[:2] or 'nothing'}")
    return bad


def main(argv):
    # the check's own proof: a command that loses a dollar, as make did, fails it
    fake = lambda target, words: [["tool", "--regex", words["RE"].replace("$|", "").replace("$)", "")]]
    assert check([("remote-check", {"RE": "^a$|^b$"}, [("--regex", "RE")])], fake), "a lost dollar is found"
    assert not check([("remote-check", {"RE": "^a$|^b$"}, [("--regex", "RE")])], lambda t, w: [["tool", "--regex", w["RE"]]])
    bad = check()
    if bad:
        print("make_words: !! a person's words did not reach the tool as written:\n" + "\n".join(f"  {b}" for b in bad))
        return 1
    print(f"make_words: {sum(len(c[2]) for c in CASES)} words through {len(CASES)} make targets, each as written")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
