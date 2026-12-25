#!/usr/bin/env python3
"""The game played by text, one shell call at a time (Stage 686; docs/WORKFLOW.md "Playing by text").

    python3 -I tools/play.py open fizz              begin (its screen, and the commands)
    python3 -I tools/play.py open fizz --hand       begin, played by gestures at places of the screen (Stage 1039)
    python3 -I tools/play.py do 'click item:jar'    one line or several, each answered
    python3 -I tools/play.py close                  end it: the report and the journal's place

`chem_tool play` reads lines and answers them, so a person at a terminal needs nothing else. A session's shell calls end
one by one, so here a small server keeps the game between them (--name NAME, more than one at a time), and ends by itself
after IDLE_S with nothing asked. The journal replays in the game (`chem_tool replay JOURNAL --screen --catalogue ...`).
"""
import argparse
import json
import os
import re
import socket
import subprocess
import sys
import tempfile
import time

IDLE_S = 30 * 60  # a game nobody plays ends by itself
ANSWER_S = 300  # one line's answer, at most: a wait of ten of the lab's minutes takes seconds
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOME = os.path.expanduser("~/Library/Caches/chem-game-v2/play")


class PlayError(Exception):
    pass


def place(name, home=HOME):
    if not re.fullmatch(r"[A-Za-z0-9_-]{1,40}", name):
        raise PlayError(f"a play's name is letters, digits, - and _: {name!r}")
    return os.path.join(home, name)


def binary(root=HERE):
    for tree in ("build-core", "build-ext"):
        path = os.path.join(root, "native", tree, "chem_tool")
        if os.path.exists(path):
            return path
    raise PlayError("chem_tool is not built here: make core")


class Game:
    """One `chem_tool play --framed`: a line given, its answer read up to the NUL that ends it."""

    def __init__(self, command):
        self.p = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        self.first = self.answer()

    def answer(self):
        out = bytearray()
        while True:
            b = self.p.stdout.read1(65536)
            if not b:
                return out.decode("utf-8", "replace")
            out += b
            if out.endswith(b"\0"):
                return out[:-1].decode("utf-8", "replace")

    def say(self, line):
        if self.p.poll() is not None:
            return "The play is over.\n"
        try:
            self.p.stdin.write(line.replace("\n", " ").encode() + b"\n")
            self.p.stdin.flush()
        except BrokenPipeError:
            return "The play is over.\n"
        return self.answer() or "The play is over.\n"

    def end(self):
        try:
            self.p.stdin.close()
        except BrokenPipeError:
            pass
        try:
            self.p.wait(60)
        except subprocess.TimeoutExpired:
            self.p.kill()
            self.p.wait()


def serve(sock, command, ready, idle_s=IDLE_S):
    """The server's life: the game, then a request at a time, until `close` or nobody asks."""
    game = Game(command)
    listener = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    listener.bind(sock)
    listener.listen(4)
    listener.settimeout(idle_s)
    ready(game.first)
    try:
        while True:
            try:
                conn, _ = listener.accept()
            except socket.timeout:
                break
            with conn:
                conn.settimeout(10)
                try:
                    asked = json.loads(conn.makefile("r", encoding="utf-8").readline() or "{}")
                    answer = game.say(asked["line"]) if "line" in asked else ""
                    if asked.get("close"):
                        game.end()
                    conn.sendall(answer.encode())
                except (OSError, ValueError):
                    continue  # (who asked went away: the game stands)
                if asked.get("close"):
                    break
    finally:
        game.end()
        listener.close()
        if os.path.exists(sock):
            os.unlink(sock)


def ask(name, message, home=HOME):
    sock = os.path.join(place(name, home), "s")
    c = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    c.settimeout(ANSWER_S)
    try:
        c.connect(sock)
    except OSError:
        raise PlayError(f"no play is open under the name {name}: play.py open EXPERIMENT") from None
    with c:
        c.sendall(json.dumps(message).encode() + b"\n")
        c.shutdown(socket.SHUT_WR)
        out = b""
        while True:
            b = c.recv(65536)
            if not b:
                return out.decode("utf-8", "replace")
            out += b


def begin(name, command, home=HOME, idle_s=IDLE_S):
    """The server started apart from this shell; its first answer."""
    d = place(name, home)
    os.makedirs(d, exist_ok=True)
    sock = os.path.join(d, "s")
    if os.path.exists(sock):
        try:
            c = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
            c.connect(sock)
            c.close()
            raise PlayError(f"a play named {name} is open: close it, or --name another")
        except OSError:
            os.unlink(sock)  # (its server is gone)
    r, w = os.pipe()
    pid = os.fork()
    if pid == 0:
        try:
            os.close(r)
            os.setsid()
            null = os.open(os.devnull, os.O_RDWR)
            for fd in (0, 1, 2):
                os.dup2(null, fd)

            def ready(text):
                os.write(w, text.encode())
                os.close(w)

            serve(sock, command, ready, idle_s)
        finally:
            os._exit(0)
    os.close(w)
    with os.fdopen(r, "rb") as f:
        return f.read().decode("utf-8", "replace")


def closed(name, home=HOME):
    """The report as the maker reads it."""
    d = place(name, home)
    try:
        with open(os.path.join(d, "report.json"), encoding="utf-8") as f:
            j = json.load(f)
    except (OSError, ValueError):
        raise PlayError(f"no report was written in {d}") from None
    lines = [f"{j['title']}: {j.get('tutorial', 'no tutorial')}, {j.get('steps_passed', 0)} of {j.get('steps', 0)} steps, {j['actions']} actions"]
    if "solved" in j:
        lines[0] = f"{j['title']}: a puzzle, {'solved' if j['solved'] else 'not solved'}, {j['actions']} actions"
    if j.get("at_step"):
        lines.append(f"it stood at: {j['at_step']}")
    for kind, title in (("stuck", "could not do it"), ("confused", "did not understand it"), ("bug", "a bug"), ("note", "a note")):
        for t in (t for t in j["told"] if t["kind"] == kind):
            lines.append(f"{title} ({t['step'] or 'no step'}; frame {t['frame']}): {t['text']}")
    lines.append(f"report: {os.path.join(d, 'report.json')}")
    lines.append(f"replay: native/build-core/chem_tool replay {j['journal']} --screen --catalogue data/experiments.json")
    return "\n".join(lines)


def self_test():
    # a game in the place of chem_tool's: it answers each line with its length, and ends at "quit"
    fake = "import sys\nsys.stdout.write('begin\\0'); sys.stdout.flush()\nfor l in sys.stdin:\n  l=l.rstrip('\\n')\n  sys.stdout.write('%d %s\\0' % (len(l), l)); sys.stdout.flush()\n  if l=='quit': break\n"
    with tempfile.TemporaryDirectory(dir="/tmp") as home:  # (a unix socket's path is short)
        command = [sys.executable, "-I", "-c", fake]
        assert begin("t", command, home, idle_s=20) == "begin"
        assert ask("t", {"line": "click item:jar's"}, home) == "16 click item:jar's"
        assert ask("t", {"line": "two\nlines"}, home) == "9 two lines", "a line's own newline is a space"
        try:
            begin("t", command, home)
            raise AssertionError("two plays under one name")
        except PlayError:
            pass
        assert begin("u", command, home, idle_s=20) == "begin", "another name is another game"
        assert ask("u", {"line": "quit"}, home) == "4 quit"
        assert ask("u", {"line": "more"}, home) == "The play is over.\n"
        ask("u", {"close": True}, home)
        ask("t", {"close": True}, home)
        for _ in range(100):
            if not os.path.exists(os.path.join(home, "t", "s")):
                break
            time.sleep(0.05)
        try:
            ask("t", {"line": "x"}, home)
            raise AssertionError("a closed play answered")
        except PlayError:
            pass
        assert begin("v", command, home, idle_s=0.3) == "begin"
        time.sleep(1.5)
        assert not os.path.exists(os.path.join(home, "v", "s")), "a play nobody plays ends by itself"
        for bad in ("", "../x", "a b"):
            try:
                place(bad, home)
                raise AssertionError(bad)
            except PlayError:
                pass
        for solved, words in ((True, "Cups: a puzzle, solved, 9 actions"), (False, "Cups: a puzzle, not solved, 9 actions")):
            with open(os.path.join(home, "v", "report.json"), "w", encoding="utf-8") as f:
                json.dump({"title": "Cups", "solved": solved, "actions": 9, "told": [], "journal": "j"}, f)
            assert closed("v", home).splitlines()[0] == words, "(Stage 1218) a puzzle's report says if it was solved"
    print("play: ok")


def main(argv):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("verb", nargs="?", choices=("open", "do", "close"))
    p.add_argument("words", nargs="*")
    p.add_argument("--name", default="")
    p.add_argument("--actions", type=int, default=0, help="the lines that act it takes at most")
    p.add_argument("--hand", action="store_true", help="played by gestures at places of the screen, no names (Stage 1039)")
    p.add_argument("--self-test", action="store_true")
    a = p.parse_args(argv)
    if a.self_test:
        return self_test()
    name = a.name or re.sub(r"[^A-Za-z0-9_-]", "-", os.path.basename(HERE))[:40]  # (a worktree's own play)
    if a.verb == "open" and len(a.words) == 1:
        d = place(name)
        command = [binary(), "play", a.words[0], "--framed", "--journal", os.path.join(d, "journal.jsonl"), "--report", os.path.join(d, "report.json")] + (["--hand"] if a.hand else [])
        print(begin(name, command + (["--actions", str(a.actions)] if a.actions > 0 else [])), end="")
    elif a.verb == "do" and a.words:
        for line in a.words:
            if len(a.words) > 1:
                print("> " + line)
            print(ask(name, {"line": line}), end="")
    elif a.verb == "close" and not a.words:
        ask(name, {"close": True})
        print(closed(name))
    else:
        p.error("open EXPERIMENT, do 'LINE'..., or close")


if __name__ == "__main__":
    try:
        main(sys.argv[1:])
    except PlayError as e:
        sys.exit(f"play: {e}")
