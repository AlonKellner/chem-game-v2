#!/usr/bin/env python3
"""A Godot that opens no window and takes no focus (Stage 516, docs/TDD_516_QUIET_WINDOWS.md), for the runs a tool makes
on the GPU. Godot draws with the GPU only with a window ("--headless" draws nothing), and on macOS its window comes to
the front as it opens: every timing, picture and compile took the focus from whoever was at the machine.

tools/slots.py runs every command (gpu, and since Stage 1963 run, of any kind) with a `godot` first on PATH that loads tools/quiet_godot.m into the real one:
the window is made and drawn to, as fast as one in front, and never shown. `make run`, the game itself, holds no GPU
lock and is as it was.

  GPU_WINDOW=1          (Stage 1211) the run's window is shown, drawn as a player's, but behind every other window and
                        never in focus: a one-off that needs a window on the screen (the user, 2026-12-24: "I don't
                        want routine tests which pop up windows into focus"); never a gate's
  GPU_WINDOW=front      the window shown in front, in focus, as before 1211: a person at the machine watching, at their asking
  GPU_AUDIO=1           the run's sound on the speakers (Stage 1030: by default a run with no player is silent,
                        `--audio-driver Dummy`, as its window is hidden; `make run`, the user's own play, is not such a run)
  quiet_godot.py path   # the quiet godot's path (built if need be), for a run outside slots.py
  quiet_godot.py --self-test
  quiet_godot.py --self-test --shown   (Stage 1211) and a one-off: a small window opened behind, never in focus

Built once a version, in ~/Library/Caches/chem-game-v2/quiet_godot/. Off macOS Godot is as it was; where it cannot be built, one with
a window is refused (Stage 1963).
"""
import hashlib
import os
import shlex
import shutil
import subprocess
import sys
import tempfile

SOURCE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "quiet_godot.m")
# the real one's own name and path: its Metal cache is the game's (make run), and `ps` reads as before
SHIM = """#!/bin/bash
# tools/quiet_godot.py (Stage 516): Godot with no window on the screen; GPU_WINDOW=1: shown
for a in "$@"; do
	if [ "$a" = --headless ]; then exec -a godot {godot} "$@"; fi
done
if [ "${{GPU_WINDOW:-}}" = front ]; then exec -a godot {godot} "$@"; fi
export DYLD_INSERT_LIBRARIES={library}
# (Stage 1211) GPU_WINDOW=1: shown, behind every other window, never in focus
if [ "${{GPU_WINDOW:-}}" = 1 ]; then export QUIET_GODOT_SHOWN=1; fi
# (Stage 1030, the user: a run with no player never reaches the speakers) the dummy driver first: a later one asked wins
if [ "${{GPU_AUDIO:-}}" = 1 ]; then exec -a godot {godot} "$@"; fi
exec -a godot {godot} --audio-driver Dummy "$@"
"""

# (Stage 1963) in its place where it cannot be built
GUARD = """#!/bin/bash
for a in "$@"; do
	case "$a" in --headless|--version|--help|-h) exec -a godot {godot} "$@";; esac
done
if [ "${{GPU_WINDOW:-}}" = front ]; then exec -a godot {godot} "$@"; fi
echo "!! quiet_godot: refused: this Godot would open a window and take the focus, and the quiet one could not be built" >&2
exit 1
"""


def cache_dir():
    d = os.path.join(os.path.expanduser("~/Library/Caches"), "chem-game-v2", "quiet_godot")
    return os.environ.get("QUIET_GODOT_DIR") or d


def is_quiet(path):
    return os.path.realpath(path).startswith(os.path.realpath(cache_dir()) + os.sep)


def real(godot=None):
    """The real Godot GODOT names (GODOT_BIN's, else PATH's), past a quiet one; None with none."""
    godot = godot or os.environ.get("GODOT_BIN") or "godot"
    found = shutil.which(godot)
    if found and is_quiet(found):
        rest = os.pathsep.join(p for p in os.environ.get("PATH", "").split(os.pathsep) if p and not is_quiet(p))
        found = os.environ.get("QUIET_GODOT_REAL") or shutil.which("godot", path=rest)
    return found


def made(godot):
    """The quiet `godot` for the real one at GODOT, built if it is not there: its path."""
    with open(SOURCE, "rb") as f:
        key = hashlib.sha256(f.read() + SHIM.encode() + godot.encode()).hexdigest()[:16]
    folder = os.path.join(cache_dir(), key)
    shim = os.path.join(folder, "godot")
    if os.path.exists(shim):
        return shim
    os.makedirs(cache_dir(), exist_ok=True)
    work = tempfile.mkdtemp(prefix=".new.", dir=cache_dir())
    try:
        subprocess.run(["/usr/bin/clang", "-fobjc-arc", "-O1", "-Wall", "-Wextra", "-Wno-unused-parameter", "-Werror", "-dynamiclib",
                        "-framework", "AppKit", "-framework", "Metal", "-framework", "QuartzCore", SOURCE, "-o",
                        os.path.join(work, "quiet.dylib")], check=True, capture_output=True, text=True, timeout=120)
        with open(os.path.join(work, "godot"), "w") as f:
            f.write(SHIM.format(godot=shlex.quote(godot), library=shlex.quote(os.path.join(folder, "quiet.dylib"))))
        os.chmod(os.path.join(work, "godot"), 0o755)
        try:
            os.rename(work, folder)  # whole or not at all: two runs may build it at once
        except OSError:
            if not os.path.exists(shim):
                raise
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return shim


def guard(godot):
    """(Stage 1963) The `godot` of a run where the quiet one could not be built: the real one at GODOT with no window, else refused."""
    folder = os.path.join(cache_dir(), "guard-" + hashlib.sha256(GUARD.encode() + godot.encode()).hexdigest()[:16])
    shim = os.path.join(folder, "godot")
    if not os.path.exists(shim):
        os.makedirs(folder, exist_ok=True)
        fd, new = tempfile.mkstemp(dir=folder)
        with os.fdopen(fd, "w") as f:
            f.write(GUARD.format(godot=shlex.quote(godot)))
        os.chmod(new, 0o755)
        os.replace(new, shim)
    return shim


def quieted(cmd, env):
    """CMD and ENV with Godot quiet in both: first on PATH, as GODOT_BIN where that is set, and in place of the real
    one where CMD names it by its path. As they were off macOS or with GPU_WINDOW=front. (Stage 1963) Where it cannot be built, a
    Godot with a window is refused (GUARD), no longer shown.
    (Stage 1211) GPU_WINDOW=1 is quieted too: its window shown behind, never in focus (the shim's QUIET_GODOT_SHOWN)."""
    if sys.platform != "darwin" or env.get("GPU_WINDOW") == "front":
        return cmd, env
    godot = real(env.get("GODOT_BIN"))
    if not godot:
        return cmd, env
    try:
        shim = made(godot)
    except (OSError, subprocess.SubprocessError) as e:
        print(f"!! quiet_godot: not built ({(getattr(e, 'stderr', None) or str(e)).strip()[:300]}): a Godot with a window is refused",
              file=sys.stderr, flush=True)
        shim = guard(godot)
    env = dict(env, PATH=os.path.dirname(shim) + os.pathsep + env.get("PATH", ""), QUIET_GODOT_REAL=godot)
    if env.get("GODOT_BIN"):
        env["GODOT_BIN"] = shim
    names = {godot, os.path.realpath(godot)}
    return [shim if c in names else c for c in cmd], env


# an application as Godot is one: it asks for a Dock icon, the front, a window on the screen, then says what it got
PROBE = """#import <AppKit/AppKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
int main(int argc, char **argv) { @autoreleasepool {
	NSApplication *app = [NSApplication sharedApplication];
	[app setActivationPolicy:NSApplicationActivationPolicyRegular];
	NSWindow *w = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 80, 60) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
	[app activateIgnoringOtherApps:YES];
	[w makeKeyAndOrderFront:nil]; [w orderFront:nil]; [w orderFrontRegardless]; [w miniaturize:nil];
	[[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.3]];
	CAMetalLayer *layer = [CAMetalLayer layer]; // its next texture: at no pace but its caller's, of the layer's size
	layer.device = MTLCreateSystemDefaultDevice();
	layer.drawableSize = CGSizeMake(64, 48);
	NSDate *t = [NSDate date];
	int drawn = 0;
	id<MTLCommandQueue> queue = [layer.device newCommandQueue];
	for (; layer.device && drawn < 240; ++drawn) { @autoreleasepool {
		id<CAMetalDrawable> next = [layer nextDrawable];
		if (next.texture.width != 64 || next.texture.height != 48) break;
		id<MTLCommandBuffer> to = [queue commandBuffer];
		[to presentDrawable:next]; [to commit]; [to waitUntilCompleted];
	} }
	NSMutableArray *args = [NSMutableArray array];
	for (int i = 1; i < argc; ++i) [args addObject:@(argv[i])];
	printf("policy %ld shown %d active %d key %d inherited %d pictures %s arg %s\\n", (long)app.activationPolicy, w.visible || w.miniaturized,
		app.active, w.keyWindow, getenv("DYLD_INSERT_LIBRARIES") != NULL, !layer.device ? "ok" : drawn == 240 && -t.timeIntervalSinceNow < 1.0 ? "ok" : "held",
		argc > 1 ? [[args componentsJoinedByString:@" "] UTF8String] : "-");
} return 0; }
"""


def probe(folder):
    """(Stage 1963) PROBE built as FOLDER/godot: its path."""
    os.makedirs(folder)
    godot = os.path.join(folder, "godot")
    with open(os.path.join(folder, "probe.m"), "w") as f:
        f.write(PROBE)
    subprocess.run(["/usr/bin/clang", "-fobjc-arc", "-framework", "AppKit", "-framework", "Metal", "-framework", "QuartzCore",
                    os.path.join(folder, "probe.m"), "-o", godot], check=True)
    return godot


def self_test(shown=False):
    if sys.platform != "darwin":
        assert quieted(["godot"], {"PATH": "x"}) == (["godot"], {"PATH": "x"})
        print("quiet_godot: self-test ok (nothing to do off macOS)")
        return 0
    with tempfile.TemporaryDirectory() as d:
        saved = dict(os.environ)
        try:
            os.environ["QUIET_GODOT_DIR"] = os.path.join(d, "cache")
            os.environ.pop("QUIET_GODOT_REAL", None)
            os.environ.pop("GPU_WINDOW", None)
            bin_dir = os.path.join(d, "a folder")
            godot = probe(bin_dir)
            env = dict(os.environ, PATH=bin_dir + os.pathsep + "/usr/bin:/bin")
            env.pop("GODOT_BIN", None)
            os.environ["PATH"] = env["PATH"]
            os.environ.pop("GODOT_BIN", None)
            # (Stage 1030) and silent: the dummy audio driver first on its line
            wanted = "policy %d shown 0 active 0 key 0 inherited 0 pictures ok arg --audio-driver Dummy --path x"
            # by its name through a shell and the system's perl (which lets no DYLD_ variable through), and by its path
            for cmd in (["sh", "-c", "perl -e 'alarm 20; exec @ARGV' godot '--path x'"], [godot, "--path x"]):
                quiet_cmd, quiet_env = quieted(cmd, env)
                said = subprocess.run(quiet_cmd, env=quiet_env, capture_output=True, text=True, timeout=60)
                assert said.stdout.strip() == wanted % 2, (cmd, said.stdout, said.stderr)
            loud = subprocess.run(quiet_cmd, env=dict(quiet_env, GPU_AUDIO="1"), capture_output=True, text=True, timeout=60)
            assert loud.stdout.strip().endswith("arg --path x"), ("GPU_AUDIO=1: its sound as asked", loud.stdout)
            os.environ.update(quiet_env)
            assert real() == godot, "the real one, from inside a quiet run: " + str(real())
            assert quieted([godot], quiet_env)[0] == [os.path.join(os.path.dirname(made(godot)), "godot")], "a run inside a run"
            named = quieted(["x"], dict(env, GODOT_BIN=godot))[1]
            assert is_quiet(named["GODOT_BIN"])
            assert quieted([godot], dict(env, GPU_WINDOW="front")) == ([godot], dict(env, GPU_WINDOW="front"))
            assert is_quiet(quieted([godot], dict(env, GPU_WINDOW="1"))[0][0]), "(Stage 1211) GPU_WINDOW=1 quieted: shown behind"
            # a headless run is the real one, nothing loaded into it; GPU_WINDOW=front inside a hold too; GPU_WINDOW=1 loads
            # it, shown behind (read, not run: a routine test opens no window, behind or not: `--self-test --shown` runs it)
            text = open(made(godot)).read()
            assert text.index("--headless") < text.index("GPU_WINDOW:-}\" = front") < text.index("DYLD_INSERT_LIBRARIES") \
                < text.index("QUIET_GODOT_SHOWN=1"), text
            # (Stage 1963) not built: a window refused, never shown; a headless run the real one
            real_clang, subprocess.run = subprocess.run, None
            try:
                def broken(cmd, **k):
                    raise OSError("no compiler") if cmd[0].endswith("clang") else AssertionError(cmd)
                subprocess.run = broken
                os.environ.update(QUIET_GODOT_DIR=os.path.join(d, "none"), PATH=env["PATH"])
                os.environ.pop("QUIET_GODOT_REAL")
                held_cmd, held_env = quieted([godot, "--path x"], env)
            finally:
                subprocess.run = real_clang
            assert is_quiet(held_cmd[0]) and held_cmd[0] != godot, held_cmd  # (before it is run: the real one would be seen)
            said = subprocess.run(held_cmd, env=held_env, capture_output=True, text=True, timeout=60)
            assert said.returncode == 1 and not said.stdout and "refused" in said.stderr, (held_cmd, said)
            assert "--headless" in open(held_cmd[0]).read()
            if shown:
                # (Stage 1211, a one-off: a window opens behind the person's work for a moment) shown, never active nor key
                behind = subprocess.run(quiet_cmd, env=dict(quiet_env, GPU_WINDOW="1"), capture_output=True, text=True, timeout=60)
                said = behind.stdout.strip()
                # (its pictures at the display's pace: "held", as a player's window's)
                assert said.startswith("policy 0 shown 1 active 0 key 0 inherited 0 pictures "), ("GPU_WINDOW=1: shown behind", said, behind.stderr)
                print("quiet_godot: shown behind: " + said)
        finally:
            os.environ.clear()
            os.environ.update(saved)
    print("quiet_godot: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test(shown=argv[1:2] == ["--shown"])
    if argv[:1] == ["path"]:
        godot = real()
        if not godot:
            print("quiet_godot: no godot found (GODOT_BIN, PATH)", file=sys.stderr)
            return 1
        print(made(godot) if sys.platform == "darwin" else godot)
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
