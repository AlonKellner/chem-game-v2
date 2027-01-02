#!/usr/bin/env python3
"""(Stage 448) What one session tells the others, without a message (docs/TDD_448_SESSIONS_TOLD.md).

Several sessions work on this machine at once, each in its worktrees. Until this stage they claimed stage numbers and
told each other of every land by message, a message to each: five to ten a stage, and a number claimed that a peer's
branch already held (2026-12-13: Stage 445).

  peers.py claim [--topic TEXT] [--n N] [--who NAME]   # the next free stage number, claimed (or N, where free)
      [--repair F1[,F2]] [--kind tooling]             # (Stage 1788) refused while a blocker found in what the session landed is
                                                        # open (tools/review_landed.py), but for its repair or a stage of tools
  peers.py claims [--days D]                            # the numbers claimed (14 days): by whom, for what, landed or not
  peers.py news [--hours H]                             # the lands (24 h): stages, main, what to do after merging main
  peers.py banner                                       # at every make in a worktree: the lands since its last make
  peers.py told --stages N[,M...] --main SHA [--before SHA]  # the train, at a land: the news written
  peers.py --self-test

A number is free where nothing holds it: no claim, no branch (local or origin's) stage-N, no worktree stage-N, no
"Stage N" in main's history, no docs/TDD_N_*.md. The claim's file is shared by every worktree
(~/Library/Caches/chem-game-v2/peers/claims.json, under a lock), so two sessions never take one number.

The news: at a land, the train writes the stages, main's commit, each stage's subject, and what a branch must do once
it merges main (the shader's source changed: make budgets; records moved: the record files main's, whole; the shared
tools changed: merge main soon). Every make in a worktree says the lands since that worktree's last make, once.
"""
import fcntl
import json
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))  # (Stage 1871: run with -I, as make does, its neighbours are not found else)
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAIN = os.environ.get("LAND_MAIN", "main")
CLAIM_DAYS = 14
BANNER_MOST = 5  # lands said at most at one make (the rest: make news)

# what a land asks of a branch that merges main: (the paths it changed, what to do)
HINTS = (
    (("native/game/shader/",), "the shader's source changed: after merging main, make budgets"),
    (("bench/", "data/times.json", "data/shares.json"), "records moved: after merging main, take main's record files whole where they conflict"),
    (("tools/", "Makefile", "gates.sh", ".github/"), "the shared tools changed: merge main soon"),
)


def cache_root():
    base = os.path.expanduser("~/Library/Caches") if sys.platform == "darwin" else (
        os.environ.get("XDG_CACHE_HOME") or os.path.expanduser("~/.cache"))
    return os.environ.get("PEERS_DIR") or os.path.join(base, "chem-game-v2", "peers")


def path(name):
    d = cache_root()
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, name)


class Locked:
    """The peers' files under one lock (flock: a process that dies lets it go)."""

    def __enter__(self):
        self.f = open(path("peers.lock"), "w")
        fcntl.flock(self.f, fcntl.LOCK_EX)
        return self

    def __exit__(self, *exc):
        fcntl.flock(self.f, fcntl.LOCK_UN)
        self.f.close()


def read_json(p, default):
    try:
        with open(p) as f:
            return json.load(f)
    except (OSError, ValueError):
        return default


def write_json(p, value):
    tmp = f"{p}.{os.getpid()}.tmp"
    with open(tmp, "w") as f:
        json.dump(value, f, indent=1)
    os.replace(tmp, p)


def git(*args, cwd=ROOT):
    r = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    return r.stdout if r.returncode == 0 else ""


def taken_in_repo(cwd=ROOT):
    """{number: what holds it} from the repository: branches (local, origin's), worktrees, main's history, main's
    TDDs."""
    held = {}
    # (Stage 459) main's first: a number landed reads as landed, never as a branch's alone (Stage 453's own branch is
    # not a holder; a landed one is, whatever branch or worktree holds it too)
    for ref in (MAIN, f"origin/{MAIN}"):
        for line in git("log", "--format=%s", "-n", "3000", ref, cwd=cwd).splitlines():
            m = re.match(r"(?:Merge )?Stage (\d+)\b", line)
            if m:
                held.setdefault(int(m.group(1)), "main's history")
        for line in git("ls-tree", "--name-only", f"{ref}:docs", cwd=cwd).splitlines():
            m = re.match(r"TDD_(\d+)_", line)
            if m:
                held.setdefault(int(m.group(1)), f"docs/{line}")
    for line in git("branch", "-a", "--format=%(refname:short)", cwd=cwd).splitlines():
        m = re.search(r"(?:^|/)stage-(\d+)$", line.strip())
        if m:
            held.setdefault(int(m.group(1)), f"branch {line.strip()}")
    for line in git("worktree", "list", "--porcelain", cwd=cwd).splitlines():
        m = re.match(r"worktree .*/stage-(\d+)$", line)
        if m:
            held.setdefault(int(m.group(1)), f"worktree stage-{m.group(1)}")
    return held


def next_free(held, claims, asked=None):
    """(the number, None) or (None, what holds ASKED). The next free: one past the most held or claimed."""
    claimed = {c["n"]: f"claimed by {c.get('who', '?')} ({c.get('topic', '')})" for c in claims}
    every = {**held, **claimed}
    if asked is not None:
        return (None, every[asked]) if asked in every else (asked, None)
    return (max(every) + 1 if every else 1), None


def own_stage(cwd=None):
    """(Stage 453) The stage number of the worktree make runs in: its branch's stage-N, else its directory's; None."""
    cwd = cwd or os.getcwd()
    m = re.fullmatch(r"stage-(\d+)", git("symbolic-ref", "--short", "-q", "HEAD", cwd=cwd).strip())
    m = m or re.fullmatch(r"stage-(\d+)", os.path.basename(os.path.normpath(cwd)))
    return int(m.group(1)) if m else None


def own_held(held, own):
    """(Stage 453) HELD without what only the caller's own stage-N branch (local or origin's) and worktree hold: a
    branch made before its claim is the claimer's own, and its number is still its to claim."""
    if own is None or own not in held or not re.fullmatch(rf"(branch (\S+/)?stage-{own}|worktree stage-{own})", held[own]):
        return held
    return {k: v for k, v in held.items() if k != own}


def claim(topic="", asked=None, who=None, held=None, now=None, own=None, cwd=None, more=None):
    """A number claimed under the lock: (n, None), or (None, what holds the one asked). (Stage 453) In a worktree whose
    branch is stage-N (OWN), N is the one asked where none is, and its own branch and worktree do not hold it. (Stage 1554)
    Where N is claimed already, a claim of another TOPIC there is a new stage's: the next free number, never N again."""
    now = time.time() if now is None else now
    cwd = cwd or os.getcwd()
    who = who or os.environ.get("PEERS_WHO") or os.path.basename(cwd)
    held = taken_in_repo() if held is None else held
    own = own_stage(cwd) if own is None else (own or None)
    with Locked():
        claims = read_json(path("claims.json"), [])
        if own is not None and asked is None and not any(
                c["n"] == own and topic and c.get("topic") != topic and (c.get("who") == who or c.get("cwd") == cwd) for c in claims):
            asked = own
        if asked is not None and asked == own:
            held = own_held(held, own)
        mine = [c for c in claims if c["n"] == asked and (c.get("who") == who or c.get("cwd") == cwd)]
        if asked is not None and mine:  # (Stage 453) one's own claim again: it stands, nothing written
            if (more or {}).get("repairs"):  # (Stage 1788) the repair named after the number was taken
                mine[0]["repairs"] = sorted({*mine[0].get("repairs", []), *more["repairs"]})
                write_json(path("claims.json"), claims)
            return asked, None
        n, why = next_free(held, claims, asked)
        if n is None:
            return None, why
        claims.append({"n": n, "who": who, "topic": topic, "at": int(now), "cwd": cwd, **(more or {})})
        write_json(path("claims.json"), claims)
    return n, None


def blocked(who, repairs=(), tooling=False, standing=False):
    """(Stage 1788; the user, 2026-12-31: "repairs come first") Why this session is given no new number: a blocker the review after landing
    found in what it landed. STANDING: the number is claimed already. What cannot be read refuses nobody, and says so."""
    try:
        import review_landed
        import review_rulings
        name = review_rulings.caller()["name"]
        return review_landed.refuses_claim({n for n in (who, name) if n}, repairs, tooling or standing)
    except Exception as e:
        print(f"!! peers: the review after landing's ledger was not asked ({type(e).__name__}: {e})", file=sys.stderr)
        return ""


def claims_lines(claims, landed, now=None, days=CLAIM_DAYS):
    now = time.time() if now is None else now
    out = []
    for c in sorted(claims, key=lambda c: c["n"]):
        if c.get("at", 0) < now - days * 86400:
            continue
        state = "landed" if c["n"] in landed else "open"
        out.append(f"  Stage {c['n']}: {c.get('who', '?')}, {time.strftime('%m-%d %H:%M', time.localtime(c.get('at', 0)))}"
                   f" ({state}){': ' + c['topic'] if c.get('topic') else ''}")
    return out


def landed_numbers(cwd=ROOT):
    return {int(m.group(1)) for m in (re.match(r"Merge Stage (\d+)\b", l) for l in
                                      git("log", "--format=%s", "-n", "3000", MAIN, cwd=cwd).splitlines()) if m}


def hints_of(files):
    return [said for prefixes, said in HINTS if any(f.startswith(prefixes) or f in prefixes for f in files)]


def told(stages, main_sha, before=None, now=None, files=None, subjects=None):
    """The train, at a land: the news written (each stage's subject, what a branch merging main must do)."""
    now = time.time() if now is None else now
    if files is None:
        files = git("diff", "--name-only", f"{before}..{main_sha}").splitlines() if before else []
    if subjects is None:
        subjects = {}
        for line in git("log", "--format=%s", "-n", "40", main_sha).splitlines():
            m = re.match(r"Merge Stage (\d+): (.*)$", line)
            if m and m.group(1) in [str(s) for s in stages]:
                subjects.setdefault(m.group(1), m.group(2))
    entry = {"at": int(now), "stages": [int(s) for s in stages], "main": main_sha[:9],
             "subjects": {str(k): v[:160] for k, v in subjects.items()}, "hints": hints_of(files)}
    with Locked():
        with open(path("news.jsonl"), "a") as f:
            f.write(json.dumps(entry) + "\n")
    return entry


def news_of(since, now=None):
    out = []
    try:
        with open(path("news.jsonl")) as f:
            for line in f:
                try:
                    e = json.loads(line)
                except ValueError:
                    continue
                if e.get("at", 0) > since:
                    out.append(e)
    except OSError:
        pass
    return out


def news_line(e):
    stages = ", ".join(str(s) for s in e.get("stages", []))
    subject = "; ".join(f"{k}: {v[:90]}" for k, v in e.get("subjects", {}).items())
    return (f"Stage{'s' if len(e.get('stages', [])) > 1 else ''} {stages} landed at "
            f"{time.strftime('%H:%M', time.localtime(e.get('at', 0)))} (main {e.get('main', '')})"
            + (f": {subject}" if subject else "") + (f" -- {'; '.join(e['hints'])}" if e.get("hints") else ""))


def banner(worktree=None, now=None, out=sys.stderr):
    """At every make in a worktree: the lands since its last make, once each (its first make: none, only marked)."""
    now = time.time() if now is None else now
    worktree = worktree or os.path.basename(ROOT)
    seen_path = path(f"seen.{re.sub(r'[^\w.-]', '-', worktree)}.json")
    seen = read_json(seen_path, None)
    if seen is None:
        write_json(seen_path, {"at": int(now)})
        return []
    news = news_of(seen.get("at", now))
    if news:
        for e in news[-BANNER_MOST:]:
            print(f"!! news: {news_line(e)}", file=out)
        if len(news) > BANNER_MOST:
            print(f"!! news: {len(news) - BANNER_MOST} more lands (make news)", file=out)
        write_json(seen_path, {"at": max(e.get("at", 0) for e in news)})
    return news


def self_test():
    import io
    import tempfile
    bad = []
    with tempfile.TemporaryDirectory() as d:
        os.environ["PEERS_DIR"] = d
        try:
            held = {440: "branch stage-440", 445: "worktree stage-445", 446: "main's history"}
            n, why = claim("compile", held=held, who="Dev", now=1000, own=0, cwd="/w/dev")
            if (n, why) != (447, None):
                bad.append(f"the next free: {n} {why}")
            n2, _ = claim("gpu", held=held, who="FPS", now=1001, own=0, cwd="/w/fps")
            if n2 != 448:
                bad.append(f"a second claim beside the first: {n2}")
            n3, why3 = claim("x", asked=445, held=held, who="Haze", own=0, cwd="/w/haze")
            if n3 is not None or "worktree" not in why3:
                bad.append(f"a number a worktree holds claimed: {n3} {why3}")
            n4, why4 = claim("x", asked=447, held=held, who="Haze", own=0, cwd="/w/haze")
            if n4 is not None or "claimed by Dev" not in why4:
                bad.append(f"a number claimed claimed again: {n4} {why4}")
            n5, _ = claim("y", asked=460, held=held, who="Haze", own=0, cwd="/w/haze")
            if n5 != 460:
                bad.append(f"a free number asked: {n5}")
            lines = claims_lines(read_json(path("claims.json"), []), {447}, now=1002)
            if len(lines) != 3 or "(landed): compile" not in lines[0] or "Stage 448: FPS" not in lines[1]:
                bad.append(f"the claims' lines: {lines}")
            # (Stage 453) in a worktree made before its claim: its own branch and worktree do not hold its number
            n6, why6 = claim("z", held={**held, 470: "branch origin/stage-470"}, who="Flame", own=470, cwd="/w/flame")
            if (n6, why6) != (470, None):
                bad.append(f"the worktree's own number, no N given: {n6} {why6}")
            n7, _ = claim("z", asked=445, held=held, who="Flame", own=445, cwd="/w/flame")
            if n7 != 445:
                bad.append(f"the worktree's own number asked: {n7}")
            if claim("again", asked=447, held=held, who="Dev", own=0, cwd="/w/dev") != (447, None) \
                    or len(read_json(path("claims.json"), [])) != 5:
                bad.append("one's own claim again: refused or written twice")
            n8, why8 = claim("z", asked=447, held=held, who="Flame", own=447, cwd="/w/flame")
            if n8 is not None or "claimed by Dev" not in why8:
                bad.append(f"the worktree's own number another's claim: {n8} {why8}")
            # (Stage 1554) a new topic in a worktree whose own number is claimed: a new number, not that one again
            kept = read_json(path("claims.json"), [])
            top = max([*held, *(c["n"] for c in kept)])
            new = [claim(topic, held=held, who="Dev", own=447, cwd=cwd) for topic, cwd in
                   (("compile", "/w/dev"), ("", "/w/dev"), ("the follow-up", "/w/dev"), ("the follow-up's own", "/w/dev"))]
            if new != [(447, None), (447, None), (top + 1, None), (top + 2, None)]:
                bad.append(f"claims in a worktree whose own number is claimed: {new}, {top} the most before")
            write_json(path("claims.json"), kept)
            n9, why9 = claim("z", held=held, who="Flame", own=446, cwd="/w/flame")
            if n9 is not None or "main's history" not in why9:
                bad.append(f"the worktree's own number landed: {n9} {why9}")
            n10, why10 = claim("z", asked=440, held=held, who="Flame", own=445, cwd="/w/flame")
            if n10 is not None or "branch" not in why10:
                bad.append(f"another's branch's number from a stage worktree: {n10} {why10}")
            if hints_of(["native/game/shader/optics_pixel.glsl", "docs/x.md"]) != [HINTS[0][1]] \
                    or hints_of(["bench/verify/a.jsonl", "tools/train.py"]) != [HINTS[1][1], HINTS[2][1]] \
                    or hints_of(["docs/TDD_1.md", "CHANGELOG.md"]) != []:
                bad.append("the hints")
            # the news: a worktree's first make marks, its next says what landed since, once
            err = io.StringIO()
            if banner("stage-1", now=2000, out=err) != [] or err.getvalue():
                bad.append("a worktree's first make said old news")
            told([446], "4e791ab62abc", now=2100, files=["native/hosts/godot/x.cpp"],
                 subjects={"446": "docs/TDD_446_UNFORCED_INLINE.md (GAME_SPEC 12.3)"})
            told([447, 448], "5f00000001", now=2200, files=["tools/train.py"], subjects={})
            err = io.StringIO()
            got = banner("stage-1", now=2300, out=err)
            said = err.getvalue()
            if len(got) != 2 or "Stage 446 landed" not in said or "Stages 447, 448 landed" not in said \
                    or "merge main soon" not in said:
                bad.append(f"the news said: {said!r}")
            err = io.StringIO()
            if banner("stage-1", now=2400, out=err) or err.getvalue():
                bad.append("the news said twice")
            err = io.StringIO()
            for i in range(BANNER_MOST + 2):
                told([500 + i], "a" * 9, now=3000 + i, files=[], subjects={})
            banner("stage-1", now=4000, out=err)
            if err.getvalue().count("!! news:") != BANNER_MOST + 1 or "2 more lands" not in err.getvalue():
                bad.append(f"many lands: {err.getvalue()!r}")
        finally:
            os.environ.pop("PEERS_DIR", None)
    # the repository's own, where main is known (a runner's shard has no checkout): every stage main landed is held
    if git("rev-parse", "--verify", "-q", MAIN).strip():
        held = taken_in_repo()
        if 300 not in held:
            bad.append("the repository's numbers not read")
        # (Stage 459) a landed number whose branch and worktree are still here reads as landed: its worktree cannot
        # claim it again (Stage 456's, 2026-12-14, claimed from its old worktree at main)
        landed = lambda why: why == "main's history" or (why or "").startswith("docs/TDD_")  # (a shallow clone: its TDD)
        if not landed(held.get(300)) or not landed(own_held(held, 300).get(300)):
            bad.append(f"a landed number read as its branch's: {held.get(300)}")
    print("peers --self-test:", "ok" if not bad else "; ".join(bad))
    return 1 if bad else 0


def main(argv):
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__)
        return 2
    if argv[0] == "--self-test":
        return self_test()

    def value(flag, default=None):
        return argv[argv.index(flag) + 1] if flag in argv and argv.index(flag) + 1 < len(argv) else default
    if argv[0] == "claim":
        asked = value("--n")
        own = own_stage()
        repairs = [r for r in re.split(r"[,\s]+", value("--repair", "")) if r]
        tooling = value("--kind") == "tooling"
        number = int(asked) if asked else own
        standing = any(c["n"] == number and (c.get("who") == value("--who") or c.get("cwd") == os.getcwd())
                       and value("--topic", "") in ("", c.get("topic")) for c in read_json(path("claims.json"), []))
        if why := blocked(value("--who"), repairs, tooling, standing):
            print(f"peers: no number: {why}", file=sys.stderr)
            return 1
        n, why = claim(value("--topic", ""), int(asked) if asked else None, value("--who"),
                       more={**({"repairs": repairs} if repairs else {}), **({"kind": "tooling"} if tooling else {})})
        if n is None:
            print(f"peers: Stage {asked or own} is taken: {why}", file=sys.stderr)
            return 1
        print(f"Stage {n} claimed" + (" for this worktree's branch: its number, no new one (another topic: a new one)" if n == own else
                                      f" (the branch: git worktree add -b stage-{n} .claude/worktrees/stage-{n} origin/main)")
              + "; make claims lists the claims")
        return 0
    if argv[0] == "claims":
        claims = read_json(path("claims.json"), [])
        days = float(value("--days", CLAIM_DAYS))
        lines = claims_lines(claims, landed_numbers(), days=days)
        print(f"stage numbers claimed in {days:g} days: {len(lines) or 'none'}; the next free: {next_free(taken_in_repo(), claims)[0]}")
        for line in lines:
            print(line)
        return 0
    if argv[0] == "news":
        hours = float(value("--hours", 24))
        news = news_of(time.time() - hours * 3600)
        if not news:
            print(f"no lands written in {hours:g} h (the train writes each land since Stage 448)")
        for e in news:
            print(news_line(e))
        return 0
    if argv[0] == "banner":
        banner()
        return 0
    if argv[0] == "told":
        stages = [s for s in (value("--stages") or "").split(",") if s]
        if not stages or not value("--main"):
            print(__doc__)
            return 2
        told(stages, value("--main"), before=value("--before"))
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
