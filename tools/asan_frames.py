#!/usr/bin/env python3
"""(Stage 638, docs/TDD_638_ASAN_FRAMES.md) Every generated function's stack frame held under ASan, before a land.

Stage 606's class: a function the build writes from a table (a block per rung, a block per shape) keeps a stack slot
per block under ASan, where an optimised build shares them, so its frame grows with the table until main's sanitizer
run overflows a thread's stack (flame_field's built_kinds at bb8bc1baa, 19 MB; glassware's built_shapes 161 KB at 31
shapes). This compiles the translation units that hold generated functions as the asan tree does (-O2, the
sanitizers), with clang's -fstack-usage (each function's frame: file:line:function bytes), and holds:

- every generated function (defined in generated/, or in a *_built.inc the build writes) to GENERATED_MOST
  (ASAN_FRAMES_GENERATED, 32 KB);
- every other function of those units to OTHER_MOST (ASAN_FRAMES_OTHER, 64 KB since Stage 640: a macOS worker thread has 512 KB, and a flame worker calls several).

    asan_frames.py run BUILD_DIR [--jobs N] [--keep DIR]   # the release tree's compile commands, made ASan's
    asan_frames.py --self-test

It proves itself first in every run: a planted generated function with a frame past GENERATED_MOST, compiled the same
way, must be named, else the run fails (the compiler wrote no frames: the check would pass on nothing). ctest
asan_frames runs it (reads: the generators, their data, these units: tools/gate_cache.py keys it by them).
"""
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

GENERATED_MOST = int(os.environ.get("ASAN_FRAMES_GENERATED", str(32 * 1024)))
OTHER_MOST = int(os.environ.get("ASAN_FRAMES_OTHER", str(64 * 1024)))
# the units that hold generated functions: generated/*.cpp, and the sources that include a *_built.inc
UNITS = re.compile(r"(/generated/builtin_\w+\.cpp|/game/src/(flame_field|glassware)\.cpp)$")
GENERATED = re.compile(r"(^|/)generated/|_built\.inc$")
ASAN = ["-O2", "-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-DCHEM_SANITIZED=1", "-fstack-usage"]
DROP = re.compile(r"^(-O\d|-Os|-Oz|-g\S*|-DNDEBUG|-fstack-usage|-flto\S*)$")
PLANT = "// (Stage 638) asan_frames' own proof: a generated function past its bound\n" \
        "float planted_frame(int i) {\n\tvolatile float a[20000];\n\ta[i % 20000] = 1;\n\treturn a[(i * 7) % 20000];\n}\n"


def su_lines(text):
    """clang's .su lines: [(file, line, function, bytes)] (file:line:col:function or file:line:function, then size)."""
    out = []
    for row in text.splitlines():
        parts = row.split("\t")
        if len(parts) < 2 or not parts[1].strip().isdigit():
            continue
        where, size = parts[0], int(parts[1])
        m = re.match(r"^(.*?):(\d+):(?:\d+:)?(.*)$", where)
        if m:
            out.append((m.group(1), int(m.group(2)), m.group(3), size))
        else:
            out.append((where.rsplit(":", 1)[0], 0, where.rsplit(":", 1)[-1], size))
    return out


def judged(frames, generated_most=None, other_most=None):
    """FRAMES ([(file, line, function, bytes)]) held to the bounds: [(file, line, function, bytes, bound)] past them."""
    gm = GENERATED_MOST if generated_most is None else generated_most
    om = OTHER_MOST if other_most is None else other_most
    out = []
    for f, line, fn, size in frames:
        bound = gm if GENERATED.search(f) else om
        if size > bound:
            out.append((f, line, fn, size, bound))
    return out


def demangled(names):
    try:
        got = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True, timeout=30)
        lines = got.stdout.splitlines()
        return lines if got.returncode == 0 and len(lines) == len(names) else names
    except (OSError, subprocess.SubprocessError):
        return names


def asan_command(command, source, obj, drop=()):
    """A compile command (a string or arguments) made the asan tree's for SOURCE, its object OBJ (DROP: its own unit's
    source, where SOURCE is compiled with another's command): (arguments)."""
    args = shlex.split(command) if isinstance(command, str) else list(command)
    if args and os.path.basename(args[0]) in ("ccache", "sccache"):
        args = args[1:]
    out, skip = [], False
    for a in args:
        if skip:
            skip = False
            continue
        if a in ("-o", "-MF", "-MT", "-MQ"):
            skip = True
            continue
        if a in ("-MD", "-MMD", "-c") or DROP.match(a) or a == source or a in drop:
            continue
        out.append(a)
    return out + ASAN + ["-c", source, "-o", obj]


def units(build):
    """The release tree's compile commands of the units that hold generated functions: [(source, command, dir)]."""
    with open(os.path.join(build, "compile_commands.json")) as f:
        db = json.load(f)
    seen, out = set(), []
    for e in db:
        src = os.path.normpath(os.path.join(e.get("directory", build), e["file"]))
        # (glassware.cpp is in chem_glassgen and chem_lab both: once)
        if UNITS.search(src) and src not in seen and "chem_glassgen.dir" not in (e.get("output") or e.get("command", "")):
            seen.add(src)
            out.append((src, e.get("arguments") or e["command"], e.get("directory", build), e["file"]))
    return out


def compile_all(jobs, work, n):
    """JOBS ([(source, command, dir, the command's own source)]) compiled into WORK, N at once: ([(file, line, function, bytes)], [failures])."""
    def one(i_job):
        i, (src, command, d, own) = i_job
        obj = os.path.join(work, f"u{i}.o")
        got = subprocess.run(asan_command(command, src, obj, drop=(own, os.path.join(d, own))), cwd=d,
                             capture_output=True, text=True)
        su = os.path.splitext(obj)[0] + ".su"
        if got.returncode != 0 or not os.path.exists(su):
            return [], [f"{os.path.basename(src)}: {'no frames written' if got.returncode == 0 else 'not compiled'}: "
                        f"{(got.stderr or got.stdout).strip()[-600:]}"]
        with open(su) as f:
            return su_lines(f.read()), []
    frames, failed = [], []
    with ThreadPoolExecutor(max(1, n)) as pool:
        for fr, fa in pool.map(one, enumerate(jobs)):
            frames += fr
            failed += fa
    return frames, failed


def run(build, n=None, keep=None):
    build = os.path.abspath(build)
    jobs = units(build)
    if not jobs:
        print(f"asan_frames: no unit that holds generated functions in {build}/compile_commands.json")
        return 1
    work = keep or tempfile.mkdtemp(prefix="asan_frames-")
    os.makedirs(work, exist_ok=True)
    # the proof: a planted generated function, compiled as the first unit is (its flags, its compiler)
    plant_dir = os.path.join(work, "generated")
    os.makedirs(plant_dir, exist_ok=True)
    plant = os.path.join(plant_dir, "planted_frame.cpp")
    with open(plant, "w") as f:
        f.write(PLANT)
    first = jobs[0]
    frames, failed = compile_all([(plant, first[1], first[2], first[3])] + jobs, work, n or os.cpu_count() or 4)
    if failed:
        print("asan_frames: FAILED to compile:\n  " + "\n  ".join(failed))
        return 1
    planted = [x for x in judged(frames) if x[2].endswith("planted_frame") or "planted_frame" in x[2]]
    if not planted:
        print("asan_frames: FAILED: the planted generated function's frame was not found past its bound (the compiler "
              "wrote no frames, or the bound is past 80 KB): this check would pass on nothing")
        return 1
    frames = [x for x in frames if "planted_frame" not in x[2]]
    over = judged(frames)
    names = demangled([fn for _, _, fn, _ in frames])
    named = {fn: d for (_, _, fn, _), d in zip(frames, names)}
    worst_gen = max([x for x in frames if GENERATED.search(x[0])], key=lambda x: x[3], default=None)
    worst = sorted(frames, key=lambda x: -x[3])[:5]
    print(f"asan_frames: {len(jobs)} units, {len(frames)} functions under ASan; generated at most "
          f"{GENERATED_MOST // 1024} KB, the rest {OTHER_MOST // 1024} KB (the planted one named: the check fires)")
    if worst_gen:
        print(f"  the largest generated: {worst_gen[3] // 1024} KB {os.path.basename(worst_gen[0])}:{worst_gen[1]} "
              f"{named.get(worst_gen[2], worst_gen[2])[:120]}")
    for f, line, fn, size in worst:
        print(f"  {size // 1024:5d} KB {os.path.basename(f)}:{line} {named.get(fn, fn)[:120]}")
    if over:
        print(f"asan_frames: FAILED: {len(over)} past their bound under ASan (a generated function: each block its own "
              "function, its tables at file scope, as Stages 606 and 638 did; another: its large locals off the stack)")
        for f, line, fn, size, bound in over:
            print(f"  {size // 1024} KB > {bound // 1024} KB  {os.path.basename(f)}:{line} {named.get(fn, fn)[:160]}")
        return 1
    if not keep:
        subprocess.run(["rm", "-rf", work])
    return 0


def self_test():
    su = ("/b/generated/lab_include/lab/flame_field_built.inc:2:6:_ZN3lab11built_kindsEv\t19000000\tstatic\n"
          "/b/generated/builtin_tables.cpp:10:_Z1tv\t4096\tstatic\n"
          "/s/native/game/src/flame_field.cpp:473:24:_ZN3lab2atEv\t265216\tstatic\n"
          "/s/native/game/src/flame_field.cpp:500:3:_ZN3lab3bigEv\t400000\tdynamic,bounded\n"
          "/s/native/game/src/glassware.cpp:12:1:_ZN3lab5smallEv\t96\tstatic\n"
          "su.cpp:asan.module_ctor\t16\tstatic\n"
          "not a line\n")
    frames = su_lines(su)
    assert len(frames) == 6, frames
    assert frames[0] == ("/b/generated/lab_include/lab/flame_field_built.inc", 2, "_ZN3lab11built_kindsEv", 19000000)
    assert frames[1][:2] == ("/b/generated/builtin_tables.cpp", 10) and frames[5][2] == "asan.module_ctor", frames
    over = judged(frames, 32768, 393216)
    assert [(fn, bound) for _, _, fn, _, bound in over] == [("_ZN3lab11built_kindsEv", 32768), ("_ZN3lab3bigEv", 393216)], over
    assert judged(frames, 32768, 300000)[-1][2] == "_ZN3lab3bigEv" and len(judged(frames, 32768, 200000)) == 3
    # a compile command made the asan tree's: its optimisation, its object and its depfile replaced
    cmd = "/usr/bin/c++ -DNDEBUG -I/x -O3 -g -std=c++20 -MD -MT o.o -MF o.d -o CMakeFiles/a.dir/f.cpp.o -c /s/f.cpp"
    a = asan_command(cmd, "/s/f.cpp", "/w/u0.o")
    assert a[:4] == ["/usr/bin/c++", "-I/x", "-std=c++20", "-O2"] and a[-4:] == ["-c", "/s/f.cpp", "-o", "/w/u0.o"], a
    assert "-fstack-usage" in a and "-DNDEBUG" not in a and "-MF" not in a and "o.d" not in a and "-O3" not in a, a
    assert asan_command(["ccache", "clang++", "-c", "/s/f.cpp"], "/s/f.cpp", "/w/u.o")[0] == "clang++"
    p = asan_command(cmd, "/w/generated/planted_frame.cpp", "/w/p.o", drop=("/s/f.cpp",))  # (the plant: another's flags)
    assert "/s/f.cpp" not in p and p[-3] == "/w/generated/planted_frame.cpp", p
    # the units: generated tables and the sources that include a built table, glassgen's copy left out
    with tempfile.TemporaryDirectory() as d:
        db = [{"directory": d, "file": "generated/builtin_tables.cpp", "command": "c++ -c generated/builtin_tables.cpp"},
              {"directory": d, "file": "/s/native/game/src/glassware.cpp",
               "command": "c++ -o CMakeFiles/chem_glassgen.dir/game/src/glassware.cpp.o -c /s/native/game/src/glassware.cpp"},
              {"directory": d, "file": "/s/native/game/src/glassware.cpp",
               "command": "c++ -o CMakeFiles/chem_lab.dir/game/src/glassware.cpp.o -c /s/native/game/src/glassware.cpp"},
              {"directory": d, "file": "/s/native/game/src/flame.cpp", "command": "c++ -c flame.cpp"}]
        with open(os.path.join(d, "compile_commands.json"), "w") as f:
            json.dump(db, f)
        got = units(d)
        assert [os.path.basename(s) for s, _, _, _ in got] == ["builtin_tables.cpp", "glassware.cpp"], got
        assert "chem_lab.dir" in got[1][1], got
    print("asan_frames: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    if argv[:1] == ["run"] and len(argv) > 1:
        n = int(argv[argv.index("--jobs") + 1]) if "--jobs" in argv else None
        keep = argv[argv.index("--keep") + 1] if "--keep" in argv else None
        return run(argv[1], n, keep)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
