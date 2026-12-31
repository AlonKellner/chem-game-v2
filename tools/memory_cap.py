#!/usr/bin/env python3
"""What our processes take of this machine's memory, and a cap on it (Stage 1586, docs/TDD_1586_WHILE_A_PERSON_PLAYS.md).
On 2026-12-23 one Python of ours, in a loop that never ended, grew to 363 GB of pages, nearly all compressed, and macOS
began to end its own services.

Read is macOS's own "footprint" (proc_pid_rusage), what Activity Monitor calls Memory: it counts a page compressed or
swapped out, which the resident size (ps's rss) does not. Elsewhere: /proc's resident and swapped sizes.

  Peak(pid)            # tools/slots.py's watch of a job: the largest process under it, and all of them together
  guard(name)          # a long-running tool's watch of itself: past SELF_MOST_GB it says so in the error ledger and ends
  memory_cap.py PID... # what each takes now, GB
  memory_cap.py --self-test
"""
import ctypes
import os
import signal
import subprocess
import sys
import threading
import time

GB = 2.0 ** 30
JOB_MOST_GB = float(os.environ.get("SLOTS_MEMORY_MOST_GB") or 6)    # a job's largest process
SELF_MOST_GB = float(os.environ.get("TOOL_MEMORY_MOST_GB") or 2)    # a long-running tool of ours
GPU_JOB_MOST_GB = float(os.environ.get("SLOTS_GPU_MEMORY_MOST_GB") or 12)  # a GPU job's: what it holds on the GPU counts too
FREE_LEAST = 20     # % of this Mac's memory free: under it no slot is given and every job of ours is paused,
FREE_AGAIN = 25     # until so much is free again,
FREE_FLOOR = 8      # ended where even so it falls under this,
PAUSED_MOST_S = float(os.environ.get("SLOTS_PAUSED_MOST_S") or 600)  # or stays short this long: a paused job keeps its memory
OURS_MOST_GB = 8.0  # any process of our programs, under the slots or not: the error ledger's (tools/errors.py)
OURS = ("python", "chem", "lab_tests", "ctest", "ninja", "clang", "godot")
SELF_POLL_S = 30.0
GRACE_S = 10.0   # asked to end (SIGTERM), then killed this long after
CAPPED = 137     # a job ended for its memory: its return code, as a shell says a killed one
ENDED = 70       # a tool that ended itself


class Usage(ctypes.Structure):
    """rusage_info_v2 (sys/resource.h) up to what is read here, and room for the rest."""
    _fields_ = [("uuid", ctypes.c_uint8 * 16)] + [(n, ctypes.c_uint64) for n in (
        "user_time", "system_time", "pkg_idle_wkups", "interrupt_wkups", "pageins", "wired_size", "resident_size",
        "phys_footprint")] + [("rest", ctypes.c_uint64 * 32)]


def libproc():
    if not hasattr(libproc, "lib"):
        libproc.lib = ctypes.CDLL("/usr/lib/libproc.dylib") if sys.platform == "darwin" else None
    return libproc.lib


def footprint(pid):
    """PID's memory in bytes, compressed and swapped pages counted; 0 where it is gone or not ours to read."""
    if sys.platform == "darwin":
        u = Usage()
        return int(u.phys_footprint) if libproc().proc_pid_rusage(int(pid), 2, ctypes.byref(u)) == 0 else 0
    try:
        with open(f"/proc/{pid}/status") as f:
            return sum(int(l.split()[1]) * 1024 for l in f if l.startswith(("VmRSS:", "VmSwap:")))
    except (OSError, ValueError, IndexError):
        return 0


def free_percent():
    """How much of this Mac's memory is free, % (what `memory_pressure` prints: kern.memorystatus_level); 100 elsewhere.
    MEMORY_FREE_FILE: a test's, read from a file."""
    f = os.environ.get("MEMORY_FREE_FILE")
    if f:
        try:
            return int(open(f).read())
        except (OSError, ValueError):
            return 100
    if sys.platform != "darwin":
        return 100
    v, n = ctypes.c_int(100), ctypes.c_size_t(4)
    return v.value if libproc().sysctlbyname(b"kern.memorystatus_level", ctypes.byref(v), ctypes.byref(n), None, 0) == 0 else 100


def short():
    """Whether no new job of ours should start: too little memory free."""
    return free_percent() < FREE_LEAST


def pids_of(kind, info):
    """(macOS) proc_listpids: every process (1, 0), or the children of one (6, its pid). A whole `ps` took over a second
    on a busy machine, too much to ask again and again beside every job."""
    buf = (ctypes.c_int32 * 16384)()
    n = libproc().proc_listpids(kind, ctypes.c_uint32(info), buf, ctypes.sizeof(buf))
    return [p for p in buf[:max(0, n) // 4] if p > 0]


def every():
    """Every process on the machine."""
    if sys.platform == "darwin":
        return pids_of(1, 0)
    return [int(d) for d in os.listdir("/proc") if d.isdigit()]


def children(pid):
    if sys.platform == "darwin":
        return pids_of(6, pid)
    try:
        with open(f"/proc/{pid}/task/{pid}/children") as f:
            return [int(x) for x in f.read().split()]
    except (OSError, ValueError):
        return []


def program(pid):
    """The path of the program PID runs, '' where it is gone or not to be read."""
    if sys.platform == "darwin":
        buf = ctypes.create_string_buffer(4096)
        n = libproc().proc_pidpath(int(pid), buf, 4096)
        return buf.raw[:n].decode("utf-8", "replace") if n > 0 else ""
    try:
        return os.readlink(f"/proc/{pid}/exe")
    except OSError:
        return ""


class Bsd(ctypes.Structure):
    """(macOS) proc_pidinfo's PROC_PIDTBSDINFO: when a process started is its last two."""
    _fields_ = [("before", ctypes.c_char * 120), ("start_s", ctypes.c_uint64), ("start_us", ctypes.c_uint64)]


def started(pid):
    """(Stage 1797) When PID started, seconds since 1970; None where it is gone or not ours to read."""
    if sys.platform == "darwin":
        b = Bsd()
        n = libproc().proc_pidinfo(int(pid), 3, ctypes.c_uint64(0), ctypes.byref(b), ctypes.sizeof(b))
        return b.start_s + b.start_us / 1e6 if n == ctypes.sizeof(b) else None
    try:
        with open(f"/proc/{pid}/stat") as f:
            ticks = int(f.read().rsplit(")", 1)[1].split()[19])
        with open("/proc/stat") as f:
            boot = next(int(l.split()[1]) for l in f if l.startswith("btime "))
        return boot + ticks / os.sysconf("SC_CLK_TCK")
    except (OSError, ValueError, IndexError, StopIteration):
        return None


def command(pid):
    """PID's command line, else its program."""
    try:
        got = subprocess.run(["ps", "-o", "command=", "-p", str(pid)], capture_output=True, text=True, errors="replace", timeout=10).stdout
    except (OSError, subprocess.TimeoutExpired):
        got = ""
    return got.strip() or program(pid)


def under(root, kids=children):
    """ROOT and every process under it, ROOT first."""
    out, i = [root], 0
    while i < len(out):
        out += [k for k in kids(out[i]) if k not in out]
        i += 1
    return out


class Peak:
    """The most a job took: its largest process (`gb`, `what`) and all together (`all_gb`), as look() found them."""

    def __init__(self, pid, read=footprint, kids=children, name=command):
        self.pid, self.read, self.kids, self.name = pid, read, kids, name
        self.gb, self.what, self.all_gb, self.of = 0.0, "", 0.0, None

    def look(self):
        """Read now: this look's largest process, in GB."""
        sizes = [(self.read(p) / GB, p) for p in under(self.pid, self.kids)]
        gb, pid = max(sizes)
        if gb > self.gb:
            self.gb = gb
            if pid != self.of:  # (its line asked once, when another process becomes the largest)
                self.of, self.what = pid, self.name(pid)[:160]
        self.all_gb = max(self.all_gb, sum(s for s, _ in sizes))
        return gb

    def entry(self):
        """For the job's line of the log."""
        return {"peak_gb": round(self.gb, 2), "peak_all_gb": round(self.all_gb, 2), "peak_of": self.what[:80]}


def signalled(pids, sig):
    for p in pids:
        try:
            os.kill(p, sig)
        except OSError:
            pass


class Watch:
    """A job P of ours, looked at every LOOK_S: its memory (Peak) held to MOST_GB, and paused while the machine is short of it."""
    LOOK_S = 2.0

    def __init__(self, p, name, most_gb=None, knob="SLOTS_MEMORY_MOST_GB", pauses=True, free=free_percent, now=time.time):
        self.p, self.name, self.knob, self.pauses, self.free, self.now = p, name, knob, pauses, free, now
        self.most = JOB_MOST_GB if most_gb is None else most_gb
        self.peak, self.since, self.paused_s, self.ended, self.was, self.stopped = Peak(p.pid), None, 0.0, "", None, []

    def say(self, what):
        print(f"!! slots: {self.name}: {what}", file=sys.stderr, flush=True)

    def pause(self, free):
        self.since = self.now()
        self.say(f"paused: {free} % of the memory is free (under {FREE_LEAST})")

        def gone(sig, _):  # (ended from outside while paused: its job goes on first, never left stopped)
            self.resume()
            signal.signal(sig, signal.SIG_DFL)
            os.kill(os.getpid(), sig)
        if threading.current_thread() is threading.main_thread():
            self.was = signal.signal(signal.SIGTERM, gone)
        self.stop()

    def stop(self):
        self.stopped = under(self.p.pid)
        signalled(self.stopped, signal.SIGSTOP)

    def resume(self):
        if self.since is None:
            return
        signalled(reversed(self.stopped), signal.SIGCONT)
        self.paused_s += self.now() - self.since
        self.since = None
        if self.was is not None:
            signal.signal(signal.SIGTERM, self.was)
            self.was = None

    def end(self, why):
        self.ended = why
        self.say(f"{why}: ended")
        self.resume()
        end_tree(self.p.pid)
        self.p.wait()
        return CAPPED

    def look(self):
        """One look: CAPPED where it was ended, else None."""
        if self.peak.look() > self.most:
            return self.end(f"memory cap: {self.peak.gb:.1f} GB in one process (at most {self.most:g}: {self.knob}): {self.peak.what}")
        if not self.pauses:
            return None
        free = self.free()
        if free < FREE_FLOOR:
            return self.end(f"memory low: {free} % of the machine's is free (under {FREE_FLOOR})")
        if self.since is None:
            if free < FREE_LEAST:
                self.pause(free)
        elif free >= FREE_AGAIN:
            self.resume()
            self.say(f"goes on: {free} % of the memory is free")
        elif self.now() - self.since > PAUSED_MOST_S:
            return self.end(f"memory low: paused {PAUSED_MOST_S / 60:.0f} min and {free} % of the machine's is free")
        elif len(under(self.p.pid)) > len(self.stopped):
            self.stop()  # (a child started as the others were stopped)
        return None

    def entry(self):
        """For the job's line of the log."""
        return {**self.peak.entry(), **({"paused_s": round(self.paused_s, 1)} if self.paused_s else {}),
                **({"memory": self.ended[:160]} if self.ended else {})}


def end_tree(pid, grace=GRACE_S):
    """PID and what runs under it ended: a job this process started, never another's."""
    mine = under(pid)
    signalled(reversed(mine), signal.SIGTERM)
    t0 = time.time()
    while time.time() - t0 < grace and any(footprint(p) for p in mine):
        time.sleep(0.1)
    signalled(reversed(mine), signal.SIGKILL)


def ninjas(pid):
    """The ninja processes under PID."""
    return [p for p in under(pid) if os.path.basename(program(p)) == "ninja"]


def run_job(cmd, env=None, name="", most_gb=None, look_s=None, popen=subprocess.Popen, pauses=True, again=None, stop=None):
    """CMD run and watched: (its return code, its Watch). STOP (Stage 1797): asked at each look; once true CMD is ended. AGAIN (Stage 1602): asked at each look while ninja runs under it; the
    (command, environment) it gives is started in CMD's place once ninja has stopped: what ninja had made stays made."""
    p = popen(cmd, env=env)
    w = Watch(p, name, most_gb, pauses=pauses)
    try:
        while True:
            try:
                return p.wait(timeout=w.LOOK_S if look_s is None else look_s), w
            except subprocess.TimeoutExpired:
                pass
            if w.look() is not None:
                return CAPPED, w
            if stop and stop():
                w.resume()
                end_tree(p.pid)
                return p.wait(), w
            if again and w.since is None and (at := ninjas(p.pid)) and (new := again()):
                signalled(at, signal.SIGINT)  # (ninja alone: it ends its compilers and takes away what they half made)
                if p.wait() == 0:
                    return 0, w  # (it was done as it was asked)
                p = popen(new[0], env=new[1])
                w.p, w.peak.pid = p, p.pid
    except BaseException:
        w.resume()
        if p.poll() is None:  # (Ctrl-C reaches it too: as subprocess.run, a moment for it, then ended)
            try:
                p.wait(timeout=0.25)
            except subprocess.TimeoutExpired:
                p.kill()
                p.wait()
        raise


def tell(what):
    """WHAT in the error ledger, Watch's (MEMORY_TELL=0: a test's, not told)."""
    if os.environ.get("MEMORY_TELL") == "0":
        return
    try:
        subprocess.run([sys.executable, "-I", os.path.join(os.path.dirname(os.path.abspath(__file__)), "errors.py"), "report", what, "Watch"],
                       capture_output=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired):
        pass


def look_at_self(name, most_gb, read=footprint, say=tell, end=None):
    """One look of a tool at itself: past MOST_GB said, and END (the process, at once)."""
    gb = read(os.getpid()) / GB
    if gb <= most_gb:
        return False
    line = f"{name} ended itself: {gb:.1f} GB of memory (at most {most_gb:g}, tools/memory_cap.py)"
    print(f"!! {line}", file=sys.stderr, flush=True)
    say(line)
    (end or (lambda: os._exit(ENDED)))()
    return True


def large(most_gb=OURS_MOST_GB, pids=every, read=footprint, prog=program, name=command):
    """[(pid, GB, command)] of the processes of our programs over MOST_GB, whoever started them."""
    out = []
    for pid in pids():
        gb = read(pid) / GB
        if gb > most_gb and os.path.basename(prog(pid)).lower().startswith(OURS):
            out.append((pid, gb, name(pid)[:160]))
    return out


def start_again(argv):
    """ARGV started 3 s from now, apart from this process, which ends meanwhile and lets its locks go."""
    subprocess.Popen(["sh", "-c", 'sleep 3; exec "$@"', "sh", *argv], stdin=subprocess.DEVNULL, start_new_session=True)


def guard(name, most_gb=None, poll_s=SELF_POLL_S, end=None, again=None):
    """A thread that looks at this process every POLL_S: a loop that never comes back to its own round is seen too. AGAIN:
    the command to start in its place once it has ended itself."""
    if again and end is None:
        def end():
            start_again(again)
            os._exit(ENDED)

    def watch():
        while not look_at_self(name, SELF_MOST_GB if most_gb is None else most_gb, end=end):
            time.sleep(poll_s)
    t = threading.Thread(target=watch, daemon=True)
    t.start()
    return t


def pause_self_test():
    """The machine short of memory: a real job and its child stopped, then going on; ended under the floor, or short too long."""
    state = lambda pid: subprocess.run(["ps", "-o", "state=", "-p", str(pid)], capture_output=True, text=True).stdout.strip()[:1]
    free, at = [90], [0.0]

    def started():
        p = subprocess.Popen(["sh", "-c", "sleep 60; true"])
        t0 = time.time()
        while len(under(p.pid)) < 2 and time.time() - t0 < 20:
            time.sleep(0.02)
        return p, under(p.pid), Watch(p, "a test's", 6, free=lambda: free[0], now=lambda: at[0])
    p, both, w = started()
    try:
        assert len(both) == 2 and w.look() is None and "T" not in map(state, both)
        free[0] = FREE_LEAST
        assert w.look() is None and "T" not in map(state, both), "at the limit, not under it"
        free[0] = FREE_LEAST - 1
        assert w.look() is None and [state(x) for x in both] == ["T", "T"], "paused, its child too"
        at[0], free[0] = 60.0, FREE_AGAIN - 1
        assert w.look() is None and state(p.pid) == "T", "a little more free: still paused"
        free[0] = FREE_AGAIN
        assert w.look() is None and "T" not in map(state, both) and w.entry()["paused_s"] == 60, w.entry()
        free[0] = FREE_FLOOR - 1
        assert w.look() == CAPPED and not any(footprint(x) for x in both) and "memory low" in w.entry()["memory"], w.entry()
        p, both, w = started()
        free[0] = FREE_LEAST - 1
        assert w.look() is None and state(p.pid) == "T"
        at[0] += PAUSED_MOST_S + 1
        assert w.look() == CAPPED and not any(footprint(x) for x in both), "short for ten minutes: it gives its memory back"
    finally:
        p.kill()
        p.wait()
    # its watcher ended from outside while it is paused: the job is not left stopped
    code = ("import sys, os, subprocess, time; sys.path.insert(0, sys.argv[1]); import memory_cap as m\n"
            "p = subprocess.Popen(['sleep', '20']); w = m.Watch(p, 't', 6, free=lambda: 10)\n"
            "w.look(); print(p.pid, flush=True); time.sleep(60)")
    q = subprocess.Popen([sys.executable, "-c", code, os.path.dirname(os.path.abspath(__file__))], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
    pid = int(q.stdout.readline())
    try:
        assert state(pid) == "T"
        q.terminate()
        assert q.wait(timeout=30) == -signal.SIGTERM and state(pid) in ("S", "R", "I"), state(pid)
    finally:
        signalled([pid], signal.SIGKILL)
        q.stdout.close()
    assert 0 < free_percent() <= 100


def found_self_test():
    """Every tool that imports this file or playing.py finds them as it is really run: python3 -I leaves a script's own
    directory out, and the wait for this stage's own sign-off stopped on it."""
    here = os.path.dirname(os.path.abspath(__file__))
    users = []
    for f in sorted(os.listdir(here)):
        if f.endswith(".py") and f != "memory_cap.py":
            with open(os.path.join(here, f), encoding="utf-8") as g:
                if any(line.split()[:2] in (["import", "memory_cap"], ["import", "playing"]) for line in g):
                    users.append(f)
    assert {"inbox.py", "slots.py", "train.py", "errors.py"} <= set(users), users
    code = "import runpy, sys; runpy.run_path(sys.argv[1], run_name='looked_at'); import memory_cap, playing"
    runs = [(f, subprocess.Popen([sys.executable, "-I", "-c", code, os.path.join(here, f)], stdout=subprocess.DEVNULL,
                                 stderr=subprocess.PIPE, text=True)) for f in users]
    said = [(f, p.communicate(timeout=60)[1][-300:], p.returncode) for f, p in runs]
    bad = [(f, e) for f, e, code in said if code]
    assert not bad, bad


def self_test():
    mb = 1 << 20
    before = footprint(os.getpid())
    block = bytearray(os.urandom(1 << 16) * (64 * 16))  # 64 MB, written
    assert footprint(os.getpid()) - before > 40 * mb, (before / mb, footprint(os.getpid()) / mb)
    del block
    assert footprint(2 ** 30) == 0, "no such process"
    # the tree: a job's children's children counted, a neighbour not
    kids = {1: [5, 8], 5: [6], 6: [7]}
    of = lambda p: kids.get(p, [])
    assert under(5, of) == [5, 6, 7] and under(99, of) == [99]
    sizes = {5: GB, 6: GB, 7: 3 * GB, 8: 90 * GB}
    asked = []
    k = Peak(5, sizes.get, of, lambda p: asked.append(p) or {7: "lab_tests"}.get(p, "sh"))
    assert k.look() == 3 and (k.gb, k.what, k.all_gb) == (3, "lab_tests", 5), vars(k)
    sizes[7] = GB
    assert k.look() == 1 and k.entry() == {"peak_gb": 3, "peak_all_gb": 5, "peak_of": "lab_tests"}, "the most, not the last"
    sizes[7] = 4 * GB
    assert k.look() == 4 and asked == [7], "its line asked once"
    # this machine's own: a child found, its program and its line read
    c = subprocess.Popen(["sleep", "30"])
    try:
        assert c.pid in children(os.getpid()) and c.pid in every() and program(c.pid).endswith("sleep") and command(c.pid) == "sleep 30"
    finally:
        c.kill()
        c.wait()
    # a job that grows is ended, with the child that grew; one that does not gets its own return code
    # (its mark first: a line is kept to 160 letters, and Homebrew's Python alone is 124 of them)
    grow = "grows=1\nimport time\nx=[]\nwhile len(x)<60: x.append(bytearray(b'a1'*(5<<20))); time.sleep(0.02)\ntime.sleep(60)"
    t0 = time.time()
    rc, w = run_job(["sh", "-c", f'{sys.executable} -c "{grow}"; true'], name="grows (a test's)", most_gb=0.2, look_s=0.1, pauses=False)
    k = w.peak
    assert rc == CAPPED and k.gb > 0.2 and "memory cap" in w.ended and time.time() - t0 < 30, (rc, vars(k))
    assert k.of and footprint(k.of) == 0 and "grows=1" in k.what, "its child, the one that grew, ended with it"
    rc, w = run_job([sys.executable, "-c", "import time, sys; time.sleep(1.5); sys.exit(3)"], name="small", most_gb=6, look_s=0.1, pauses=False)
    assert rc == 3 and 0 < w.peak.gb < 1 and not w.ended, (rc, vars(w.peak))
    pause_self_test()
    # a tool of its own past its cap: said, then ended; under it, nothing
    heard = []
    assert not look_at_self("t", 2, lambda _: GB, heard.append, lambda: heard.append("end")) and not heard
    assert look_at_self("t", 2, lambda _: 3 * GB, heard.append, lambda: heard.append("end")) and heard[1] == "end" and "3.0 GB" in heard[0]
    ours = {1: ("/opt/x/python3.13", 9), 2: ("/x/Google Chrome", 30), 3: ("/x/lab_tests", 2), 4: ("/x/Slay the Spire 2", 20)}
    got = large(8, lambda: list(ours), lambda p: ours[p][1] * GB, lambda p: ours[p][0], lambda p: "its line")
    assert got == [(1, 9.0, "its line")], got
    # and from inside a loop that never comes back
    code = ("import sys; sys.path.insert(0, sys.argv[1]); import memory_cap as m\nm.tell = lambda w: print('told', w, flush=True)\n"
            "m.look_at_self.__defaults__ = (m.footprint, m.tell, None)\nm.guard('a loop', 0.2, 0.05)\nx=[]\n"
            "while True: x.append(bytearray(b'a1'*(1<<20)))\n")
    r = subprocess.run([sys.executable, "-c", code, os.path.dirname(os.path.abspath(__file__))], capture_output=True, text=True, timeout=60)
    assert r.returncode == ENDED and "told a loop ended itself" in r.stdout, r
    found_self_test()
    print("memory_cap.py: ok")
    return 0


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        sys.exit(self_test())
    for a in sys.argv[1:]:
        print(f"{a}: {footprint(int(a)) / GB:.2f} GB")
