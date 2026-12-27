#!/usr/bin/env python3
"""The review gate's step 2 (Stage 1632, docs/TDD_1632_REVIEW_AUDIT.md): what the reviews cost and what they were worth.

  review_audit.py run [--if-due]   # make review-audit: the day's audit by Fable, its request put in the inbox (some minutes)
  review_audit.py card [--hours N] # make review-card: the scorecard alone, no model asked
  review_audit.py blocks           # every block, what became of it
  review_audit.py --self-test

The user, 2026-12-26: "randomly sample some of the reviews each day, and inspect them with ... Fable, whose goal will be to
improve the review process"; 2026-12-27, of the Inbox's ideas (inbox/review_efficiency_ideas.md): "make sure that the daily
Fable efficiency review knows about it. Fable will decide which should be implemented and how to maximize the efficiency."

An audit changes no rule by itself. It writes down, marks its decisions in the ideas' file and asks the Inbox; a change is a
stage of its own. One that lessens what a cheaper model's stage must pass goes to the user first.
"""
import collections
import glob
import json
import os
import random
import re
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import review_gate as G  # noqa: E402

MODEL, EFFORT = "claude-fable-5-2", "high"
PROMPT = "audit_v1.md"      # in tools/review, read from main as the reviewer's is
DAY_USD = 7.5               # an audit in all: about 1 % of a week's use over seven days ($54 a % on 2026-12-27)
DECIDE_USD = 3.0            # of it, kept for the day's decisions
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
TOOLING = re.compile(r"tooling only|tools only|no behaviour|tooling:|\(tooling", re.I)  # (the inbox's efficiency.py's)
FIX = re.compile(r"fix|mend|repair|restor|put back|fail|regression|broke|\bbug|wrong|finding C-|ledger [A-Z]-|leak|known failure|\bred\b", re.I)  # (its sessions_plan.py's)
OUTCOMES = ("confirmed", "refuted", "petty", "cannot_tell")
DECISIONS = ("implement", "shadow", "reject", "wait")
USERS = ("tools/review/required.json", "tools/review/routing.json")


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


# ---- what became of each block (idea 7)

def files_changed(a, b, files):
    """Of FILES those that differ between the commits A and B; None where a commit is gone."""
    try:
        return [f for f in G.git("diff", "--name-only", "--no-renames", a, b).splitlines() if f in files]
    except (G.Unknown, OSError):
        return None


def blocks(rows=None, asks=None, spent=()):
    """Every review that blocked: what it found, what was done to those files by the branch's next review, what that took, and
    what the audit said of it. The author's dollars are all its session spent meanwhile, on other work too: the most it can be."""
    rows, asks = runs() if rows is None else rows, requests() if asks is None else asks
    said = {o["sha"]: o for o in lines(os.path.join(G.folder(), "outcomes.jsonl"))}
    out = []
    for i, r in enumerate(rows):
        if r.get("verdict") != "block":
            continue
        after = [x for x in rows[i + 1:] if x["branch"] == r["branch"] and x.get("verdict")]
        nxt = next((x for x in after if x["sha"] != r["sha"]), None)
        until = next((k for k, x in enumerate(after) if x["verdict"] == "pass"), None)
        try:
            found = (G.load(r["sha"]) or {}).get("findings", [])
        except G.Unknown:
            found = []
        gravest = [f for f in found if f["severity"] == "blocker"]
        entry = next((e for e in reversed(asks) if e.get("branch") == r["branch"]), {})
        session = (entry.get("author") or {}).get("session")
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
        if r["sha"] in said:
            b["outcome"], b["why"] = said[r["sha"]]["outcome"], said[r["sha"]]["why"]
        out.append(b)
    return out


# ---- the scorecard

def landings(since):
    """[{n, sha, at, subject, kind}] of main's landings from SINCE on, the newest first; kind: game, fix or tooling."""
    out, seen = [], set()
    for row in G.git("log", G.MAIN, "--first-parent", "--merges", f"--since=@{int(since)}", "--format=%H%x1f%ct%x1f%s").splitlines():
        sha, at, subject = row.split("\x1f")
        m = re.match(r"Merge Stage (\d+)[a-z]?\b:?\s*(.*)", subject)
        if m and int(m[1]) not in seen:
            seen.add(int(m[1]))
            kind = "tooling" if TOOLING.search(subject) else "fix" if FIX.search(m[2]) else "game"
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
    for r in mine:
        out["rounds"][r["branch"]] = out["rounds"].get(r["branch"], 0) + 1
    told = collections.Counter(b.get("outcome", "not judged") for b in (blocks(rows, asks, spent) if done is None else done) if b["at"] >= since)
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
    out.append("blocks: " + (", ".join(f"{k} {v}" for k, v in sorted(c["outcomes"].items())) or "none")
               + (f"; right {c['precision']:.0%} of those judged" if c["precision"] is not None else ""))
    return "\n".join(out)


# ---- the sample

def sample(lands, rows, asks, seed, done=()):
    """[(landing, why)] in the order they are looked at, by SEED: those that must be, then by turns a reviewed one that passed,
    one that was blocked on its way, and one a trusted model wrote with no review, to compare with. DONE: audited before."""
    rng = random.Random(seed)
    bad = broke(asks, 0)
    lands = [x for x in lands if x["n"] not in done]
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
    return must + turns


# ---- the auditor

FINDINGS = {"type": "array", "items": {"type": "object", "additionalProperties": False, "required": ["severity", "file", "line", "text"], "properties": {
    "severity": {"type": "string", "enum": list(G.SEVERITIES)}, "file": {"type": "string"}, "line": {"type": "integer"}, "text": {"type": "string"}}}}


def shape(**fields):
    return {"type": "object", "additionalProperties": False, "required": list(fields), "properties": fields}


TEXT, FLAG = {"type": "string"}, {"type": "boolean"}
BLIND = shape(summary=TEXT, findings=FINDINGS)
COMPARE = shape(missed=FINDINGS, wrong={"type": "array", "items": shape(finding=TEXT, why=TEXT)}, grade={"type": "string", "enum": ["good", "fair", "poor"]}, why=TEXT)
DAY = shape(
    outcomes={"type": "array", "items": shape(sha=TEXT, outcome={"type": "string", "enum": list(OUTCOMES)}, why=TEXT)},
    ideas={"type": "array", "items": shape(n={"type": "integer"}, decision={"type": "string", "enum": list(DECISIONS)}, how=TEXT, numbers=TEXT, lessens=FLAG)},
    new_ideas={"type": "array", "items": shape(title=TEXT, decision={"type": "string", "enum": list(DECISIONS)}, how=TEXT, numbers=TEXT, lessens=FLAG)},
    edits={"type": "array", "items": shape(file=TEXT, change=TEXT, why=TEXT, lessens=FLAG)}, summary=TEXT)


def ask_model(system, text, schema, cwd, most, resume=None):
    """The auditor's answer to TEXT: (its fields, its session, dollars); G.Unknown where it gives none (its dollars in .usd)."""
    argv = G.command({"model": MODEL, "effort": EFFORT, "most_usd": round(most, 2)}, system)
    argv[argv.index("--json-schema") + 1] = json.dumps(schema)
    argv += ["--resume", resume] if resume else []
    r = subprocess.run(argv, cwd=cwd, input=text, capture_output=True, text=True, env=G.clean_env(), timeout=RUN_MOST_S)
    try:
        got = json.loads(r.stdout)
    except ValueError:
        got = {"subtype": f"ended {r.returncode}: {(r.stderr or r.stdout).strip()[-200:]}"}
    usd = got.get("total_cost_usd") or 0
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
    cost = 0.0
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
        said, _, usd = ask_one(system, text, COMPARE, tree, SAMPLE_USD * 0.4, resume=session)
        cost += usd
        return {"stage": x["n"], "sha": x["sha"], "why_sampled": why, "reviews": len(reviews), "blind": blind, **said, "cost_usd": round(cost, 4)}
    except G.Unknown as e:
        return {"stage": x["n"], "sha": x["sha"], "why_sampled": why, "failed": str(e), "cost_usd": round(cost + getattr(e, "usd", 0), 4)}
    finally:
        subprocess.run(["git", "worktree", "remove", "--force", tree], cwd=G.REPO, capture_output=True)
        shutil.rmtree(tree, ignore_errors=True)


def ideas_path():
    return os.path.join(inbox_root(), "review_efficiency_ideas.md")


def held(row):
    """Whether a decision waits for the user: it lessens what a cheaper model's stage must pass, by the auditor's word, or it
    changes who is reviewed or by whom."""
    words = " ".join(str(row.get(k) or "") for k in ("file", "how", "change", "title"))
    return bool(row.get("lessens")) or any(os.path.basename(u) in words for u in USERS)


def marked(text, day, ideas, new_ideas):
    """TEXT, the ideas' file, with each decision written under its idea, and the new ones at the list's end. A decision on an
    idea the file does not hold is left out here (the request says it)."""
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
    put = {ends[d["n"]]: line(d) for d in ideas if d["n"] in ends}
    last = max(heads)
    more = "".join(f"{last + 1 + k}. **{d['title'].rstrip('.')}.** (Fable's own, {day}.)\n{line(d)}" for k, d in enumerate(new_ideas))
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


def told(day, said, looked, c, usd, seed, left):
    """The request's words."""
    out = [f"REVIEW AUDIT of {day} (Fable, ${usd:.2f}, seed {seed}). {said['summary']}", "", "SCORECARD", card_text(c), "", "DECISIONS ON THE IDEAS (marked in review_efficiency_ideas.md)"]
    row = lambda name, d: f"- {name}: {d['decision'].upper()}. {d['how']} [{d['numbers']}]" + (" WAITS FOR THE USER: it lessens what a cheaper model's stage must pass, or changes who reviews." if held(d) and d["decision"] in ("implement", "shadow") else "")
    out += [row(f"idea {d['n']}", d) for d in said["ideas"]] + [row(f"new: {d['title']}", d) for d in said["new_ideas"]] or ["- none changed"]
    out += ["", "EDITS PROPOSED (none is made yet: each is a stage)"] + ([f"- {e['file']}: {e['change']} Why: {e['why']}" + (" WAITS FOR THE USER." if held(e) else "") for e in said["edits"]] or ["- none"])
    out += ["", "STAGES LOOKED AT"]
    for s in looked:
        out.append(f"- {s['stage']} ({s['why_sampled']}, ${s['cost_usd']:.2f}): " + (f"no answer: {s['failed']}" if "failed" in s else
                   f"{s['grade']}; missed {len(s['missed'])}, wrong {len(s['wrong'])}. {s['why']}"))
        out += [f"    missed, {f['severity']}: {f['file']}:{f['line']} {f['text']}" for f in s.get("missed", []) if f["severity"] != "minor"]
    if left:
        out.append(f"- not looked at, the audit's ${DAY_USD} being spent: {left} more of the sample")
    return "\n".join(out)


def decide_message(c, done, looked, ideas):
    fresh = [b for b in done if "outcome" not in b]
    return ("TASK: DAY.\n\n<scorecard>\n" + card_text(c) + "\n</scorecard>\n\nBlocks not judged yet; give an outcome for every one, by its sha:\n<blocks>\n"
            + json.dumps(fresh, indent=1, ensure_ascii=False) + "\n</blocks>\n\nBlocks judged on earlier days: "
            + json.dumps([{k: b.get(k) for k in ("sha", "branch", "route", "cost_usd", "rounds_to_pass", "reviews_to_pass_usd", "outcome")} for b in done if "outcome" in b])
            + "\n\nThe stages you looked at today:\n<looked>\n" + json.dumps(looked, indent=1, ensure_ascii=False)
            + "\n</looked>\n\nThe ideas, with what was decided before:\n<ideas>\n" + ideas + "\n</ideas>")


def run(if_due=False, ask_one=ask_model, put=None, now=None, spent=None):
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
    order = sample(landings(now - SAMPLE_H * 3600), rows, asks, seed, {s for a in before for s in a.get("stages", [])})
    looked, usd = [], 0.0
    while order and usd + SAMPLE_USD * 0.8 <= DAY_USD - DECIDE_USD:
        x, why = order.pop(0)
        print(f"review-audit: Stage {x['n']} ({why})", flush=True)
        looked.append(looked_at(x, why, system, rows, ask_one))
        usd += looked[-1]["cost_usd"]
    row = {"at": now, "day": day, "seed": seed, "model": MODEL, "effort": EFFORT, "prompt": PROMPT, "stages": [s["stage"] for s in looked if "failed" not in s], "looked": looked}
    with tempfile.TemporaryDirectory() as d:
        try:
            said, _, cost = ask_one(system, decide_message(c, done, looked, ideas), DAY, d, max(DECIDE_USD, DAY_USD - usd))
        except G.Unknown as e:
            keep("audits.jsonl", {**row, "cost_usd": round(usd + getattr(e, "usd", 0), 4), "asked": None, "failed": str(e)})
            print(f"!! review-audit: {e}: nothing decided", file=sys.stderr)
            return 2
    usd += cost
    fresh = {b["sha"]: b for b in done if "outcome" not in b}
    for o in {o["sha"]: o for o in said["outcomes"] if o["sha"] in fresh}.values():
        keep("outcomes.jsonl", {"at": now, "sha": o["sha"], "branch": fresh[o["sha"]]["branch"], "outcome": o["outcome"], "why": o["why"], "by": MODEL})
    c = card(now, rows=rows, asks=asks, spent=spent)
    keep("scorecard.jsonl", c)
    try:  # read again: the inbox writes in it too
        text = marked(open(ideas_path(), encoding="utf-8").read(), day, said["ideas"], said["new_ideas"])
        with open(ideas_path() + ".new", "w", encoding="utf-8") as f:
            f.write(text)
        os.replace(ideas_path() + ".new", ideas_path())
    except OSError as e:
        print(f"!! review-audit: the ideas' file is not marked: {e}", file=sys.stderr)
    if put is None:
        import inbox
        put = lambda words: inbox.ask(words, question="Which of these do you order built? What is marked WAITS FOR THE USER is the user's to say.", kind="question", cwd=G.REPO)
    words = told(day, said, looked, c, usd, seed, len(order))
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
