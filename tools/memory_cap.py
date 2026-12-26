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
import subprocess
import sys
import threading
import time

GB = 2.0 ** 30
JOB_MOST_GB = float(os.environ.get("SLOTS_MEMORY_MOST_GB") or 6)    # a job's largest process
SELF_MOST_GB = float(os.environ.get("TOOL_MEMORY_MOST_GB") or 2)    # a long-running tool of ours
GPU_JOB_MOST_GB = float(os.environ.get("SLOTS_GPU_MEMORY_MOST_GB") or 12)  # a GPU job's: what it holds on the GPU counts too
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
        self.gb, self.what, self.all_gb, self.of, self.capped = 0.0, "", 0.0, None, False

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


def end_tree(pid, grace=GRACE_S):
    """PID and what runs under it ended: a job this process started, never another's."""
    mine = under(pid)
    for sig in (15, 9):
        for p in reversed(mine):
            try:
                os.kill(p, sig)
            except OSError:
                pass
        if sig == 15:
            t0 = time.time()
            while time.time() - t0 < grace and any(footprint(p) for p in mine):
                time.sleep(0.1)


def capped(p, peak, name, most, knob="SLOTS_MEMORY_MOST_GB"):
    """The job P, past its cap, ended with all it started: CAPPED."""
    print(f"!! slots: {name}: memory cap: {peak.gb:.1f} GB in one process (at most {most:g}: {knob}): ended: {peak.what}",
          file=sys.stderr, flush=True)
    peak.capped = True
    end_tree(p.pid)
    p.wait()
    return CAPPED


def run_job(cmd, env=None, name="", most_gb=None, poll_s=2.0, popen=subprocess.Popen):
    """CMD run and watched: (its return code, its Peak). Past MOST_GB (its largest process) it is ended: CAPPED."""
    most = JOB_MOST_GB if most_gb is None else most_gb
    p = popen(cmd, env=env)
    peak = Peak(p.pid)
    try:
        while True:
            try:
                return p.wait(timeout=poll_s), peak
            except subprocess.TimeoutExpired:
                pass
            if peak.look() > most:
                return capped(p, peak, name, most), peak
    except BaseException:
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
    grow = "import time\nx=[]\nwhile len(x)<60: x.append(bytearray(b'a1'*(5<<20))); time.sleep(0.02)\ntime.sleep(60)"
    t0 = time.time()
    rc, k = run_job(["sh", "-c", f'{sys.executable} -c "{grow}"; true'], name="grows (a test's)", most_gb=0.2, poll_s=0.1)
    assert rc == CAPPED and k.gb > 0.2 and time.time() - t0 < 30, (rc, vars(k))
    assert k.of and footprint(k.of) == 0 and "while len(x)<60" in k.what, "its child, the one that grew, ended with it"
    rc, k = run_job([sys.executable, "-c", "import time, sys; time.sleep(1.5); sys.exit(3)"], name="small", most_gb=6, poll_s=0.1)
    assert rc == 3 and 0 < k.gb < 1, (rc, vars(k))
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
    print("memory_cap.py: ok")
    return 0


if __name__ == "__main__":
    if "--self-test" in sys.argv:
        sys.exit(self_test())
    for a in sys.argv[1:]:
        print(f"{a}: {footprint(int(a)) / GB:.2f} GB")
