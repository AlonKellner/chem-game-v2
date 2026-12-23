"""chemsim shell on a terminal (Stage 718, the inbox's q207: keys held by tests): the shell run on a pseudo-terminal,
keys typed, what the lab says read back. python3 -I chemsim_tty.py BINARY SAVE HISTORY"""
import os
import pty
import re
import select
import sys
import time

binary, save, history = sys.argv[1:4]
pid, fd = pty.fork()
if pid == 0:
    os.environ["CHEMSIM_HISTORY"] = history
    os.execv(binary, [binary, "shell", save])

seen = ""
matched = 0  # where the last match ended: the next is looked for after it


def until(pattern, timeout=30.0):
    """what the terminal shows, read until PATTERN (a regex) appears after what was already matched"""
    global seen, matched
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        found = re.compile(pattern).search(seen, matched)
        if found:
            matched = found.end()
            return found
        ready, _, _ = select.select([fd], [], [], 0.2)
        if ready:
            try:
                seen += os.read(fd, 4096).decode("utf-8", "replace")
            except OSError:
                break
    sys.exit("FAIL (tty): %r not shown; the terminal ended with %r" % (pattern, seen[-400:]))


def keys(text):
    os.write(fd, text.encode())


until(r"chemsim 0\.0s> ")
keys("wai\t")                      # Tab: as far as wait and wait_until agree
until(r"> wait\x1b")
keys("\t")                         # Tab again: what it may be, listed
until(r"wait_until")
keys(" 30s\r")
until(r"chemsim 30\.0s> ")          # (the prompt drawn after the command, its clock moved)
keys("\x1b[A")                     # up: the line before
until(r"wait 30s")
keys("\r")
until(r"chemsim 60\.0s> ")
keys("clck\x01\x1b[C\x1b[Co\r")    # home, right, right, an o: "clock"
clock = until(r"([0-9.]+) s\r?\n")
until(r"chemsim 60\.0s> ")
keys("wait 99s\x03")               # ^C: the line dropped
until(r"\^C")
keys("heat fl\t")                  # Tab: an item of the lab
until(r"heat flask ")
keys("\x15digest\r")               # ^U: the line cleared
until(r"[0-9a-f]{64}")
until(r"chemsim 60\.0s> ")
keys("clock\r")
again = until(r"([0-9.]+) s\r?\n")
until(r"chemsim 60\.0s> ")
keys("\x04")                       # ^D on an empty line: the end
status = None
end = time.monotonic() + 30.0
while status is None and time.monotonic() < end:  # (read on while it ends: a terminal not read holds its writes)
    done, code = os.waitpid(pid, os.WNOHANG)
    if done:
        status = code
        break
    if select.select([fd], [], [], 0.2)[0]:
        try:
            seen += os.read(fd, 4096).decode("utf-8", "replace")
        except OSError:
            pass
if status is None:
    os.kill(pid, 9)
    sys.exit("FAIL (tty): ^D did not end the shell")

after = float(clock.group(1))
if abs(float(again.group(1)) - after) > 1e-9:
    sys.exit("FAIL (tty): ^C did not drop the line: the clock moved from %s to %s" % (clock.group(1), again.group(1)))
lines = open(history).read().splitlines()
if os.WEXITSTATUS(status) != 0 or "wait 30s" not in lines or "clock" not in lines or "wait 99s" in lines:
    sys.exit("FAIL (tty): exit %d, history %r" % (os.WEXITSTATUS(status), lines))
print("tty: Tab, up, home and right, ^C, ^U, ^D; the clock at %s s" % clock.group(1))
