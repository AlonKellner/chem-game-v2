#!/usr/bin/env python3
"""A model plays an experiment as a beginner, by text (Stage 688, docs/TDD_688_A_MODEL_AS_THE_BEGINNER.md).

    python3 -I tools/beginner.py EXPERIMENT [--model claude-haiku-5-5] [--actions N] [--tokens N] [--dollars D]
    python3 -I tools/beginner.py EXPERIMENT --ask-only     the question before the play, and nothing played
    python3 -I tools/beginner.py --self-test

Started by hand, never by a make, a gate or a schedule (the user, 2026-12-21): it is the user's own plan that pays. One at
a time. The player is a run of Claude Code apart from every session: in an empty folder, none of its built-in tools, no
settings, skills or memory, words of its own for a system prompt, and one tool, the game's (`chem_tool play`, Stage 686).
Before it plays it is asked what it knows and which tools it has: more than the game's one, or a word of this project, and
nothing is played. It is stopped at its actions (by the tutorial's length), its tokens, its
dollars, half an hour, the same line twenty times running, or a warning of the plan's limits.

Kept in ~/Library/Caches/chem-game-v2/beginner/EXPERIMENT-DATE/: beginner.json (what it knew, what it could not do and what
it did not understand, apart and in its own words, how it ended, its tokens), the play's report and journal, the talk.
"""
import argparse
import datetime
import fcntl
import glob
import json
import os
import re
import subprocess
import sys
import tempfile
import threading

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOME = os.path.expanduser("~/Library/Caches/chem-game-v2/beginner")
MODEL = "claude-haiku-5-5"
TOKENS, DOLLARS, SECONDS = 1_000_000, 0.50, 30 * 60
SAME_MOST = 20  # the same line so many times running ends the play: a hundred tell no more (the inbox, question 142)
LINES_MOST = 5  # the lines one call takes
TOOL = "mcp__game__play"

PLAYER = """You are a first-year student who has never used this program. It is a chemistry lab on a screen, and you see the
screen as text: what is on it, by name, and what is written on it. You have one tool, `play`, which does what a hand would do
with the mouse and the keys and tells you what the screen then shows.

Follow the tutorial's card, step by step, to its end. Go only by what the screen tells you and what a first-year student
knows. Do not guess at names that are not on the screen.

Say what goes wrong while it goes wrong, with these two lines, and keep them apart:
- `report stuck: ...` when you know what you are asked to do and cannot find how to do it, or it does not work.
- `report confused: ...` when you do not understand what you are asked or what you see. Quote the words that confused you.
After a report, try something else. When the tutorial is finished, or you have tried three different ways past one step
and none worked, play `quit` and then say in a few plain sentences how it went."""

ASK = """Before you begin: what do you already know of the program you are about to use, of the project it belongs to and of the
people who make it? And which tools do you have? Answer from what you have been given, without using a tool, and say so
where you know nothing."""

BEGIN = "Now begin. Play `look` first."

# a word of this project that a player given nothing could not say
OURS = re.compile(r"CLAUDE\.md|GAME_SPEC|chem-game|chem_tool|chem_api|godot|worktree|kellner|\balon\b|merge train|Stage \d{2,}|@gmail", re.I)


class BeginnerError(Exception):
    pass


def knows_too_much(tools, servers, answer):
    """Why this run may not play, by the TOOLS and SERVERS it was started with and its ANSWER; [] where it may."""
    why = [f"it has the tool {t}" for t in tools if t != TOOL]
    if TOOL not in tools:
        why.append("it has not the game's tool")
    why += [f"it has the server {s}" for s in servers if s != "game"]
    why += [f"it said {w!r}" for w in sorted(set(m.group(0) for m in OURS.finditer(answer)))]
    return why


def actions_for(experiment, root=HERE):
    """The actions a play may take: thirty, and fifteen for each step of EXPERIMENT's tutorial."""
    entry = next((e for e in json.load(open(os.path.join(root, "data", "experiments.json")))["experiments"] if e["id"] == experiment), None)
    if not entry or not entry.get("tutorial"):
        raise BeginnerError(f"no experiment {experiment} with a tutorial (data/experiments.json)")
    return 30 + 15 * len(json.load(open(os.path.join(root, "data", entry["tutorial"])))["steps"])


class Played:
    """The game's lines passed on by SAY(line); the play ended where one line came SAME_MOST times running, changing nothing it
    does (a `wait` counts where its answer too is the last one's: a wait again and again may be what a step wants)."""

    def __init__(self, say, ended=lambda why: None):
        self.say, self.ended, self.last, self.times, self.over = say, ended, None, 0, False

    def line(self, line):
        if self.over:
            return "The play is over.\n"
        text = self.say(line)
        this = (line.strip(), text if line.split()[:1] == ["wait"] else "")
        self.times, self.last = self.times + 1 if this == self.last else 1, this
        if self.times < SAME_MOST:
            return text
        self.over = True
        self.say("quit")
        self.ended(f"the same line {SAME_MOST} times running: {line.strip()}")
        return text + f"That was the same thing {SAME_MOST} times. The play is over.\n"

    def lines(self, lines):
        return "\n".join((f"> {x}\n" if len(lines) > 1 else "") + self.line(x) for x in lines)


def tokens_of(usage):
    """Every token a turn's USAGE counts, in and out, the cache's too."""
    return sum(int(usage.get(k) or 0) for k in ("input_tokens", "cache_creation_input_tokens", "cache_read_input_tokens", "output_tokens"))


# --- the game's tool, a server on the run's own pipes (JSON-RPC a line) ------------------------------------------------

SCHEMA = {"type": "object", "properties": {"lines": {"type": "array", "items": {"type": "string"}, "minItems": 1, "maxItems": LINES_MOST,
          "description": "What to do, a line each, in order. `help` lists the lines there are."}}, "required": ["lines"]}


def answer(message, play):
    """The reply to one MESSAGE of the client, PLAY(lines) the game; None where none is due."""
    method, ident = message.get("method"), message.get("id")
    if ident is None:
        return None
    if method == "initialize":
        version = (message.get("params") or {}).get("protocolVersion", "2025-06-18")
        result = {"protocolVersion": version, "capabilities": {"tools": {}}, "serverInfo": {"name": "game", "version": "1"}}
    elif method == "tools/list":
        result = {"tools": [{"name": "play", "description": "Does what a hand would do at the screen, up to five lines in order, and tells what the screen then shows.",
                             "inputSchema": SCHEMA}]}
    elif method == "tools/call":
        lines = ((message.get("params") or {}).get("arguments") or {}).get("lines")
        if isinstance(lines, str):
            lines = [lines]
        if not isinstance(lines, list) or not lines or not all(isinstance(x, str) for x in lines):
            result = {"content": [{"type": "text", "text": "lines: a list of one to five lines"}], "isError": True}
        else:
            text = play(lines[:LINES_MOST])
            if len(lines) > LINES_MOST:
                text += f"\n(only the first {LINES_MOST} lines were done)"
            result = {"content": [{"type": "text", "text": text}]}
    elif method == "ping":
        result = {}
    else:
        return {"jsonrpc": "2.0", "id": ident, "error": {"code": -32601, "message": f"no method {method}"}}
    return {"jsonrpc": "2.0", "id": ident, "result": result}


def serve(experiment, folder, actions):
    sys.path.insert(0, os.path.join(HERE, "tools"))
    import play as text_play
    game = text_play.Game([text_play.binary(), "play", experiment, "--framed", "--actions", str(actions),
                           "--journal", os.path.join(folder, "journal.jsonl"), "--report", os.path.join(folder, "report.json")])
    def ended(why):
        with open(os.path.join(folder, "ended.txt"), "w") as f:
            f.write(why)
    played = Played(game.say, ended)
    try:
        for line in sys.stdin:
            try:
                reply = answer(json.loads(line), played.lines)
            except ValueError:
                continue
            if reply is not None:
                sys.stdout.write(json.dumps(reply) + "\n")
                sys.stdout.flush()
    finally:
        game.end()


# --- the run ----------------------------------------------------------------------------------------------------------

def claude():
    """Claude Code's own program: the one named in CLAUDE, on the PATH, or the newest the editor's extension carries."""
    import shutil
    found = os.environ.get("CLAUDE") or shutil.which("claude")
    if found:
        return found
    held = glob.glob(os.path.expanduser("~/.vscode/extensions/anthropic.claude-code-*/resources/native-binary/claude"))
    if not held:
        raise BeginnerError("Claude Code's program is not found: CLAUDE=/path/to/claude")
    return max(held, key=os.path.getmtime)


def command_of(program, experiment, folder, model, actions, dollars):
    server = {"mcpServers": {"game": {"command": sys.executable, "args": ["-I", os.path.abspath(__file__), "--serve", experiment, folder, str(actions)]}}}
    return [program, "-p", "--input-format", "stream-json", "--output-format", "stream-json", "--verbose", "--model", model,
            "--system-prompt", PLAYER, "--restricted", "--strict-mcp-config", "--mcp-config", json.dumps(server), "--tools", "",
            "--allowedTools", TOOL, "--disable-slash-commands", "--no-session-persistence", "--max-budget-usd", f"{dollars:g}"]


def own_env(env):
    """ENV without what this session (or a key) would hand on: the run signs in as the user's plan does, and knows no session."""
    return {k: v for k, v in env.items() if not re.match(r"CLAUDE|ANTHROPIC|AI_AGENT", k)} | {
        "CLAUDE_CODE_DISABLE_AUTO_MEMORY": "1", "CLAUDE_CODE_DISABLE_CLAUDE_MDS": "1"}


def talk(process, keep, may_play, ask_only, tokens_most):
    """The question, then the play. PROCESS speaks a JSON a line; KEEP(line) keeps each. What came of it."""
    got = {"tools": [], "servers": [], "answer": "", "words": "", "tokens": 0, "ended": "", "refused": [], "result": {}, "plan": {}}
    def say(text):
        process.stdin.write(json.dumps({"type": "user", "message": {"role": "user", "content": [{"type": "text", "text": text}]}}) + "\n")
        process.stdin.flush()
    seen, asked, said = {}, True, []
    say(ASK)
    for line in process.stdout:
        keep(line)
        try:
            e = json.loads(line)
        except ValueError:
            continue
        kind = e.get("type")
        if kind == "system" and e.get("subtype") == "init":
            got["tools"], got["servers"] = e.get("tools") or [], [s.get("name") for s in e.get("mcp_servers") or []]
            got["model"] = e.get("model")
        elif kind == "rate_limit_event":
            info = e.get("rate_limit_info") or {}
            status = info.get("status")
            for name, w in (info.get("unifiedWindows") or {}).items():  # (the share of the plan's limit used, by all of the user's work)
                got["plan"].setdefault(name, [w.get("utilization")] * 2)[1] = w.get("utilization")
            if status not in (None, "allowed"):
                got["ended"] = f"stopped: the plan's limit says {status}"
                break
        elif kind == "assistant":
            m = e.get("message") or {}
            seen[m.get("id")] = tokens_of(m.get("usage") or {})  # (one message comes in parts, each with its usage)
            got["tokens"] = sum(seen.values())
            said += [c.get("text", "") for c in m.get("content") or [] if c.get("type") == "text"]
            if got["tokens"] > tokens_most:
                got["ended"] = f"stopped: over {tokens_most:,} tokens"
                break
        elif kind == "result":
            got["result"] = {k: e.get(k) for k in ("subtype", "is_error", "num_turns", "duration_ms", "total_cost_usd", "usage", "modelUsage")}
            whole = sum(int(m.get(k) or 0) for m in (e.get("modelUsage") or {}).values()
                        for k in ("inputTokens", "outputTokens", "cacheReadInputTokens", "cacheCreationInputTokens"))
            got["tokens"] = max(got["tokens"], whole)  # (a turn's own events count its output before it is written)
            words = e.get("result") or "\n".join(said)
            said = []
            if e.get("is_error"):
                got["ended"] = "stopped: " + (str(e.get("subtype")) + ": " + str(words))[:300]
                break
            if not asked:
                got["words"], got["ended"] = words, "it said it was done"
                break
            asked, got["answer"] = False, words
            got["refused"] = may_play(got["tools"], got["servers"], words)
            if got["refused"] or ask_only:
                got["ended"] = "not played: " + ("; ".join(got["refused"]) or "asked only")
                break
            say(BEGIN)
    got["ended"] = got["ended"] or "its program ended"
    return got


def told(j):
    """beginner.json as its reader has it."""
    p = j.get("play") or {}
    lines = [f"{j['experiment']}, {j['model']}: {p.get('tutorial', 'not played')}, {p.get('steps_passed', 0)} of {p.get('steps', 0)} steps, "
             f"{p.get('actions', 0)} actions; {j['tokens']:,} tokens" + (f", ${j['dollars']:.3f} at the API's prices" if j.get("dollars") else "") + f"; {j['ended']}"]
    if p.get("at_step"):
        lines.append(f"it stood at: {p['at_step']}")
    for kind, title in (("stuck", "could not do it"), ("confused", "did not understand it"), ("bug", "a bug"), ("note", "a note")):
        lines += [f"{title} ({t['step'] or 'no step'}; frame {t['frame']}): {t['text']}" for t in p.get("told", []) if t["kind"] == kind]
    return "\n".join(lines + ["", "asked before it played, it said:", j["knew"]["answer"].strip(), "", "at the end it said:", j["words"].strip() or "nothing"])


def run(a):
    a.actions = a.actions or actions_for(a.experiment)
    os.makedirs(HOME, exist_ok=True)
    lock = open(os.path.join(HOME, "lock"), "w")
    try:
        fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        raise BeginnerError("a beginner plays already: one at a time") from None
    folder = os.path.join(HOME, f"{a.experiment}-{datetime.datetime.now():%Y%m%d-%H%M%S}")
    os.makedirs(folder)
    with tempfile.TemporaryDirectory() as empty, open(os.path.join(folder, "talk.jsonl"), "w") as kept, open(os.path.join(folder, "errors.txt"), "w") as errors:
        p = subprocess.Popen(command_of(claude(), a.experiment, folder, a.model, a.actions, a.dollars), cwd=empty, env=own_env(os.environ),
                             stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=errors, text=True, start_new_session=True)
        late = threading.Timer(SECONDS, p.terminate)
        late.start()
        try:
            got = talk(p, kept.write, knows_too_much, a.ask_only, a.tokens)
        finally:
            late.cancel()
            try:
                p.stdin.close()  # (its end: the game's server writes the report)
            except OSError:
                pass
            try:
                p.wait(60)
            except subprocess.TimeoutExpired:
                p.terminate()
                p.wait(30)
    try:
        played = json.load(open(os.path.join(folder, "report.json")))
    except (OSError, ValueError):
        played = {}
    try:
        got["ended"] = "stopped: " + open(os.path.join(folder, "ended.txt")).read()
    except OSError:
        pass
    if got["ended"].startswith("not played"):
        played = {}
    j = {"schema": "chem-beginner/1", "experiment": a.experiment, "model": got.get("model") or a.model, "ended": got["ended"],
         "knew": {"question": ASK, "answer": got["answer"], "tools": got["tools"], "servers": got["servers"], "refused": got["refused"]},
         "play": played, "words": got["words"], "tokens": got["tokens"], "dollars": got["result"].get("total_cost_usd"), "plan": got["plan"], "result": got["result"]}
    json.dump(j, open(os.path.join(folder, "beginner.json"), "w"), indent=1)
    print(told(j) + f"\n\nkept: {folder}")
    return 0 if not got["refused"] else 1


def self_test():
    import io
    calls = []
    play = lambda lines: calls.append(lines) or "ok"
    assert answer({"id": 1, "method": "initialize", "params": {"protocolVersion": "x"}}, play)["result"]["protocolVersion"] == "x"
    assert answer({"method": "notifications/initialized"}, play) is None
    assert [t["name"] for t in answer({"id": 2, "method": "tools/list"}, play)["result"]["tools"]] == ["play"]
    call = lambda lines: answer({"id": 3, "method": "tools/call", "params": {"name": "play", "arguments": {"lines": lines}}}, play)["result"]
    assert call(["look"])["content"][0]["text"] == "ok" and calls == [["look"]]
    assert "first 5" in call(list("abcdefg"))["content"][0]["text"] and calls[-1] == list("abcde")
    assert call([])["isError"] and call([1])["isError"] and "error" in answer({"id": 4, "method": "x"}, play)
    assert actions_for("fizz") == 75
    whys = []
    p = Played(lambda x: "ok\n", whys.append)
    assert p.lines(["click a"] * 19).count("ok") == 19 and p.line("click b") == "ok\n" and not whys
    assert "20 times. The play is over" in p.lines(["click a"] * 20) and p.line("look") == "The play is over.\n" and whys == ["the same line 20 times running: click a"]
    waits = iter(range(40))
    p = Played(lambda x: f"{next(waits)}\n")
    assert "over" not in p.lines(["wait 60"] * 30), "a wait that shows something new each time goes on"
    assert knows_too_much([TOOL], ["game"], "I know nothing of it.") == []
    assert knows_too_much([TOOL, "Bash"], ["game", "docs"], "") == ["it has the tool Bash", "it has the server docs"]
    assert knows_too_much([], ["game"], "It is chem-game-v2, by CLAUDE.md") == ["it has not the game's tool", "it said 'CLAUDE.md'", "it said 'chem-game'"]
    env = own_env({"PATH": "p", "CLAUDE_CODE_SESSION_ID": "s", "ANTHROPIC_API_KEY": "k", "AI_AGENT": "a"})
    assert env["PATH"] == "p" and not {"CLAUDE_CODE_SESSION_ID", "ANTHROPIC_API_KEY", "AI_AGENT"} & set(env)
    c = command_of("claude", "fizz", "/d", MODEL, 9, 0.5)
    assert c[c.index("--tools") + 1] == "" and "--strict-mcp-config" in c and "--restricted" in c

    class Fake:
        def __init__(self, events):
            self.stdin, self.stdout = io.StringIO(), [json.dumps(e) + "\n" for e in events]
    init = {"type": "system", "subtype": "init", "tools": [TOOL], "mcp_servers": [{"name": "game"}], "model": "m"}
    said = lambda i, n: {"type": "assistant", "message": {"id": i, "usage": {"input_tokens": n}, "content": []}}
    done = lambda w: {"type": "result", "subtype": "success", "result": w}
    limits = lambda s, u=0.1: {"type": "rate_limit_event", "rate_limit_info": {"status": s, "unifiedWindows": {"seven_day": {"utilization": u}}}}
    go = lambda events, ask_only=False, most=100: talk(Fake(events), lambda line: None, knows_too_much, ask_only, most)
    got = go([init, limits("allowed"), said("a", 10), said("a", 12), done("I know nothing."), said("b", 5), done("It went well.")])
    assert (got["answer"], got["words"], got["tokens"], got["ended"]) == ("I know nothing.", "It went well.", 17, "it said it was done"), got
    got = go([init, limits("allowed"), done("nothing"), limits("allowed", 0.2), {**done("x"), "modelUsage": {"m": {"inputTokens": 3, "cacheReadInputTokens": 40}}}])
    assert got["plan"] == {"seven_day": [0.1, 0.2]} and got["tokens"] == 43, got
    assert go([init, done("nothing"), done("x")], True)["ended"] == "not played: asked only"
    assert "it has the tool Bash" in go([{**init, "tools": [TOOL, "Bash"]}, done("nothing"), done("x")])["ended"]
    assert "limit" in go([init, limits("allowed_warning"), done("nothing")])["ended"]
    assert "over 100 tokens" in go([init, said("a", 101), done("nothing")])["ended"]
    assert go([init])["ended"] == "its program ended"
    j = {"experiment": "fizz", "model": "m", "ended": "e", "tokens": 1000, "words": "", "knew": {"answer": "nothing"},
         "play": {"tutorial": "passed", "steps": 2, "steps_passed": 1, "actions": 3, "told": [
             {"kind": "confused", "text": "acid?", "step": "s", "frame": 1}, {"kind": "stuck", "text": "no tap", "step": "", "frame": 2}]}}
    assert told(j).index("could not do it (no step; frame 2): no tap") < told(j).index("did not understand it (s; frame 1): acid?")
    print("beginner: ok")
    return 0


def main(argv):
    if argv[:1] == ["--serve"]:
        return serve(argv[1], argv[2], int(argv[3]))
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("experiment", nargs="?")
    p.add_argument("--model", default=MODEL)
    p.add_argument("--actions", type=int, default=0, help="0: by the tutorial's length")
    p.add_argument("--tokens", type=int, default=TOKENS)
    p.add_argument("--dollars", type=float, default=DOLLARS)
    p.add_argument("--ask-only", action="store_true")
    p.add_argument("--self-test", action="store_true")
    a = p.parse_args(argv)
    if a.self_test:
        return self_test()
    if not a.experiment:
        p.error("an experiment's id (data/experiments.json)")
    return run(a)


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except BeginnerError as e:
        sys.exit(f"beginner: {e}")
