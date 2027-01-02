#!/usr/bin/env python3
"""(Stage 1193, GAME_SPEC §13.23) The game minimised, hidden and put behind another app, in a window on macOS, and what
its host made of each held: `make minimise-probe` (the game built: make play-ready).

The user, 2026-12-24: "I minimise but nothing pops up." Two runs of the Godot host's `-- --minimise-probe`, each time-limited
and silent (`--audio-driver Dummy`), the host saying every half second what it sees ("MINI t s mode M draws D focused F
minimised N asleep A asking Q frames K"):

1. minimised by the host itself (as the yellow button and Cmd+M do), then shown again: asleep while minimised, its frames
   standing; asked once shown.
2. watched (`--watch`) while System Events hides it (Cmd+H's), shows it, then puts Finder in front and the game back:
   asleep while hidden, asked once shown; with Finder in front, minimised exactly where macOS stops drawing it (a Finder
   window covering it whole) and, drawn, running on (frames moving).

  minimise_probe.py [GODOT]     # exit 0: every case held; 1: one did not (its lines said); 2: not run (no window here)
"""
import os
import re
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from own_user import own_user  # noqa: E402
LINE = re.compile(r"^MINI (\d+\.\d) s mode (\d) draws (\d) focused (\d) minimised (\d) asleep (\d) asking (\d) frames (\d+)")


def lines(text):
    """The probe's half-second lines: (t, {mode, draws, focused, minimised, asleep, asking, frames})."""
    out = []
    for l in text.splitlines():
        m = LINE.match(l)
        if m:
            keys = ("mode", "draws", "focused", "minimised", "asleep", "asking", "frames")
            out.append((float(m.group(1)), dict(zip(keys, map(int, m.groups()[1:])))))
    return out


def between(rows, a, b):
    return [r for t, r in rows if a <= t < b]


def judged_minimise(rows):
    """Case 1's misses: asleep with its frames standing while minimised (6.5 to 10 s), asked after (12 s on)."""
    miss = []
    held = between(rows, 6.5, 10.0)
    if not held or not all(r["minimised"] and r["asleep"] for r in held):
        miss.append("minimised by its button: not asleep while minimised")
    elif len({r["frames"] for r in held}) > 1:
        miss.append("minimised by its button: frames drawn while asleep")
    after = between(rows, 12.0, 15.0)
    if not after or not all(r["asking"] and not r["asleep"] for r in after):
        miss.append("minimised by its button: not asked once shown again")
    return miss


def judged_watch(rows, marks):
    """Case 2's misses, by the times System Events acted (MARKS, seconds of the probe's clock)."""
    miss = []
    hid, shown, finder, back = marks
    held = between(rows, hid + 1.0, shown)
    if not held or not all(r["minimised"] and r["asleep"] for r in held):
        miss.append("hidden (Cmd+H): not asleep while hidden")
    after = between(rows, shown + 1.0, finder)
    if not after or not all(r["asking"] for r in after):
        miss.append("hidden (Cmd+H): not asked once shown again")
    # another app in front: minimised where macOS stops drawing the window (covered whole), and only there; drawn, it runs on
    behind = between(rows, finder + 1.0, back)
    drawn = [r for r in behind if r["draws"]]
    if not behind or any(r["minimised"] != (not r["draws"] or r["mode"] == 1) for r in behind):
        miss.append("another app in front: taken as minimised where it was drawn, or not where it was not")
    elif drawn and (any(r["asleep"] for r in drawn) or len({r["frames"] for r in drawn}) < 2):
        miss.append("another app in front: drawn, it did not run on")
    return miss


def run(godot, watch, log):
    with own_user() as own:  # (Stage 1733: never the player's folder)
        return run_on(godot, watch, log, own)


def run_on(godot, watch, log, own):
    """The probe in a window, time-limited; WATCH: System Events hides, shows and covers it. (its text, the marks)"""
    args = ["perl", "-e", "alarm 50; exec @ARGV", *own.words, godot, "--audio-driver", "Dummy", "--path", os.path.join(ROOT, "engines", "godot"),
            "--", "--minimise-probe"] + (["--watch"] if watch else [])
    with open(log, "w") as f:
        p = subprocess.Popen(args, stdout=f, stderr=subprocess.STDOUT)
        marks = []
        if watch:
            began = None
            for _ in range(120):
                if "MINI begin" in open(log).read():
                    began = time.time()
                    break
                time.sleep(0.5)

            def tell(what):
                subprocess.run(["osascript", "-e", f'tell application "System Events" to {what}'], capture_output=True)
            proc = f"(first process whose unix id is {p.pid})"
            for at, act in ((4, lambda: tell(f"set visible of {proc} to false")),
                            (9, lambda: (tell(f"set visible of {proc} to true"), tell(f"set frontmost of {proc} to true"))),
                            (14, lambda: subprocess.run(["osascript", "-e", 'tell application "Finder" to activate'], capture_output=True)),
                            (19, lambda: tell(f"set frontmost of {proc} to true"))):
                if began is None:
                    break
                time.sleep(max(0.0, began + at - time.time()))
                act()
                marks.append(time.time() - began)
        p.wait()
    return open(log).read(), marks


def main(argv):
    if sys.platform != "darwin":
        print("minimise_probe: macOS only (the window's minimise and Cmd+H are its)")
        return 2
    if os.environ.get("GPU_WINDOW") != "front":  # (Stage 1963) its cases are a window's in front: never beside somebody's work unasked
        print("minimise_probe: not run: it takes the focus, over and over for a minute. At a person's asking alone: GPU_WINDOW=front make minimise-probe")
        return 2
    godot = argv[1] if len(argv) > 1 else os.environ.get("GODOT_BIN", "godot")
    misses = []
    with tempfile.TemporaryDirectory() as d:
        text, _ = run(godot, False, os.path.join(d, "minimise.log"))
        if "MINI end" not in text:
            print("minimise_probe: the probe did not end (no window here?):\n" + text[-800:])
            return 2
        misses += judged_minimise(lines(text))
        text, marks = run(godot, True, os.path.join(d, "watch.log"))
        if len(marks) < 4 or "MINI end" not in text:
            print("minimise_probe: the watched run did not end:\n" + text[-800:])
            return 2
        found = judged_watch(lines(text), marks)
        if found:  # (what it saw, by the marks)
            print("minimise_probe: the watched run, System Events at " + ", ".join(f"{m:.1f}" for m in marks) + " s:")
            print("\n".join(l for l in text.splitlines() if l.startswith("MINI")))
        misses += found
    for m in misses:
        print(f"  !! minimise_probe: {m}")
    print(f"minimise_probe: {3 - len({m.split(':')[0] for m in misses})} of 3 cases held (minimised by its button, hidden, another app in front)")
    return 1 if misses else 0


def self_test():
    """The judges fire on a corrupted trace: a hidden window that ran on; and pass a good one."""
    good = "\n".join(f"MINI {t / 2:.1f} s mode 0 draws {0 if 5 <= t / 2 < 9 else 1} focused 1 minimised {1 if 5 <= t / 2 < 9 else 0} "
                     f"asleep {1 if 5 <= t / 2 < 9 else 0} asking {1 if t / 2 >= 9 else 0} frames {t if not 5 <= t / 2 < 9 else 10}" for t in range(0, 48))
    marks = (4.0, 9.0, 14.0, 19.0)
    assert judged_watch(lines(good), marks) == [], judged_watch(lines(good), marks)
    bad = good.replace("minimised 1 asleep 1", "minimised 0 asleep 0")
    assert "hidden (Cmd+H): not asleep while hidden" in judged_watch(lines(bad), marks)
    behind = "\n".join(l.replace("minimised 0", "minimised 1") if l.startswith("MINI 15.") else l for l in good.splitlines())
    assert "another app in front: taken as minimised where it was drawn, or not where it was not" in judged_watch(lines(behind), marks)
    mini = "\n".join(f"MINI {t / 2:.1f} s mode {1 if 5 <= t / 2 < 11 else 0} draws 1 focused 1 minimised {1 if 5.5 <= t / 2 < 11 else 0} "
                     f"asleep {1 if 5.5 <= t / 2 < 11 else 0} asking {1 if t / 2 >= 11 else 0} frames {300 if 5.5 <= t / 2 < 11 else t}" for t in range(0, 30))
    assert judged_minimise(lines(mini)) == [], judged_minimise(lines(mini))
    assert judged_minimise(lines(mini.replace("asking 1", "asking 0"))) == ["minimised by its button: not asked once shown again"]
    print("minimise_probe --self-test: ok")
    return 0


if __name__ == "__main__":
    sys.exit(self_test() if sys.argv[1:] == ["--self-test"] else main(sys.argv))
