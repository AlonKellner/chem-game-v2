#!/usr/bin/env python3
"""The daily audit (Stage 1632, docs/TDD_1632_REVIEW_AUDIT.md: what the reviews cost and what they were worth; Stage 1702,
docs/TDD_1702_THE_WIDER_AUDIT.md: of everything that makes landings).

  review_audit.py run [--if-due]   # make review-audit: the day's audit by Fable, its request put in the inbox (some minutes)
  review_audit.py card [--hours N] # make review-card: the scorecard alone, no model asked
  review_audit.py blocks           # every block, what became of it
  review_audit.py trend            # make trend: the efficiency by day, the strategies and what they moved (Stage 1711)
  review_audit.py strategy 'WHAT' [--began '2026-12-26 18:44'] [--figure NAME] [--by WHO] [--ended [WHEN]]   # make strategy: one begun, or ended
  review_audit.py --self-test

The user, 2026-12-26: "randomly sample some of the reviews each day, and inspect them with ... Fable, whose goal will be to
improve the review process"; 2026-12-27, of the Inbox's ideas (inbox/review_efficiency_ideas.md): "make sure that the daily
Fable efficiency review knows about it", and: "Fable should have complete freedom. It may decide to build something completely
different or explore things that were not planned for it. The Fable audit should prioritize the non-fix game landings per week above
all, it should not adhere to your [the Inbox's] preferences if it decides against them."

An audit changes no rule by itself. It writes down, marks its decisions in the ideas' file and asks the Inbox; a change is a
stage of its own. One that would change a rule of the user's own (a cheaper model's stage never lands unreviewed; required.json)
goes to the user at once; so does (Stage 1702) one on money, releases, git history, CLAUDE.md, permissions, hooks or a loosened test.
"""
import collections
import fcntl
import glob
import json
import os
import random
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit_records as R  # noqa: E402
import audit_trend as T  # noqa: E402
import meter  # noqa: E402
import landing_kind  # noqa: E402
import review_gate as G  # noqa: E402

MODEL, EFFORT = "claude-fable-5-2", "high"
PROMPT = "audit_v4.md"      # in tools/review, read from main as the reviewer's is
FIRST_USD, FIRST = 15.0, 3  # (Stage 1635; the inbox, request 1776) an audit in all, the first three; then what the last one named
LEAST_USD, MOST_USD = 5.0, 25.0  # its bounds: enough to decide, and (Stage 1702, the Judge) about 3 % of a week's use over seven days
DECIDE_USD = 10.0           # of it, kept for the day's looks and decisions (Stage 1638: the first had $3 and reached it as it answered; Stage 1702: every area)
SAMPLE_USD = 3.0            # a sampled stage's most, both its turns; a new one is begun only with this left
DUE_H = 20.0
SAMPLE_H = 48.0             # landings an audit samples from
CARD_H = 72.0               # the scorecard's window (the ideas' file: "measured over 72 h")
LARGE = 300                 # lines of a change passed with no finding that is always looked at
RUN_MOST_S = 45 * 60
ASK_MOST = 5000             # (Stage 1726) characters of the audit's request: 12-29's, of 33000, was cut off before its second decision
# dollars a million tokens (input, a cache write for 5 minutes, for an hour, a cache read, output), list prices of 2026-12-10;
# they give back the costs of the runs in runs.jsonl. A family's are its newest models'; Opus 5's own (Stage 1866, the price page of
# 2027-01-02: 5.5 and 5.6 stand at 4 and 20)
PRICES = {"claude-opus": (4, 5, 8, .2, 20), "claude-opus-5": (5, 6.25, 10, .5, 25), "claude-fable": (8, 10, 16, .2, 40), "claude-sonnet": (2, 2.5, 4, .1, 10), "claude-haiku": (.1, .125, .2, .01, .5)}
OUTCOMES = ("confirmed", "refuted", "petty", "cannot_tell")
DECISIONS = ("implement", "shadow", "reject", "wait")
USERS = "required.json"
# (Stage 1702) what is the user's alone to change: said by the auditor, or named by a decision's words
USERS_OWN = re.compile(r"required\.json|CLAUDE\.md|settings(\.local)?\.json|\bpermissions?\b|\bhooks?\b|\breleases?\b|force.push|rewrit\w+ (of )?(git )?history|git history"
                       r"|\b(money|billing|subscription|paid|pay for)\b|\bloosen|\bwiden\w* (a |the )?(test|limit|tolerance)|\b(drop|delete|remove|skip)\w* (a |the )?tests?\b", re.I)
# (the user, 2026-12-28) what the audit looks at: every area shortly each day, one group of them deeply, each group within DEEP_DAYS
AREAS = {"stages": ("stage quality and the fixes that follow", "stage choice"), "reviews": ("reviews", "the audit itself"), "sessions": ("open sessions", "prompts"),
         "setup": ("processes", "the setup's structure", "automations"), "machines": ("CI", "the host machine"), "playtests": ("playtests",)}
DEEP_DAYS = 7
MOVED = ("moved", "did not move", "cannot tell")
SURE = ("the figures show it", "likely", "a guess")
CAME = ("yes", "in part", "no", "too early", "cannot tell")


def inbox_root():
    return os.path.dirname(G.folder())


def lines(path):
    out = []
    try:
        for row in open(path, encoding="utf-8"):
            try:
                out.append(json.loads(row))
            except ValueError:
                pass
    except OSError:
        pass
    return out


def keep(name, row):
    os.makedirs(G.folder(), exist_ok=True)
    with open(os.path.join(G.folder(), name), "a", encoding="utf-8") as f:
        f.write(json.dumps(row, ensure_ascii=False) + "\n")


def runs():
    return sorted(lines(os.path.join(G.folder(), "runs.jsonl")), key=lambda r: r["at"])


def requests():
    out = []
    for p in glob.glob(os.path.join(inbox_root(), "requests", "*.json")):
        try:
            out.append(json.load(open(p, encoding="utf-8")))
        except (OSError, ValueError):
            pass
    return sorted(out, key=lambda e: e.get("id") or 0)


def number(branch):
    m = re.search(r"\d+", branch or "")
    return int(m[0]) if m else 0


def family(model):
    m = re.match(r"claude-[a-z]+", model or "")
    return m[0] if m else "not known"


# ---- what sessions spent

def answers(since):
    """[(when, session, model, dollars)] of the project's sessions' answers from SINCE on, each once; the reviewers' own runs
    are not among them (their costs are in runs.jsonl)."""
    floor, seen, out = time.strftime("%Y-%m-%dT%H:%M:%S", time.gmtime(since)), set(), []
    for path in glob.glob(os.path.join(G.PROJECTS, "*chem-game-v2*", "**", "*.jsonl"), recursive=True):
        rel = os.path.relpath(path, G.PROJECTS).split(os.sep)
        try:
            if "inbox-reviews-tree" in rel[0] or os.path.getmtime(path) < since:
                continue
            rows = open(path, "rb")
        except OSError:
            continue
        session = rel[1] if len(rel) > 2 else rel[-1][:-6]
        with rows:
            for row in rows:
                if b'"usage"' not in row or b'"assistant"' not in row:
                    continue
                try:
                    e = json.loads(row)
                except ValueError:
                    continue
                m, at = e.get("message"), str(e.get("timestamp") or "")
                if e.get("type") != "assistant" or not isinstance(m, dict) or not isinstance(m.get("usage"), dict) or at < floor:
                    continue
                price = meter.price(m.get("model"), PRICES)
                key = (m.get("id"), e.get("requestId"))
                if not price or key in seen:
                    continue
                seen.add(key)
                u = m["usage"]
                made = u.get("cache_creation") or {"ephemeral_1h_input_tokens": u.get("cache_creation_input_tokens") or 0}
                n = (u.get("input_tokens"), made.get("ephemeral_5m_input_tokens"), made.get("ephemeral_1h_input_tokens"),
                     u.get("cache_read_input_tokens"), u.get("output_tokens"))
                when = time.mktime(time.strptime(at[:19], "%Y-%m-%dT%H:%M:%S")) - time.timezone
                out.append((when, session, m["model"], sum((a or 0) * p for a, p in zip(n, price)) / 1e6))
    return sorted(out)


def title(session):
    """The name a session was last given, by its own record; its id's start where it has none."""
    path, got = G.transcript(session), session[:8]
    if path:
        with open(path, "rb") as f:
            for row in f:
                if b'"customTitle"' in row or b'"agentName"' in row:
                    try:
                        e = json.loads(row)
                    except ValueError:
                        continue
                    got = e.get("customTitle") or e.get("agentName") or got
    return got


# ---- what became of each block (idea 7)

def files_changed(a, b, files):
    """Of FILES those that differ between the commits A and B; None where a commit is gone."""
    try:
        return [f for f in G.git("diff", "--name-only", "--no-renames", a, b).splitlines() if f in files]
    except (G.Unknown, OSError):
        return None


def repeated(sha, gravest, earlier):
    """(Stage 1696) The commit of the EARLIER block [(sha, blockers)] of the same branch that said all GRAVEST of SHA already: of the same
    file and category, the lines about the place unchanged since; "" where one of them is new."""
    def lines_at(rev, f):
        try:
            return G.git("show", f"{rev}:{f['file']}").splitlines()
        except (G.Unknown, OSError):
            return []

    def same(f, rev, g):
        if (f["file"], f["category"]) != (g["file"], g["category"]):
            return False
        about = lambda got, k: [line.strip() for line in got[max(k - 3, 0):k + 2]]
        now, was = about(lines_at(sha, f), f["line"]), about(lines_at(rev, g), g["line"])
        return bool(now) and now == was
    for rev, found in reversed(earlier):
        if gravest and all(any(same(f, rev, g) for g in found) for f in gravest):
            return rev
    return ""


def blocks(rows=None, asks=None, spent=()):
    """Every review that blocked: what it found, what was done to those files by the branch's next review, what that took, and
    what the audit said of it. The author's dollars are all its session spent meanwhile, on other work too: the most it can be."""
    rows, asks = runs() if rows is None else rows, requests() if asks is None else asks
    said = {o["sha"]: o for o in lines(os.path.join(G.folder(), "outcomes.jsonl"))}
    out, earlier = [], collections.defaultdict(list)
    for i, r in enumerate(rows):
        if r.get("verdict") != "block":
            continue
        after = [x for x in rows[i + 1:] if x["branch"] == r["branch"] and x.get("verdict")]
        nxt = next((x for x in after if x["sha"] != r["sha"]), None)
        until = next((k for k, x in enumerate(after) if x["verdict"] == "pass"), None)
        try:
            rec = G.load(r["sha"], bool(r.get("final"))) or {}
        except G.Unknown:
            rec = {}
        found = rec.get("findings", [])
        gravest = [f for f in found if f["severity"] == "blocker"]
        # (Stage 1696: a question of the branch's names no author, and one not asked for yet has the session that ran the review)
        session = next((e["author"]["session"] for e in reversed(asks) if e.get("branch") == r["branch"] and (e.get("author") or {}).get("session")), r.get("author"))
        b = {"sha": r["sha"], "branch": r["branch"], "at": r["at"], "route": r["route"], "model": r["model"], "cost_usd": r.get("cost_usd") or 0,
             "blockers": [{k: f[k] for k in ("category", "file", "line", "text")} for f in gravest],
             "other_findings": len(found) - len(gravest), "next": nxt["sha"] if nxt else "",
             "changed": files_changed(r["sha"], nxt["sha"], {f["file"] for f in gravest}) if nxt else None,
             "minutes_to_next": round((nxt["at"] - (nxt.get("duration_s") or 0) - r["at"]) / 60) if nxt else None,
             "reviews_to_pass_usd": round(sum(x.get("cost_usd") or 0 for x in after[:until + 1]), 2) if until is not None else None,
             "rounds_to_pass": until + 1 if until is not None else None,
             "author_usd_at_most": round(sum(c for at, s, _, c in spent if s == session and r["at"] <= at <= nxt["at"]), 2) if nxt and session else None}
        if any(str(e.get("review_override") or "") for e in asks if e.get("branch") == r["branch"]):
            b["override"] = True
        if again := repeated(r["sha"], gravest, earlier[r["branch"]]):
            b["repeat_of"] = again
        earlier[r["branch"]].append((r["sha"], gravest))
        if rec.get("pending"):
            b["pending_ruling"] = len(rec["pending"])
        if r["sha"] in said:
            b["outcome"], b["why"] = said[r["sha"]]["outcome"], said[r["sha"]]["why"]
        out.append(b)
    return out


# ---- the scorecard

def landings(since):
    """[{n, sha, at, subject, kind}] of main's landings from SINCE on, the newest first; kind: game, fix or tooling."""
    out, seen = [], set()
    # (Stage 1674: each merge with the files it changed, by which its kind is told; \x1e and \x1f are white space to git()'s strip)
    for row in G.git("log", G.MAIN, "--first-parent", "--merges", f"--since=@{int(since)}", "-m", "--name-only", "--format=%x01%H%x02%ct%x02%s%x02").split("\x01")[1:]:
        sha, at, subject, files = row.split("\x02")
        m = re.match(r"Merge Stage (\d+)[a-z]?\b:?\s*(.*)", subject)
        if m and int(m[1]) not in seen:
            seen.add(int(m[1]))
            kind = landing_kind.kind(subject, files.split())
            out.append({"n": int(m[1]), "sha": sha, "at": int(at), "subject": m[2][:240], "kind": kind, "words": kind == "game" and bool(own := landing_kind.words_files(files.split())) and landing_kind.words_alone(G.git("diff", "-U0", "--no-renames", f"{sha}^1", sha, "--", *own)),
                        "kind_before": landing_kind.kind(subject, files.split(), landing_kind.FIX_BEFORE)})
    return out


def written_by(n, asks):
    """The family of models that wrote stage N, by the record its sign-off request keeps: the one with most answers."""
    e = next((e for e in reversed(asks) if e.get("stage") == n and (e.get("author") or {}).get("models")), None)
    return (family(max(e["author"]["models"].items(), key=lambda kv: kv[1])[0]), e["author"].get("session")) if e else ("not known", None)


def broke(asks, since):
    """{stage: the alarm} of the stages an alarm of main's failure named, alone, as what broke it."""
    out = {}
    for e in asks:
        m = re.search(r"ALARM: (?:main fails|SM1).*Owner: Stage (\d+)\b", e.get("summary") or "", re.S)
        if m and (e.get("at") or 0) >= since:
            out[int(m[1])] = e["id"]
    return out


def card(now=None, hours=CARD_H, rows=None, asks=None, spent=None, lands=None, done=None):
    """What the last HOURS cost and landed, by who wrote it."""
    now = now or time.time()
    rows, asks = runs() if rows is None else rows, requests() if asks is None else asks
    # (who wrote a stage is kept since Stage 1591 alone: before the first such request no landing could be told its cost)
    known = min((e["at"] for e in asks if (e.get("author") or {}).get("models")), default=now)
    since = max(now - hours * 3600, known)
    hours = (now - since) / 3600
    spent = [a for a in (answers(since) if spent is None else spent) if a[0] >= since]
    lands = [x for x in (landings(since) if lands is None else lands) if x["at"] >= since]
    bad = broke(asks, since)
    by, wrote, w = collections.defaultdict(collections.Counter), {}, meter.weights(G.folder(), now)
    took = lambda r: meter.pct({r.get("model"): r.get("cost_usd") or 0}, w, r["at"])  # (Stage 1726: a review's dollars by its own model's weight)
    for x in lands:
        fam, session = written_by(x["n"], asks)
        wrote[x["n"]] = fam
        by[fam][x["kind"]] += 1
        by[fam]["broke"] += x["n"] in bad
        if session and x["kind"] != "tooling":  # (a session that landed tools alone made no game's cost)
            by[fam].setdefault("sessions", set()).add(session)
    of = {s: f for f, c in by.items() for s in c.get("sessions", ())}
    for at, s, m, c in spent:  # a session that landed: its spend in full, by the model that answered
        if s in of:
            by[family(m)]["author_usd"] += c
            by[family(m)]["pct"] += meter.pct({m: c}, w, at)
    mine = [r for r in rows if r["at"] >= since]
    for r in mine:
        fam = wrote.get(number(r["branch"])) or written_by(number(r["branch"]), asks)[0]
        by[fam]["review_usd"] += r.get("cost_usd") or 0
        by[fam]["pct"] += took(r)
    out = {"at": now, "hours": hours, "reviews": len(mine), "review_usd": round(sum(r.get("cost_usd") or 0 for r in mine), 2),
           "review_pct": round(sum(map(took, mine)), 2), "meter": meter.said(w, now),
           "blocked": sum(r.get("verdict") == "block" for r in mine), "by_model": {}, "by_route": {}, "rounds": {}}
    for f, c in sorted(by.items()):
        n, usd = c["game"], c["author_usd"] + c["review_usd"]
        landed = c["game"] + c["fix"] + c["tooling"]
        out["by_model"][f] = {"game": n, "fix": c["fix"], "tooling": c["tooling"], "author_usd": round(c["author_usd"], 2), "review_usd": round(c["review_usd"], 2),
                              "usd_per_game_landing": round(usd / n, 2) if n else None, "pct_per_game_landing": round(c["pct"] / n, 3) if n else None,
                              "escapes_per_100": round(100 * c["broke"] / landed, 1) if landed else None}
    for name in sorted({(r["route"], bool(r.get("since"))) for r in mine}):
        got = [r for r in mine if (r["route"], bool(r.get("since"))) == name]
        out["by_route"][f"{name[0]}, {'going on' if name[1] else 'whole'}"] = {
            "runs": len(got), "usd": round(sum(r.get("cost_usd") or 0 for r in got), 2), "pct": round(sum(map(took, got)), 2), "blocked": sum(r.get("verdict") == "block" for r in got)}
    out["without_gate"] = [{"branch": r["branch"], "why": r["without_gate"]} for r in mine if r.get("without_gate")]  # (Stage 1642; the inbox, request 1780)
    for r in mine:
        out["rounds"][r["branch"]] = out["rounds"].get(r["branch"], 0) + 1
    told = collections.Counter("repeats" if b.get("repeat_of") else b.get("outcome", "not judged")  # (Stage 1696: judged once, where it was first said)
                               for b in (blocks(rows, asks, spent) if done is None else done) if b["at"] >= since)
    out["outcomes"] = dict(told)
    judged = told["confirmed"] + told["refuted"] + told["petty"]
    out["precision"] = round(told["confirmed"] / judged, 2) if judged else None
    out["audit_usd"] = round(sum(a.get("cost_usd") or 0 for a in lines(os.path.join(G.folder(), "audits.jsonl")) if a["at"] >= since), 2)
    return out


def card_text(c):
    out = [f"The last {c['hours']:.0f} h (at most {CARD_H:.0f}, and none before a stage's author was kept): {c['reviews']} reviews, ${c['review_usd']} ({c['review_pct']} % of a week's use), "
           f"{c['blocked']} blocked; audits ${c['audit_usd']}.",
           "written by       game  fix  tooling  authors $  reviews $  $ a game landing (% of a week)  broke main per 100"]
    for f, m in c["by_model"].items():
        per = f"{m['usd_per_game_landing']} ({m['pct_per_game_landing']} %)" if m["usd_per_game_landing"] is not None else "none landed"
        out.append(f"{f:15} {m['game']:5} {m['fix']:4} {m['tooling']:8} {m['author_usd']:10.2f} {m['review_usd']:10.2f}  {per:30} {m['escapes_per_100']}")
    out += [f"{r}: {v['runs']} runs, ${v['usd']} ({v['pct']} %), {v['blocked']} blocked" for r, v in c["by_route"].items()]
    most = sorted(c["rounds"].items(), key=lambda kv: -kv[1])[:8]
    out.append(f"rounds a branch: {sum(c['rounds'].values()) / max(1, len(c['rounds'])):.1f}; the most: " + ", ".join(f"{b} {n}" for b, n in most))
    early = c.get("without_gate") or []
    out.append(f"reviews made before a gate had passed (WITHOUT_GATE): {len(early)}" + "".join(f"; {e['branch']}: {e['why'][:160]}" for e in early))
    out.append("blocks: " + (", ".join(f"{k} {v}" for k, v in sorted(c["outcomes"].items())) or "none")
               + (f"; right {c['precision']:.0%} of those judged" if c["precision"] is not None else ""))
    out.append(f"The meter: {c['meter']}.")
    return "\n".join(out)


# ---- the sample

def sample(lands, rows, asks, seed, done=(), wanted=()):
    """[(landing, why)] in the order they are looked at, by SEED: those the last audit WANTED, those that must be, then by turns a reviewed one that passed,
    one that was blocked on its way, and one a trusted model wrote with no review, to compare with. DONE: audited before."""
    rng = random.Random(seed)
    bad = broke(asks, 0)
    first = [(x, "the last audit asked for it") for x in lands if x["n"] in wanted]
    lands = [x for x in lands if x["n"] not in done and x["n"] not in wanted]
    mine = {x["n"]: [r for r in rows if number(r["branch"]) == x["n"] and r.get("verdict")] for x in lands}
    must, pools = [], {"passed by its first review": [], "blocked on its way": [], "not reviewed, to compare with": []}
    for x in lands:
        got = mine[x["n"]]
        entry = [e for e in asks if e.get("stage") == x["n"]]
        if x["n"] in bad:
            must.append((x, f"an alarm of main named it (request {bad[x['n']]})"))
        elif any(e.get("review_override") for e in entry):
            must.append((x, "signed over its review"))
        elif got and got[-1]["verdict"] == "pass" and not sum((got[-1].get("findings") or {}).values()) and (got[-1].get("lines") or 0) > LARGE:
            must.append((x, "a large change passed with no finding"))
        elif got:
            pools["blocked on its way" if any(r["verdict"] == "block" for r in got) else "passed by its first review"].append(x)
        elif x["kind"] != "tooling":
            pools["not reviewed, to compare with"].append(x)
    rng.shuffle(must)
    names = list(pools)
    rng.shuffle(names)
    for p in pools.values():
        rng.shuffle(p)
    turns = [(pools[k][i], k) for i in range(max(map(len, pools.values()), default=0)) for k in names if i < len(pools[k])]
    return first + must + turns


# ---- the auditor

FINDINGS = {"type": "array", "items": {"type": "object", "additionalProperties": False, "required": ["severity", "file", "line", "text"], "properties": {
    "severity": {"type": "string", "enum": list(G.SEVERITIES)}, "file": {"type": "string"}, "line": {"type": "integer"}, "text": {"type": "string"}}}}


def budget(before):
    """The dollars this audit has, by the audits BEFORE it: the last one's own word after the first three, within its bounds."""
    whole = [a["said"] for a in before if a.get("said")]
    if len(whole) < FIRST:
        return FIRST_USD
    return min(max(float(whole[-1].get("budget_usd") or FIRST_USD), LEAST_USD), MOST_USD)


# (Stage 1702) the figures of a scorecard a decision can be held to: each from one card
def _of(c, *names):
    return sum(m[n] or 0 for m in c["by_model"].values() for n in names)


FIGURES = {
    "game landings a day": lambda c: 24 * _of(c, "game") / c["hours"],
    "dollars a game landing": lambda c: _of(c, "author_usd", "review_usd") / _of(c, "game"),
    "dollars of reviews a landing": lambda c: c["review_usd"] / _of(c, "game", "fix", "tooling"),
    "rounds a branch": lambda c: sum(c["rounds"].values()) / len(c["rounds"]),
    "share of blocks that were right": lambda c: c["precision"],
    "landings that broke main, of 100": lambda c: sum((m["escapes_per_100"] or 0) * (m["game"] + m["fix"] + m["tooling"]) for m in c["by_model"].values()) / _of(c, "game", "fix", "tooling"),
    "another": lambda c: None}


def figure(name, c):
    """The figure NAME of the card C; "" where that card cannot say it."""
    try:
        got = FIGURES[name](c)
    except (KeyError, TypeError, ZeroDivisionError):
        return ""
    return "" if got is None else round(got, 2)


def called(a, k):
    """What the K-th decision (from 1) of the audit A is called: a stage that builds it says so in the head of its document."""
    return f"audit {a['day']}, decision {k}"


HEADS = {}


def head_of(x):
    """What the landing X says it is: its title and the head of its own document."""
    if x["sha"] not in HEADS:
        m = re.search(r"docs/TDD_\w+\.md", x["subject"])
        try:
            HEADS[x["sha"]] = x["subject"] + ("\n" + "\n".join(G.git("show", f"{x['sha']}:{m[0]}").splitlines()[:25]) if m else "")
        except (G.Unknown, OSError):
            HEADS[x["sha"]] = x["subject"]
    return HEADS[x["sha"]]


def builders(a, k, d, lands):
    """The stages of LANDS that say they build D, the K-th decision of the audit A, the oldest first."""
    cite = called(a, k) if d.get("figure") else f"request {a['asked']}"
    return [x for x in reversed(lands) if re.search(re.escape(cite) + r"\b", head_of(x))]


def begun(before, lands):
    """(Stage 1711) The strategies the audits BEFORE began: each stage of LANDS that says it builds a decision of theirs, once."""
    out = {}
    for a in before:
        for k, d in enumerate((a.get("said") or {}).get("decisions", []), 1):
            for x in builders(a, k, d, lands) if d["decision"] in ("implement", "shadow") else ():
                whose = called(a, k) if d.get("figure") else f"audit {a['day']}"
                out.setdefault(x["n"], {"at": x["at"], "what": f"Stage {x['n']}: {x['subject'][:140]}", "by": whose, "figure": T.OF_CARD.get(d.get("figure"), T.MAIN)})
    return list(out.values())


def built(before, lands, cards, c):
    """Every decision to build of the audits BEFORE, with the stages of LANDS that say they build it, the gain it was to bring,
    and its figure on the day and now (the card C). Those of the first form name their audit's request alone."""
    out = []
    for a in before:
        then = next((x for x in cards if x["at"] == a["at"]), None)
        for k, d in enumerate((a.get("said") or {}).get("decisions", []), 1):
            if d["decision"] not in ("implement", "shadow"):
                continue
            name = d.get("figure")
            got = builders(a, k, d, lands)
            row = {"decision": called(a, k), "title": d["title"], "landed": [f"{x['n']} on {R.day(x['at'])}" for x in got]}
            if name:
                row.update(expected_a_week=d["gain"], figure=name, on_the_day=figure(name, then) if then else "", now=figure(name, c))
            else:
                row.update(landed_note="every stage of that audit's request, not this decision's alone", expected=d["numbers"][-200:])
            out.append(row)
    return out


def deep(before, now):
    """(the groups of areas the deep look may be at, {group: days since its last one, None for never}). Free, until the groups that
    wait need every day left: then one of those that cannot wait."""
    first = min((a["at"] for a in before if (a.get("said") or {}).get("deep")), default=now)
    last = {g: max((a["at"] for a in before if (a.get("said") or {}).get("deep") == g), default=None) for g in AREAS}
    left = {g: DEEP_DAYS - round((now - (last[g] if last[g] is not None else first)) / 86400) for g in AREAS}
    order = sorted(AREAS, key=left.get)
    tight = next((order[:i] for i in range(1, len(order) + 1) if left[order[i - 1]] < i), list(AREAS))
    return tight, {g: None if at is None else round((now - at) / 86400, 1) for g, at in last.items()}


def shape(**fields):
    return {"type": "object", "additionalProperties": False, "required": list(fields), "properties": fields}


TEXT = {"type": "string"}
TREND = shape(shows=TEXT, causes={"type": "array", "items": shape(cause=TEXT, sure={"type": "string", "enum": list(SURE)}, separates=TEXT)})
BLIND = shape(summary=TEXT, findings=FINDINGS)
COMPARE = shape(missed=FINDINGS, wrong={"type": "array", "items": shape(finding=TEXT, why=TEXT)}, grade={"type": "string", "enum": ["good", "fair", "poor"]}, why=TEXT)
DAY = shape(
    trend=TREND, strategies={"type": "array", "items": shape(strategy=TEXT, moved={"type": "string", "enum": list(MOVED)}, why=TEXT)},
    outcomes={"type": "array", "items": shape(sha=TEXT, outcome={"type": "string", "enum": list(OUTCOMES)}, why=TEXT)},
    decisions={"type": "array", "items": shape(idea={"type": "integer"}, title=TEXT, decision={"type": "string", "enum": list(DECISIONS)},
                                               how=TEXT, numbers=TEXT, users_word={"type": "boolean"},
                                               figure={"type": "string", "enum": list(FIGURES)}, gain={"type": "number"})},
    areas={"type": "array", "items": shape(area={"type": "string", "enum": [a for g in AREAS.values() for a in g]}, said=TEXT)},
    deep={"type": "string", "enum": list(AREAS)}, deep_found=TEXT,
    gains={"type": "array", "items": shape(decision=TEXT, came={"type": "string", "enum": list(CAME)}, why=TEXT)},
    no_less={"type": "array", "items": shape(place=TEXT, holds={"type": "boolean"}, why=TEXT)},
    look_at={"type": "array", "items": {"type": "integer"}}, budget_usd={"type": "number"}, note=TEXT, summary=TEXT)


def accepted(session, schema):
    """The answer a stopped run had given to its last message, from its own record: one the run's own check accepted, by MODEL,
    with every field asked for; None where there is none. (Stage 1638: a run that reaches its dollars as it answers says only that.)"""
    given, answer = {}, None
    for path in glob.glob(os.path.join(G.PROJECTS, "*", f"{session}.jsonl")) if session else []:
        for e in lines(path):
            m = e.get("message") or {}
            if e.get("type") == "user" and isinstance(m.get("content"), str):
                given, answer = {}, None  # a new message: what was answered before it is not its answer
            for c in m["content"] if isinstance(m.get("content"), list) else []:
                if c.get("type") == "tool_use" and c.get("name") == "StructuredOutput" and m.get("model") == MODEL:
                    given[c["id"]] = c["input"]
                if c.get("type") == "tool_result" and c.get("tool_use_id") in given and "provided successfully" in str(c.get("content")):
                    answer = given[c["tool_use_id"]]
    return answer if answer is not None and set(schema["required"]) <= set(answer) else None


def ask_model(system, text, schema, cwd, most, resume=None, before=0.0):
    """The auditor's answer to TEXT: (its fields, its session, dollars); G.Unknown where it gives none (its dollars in .usd).
    A resumed run's dollars and its limit both count the session's earlier ones, BEFORE: they are taken out of the first and
    added to the second (Stage 1638)."""
    argv = G.command({"model": MODEL, "effort": EFFORT, "most_usd": round(before + most, 2)}, system)
    argv[argv.index("--json-schema") + 1] = json.dumps(schema)
    argv += ["--resume", resume] if resume else []
    r = subprocess.run(argv, cwd=cwd, input=text, capture_output=True, text=True, env=G.clean_env(), timeout=RUN_MOST_S)
    try:
        got = json.loads(r.stdout)
    except ValueError:
        got = {"subtype": f"ended {r.returncode}: {(r.stderr or r.stdout).strip()[-200:]}"}
    usd = max((got.get("total_cost_usd") or 0) - before, 0)
    if got.get("subtype") == "error_max_budget_usd":
        said = accepted(got.get("session_id"), schema)
        if said is not None:
            return said, got["session_id"], usd
    if got.get("is_error") or not isinstance(got.get("structured_output"), dict) or MODEL not in (got.get("modelUsage") or {}):
        e = G.Unknown(f"the auditor gave no answer ({got.get('subtype') or 'no reason said'}; answered by {sorted(got.get('modelUsage') or {})})")
        e.usd = usd
        raise e
    return got["structured_output"], got.get("session_id"), usd


def read_after(x):
    """(Stage 1938) What the review after landing found in the stage X, each finding with its fate, for the auditor to compare its own with."""
    import review_landed as L
    if not any(x["sha"] in r["shas"] and "failed" not in r for r in lines(L.at(L.READS))):
        return "none yet."
    found = [f for f in L.ledger().values() if f.get("stage") == x["n"]]
    return f"{len(found)} findings.\n" + json.dumps([{**{k: f.get(k) for k in ("id", "severity", "category", "file", "line", "text", "owner")}, "fate": fate_of(f)} for f in found], indent=1, ensure_ascii=False)


def fate_of(f):
    return "mended" if "mended_at" in f else "refuted" if "refuted" in f else "open"


def landed_reads():
    """(Stage 1938) landed_reads.tsv: a line a stage read after it landed: what its read cost and found, by severity, and what became of it."""
    import review_landed as L
    routing, found, out = G.rules("routing.json"), list(L.ledger().values()), []
    for r in lines(L.at(L.READS)):
        for n, sha in zip(r["stages"], r["shas"]):
            try:
                base = G.git("rev-parse", f"{sha}^1")
                files = G.read_of(base, sha, routing)
                size = sum(int(a) + int(b) for a, b in (row.split("\t")[:2] for row in (G.git("diff", "--numstat", "--no-renames", base, sha, "--", *files).splitlines() if files else [])) if a != "-")
            except G.Unknown:
                size = ""
            mine = [f for f in found if f.get("stage") == n]
            out.append("\t".join(map(str, (time.strftime("%m-%d %H:%M", time.gmtime(r["at"])), n, r["owner"], r.get("model", ""), size, f"{(r.get('cost_usd') or 0) / len(r['stages']):.2f}",
                                           "failed" if "failed" in r else "read", *(sum(f["severity"] == s for f in mine) for s in ("blocker", "major", "minor")),
                                           *(sum(fate_of(f) == s for f in mine) for s in ("open", "mended", "refuted"))))))
    return "\n".join(["\t".join(("at", "stage", "owner", "model", "lines read", "its share of the $", "how", "blockers", "majors", "minors", "open", "mended", "refuted")), *out]) + "\n" if out else ""


def looked_at(x, why, system, rows, ask_one):
    """One landed stage: judged by its change alone, then beside its reviews and what main did with it since."""
    tree = os.path.join(G.folder(), f"tree-audit-{x['sha'][:9]}-{os.getpid()}")
    base = G.git("rev-parse", f"{x['sha']}^1")
    routing = G.rules("routing.json")
    read = G.read_of(base, x["sha"], routing)
    cost, blind = 0.0, None
    try:
        G.git("worktree", "add", "-q", "--detach", tree, x["sha"])
        diff = G.git("diff", "--no-renames", base, x["sha"], "--", *read) if read else ""
        if len(diff) > G.INLINE_MOST:
            open(os.path.join(tree, "REVIEW_DIFF.patch"), "w", encoding="utf-8").write(diff)
            diff = "(long: read REVIEW_DIFF.patch in this directory, whole)"
        text = (f"TASK: BLIND. Stage {x['n']} as it landed: {x['sha']}, on {base[:9]}. This directory is that commit.\n\n"
                + G.git("diff", "--stat=160", "--no-renames", base, x["sha"]) + f"\n\n<diff>\n{diff}\n</diff>")
        blind, session, usd = ask_one(system, text, BLIND, tree, SAMPLE_USD * 0.8)
        cost += usd
        reviews = []
        for r in rows:
            if number(r["branch"]) == x["n"] and r.get("verdict"):
                try:
                    rec = G.load(r["sha"], bool(r.get("final"))) or {}
                except G.Unknown:
                    rec = {}
                reviews.append({"sha": r["sha"][:9], "route": r["route"], "model": r["model"], "verdict": r["verdict"], "cost_usd": r.get("cost_usd"),
                                "going_on": bool(r.get("since")), "findings": rec.get("findings", [])})
        later = G.git("log", G.MAIN, "--first-parent", f"--grep=Stage {x['n']}\\b", "--extended-regexp", "--format=%h %s", f"{x['sha']}..{G.MAIN}")
        text = (f"TASK: COMPARE. Its reviews before it landed, first to last ({len(reviews)}; none is bought since 2026-12-31):\n" + json.dumps(reviews, indent=1, ensure_ascii=False)
                + "\n\nThe read after it landed: " + read_after(x)
                + f"\n\nWhy it was sampled: {why}.\nMain's later landings that name it:\n{later[:4000] or 'none'}")
        said, _, usd = ask_one(system, text, COMPARE, tree, SAMPLE_USD * 0.4, resume=session, before=usd)
        cost += usd
        return {"stage": x["n"], "sha": x["sha"], "why_sampled": why, "reviews": len(reviews), "blind": blind, **said, "cost_usd": round(cost, 4)}
    except G.Unknown as e:
        return {"stage": x["n"], "sha": x["sha"], "why_sampled": why, "failed": str(e), **({"blind": blind} if blind else {}), "cost_usd": round(cost + getattr(e, "usd", 0), 4)}
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", tree], cwd=G.REPO, capture_output=True)
        shutil.rmtree(tree, ignore_errors=True)


def ideas_path():
    return os.path.join(inbox_root(), "review_efficiency_ideas.md")


def held(d):
    """Whether decision D waits for the user: it would change what is theirs alone, by the auditor's word or by its own words."""
    return d["decision"] in ("implement", "shadow") and (bool(d["users_word"]) or bool(USERS_OWN.search(f"{d['title']} {d['how']}")))


def marked(text, day, decisions):
    """TEXT, the ideas' file, with each decision written under its idea, and those on none at the list's end."""
    line = lambda d: (f"   - **{day}, Fable: {d['decision']}.** {' '.join(d['how'].split())} Numbers: {' '.join(d['numbers'].split())}"
                      + (" (Waits for the user's word.)" if held(d) else "") + "\n")
    rows, heads = text.splitlines(keepends=True), {}
    for i, row in enumerate(rows):
        if m := re.match(r"(\d+)\. \*\*", row):
            heads.setdefault(int(m[1]), i)
    if not heads:
        return text
    ends = {}
    for n, i in heads.items():
        j = i + 1
        while j < len(rows) and not re.match(r"\d+\. \*\*|#", rows[j]):
            j += 1
        while not rows[j - 1].strip():
            j -= 1
        ends[n] = j
    put, own, last = {}, [d for d in decisions if d["idea"] not in ends], max(heads)
    for d in decisions:
        if d["idea"] in ends:
            put[ends[d["idea"]]] = put.get(ends[d["idea"]], "") + line(d)
    more = "".join(f"{last + 1 + k}. **{d['title'].rstrip('.')}.** (Fable's own, {day}.)\n{line(d)}" for k, d in enumerate(own))
    end = max(ends.values())
    put[end] = put.get(end, "") + more
    out = []
    for i, row in enumerate(rows + [""]):
        if i in put:
            if out and not out[-1].endswith("\n"):
                out[-1] += "\n"
            out.append(put[i])
        out.append(row)
    return "".join(out)


def told(day, said, looked, c, usd, seed, left, most):
    """The request's words."""
    out = [f"DAILY AUDIT of {day} (Fable, ${usd:.2f}, seed {seed}). {said['summary']}", "", "SCORECARD", card_text(c), "", "DECISIONS (marked in review_efficiency_ideas.md; none is made yet: each is a stage, "
           f"and one of them is built at a time; the stage says in its document's head which it is, as \"{called({'day': day}, 1)}\")"]
    out += [f"{k}. " + ("idea %d" % d["idea"] if d["idea"] else "its own") + f", {d['title']}: {d['decision'].upper()}. {d['how']} [{d['numbers']}] Expected: {d['gain']:+g} a week, by {d['figure']}."
            + (" FOR THE USER, AT ONCE: it would change what is the user's own." if held(d) else "") for k, d in enumerate(said["decisions"], 1)] or ["- none"]
    out += ["", f"THE TREND. {said['trend']['shows']}"] + [f"- {x['sure']}: {x['cause']} What would separate it: {x['separates']}" for x in said["trend"]["causes"]]
    out += ["", "THE STRATEGIES IN FORCE"] + ([f"- {x['strategy']}: {x['moved']}. {x['why']}" for x in said["strategies"]] or ["- none judged"])
    seen = {a["area"]: a["said"] for a in said["areas"]}
    out += ["", f"THE DEEP LOOK: {said['deep']} ({', '.join(AREAS[said['deep']])}). {said['deep_found']}", "", "EVERY AREA"]
    out += [f"- {a}: {seen.get(a) or 'NOT LOOKED AT'}" for g in AREAS.values() for a in g]
    out += ["", "EARLIER DECISIONS: DID THE GAIN COME?"] + ([f"- {g['decision']}: {g['came']}. {g['why']}" for g in said["gains"]] or ["- none judged"])
    out += ["", "RULED TO JUDGE NO LESS, READ AGAIN"] + ([f"- {g['place']}: {'holds' if g['holds'] else 'WRONG, IT JUDGES LESS'}. {g['why']}" for g in said["no_less"]] or ["- none read"])
    out += ["", "STAGES LOOKED AT"]
    for s in looked:
        out.append(f"- {s['stage']} ({s['why_sampled']}, ${s['cost_usd']:.2f}): " + (f"no answer: {s['failed']}" if "failed" in s else
                   f"{s['grade']}; missed {len(s['missed'])}, wrong {len(s['wrong'])}. {s['why']}"))
        out += [f"    missed, {f['severity']}: {f['file']}:{f['line']} {f['text']}" for f in s.get("missed", []) if f["severity"] != "minor"]
    if left:
        out.append(f"- not looked at, the audit's ${most:.2f} being spent: {left} more of the sample")
    out.append(f"\nIts budget: ${most:.2f}; for the next it asks ${said['budget_usd']:.2f} (its own word counts from audit {FIRST + 1} on, ${MOST_USD:.2f} at most).")
    return "\n".join(out)


def in_short(words, path, said):
    """(Stage 1726) The request of an audit whose WORDS are kept whole at PATH: its summary, every decision with its line there, and
    where each part begins; ASK_MOST characters at most, so that none is cut off on its way."""
    rows = words.split("\n")
    at = lambda start, frm=0: next((i for i, r in enumerate(rows[frm:], frm + 1) if r.startswith(start)), 0)
    first, n = at("DECISIONS ("), len(said["decisions"])
    clip = lambda text, most: text if len(text) <= most else text[:max(0, most - 3)].rsplit(" ", 1)[0] + "..."
    parts = [(name, at(start)) for name, start in (("scorecard", "SCORECARD"), ("the trend", "THE TREND."), ("strategies", "THE STRATEGIES"), ("the deep look", "THE DEEP LOOK"), ("every area", "EVERY AREA"),
                                                  ("earlier decisions", "EARLIER DECISIONS"), ("ruled to judge no less", "RULED TO"), ("stages looked at", "STAGES LOOKED AT"))]
    tail = f"THE WHOLE, {len(rows)} lines: {path} (" + ", ".join(f"{name} line {i}" for name, i in parts if i) + ")."
    wrong = [g["place"] for g in said["no_less"] if not g["holds"]]
    tail += clip(f" RULED NO LESS, AND WRONG: {'; '.join(wrong)}.", 400) if wrong else ""
    tail += "".join(f"\n{r}" for r in rows if r.startswith("!!"))
    heads = []
    for k, d in enumerate(said["decisions"], 1):
        whole = f"{k}. " + (f"idea {d['idea']}" if d["idea"] else "its own") + f", {d['title']}".split("\n")[0]
        head = f"{k}. " + (f"idea {d['idea']}, " if d["idea"] else "") + f"{clip(d['title'], 160)}: {d['decision'].upper()}, {d['gain']:+g} a week, line {at(whole, first)}."
        heads.append(head + (" FOR THE USER, AT ONCE: it would change what is the user's own." if held(d) else ""))
    top = clip(rows[0], 1800)
    room = ASK_MOST - len(top) - len(tail) - sum(map(len, heads)) - 200 - 2 * n
    out = [top, "", f"ALL {n} DECISIONS (none is made yet; each whole, with its numbers, at its line of the file below)" if n else "NO DECISIONS"]
    out += [f"{h} {clip(' '.join(d['how'].split()), room // n)}" if room // n >= 60 else h for h, d in zip(heads, said["decisions"])]
    return "\n".join([*out, "", tail])


RECORDS = {
    "ideas.md": "the Inbox's suggestions and your earlier decisions on them", "scorecard.jsonl": "each audit's scorecard, the newest last",
    "landings.tsv": "every landing of 14 days: when, stage, kind (game, fix, tooling), who wrote it (model, then session; kept since 2026-12-26 only), hours from the first ask to the land, times asked, reviews, their dollars, what it was, and whether it changed words alone, no thing, number or goal (Stage 1938)",
    "spending.tsv": "dollars at list price by day, session and model, over 72 h (the Inbox, resting sessions and tools' sessions too)",
    "shadow.jsonl": "the shadow (Stage 1642): unreviewed Opus stages read by Opus after they landed, its findings",
    "runs.jsonl": "every review run: route, model, effort, cost, lines read, verdict", "reviews/": "the reviews themselves, a file a commit; final/: Fable's reads of science stages' final versions (Stage 1734)",
    "landed.jsonl": "every read after landing (no review is bought before one since 2026-12-31): whose stages, the model, the dollars, its summary", "landed_findings.jsonl": "what those reads found, and then what became of each (ref: the finding's id)",
    "landed_reads.tsv": "the same by stage: owner, lines read, its share of the dollars, findings by severity and by fate",
    "notes.jsonl": "notes on reviews by hand", "outcomes.jsonl": "what you said of each block", "audits.jsonl": "your earlier audits whole",
    "efficiency.log": "the hourly monitor: usage, landings, alarms", "efficiency.json": "its state, the usage history in it", "METRIC.md": "the target, as written on 2026-12-23",
    "sessions_plan.py": "how many sessions are kept working, and why", "review_gate_design.md": "the review gate as designed", "trend.tsv": "the efficiency: landings by kind, the usage and landings per 1 % of it, by UTC day and over a rolling 24 h; the week's landings as they were expected; a day's waits, times asked and dollars",
    "strategies.tsv": "every strategy begun, by an audit's stage or by the Judge or the user: its figure before and since, and what else began with it", "verdicts.jsonl": "every request's verdict and why",
    "train.log": "the land trains' log: what failed, what waited", "decisions.json": "every decision to build of the earlier audits: the stages that say they built it, its figure then and now"}


def desk(tree, c, rows, asks, spent, now, standing=(), trend=None):
    """The records an audit may read, copied into TREE's AUDIT/: what it does there touches nothing."""
    d = os.path.join(tree, "AUDIT")
    os.makedirs(d)
    root, reviews, own = inbox_root(), G.folder(), R.names()
    only = lambda at, names: [n for n in names if os.path.isdir(os.path.join(at, n)) or not n.endswith(".json")]
    shutil.copytree(reviews, os.path.join(d, "reviews"), ignore=only)
    if os.path.isdir(os.path.join(reviews, "final")):
        shutil.copytree(os.path.join(reviews, "final"), os.path.join(d, "reviews", "final"), ignore=only)
    for name, at in {**{n: os.path.join(reviews, n) for n in ("scorecard.jsonl", "runs.jsonl", "notes.jsonl", "outcomes.jsonl", "audits.jsonl", "shadow.jsonl", "landed.jsonl", "landed_findings.jsonl")},
                     **{n: os.path.join(root, n) for n in ("efficiency.log", "efficiency.json", "METRIC.md", "sessions_plan.py", "review_gate_design.md", "verdicts.jsonl")},
                     "ideas.md": ideas_path(), "train.log": os.path.join(os.path.dirname(root), "land", "train.log")}.items():
        if os.path.exists(at):
            with open(os.path.join(d, name), "w", encoding="utf-8") as f:
                f.write(R.clean(open(at, encoding="utf-8", errors="replace").read(), own))
    with open(os.path.join(d, "scorecard.jsonl"), "a", encoding="utf-8") as f:
        f.write(json.dumps(c) + "\n")
    utc = lambda t, form="%m-%d %H:%M": time.strftime(form, time.gmtime(t))
    with open(os.path.join(d, "landings.tsv"), "w", encoding="utf-8") as f:
        for x in landings(now - 14 * 86400):
            first, again = T.asked(x["n"], asks)
            got = [r for r in rows if number(r["branch"]) == x["n"]]
            f.write("\t".join(map(str, (utc(x["at"]), x["n"], x["kind"], written_by(x["n"], asks)[0], title(written_by(x["n"], asks)[1] or "") or "not known", round((x["at"] - first) / 3600, 1) if first else "", again,
                                        len(got), round(sum(r.get("cost_usd") or 0 for r in got), 2), x["subject"], "words alone" if x["words"] else ""))) + "\n")
    names = {s: title(s) for s in {s for _, s, _, _ in spent}}
    sums = collections.Counter()
    for at, session, model, usd in spent:
        sums[utc(at, "%m-%d"), names[session], model] += usd
    with open(os.path.join(d, "spending.tsv"), "w", encoding="utf-8") as f:
        f.writelines(f"{day}\t{who}\t{model}\t{usd:.2f}\n" for (day, who, model), usd in sorted(sums.items()))
    for name, text in {**(trend or {}), "landed_reads.tsv": landed_reads()}.items():
        if text:
            with open(os.path.join(d, name), "w", encoding="utf-8") as f:
                f.write(R.clean(text, own))
    with open(os.path.join(d, "decisions.json"), "w", encoding="utf-8") as f:
        json.dump(list(standing), f, indent=1, ensure_ascii=False)
    with open(os.path.join(d, "README.md"), "w", encoding="utf-8") as f:
        f.writelines(f"- {n}: {what}{'' if os.path.exists(os.path.join(d, n)) else ' (none yet)'}\n" for n, what in RECORDS.items())
        without = R.write(d, root, tree, G.PROJECTS, landings(now - 14 * 86400), asks, broke(asks, 0), head_of, now)
        f.writelines(f"- {n}: {what}{f' (MISSING today: {without[n]})' if n in without else ''}\n" for n, what in R.TABLES.items())
        f.write("- prompts/: the scripts that start, resume and wake the sessions, their prompts in them\n")
        f.write("\nNot kept by anything yet:\n" + "".join(f"- {m}\n" for m in R.MISSING))


def decide_message(c, done, looked, ideas, note="", most=DECIDE_USD, shadow="", standing=(), may=tuple(AREAS), since=None, trend=None, carried=None):
    fresh = [b for b in done if "outcome" not in b and not b.get("repeat_of")]
    again = collections.Counter(b["branch"] for b in done if b.get("repeat_of"))
    rules = "".join(f"\n<{n}>\n{G.git('show', f'{G.MAIN}:{G.DIR}/{n}')}\n</{n}>" for n in ("routing.json", USERS))
    return (f"TASK: DAY. You have ${most:.2f} for this, what you read here included; answer before it is spent: past it the run is stopped."
            + "\n\nWho reviews what now, and whose stages must be reviewed:" + rules + "\n\n<scorecard>\n" + card_text(c) + "\n</scorecard>\n\nBlocks not judged yet; give an outcome for every one, by its sha:\n<blocks>\n"
            + json.dumps(fresh, indent=1, ensure_ascii=False) + "\n</blocks>\n\nBlocks judged on earlier days: "
            + json.dumps([{k: b.get(k) for k in ("sha", "branch", "route", "cost_usd", "rounds_to_pass", "reviews_to_pass_usd", "outcome")} for b in done if "outcome" in b])
            + (f"\n\nBlocks that only said again what an earlier one of their branch had, not to be judged: {json.dumps(again)}." if again else "")
            + "\n\nThe stages you looked at today:\n<looked>\n" + json.dumps(looked, indent=1, ensure_ascii=False)
            + "\n</looked>\n\nThe ideas, with what was decided before:\n<ideas>\n" + ideas + "\n</ideas>"
            + (f"\n\nWhere {shadow}. Its blocked stages are among the blocks to judge." if shadow else "")
            + "".join(f"\n\n<{n}>\n{(trend or {}).get(n) or '(nothing kept, or it could not be made)'}\n</{n}>" for n in ("trend.tsv", "strategies.tsv"))
            + "\n\nThe groups of areas, with the days since each was last looked at deeply: "
            + "; ".join(f"{g} ({', '.join(AREAS[g])}): {'never' if (since or {}).get(g) is None else f'{since[g]:g}'}" for g in AREAS)
            + (". Your deep look may be at any." if len(may) == len(AREAS) else f". None may wait more than {DEEP_DAYS} days: today's deep look is at one of: {', '.join(may)}.")
            + "\n\nEarlier decisions to build; say of each that has landed whether its gain came:\n<decisions>\n" + json.dumps(list(standing), indent=1, ensure_ascii=False) + "\n</decisions>"
            + (f"\n\n{carried[0]} rulings of the Judge were carried by the tool since the last audit to a branch that holds the commit ruled on. {len(carried[1])} of them, drawn by the seed: read each in its branch "
               "and say in your summary whether the reason given still holds there; name one that does not by its branch, file and line:\n<carried>\n" + json.dumps(carried[1], indent=1, ensure_ascii=False) + "\n</carried>"
               if carried and carried[1] else "")
            + "\n\nYour note from the last audit: " + (note or "none, this is the first."))


CARRIED_A_DAY = 3  # (Stage 1924; the user, 2027-01-02, question 7: "the daily audit reads three of them again each day")


def carried_today(since, seed):
    """(Stage 1924) How many rulings were carried since SINCE, and CARRIED_A_DAY of them drawn by SEED, for the auditor to read again."""
    import review_rulings
    got = review_rulings.carried_since(since)
    drawn = random.Random(f"carried {seed}").sample(got, min(CARRIED_A_DAY, len(got)))
    return len(got), [{"branch": branch, "carried_from": p["carried"], **{k: p.get(k) for k in ("file", "line", "was", "now", "ruling", "ruled_why")}} for branch, p in drawn]


def mended_later(lands):
    """The game's stages of LANDS that a later fix names."""
    rows = [r.split("\t") for r in R.fixes(lands, head_of, {}).splitlines()[1:]]
    return {int(r[1]) for r in rows if r[2] != "0"}


def trend_of(now, before, rows, asks, spent):
    """(Stage 1711) The trend's two tables; one that cannot be made is said so in its place, no audit lost."""
    try:
        lands = landings(now - 21 * 86400)
        mended = mended_later(lands)
        return T.tables(inbox_root(), G.folder(), now, now - CARD_H * 3600, lands, rows, asks, spent, title, begun(before, lands), mended)
    except Exception as e:  # (as audit_records.write: a record whose form changed)
        print(f"!! review-audit: the trend could not be made: {type(e).__name__}: {e}", file=sys.stderr)
        return {"trend.tsv": f"(it could not be made: {type(e).__name__}: {e})\n", "strategies.tsv": ""}


def run(if_due=False, **more):
    """One audit at a time on the machine: a run is noted when it ends, so another would not see it."""
    os.makedirs(G.folder(), exist_ok=True)
    with open(os.path.join(G.folder(), "audit.lock"), "w") as f:
        try:
            fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError:
            print("review-audit: one is running")
            return 0
        return audit(if_due, **more)


def audit(if_due=False, ask_one=ask_model, put=None, now=None, spent=None):
    now = now or time.time()
    before = lines(os.path.join(G.folder(), "audits.jsonl"))
    if if_due and any(now - a["at"] < DUE_H * 3600 for a in before):  # (one that failed too: each hour's try would cost a day's)
        print("review-audit: not due")
        return 0
    try:
        ideas = open(ideas_path(), encoding="utf-8").read()
    except OSError as e:
        print(f"!! review-audit: the ideas' file is an input of every audit (the user, 2026-12-27) and cannot be read: {e}", file=sys.stderr)
        return 2
    G.git("fetch", "-q", "origin", "main", ok=(0, 1, 128))
    system = G.git("show", f"{G.MAIN}:{G.DIR}/{PROMPT}")
    day, seed = time.strftime("%Y-%m-%d", time.gmtime(now)), int(now)
    try:  # (Stage 1726) once a week, what a dollar of each family takes of the week, from the readings kept since
        if fitted := meter.refit(G.folder(), inbox_root(), G.PROJECTS, PRICES, now):
            print(f"review-audit: {fitted}", flush=True)
    except Exception as e:  # the day's audit goes on with the weights it had
        print(f"!! review-audit: the meter was not fitted: {type(e).__name__}: {e}", file=sys.stderr)
    rows, asks = runs(), requests()
    spent = answers(now - CARD_H * 3600) if spent is None else spent
    done = blocks(rows, asks, spent)
    c = card(now, rows=rows, asks=asks, spent=spent, done=done)
    import review_landed
    import review_shadow
    done, shadow = done + review_shadow.blocks() + review_landed.blocks(), f"{review_shadow.line()}\n{review_landed.line(now)}"
    last = next((a["said"] for a in reversed(before) if a.get("said")), {})
    wanted = [x for x in landings(now - 14 * 86400) if x["n"] in last.get("look_at", []) and x["at"] < now - SAMPLE_H * 3600]
    order = sample(wanted + landings(now - SAMPLE_H * 3600), rows, asks, seed, {s for a in before for s in a.get("stages", [])}, last.get("look_at", []))
    standing = built(before, landings(now - 14 * 86400), lines(os.path.join(G.folder(), "scorecard.jsonl")), c)
    may, since = deep(before, now)
    trend = trend_of(now, before, rows, asks, spent)
    looked, usd, most = [], 0.0, budget(before)
    while order and usd + SAMPLE_USD * 0.8 <= most - DECIDE_USD:
        x, why = order.pop(0)
        print(f"review-audit: Stage {x['n']} ({why})", flush=True)
        looked.append(looked_at(x, why, system, rows, ask_one))
        usd += looked[-1]["cost_usd"]
    row = {"at": now, "day": day, "seed": seed, "model": MODEL, "effort": EFFORT, "prompt": PROMPT, "stages": [s["stage"] for s in looked if "failed" not in s], "looked": looked}
    tree = os.path.join(G.folder(), f"tree-audit-day-{os.getpid()}")
    try:
        G.git("worktree", "add", "-q", "--detach", tree, G.MAIN)
        desk(tree, c, rows, asks, spent, now, standing, trend)
        left = max(DECIDE_USD, most - usd)
        said, _, cost = ask_one(system, decide_message(c, done, looked, ideas, last.get("note", ""), left, shadow, standing, may, since, trend, carried_today(before[-1]["at"] if before else now - 86400, seed)), DAY, tree, left)
    except G.Unknown as e:
        keep("audits.jsonl", {**row, "cost_usd": round(usd + getattr(e, "usd", 0), 4), "asked": None, "failed": str(e)})
        print(f"!! review-audit: {e}: nothing decided", file=sys.stderr)
        return 2
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", tree], cwd=G.REPO, capture_output=True)
        shutil.rmtree(tree, ignore_errors=True)
    usd += cost
    fresh = {b["sha"]: b for b in done if "outcome" not in b and not b.get("repeat_of")}
    for o in {o["sha"]: o for o in said["outcomes"] if o["sha"] in fresh}.values():
        keep("outcomes.jsonl", {"at": now, "sha": o["sha"], "branch": fresh[o["sha"]]["branch"], "outcome": o["outcome"], "why": o["why"], "by": MODEL})
    c = card(now, rows=rows, asks=asks, spent=spent)
    keep("scorecard.jsonl", c)
    try:  # read again: the inbox writes in it too
        text = marked(open(ideas_path(), encoding="utf-8").read(), day, said["decisions"])
        with open(ideas_path() + ".new", "w", encoding="utf-8") as f:
            f.write(text)
        os.replace(ideas_path() + ".new", ideas_path())
    except OSError as e:
        print(f"!! review-audit: the ideas' file is not marked: {e}", file=sys.stderr)
    if put is None:
        import inbox
        put = lambda words: inbox.ask(words, question="Which of these do you order built? One is built at a time. What is marked FOR THE USER goes to them at once.", kind="question", cwd=G.REPO)
    words = told(day, said, looked, c, usd, seed, len(order), most) + f"\nWhere {shadow}."
    if said["deep"] not in may:
        words += f"\n!! Its deep look was at {said['deep']}, where one of {', '.join(may)} was due."
    path = os.path.join(G.folder(), f"audit_{day}.md")
    path = path if not os.path.exists(path) else path[:-3] + f"_{seed}.md"
    with open(path, "w", encoding="utf-8") as f:
        f.write(words + "\n")
    n = put(in_short(words, path, said))
    keep("audits.jsonl", {**row, "cost_usd": round(usd, 4), "asked": n, "said": said, "not_looked_at": len(order)})
    print(words + f"\nreview-audit: request {n} in the inbox")
    missing = len(fresh) - len({o["sha"] for o in said["outcomes"]} & set(fresh))
    if missing:
        print(f"review-audit: {missing} blocks were given no outcome; the next audit is asked again")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        import review_audit_test
        return review_audit_test.self_test()
    if argv[:1] == ["run"]:
        try:  # (Stage 1705: the week's list for the user goes with the daily run, whether an audit is due or not)
            import review_rulings
            if n := review_rulings.weekly():
                print(f"review-audit: {n} no_less rulings listed for the user")
        except (OSError, ValueError) as e:
            print(f"!! review-audit: the week's no_less rulings are not listed for the user: {e}", file=sys.stderr)
        return run("--if-due" in argv)
    if argv[:1] == ["card"]:
        print(card_text(card(hours=float(argv[argv.index("--hours") + 1]) if "--hours" in argv else CARD_H)))
        return 0
    if argv[:1] == ["strategy"]:
        print(T.note(G.folder(), argv[1:]))
        return 0
    if argv[:1] == ["trend"]:
        now = time.time()
        for name, text in trend_of(now, lines(os.path.join(G.folder(), "audits.jsonl")), runs(), requests(), answers(now - CARD_H * 3600)).items():
            print(f"{name}\n{text}")
        return 0
    if argv[:1] == ["blocks"]:
        for b in blocks():
            print(f"{time.strftime('%m-%d %H:%M', time.gmtime(b['at']))} {b['branch']} {b['sha'][:9]} {b['route']} ${b['cost_usd']:.2f}: {b.get('outcome', 'not judged')}; "
                  f"changed {b['changed']}; {b['rounds_to_pass']} rounds, ${b['reviews_to_pass_usd']} to a pass")
            for f in b["blockers"]:
                print(f"    {f['file']}:{f['line']} {f['text'][:200]}")
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
