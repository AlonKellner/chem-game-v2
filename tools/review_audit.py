#!/usr/bin/env python3
"""The review gate's step 2 (Stage 1632, docs/TDD_1632_REVIEW_AUDIT.md): what the reviews cost and what they were worth.

  review_audit.py run [--if-due]   # make review-audit: the day's audit by Fable, its request put in the inbox (some minutes)
  review_audit.py card [--hours N] # make review-card: the scorecard alone, no model asked
  review_audit.py blocks           # every block, what became of it
  review_audit.py --self-test

The user, 2026-12-26: "randomly sample some of the reviews each day, and inspect them with ... Fable, whose goal will be to
improve the review process"; 2026-12-27, of the Inbox's ideas (inbox/review_efficiency_ideas.md): "make sure that the daily
Fable efficiency review knows about it", and: "Fable should have complete freedom. It may decide to build something completely
different or explore things that were not planned for it. The Fable audit should prioritize the non-fix game landings per week above
all, it should not adhere to your [the Inbox's] preferences if it decides against them."

An audit changes no rule by itself. It writes down, marks its decisions in the ideas' file and asks the Inbox; a change is a
stage of its own. One that would change a rule of the user's own (a cheaper model's stage never lands unreviewed; required.json)
goes to the user at once.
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
import landing_kind  # noqa: E402
import review_gate as G  # noqa: E402

MODEL, EFFORT = "claude-fable-5-2", "high"
PROMPT = "audit_v1.md"      # in tools/review, read from main as the reviewer's is
FIRST_USD, FIRST = 15.0, 3  # (Stage 1635; the inbox, request 1776) an audit in all, the first three; then what the last one named
LEAST_USD, MOST_PCT = 5.0, 2.0  # its bounds: enough to decide, and about 2 % of a week's use over seven days
DECIDE_USD = 5.0            # of it, kept for the day's decisions (Stage 1638: the first had $3 and reached it as it answered)
SAMPLE_USD = 3.0            # a sampled stage's most, both its turns; a new one is begun only with this left
DUE_H = 20.0
SAMPLE_H = 48.0             # landings an audit samples from
CARD_H = 72.0               # the scorecard's window (the ideas' file: "measured over 72 h")
LARGE = 300                 # lines of a change passed with no finding that is always looked at
RUN_MOST_S = 45 * 60
PCT_USD = 54.0              # dollars at list price a % of the week's use (the Inbox, 2026-12-27: $13 is 0.24 %)
# dollars a million tokens (input, a cache write for 5 minutes, for an hour, a cache read, output), list prices of 2026-12-10;
# they give back the costs of the runs in runs.jsonl
PRICES = {"claude-opus": (4, 5, 8, .2, 20), "claude-fable": (8, 10, 16, .2, 40), "claude-sonnet": (2, 2.5, 4, .1, 10), "claude-haiku": (.1, .125, .2, .01, .5)}
OUTCOMES = ("confirmed", "refuted", "petty", "cannot_tell")
DECISIONS = ("implement", "shadow", "reject", "wait")
USERS = "required.json"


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
                price = PRICES.get(family(m.get("model")))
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
            rec = G.load(r["sha"]) or {}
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
            out.append({"n": int(m[1]), "sha": sha, "at": int(at), "subject": m[2][:240], "kind": kind})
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
    by, wrote = collections.defaultdict(collections.Counter), {}
    for x in lands:
        fam, session = written_by(x["n"], asks)
        wrote[x["n"]] = fam
        by[fam][x["kind"]] += 1
        by[fam]["broke"] += x["n"] in bad
        if session and x["kind"] != "tooling":  # (a session that landed tools alone made no game's cost)
            by[fam].setdefault("sessions", set()).add(session)
    of = {s: f for f, c in by.items() for s in c.get("sessions", ())}
    for _, s, m, c in spent:  # a session that landed: its spend in full, by the model that answered
        if s in of:
            by[family(m)]["author_usd"] += c
    mine = [r for r in rows if r["at"] >= since]
    for r in mine:
        fam = wrote.get(number(r["branch"])) or written_by(number(r["branch"]), asks)[0]
        by[fam]["review_usd"] += r.get("cost_usd") or 0
    out = {"at": now, "hours": hours, "reviews": len(mine), "review_usd": round(sum(r.get("cost_usd") or 0 for r in mine), 2),
           "blocked": sum(r.get("verdict") == "block" for r in mine), "by_model": {}, "by_route": {}, "rounds": {}}
    for f, c in sorted(by.items()):
        n, usd = c["game"], c["author_usd"] + c["review_usd"]
        landed = c["game"] + c["fix"] + c["tooling"]
        out["by_model"][f] = {"game": n, "fix": c["fix"], "tooling": c["tooling"], "author_usd": round(c["author_usd"], 2), "review_usd": round(c["review_usd"], 2),
                              "usd_per_game_landing": round(usd / n, 2) if n else None, "pct_per_game_landing": round(usd / n / PCT_USD, 3) if n else None,
                              "escapes_per_100": round(100 * c["broke"] / landed, 1) if landed else None}
    for name in sorted({(r["route"], bool(r.get("since"))) for r in mine}):
        got = [r for r in mine if (r["route"], bool(r.get("since"))) == name]
        out["by_route"][f"{name[0]}, {'going on' if name[1] else 'whole'}"] = {
            "runs": len(got), "usd": round(sum(r.get("cost_usd") or 0 for r in got), 2), "blocked": sum(r.get("verdict") == "block" for r in got)}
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
    out = [f"The last {c['hours']:.0f} h (at most {CARD_H:.0f}, and none before a stage's author was kept): {c['reviews']} reviews, ${c['review_usd']} (about {c['review_usd'] / PCT_USD:.1f} % of a week's use), "
           f"{c['blocked']} blocked; audits ${c['audit_usd']}.",
           "written by       game  fix  tooling  authors $  reviews $  $ a game landing (% of a week)  broke main per 100"]
    for f, m in c["by_model"].items():
        per = f"{m['usd_per_game_landing']} ({m['pct_per_game_landing']} %)" if m["usd_per_game_landing"] is not None else "none landed"
        out.append(f"{f:15} {m['game']:5} {m['fix']:4} {m['tooling']:8} {m['author_usd']:10.2f} {m['review_usd']:10.2f}  {per:30} {m['escapes_per_100']}")
    out += [f"{r}: {v['runs']} runs, ${v['usd']}, {v['blocked']} blocked" for r, v in c["by_route"].items()]
    most = sorted(c["rounds"].items(), key=lambda kv: -kv[1])[:8]
    out.append(f"rounds a branch: {sum(c['rounds'].values()) / max(1, len(c['rounds'])):.1f}; the most: " + ", ".join(f"{b} {n}" for b, n in most))
    early = c.get("without_gate") or []
    out.append(f"reviews made before a gate had passed (WITHOUT_GATE): {len(early)}" + "".join(f"; {e['branch']}: {e['why'][:160]}" for e in early))
    out.append("blocks: " + (", ".join(f"{k} {v}" for k, v in sorted(c["outcomes"].items())) or "none")
               + (f"; right {c['precision']:.0%} of those judged" if c["precision"] is not None else ""))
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
    return min(max(float(whole[-1].get("budget_usd") or FIRST_USD), LEAST_USD), MOST_PCT * PCT_USD / 7)


def shape(**fields):
    return {"type": "object", "additionalProperties": False, "required": list(fields), "properties": fields}


TEXT = {"type": "string"}
BLIND = shape(summary=TEXT, findings=FINDINGS)
COMPARE = shape(missed=FINDINGS, wrong={"type": "array", "items": shape(finding=TEXT, why=TEXT)}, grade={"type": "string", "enum": ["good", "fair", "poor"]}, why=TEXT)
DAY = shape(
    outcomes={"type": "array", "items": shape(sha=TEXT, outcome={"type": "string", "enum": list(OUTCOMES)}, why=TEXT)},
    decisions={"type": "array", "items": shape(idea={"type": "integer"}, title=TEXT, decision={"type": "string", "enum": list(DECISIONS)},
                                               how=TEXT, numbers=TEXT, users_word={"type": "boolean"})},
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
                    rec = G.load(r["sha"]) or {}
                except G.Unknown:
                    rec = {}
                reviews.append({"sha": r["sha"][:9], "route": r["route"], "model": r["model"], "verdict": r["verdict"], "cost_usd": r.get("cost_usd"),
                                "going_on": bool(r.get("since")), "findings": rec.get("findings", [])})
        later = G.git("log", G.MAIN, "--first-parent", f"--grep=Stage {x['n']}\\b", "--extended-regexp", "--format=%h %s", f"{x['sha']}..{G.MAIN}")
        text = (f"TASK: COMPARE. Its reviews, first to last ({len(reviews)}; none: a trusted model wrote it):\n" + json.dumps(reviews, indent=1, ensure_ascii=False)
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
    """Whether decision D waits for the user: it would change one of the user's own two rules, by the auditor's word or because
    it names their file."""
    return d["decision"] in ("implement", "shadow") and (bool(d["users_word"]) or USERS in f"{d['title']} {d['how']}")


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
    out = [f"REVIEW AUDIT of {day} (Fable, ${usd:.2f}, seed {seed}). {said['summary']}", "", "SCORECARD", card_text(c), "", "DECISIONS (marked in review_efficiency_ideas.md; none is made yet: each is a stage)"]
    out += [("- idea %d" % d["idea"] if d["idea"] else "- its own") + f", {d['title']}: {d['decision'].upper()}. {d['how']} [{d['numbers']}]"
            + (" FOR THE USER, AT ONCE: it would change one of the user's own rules." if held(d) else "") for d in said["decisions"]] or ["- none"]
    out += ["", "STAGES LOOKED AT"]
    for s in looked:
        out.append(f"- {s['stage']} ({s['why_sampled']}, ${s['cost_usd']:.2f}): " + (f"no answer: {s['failed']}" if "failed" in s else
                   f"{s['grade']}; missed {len(s['missed'])}, wrong {len(s['wrong'])}. {s['why']}"))
        out += [f"    missed, {f['severity']}: {f['file']}:{f['line']} {f['text']}" for f in s.get("missed", []) if f["severity"] != "minor"]
    if left:
        out.append(f"- not looked at, the audit's ${most:.2f} being spent: {left} more of the sample")
    out.append(f"\nIts budget: ${most:.2f}; for the next it asks ${said['budget_usd']:.2f} (its own word counts from audit {FIRST + 1} on, ${MOST_PCT * PCT_USD / 7:.2f} at most).")
    return "\n".join(out)


RECORDS = {
    "ideas.md": "the Inbox's suggestions and your earlier decisions on them", "scorecard.jsonl": "each audit's scorecard, the newest last",
    "landings.tsv": "every landing of 14 days: when, stage, kind (game, fix, tooling), who wrote it (model, then session; kept since 2026-12-26 only), hours from the first ask to the land, times asked, reviews, their dollars, what it was",
    "spending.tsv": "dollars at list price by day, session and model, over 72 h (the Inbox, resting sessions and tools' sessions too)",
    "shadow.jsonl": "the shadow (Stage 1642): unreviewed Opus stages read by Opus after they landed, its findings",
    "runs.jsonl": "every review run: route, model, effort, cost, lines read, verdict", "reviews/": "the reviews themselves, a file a commit",
    "notes.jsonl": "notes on reviews by hand", "outcomes.jsonl": "what you said of each block", "audits.jsonl": "your earlier audits whole",
    "efficiency.log": "the hourly monitor: usage, landings, alarms", "efficiency.json": "its state, the usage history in it", "METRIC.md": "the target, as written on 2026-12-23",
    "sessions_plan.py": "how many sessions are kept working, and why", "review_gate_design.md": "the review gate as designed", "verdicts.jsonl": "every request's verdict and why",
    "train.log": "the land trains' log: what failed, what waited"}


def desk(tree, c, rows, asks, spent, now):
    """The records an audit may read, copied into TREE's AUDIT/: what it does there touches nothing."""
    d = os.path.join(tree, "AUDIT")
    os.makedirs(d)
    root, reviews = inbox_root(), G.folder()
    shutil.copytree(reviews, os.path.join(d, "reviews"), ignore=lambda at, names: [n for n in names if os.path.isdir(os.path.join(at, n)) or not n.endswith(".json")])
    for name, at in {**{n: os.path.join(reviews, n) for n in ("scorecard.jsonl", "runs.jsonl", "notes.jsonl", "outcomes.jsonl", "audits.jsonl", "shadow.jsonl")},
                     **{n: os.path.join(root, n) for n in ("efficiency.log", "efficiency.json", "METRIC.md", "sessions_plan.py", "review_gate_design.md", "verdicts.jsonl")},
                     "ideas.md": ideas_path(), "train.log": os.path.join(os.path.dirname(root), "land", "train.log")}.items():
        if os.path.exists(at):
            shutil.copy(at, os.path.join(d, name))
    with open(os.path.join(d, "scorecard.jsonl"), "a", encoding="utf-8") as f:
        f.write(json.dumps(c) + "\n")
    utc = lambda t, form="%m-%d %H:%M": time.strftime(form, time.gmtime(t))
    with open(os.path.join(d, "landings.tsv"), "w", encoding="utf-8") as f:
        for x in landings(now - 14 * 86400):
            mine = [e for e in asks if e.get("stage") == x["n"] and e.get("kind", "signoff") == "signoff"]
            first = min((h["at"] for e in mine for h in [e, *e.get("history", [])] if h.get("at")), default=None)
            again = sum(len([h for h in e.get("history", []) if h.get("verdict") == "asked again"]) + 1 for e in mine)
            got = [r for r in rows if number(r["branch"]) == x["n"]]
            f.write("\t".join(map(str, (utc(x["at"]), x["n"], x["kind"], written_by(x["n"], asks)[0], title(written_by(x["n"], asks)[1] or "") or "not known", round((x["at"] - first) / 3600, 1) if first else "", again,
                                        len(got), round(sum(r.get("cost_usd") or 0 for r in got), 2), x["subject"]))) + "\n")
    names = {s: title(s) for s in {s for _, s, _, _ in spent}}
    sums = collections.Counter()
    for at, session, model, usd in spent:
        sums[utc(at, "%m-%d"), names[session], model] += usd
    with open(os.path.join(d, "spending.tsv"), "w", encoding="utf-8") as f:
        f.writelines(f"{day}\t{who}\t{model}\t{usd:.2f}\n" for (day, who, model), usd in sorted(sums.items()))
    with open(os.path.join(d, "README.md"), "w", encoding="utf-8") as f:
        f.writelines(f"- {n}: {what}{'' if os.path.exists(os.path.join(d, n)) else ' (none yet)'}\n" for n, what in RECORDS.items())


def decide_message(c, done, looked, ideas, note="", most=DECIDE_USD, shadow=""):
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
            + "\n\nYour note from the last audit: " + (note or "none, this is the first."))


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
    rows, asks = runs(), requests()
    spent = answers(now - CARD_H * 3600) if spent is None else spent
    done = blocks(rows, asks, spent)
    c = card(now, rows=rows, asks=asks, spent=spent, done=done)
    import review_shadow
    done, shadow = done + review_shadow.blocks(), review_shadow.line()
    last = next((a["said"] for a in reversed(before) if a.get("said")), {})
    wanted = [x for x in landings(now - 14 * 86400) if x["n"] in last.get("look_at", []) and x["at"] < now - SAMPLE_H * 3600]
    order = sample(wanted + landings(now - SAMPLE_H * 3600), rows, asks, seed, {s for a in before for s in a.get("stages", [])}, last.get("look_at", []))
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
        desk(tree, c, rows, asks, spent, now)
        left = max(DECIDE_USD, most - usd)
        said, _, cost = ask_one(system, decide_message(c, done, looked, ideas, last.get("note", ""), left, shadow), DAY, tree, left)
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
        put = lambda words: inbox.ask(words, question="Which of these do you order built? What is marked FOR THE USER goes to them at once.", kind="question", cwd=G.REPO)
    words = told(day, said, looked, c, usd, seed, len(order), most) + f"\nWhere {shadow}."
    n = put(words)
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
        return run("--if-due" in argv)
    if argv[:1] == ["card"]:
        print(card_text(card(hours=float(argv[argv.index("--hours") + 1]) if "--hours" in argv else CARD_H)))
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
