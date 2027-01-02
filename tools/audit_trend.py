#!/usr/bin/env python3
"""(Stage 1711, docs/TDD_1711_THE_TREND.md) The efficiency's trend for the daily audit (tools/review_audit.py, its one reader):
landings a per cent of the week's usage by day and over a rolling day, the week's forecast as it stood, where a day's dollars
went, and the strategies begun, each with a figure before and since.

The user, 2026-12-28: "The goal of the audit is to try and explain these kinds of trend, suggest strategies to deal with them,
and then track the effects of the strategies on the efficiency over time."

  review_audit.py strategy 'WHAT' [--began '2026-12-26 18:44'] [--figure NAME] [--by WHO]   # make strategy: one begun (UTC)
  review_audit.py strategy 'WHAT' --ended ['2026-12-29 10:00']                              # the same words: no more in force
  review_audit.py trend                                                                     # make trend: the tables alone

What it reads: the hourly monitor's readings (inbox/efficiency.json keeps its last 200, so each audit copies the new ones to
reviews/usage.jsonl), main's landings by kind, the review runs, the sign-off requests, the sessions' spending.
"""
import bisect
import collections
import json
import os
import statistics
import time

DAY, WEEK = 86400, 7 * 86400
RESET = 1798851600           # Sat 2027-01-02 01:00 UTC: a weekly reset (tools/efficiency.py); the others are weeks from it
STEP_S = 4 * 3600            # between the rolling day's rows
LEAST_PCT = 2.0              # usage under which no landings a per cent are told: readings are whole per cents
LONGEST_S, SHORTEST_S = 3 * DAY, DAY  # a strategy's figure before it: as long as it has run, within these
TOGETHER_S = DAY             # strategies begun this close cannot be told apart by a curve
HOUSE = {"Judge": "Judge", "Inbox": "Judge", "Front": "Front", "Watch": "Watch"}  # the desk: a session's name's first word, and whose dollars they are (the Judge was the Inbox until 2026-12-27)
MAIN = "non-fix game landings per 1 % of usage"
FIGURES = (MAIN, "all landings per 1 % of usage", "non-fix game landings a day", "usage % a day", "fixes a non-fix game landing",
           "dollars of reviews a landing", "hours from the first ask to the land", "asks a landing")
OF_CARD = {"game landings a day": "non-fix game landings a day", "dollars of reviews a landing": "dollars of reviews a landing"}  # a decision's figure, as here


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


def append(path, rows):
    with open(path, "a", encoding="utf-8") as f:
        f.writelines(json.dumps(r, ensure_ascii=False) + "\n" for r in rows)


def readings(root, reviews):
    """[(when, % of the week used)], [(when, the week's landings forecast, the game's of them, fixes too)]: all kept, the new
    ones of the monitor's state added to the copy first."""
    path = os.path.join(reviews, "usage.jsonl")
    kept = {(r["what"], r["at"]): r for r in lines(path)}
    try:
        with open(os.path.join(root, "efficiency.json"), encoding="utf-8") as f:
            state = json.load(f)
    except (OSError, ValueError):
        state = {}
    now = [{"what": "usage", "at": t, "pct": u} for t, u in state.get("usage", [])]
    now += [{"what": "week", "at": t, "all": a, "game": g} for t, a, g in state.get("week_hist", [])]
    fresh = [r for r in now if (r["what"], r["at"]) not in kept]
    if fresh:
        append(path, fresh)
    rows = sorted([*kept.values(), *fresh], key=lambda r: r["at"])
    return [(r["at"], r["pct"]) for r in rows if r["what"] == "usage"], [(r["at"], r["all"], r["game"]) for r in rows if r["what"] == "week"]


class Curve:
    """The usage from the first reading on, a reset's fall taken as a start from nothing."""

    def __init__(self, usage):
        self.t, self.sum, was, total = [], [], None, 0
        for t, u in usage:
            total += 0 if was is None else u - was if u >= was else u
            was = u
            self.t.append(t)
            self.sum.append(total)

    def between(self, a, b):
        """The per cents used from A to B; None where the readings do not reach."""
        if not self.t or a < self.t[0] or b > self.t[-1] + 2 * 3600:
            return None
        return self.at(b) - self.at(a)

    def at(self, t):
        i = bisect.bisect_left(self.t, t)
        if i in (0, len(self.t)):
            return self.sum[min(i, len(self.t) - 1)]
        return self.sum[i - 1] + (self.sum[i] - self.sum[i - 1]) * (t - self.t[i - 1]) / (self.t[i] - self.t[i - 1])


def asked(n, asks):
    """(when stage N's sign-off was first asked or None, how often it was)."""
    mine = [e for e in asks if e.get("stage") == n and e.get("kind", "signoff") == "signoff"]
    first = min((h["at"] for e in mine for h in [e, *e.get("history", [])] if h.get("at")), default=None)
    return first, sum(len([h for h in e.get("history", []) if h.get("verdict") == "asked again"]) + 1 for e in mine)


def figures(a, b, curve, lands, runs, asks):
    """FIGURES over A to B, and the landings of each kind; None where the records do not say."""
    got = [x for x in lands if a <= x["at"] < b]
    n = collections.Counter(x["kind"] for x in got)
    pct, days = curve.between(a, b), (b - a) / DAY
    per = lambda k: k / pct if pct is not None and pct >= LEAST_PCT else None
    waits = [(x["at"] - first) / 3600 for x in got for first, _ in [asked(x["n"], asks)] if first]
    times = [k for x in got for _, k in [asked(x["n"], asks)] if k]
    usd = sum(r.get("cost_usd") or 0 for r in runs if a <= r["at"] < b)
    values = (per(n["game"]), per(len(got)), n["game"] / days, None if pct is None else pct / days, n["fix"] / n["game"] if n["game"] else None,
              usd / len(got) if got and usd else None, statistics.median(waits) if waits else None, statistics.mean(times) if times else None)
    return {**dict(zip(FIGURES, values)), "game": n["game"], "fix": n["fix"], "tooling": n["tooling"], "pct": pct}


def forecast(t, usage, lands):
    """The week's non-fix game landings as they were to be expected at T, by the monitor's own rule: the lower of the last 6 h's rate
    kept to the reset and the usage left at the week's landings a per cent."""
    end = RESET + -(-(t - RESET) // WEEK) * WEEK
    used = next((u for at, u in reversed(usage) if end - WEEK <= at <= t), None)
    if not used or used < LEAST_PCT:
        return None
    count = lambda a: sum(x["kind"] == "game" and a <= x["at"] < t for x in lands)
    so_far = count(end - WEEK)
    return round(min(so_far + count(t - 6 * 3600) / 6 * (end - t) / 3600, so_far / used * 100))


def split(day, spent, lands, asks, runs, title):
    """Where the dollars at list price of the UTC day that began at DAY went."""
    mine = [s for s in spent if day <= s[0] < day + DAY]
    names = {s: title(s) for s in {s[1] for s in mine}}
    landed = {(e.get("author") or {}).get("session") for x in lands if day <= x["at"] < day + DAY for e in asks if e.get("stage") == x["n"]}
    known = min((e["at"] for e in asks if (e.get("author") or {}).get("session") and e.get("at")), default=day + DAY)  # (who wrote a stage: kept since 2026-12-26)
    house = lambda s: names[s].split(" ")[0] in HOUSE
    usd = lambda test: round(sum(c for _, s, _, c in mine if test(s)), 2)
    return {"day": day, "house_usd": usd(house), "house": {n: usd(lambda s: HOUSE.get(names[s].split(" ")[0]) == n) for n in dict.fromkeys(HOUSE.values())}, "writing_usd": usd(lambda s: not house(s)), "idle_usd": usd(lambda s: not house(s) and s not in landed) if known <= day else None,
            "reviews_usd": round(sum(r.get("cost_usd") or 0 for r in runs if day <= r["at"] < day + DAY), 2)}


def splits(reviews, since, now, spent, lands, asks, runs, title):
    """{day: split}: kept in reviews/trend_days.jsonl, for the sessions' records are read three days back only; the whole days
    from SINCE on that are not there yet are added."""
    path = os.path.join(reviews, "trend_days.jsonl")
    kept = {r["day"]: r for r in lines(path)}
    day = -(-int(since) // DAY) * DAY
    fresh = [split(d, spent, lands, asks, runs, title) for d in range(day, int(now) - DAY + 1, DAY) if d not in kept]
    if fresh:
        append(path, fresh)
    return {**kept, **{r["day"]: r for r in fresh}}


def strategies(reviews, begun=()):
    """Every strategy, the oldest first: those the audits' landed stages are (BEGUN) and those told by hand, an end by the same words."""
    out = {}
    for r in [*begun, *lines(os.path.join(reviews, "strategies.jsonl"))]:
        if "ended" in r:
            if r["what"] in out:
                out[r["what"]]["ended"] = r["ended"]
        else:
            out[r["what"]] = dict(r)
    return sorted(out.values(), key=lambda r: r["at"])


def effect(s, every, now, *records):
    """The strategy S with its figure and the main one before it and since, and those of EVERY begun with it."""
    end = min(s.get("ended") or now, now)
    long = min(max(end - s["at"], SHORTEST_S), LONGEST_S)
    before, since = figures(s["at"] - long, s["at"], *records), figures(s["at"], end, *records) if end > s["at"] else {}
    return {**s, "before": before.get(s["figure"]), "since": since.get(s["figure"]), "main_before": before[MAIN], "main_since": since.get(MAIN), "hours": (end - s["at"]) / 3600,
            "hours_before": long / 3600, "game": (before["game"], since.get("game", 0)), "with": [o["what"] for o in every if o is not s and abs(o["at"] - s["at"]) <= TOGETHER_S]}


def utc(t):
    return time.strftime("%m-%d %H:%M", time.gmtime(t))


def told(x, places=2):
    return "" if x is None else f"{x:.{places}f}"


def trend_table(now, usage, lands, runs, asks, week, days, mended):
    """trend.tsv: by UTC day, then over the 24 h before each STEP_S."""
    curve = Curve(usage)
    if not usage:
        return ""
    out = ["BY UTC DAY (a day's first and last may be cut; usage is read in whole per cents: a figure of few of them is rough)",
           "\t".join(("from", "hours", "usage %", "non-fix game", "of them mended by a later fix", "of them words alone (Stage 1938)", "non-fix game by the rule until 2027-01-02", "fix", "tooling", "non-fix game per 1 %", "all per 1 %", "hours first ask to land (median)", "asks a landing",
                      "sessions $", "of them in sessions that landed nothing that day $", "reviews $", *(f"{n} $" for n in dict.fromkeys(HOUSE.values())), "the three $",
                      "a non-fix game landing: sessions $", "reviews $", "the three $", "all $ in 1 % of usage"))]
    a = usage[0][0]
    while a < now:
        b = min((a // DAY + 1) * DAY, now)
        f, s = figures(a, b, curve, lands, runs, asks), days.get(a, {})  # (a day cut short has no dollars of its own)
        usd = sum(r.get("cost_usd") or 0 for r in runs if a <= r["at"] < b)
        out.append("\t".join((utc(a), told((b - a) / 3600, 1), told(f["pct"], 1), str(f["game"]), str(sum(x["n"] in mended for x in lands if a <= x["at"] < b and x["kind"] == "game")), str(sum(bool(x.get("words")) for x in lands if a <= x["at"] < b)), str(sum(x.get("kind_before", x["kind"]) == "game" for x in lands if a <= x["at"] < b)), str(f["fix"]), str(f["tooling"]), told(f[FIGURES[0]]), told(f[FIGURES[1]]),
                              told(f[FIGURES[6]], 1), told(f[FIGURES[7]], 1), *(told(s.get(k), 0) for k in ("writing_usd", "idle_usd")), told(usd, 0), *(told(s.get("house", {}).get(n), 0) for n in dict.fromkeys(HOUSE.values())), told(s.get("house_usd"), 0),
                              *(told(x / f["game"], 1) if s and f["game"] else "" for x in (s.get("writing_usd", 0), usd, s.get("house_usd", 0))),
                              told((s["writing_usd"] + usd + s["house_usd"]) / f["pct"], 1) if s and f["pct"] and f["pct"] >= LEAST_PCT else "")))
        a = b
    out += ["(landings per 1 % = the dollars in 1 % of usage / the dollars a landing takes, all of them: a fall is the one, the other or both)",
            "(what the three spend is much the same each day: a landing's share of it rises when fewer land, whatever the cause. A landing of the last days has had less time to be mended)"]
    out += ["", "OVER THE 24 h BEFORE EACH TIME, and the week's landings expected then (the monitor's rule; its own count of the game's has the fixes in it)",
            "\t".join(("at", "non-fix game per 1 %", "game with fixes per 1 %", "all per 1 %", "non-fix game expected in the week", "the monitor's: all", "the monitor's: game with fixes"))]
    for k in range(int((now - usage[0][0] - DAY) // STEP_S), -1, -1):
        t = now - k * STEP_S
        f = figures(t - DAY, t, curve, lands, runs, asks)
        near = next(((a, g) for at, a, g in reversed(week) if at <= t and t - at < STEP_S), ("", ""))
        both = (f["game"] + f["fix"]) / f["pct"] if f["pct"] and f["pct"] >= LEAST_PCT else None
        out.append("\t".join(map(str, (utc(t), told(f[MAIN]), told(both), told(f[FIGURES[1]]), forecast(t, usage, lands) or "", *near))))
    return "\n".join(out) + "\n"


def strategies_table(found):
    if not found:
        return ""
    head = ("began (UTC)", "what", "by", "in force", "its figure", "before", "since", f"{MAIN}: before", "since", "hours before, since", "non-fix game landings before, since", "begun within a day of it")
    rows = [(utc(s["at"]), s["what"], s["by"], f"until {utc(s['ended'])}" if s.get("ended") else "yes", s["figure"], told(s["before"]), told(s["since"]), told(s["main_before"]), told(s["main_since"]),
             f"{s['hours_before']:.0f}, {s['hours']:.0f}", f"{s['game'][0]}, {s['game'][1]}", "; ".join(w[:40] for w in s["with"]) or "none") for s in found]
    return "\n".join("\t".join(r) for r in [head, *rows]) + "\n"


def tables(root, reviews, now, since, lands, runs, asks, spent, title, begun=(), mended=()):
    """{trend.tsv, strategies.tsv}: their text; "" for one there is nothing for. LANDS: three weeks' at the least; SPENT from SINCE; MENDED: the stages a later fix names."""
    usage, week = readings(root, reviews)
    days = splits(reviews, since, now, spent, lands, asks, runs, title)
    every = strategies(reviews, begun)
    return {"trend.tsv": trend_table(now, usage, lands, runs, asks, week, days, set(mended)),
            "strategies.tsv": strategies_table([effect(s, every, now, Curve(usage), lands, runs, asks) for s in every])}


def when(text):
    return int(time.mktime(time.strptime(text, "%Y-%m-%d %H:%M")) - time.timezone)


def note(reviews, argv, now=None):
    """The command: WHAT with its options, kept. What was said, as a line."""
    import argparse
    p = argparse.ArgumentParser(prog="review_audit.py strategy")
    p.add_argument("what")
    p.add_argument("--began", type=when)
    p.add_argument("--ended", type=when, nargs="?", const=0)
    p.add_argument("--figure", choices=FIGURES, default=MAIN)
    p.add_argument("--by", default="the Judge")
    a = p.parse_args(argv)
    now, what = int(now or time.time()), " ".join(a.what.split())
    if a.ended is not None:
        if what not in {r["what"] for r in lines(os.path.join(reviews, "strategies.jsonl"))}:
            p.error("no strategy was begun by these words (one of an audit's stage ends with the stage that takes it back)")
        row = {"what": what, "ended": a.ended or now}
    else:
        row = {"at": a.began or now, "what": what, "by": a.by, "figure": a.figure}
    os.makedirs(reviews, exist_ok=True)
    append(os.path.join(reviews, "strategies.jsonl"), [row])
    return f"strategy {'ended' if 'ended' in row else 'begun'} {utc(row.get('ended') or row['at'])} UTC: {what}"
