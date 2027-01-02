#!/usr/bin/env python3
"""(Stage 1726, docs/TDD_1726_THE_METER.md) What 1 % of the week's usage costs, by the family of models that answers.

A list dollar of one family does not move the week's meter as another's does, so a per cent is made of each family's dollars by its
own weight. The weights are fitted, once a week, to the whole-per-cent readings the hourly monitor keeps.

(Stage 1866) From SPLIT on a dollar takes twice the per cent it took before, so no fit runs across it: readings before and after are fitted
apart, and until those after it are enough the weights from before count twice, which `said` tells.

  meter.py               the weights in use, their intervals, how old they are
  meter.py --fit         fitted now from the readings and the sessions' records; kept where it can be trusted
  meter.py --rate        the usage an hour over the last 24 h: the meter's own, and by the weights
  meter.py --self-test
"""
import collections
import glob
import itertools
import json
import math
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit_trend as T  # noqa: E402

SPLIT = 1799020800        # 2027-01-04 00:00Z (the user, 2027-01-01; inbox/PLAN_DOUBLE.md)
TIMES = 2.0               # what a dollar's per cent is after it, of what it was before

FAMILIES = ("opus", "sonnet", "fable")
# % of the week a list dollar takes: (the fit, its 95 % interval) on 103 readings, 2026-12-23 to 12-29 (inbox/meter_2026-12-29.md)
FIRST = {"at": 1798515300, "readings": 103, "blocks": 10, "rms": 0.30, "held_out": 0.47,
         "per_usd": {"opus": [0.01655, 0.01618, 0.01692], "sonnet": [0.02614, 0.02284, 0.02944], "fable": [0.04239, 0.03769, 0.04708]}}
REFIT_S = 7 * 86400
TRY_S = 86400            # after SPLIT, until a fit of its own stands: tried once a day
SPAN_S = 14 * 86400      # the readings a fit is made of
BLOCK_S = 12 * 3600      # what is left out at a time, for the intervals and the held-out miss
# a fit is kept where it has this much to stand on; else the one before stays
READINGS, BLOCKS, HELD_OUT, WIDEST = 60, 6, 1.0, 3.0
T95 = {5: 2.57, 6: 2.45, 7: 2.36, 8: 2.31, 9: 2.26}
NOT_SETTLED = "the sum holds for the mix of work it was fitted on"


def path(folder):
    return os.path.join(folder, "meter.json")


def after(w):
    """Whether the weights W are those of SPLIT and on."""
    return w.get("after", w["at"] >= SPLIT)


def scaled(w, later):
    """W as the weights on SPLIT's other side: LATER, or before it."""
    if after(w) == later:
        return w
    return {**w, "after": later, "per_usd": {k: [x * (TIMES if later else 1 / TIMES) for x in v] for k, v in w["per_usd"].items()}}


def weights(folder=None, now=None):
    """The weights in use now: the kept fit's, or this file's first; those fitted before SPLIT count twice from it on."""
    return scaled(kept_fit(folder), (now or time.time()) >= SPLIT)


def kept_fit(folder=None):
    try:
        with open(path(folder or _folder()), encoding="utf-8") as f:
            got = json.load(f)
        if all(got["per_usd"][k][0] > 0 for k in FAMILIES):
            return got
    except (OSError, ValueError, KeyError, TypeError, IndexError):
        pass
    return FIRST


def _folder():
    import review_gate
    return review_gate.folder()


def of(name):
    """A model's or a family's name -> the family whose weight it takes; Haiku's few dollars go with Sonnet's."""
    return next((k for k in FAMILIES if k in (name or "")), "sonnet" if "haiku" in (name or "") else "opus")


def pct(usd, w=None, at=None):
    """The per cent of a week that USD, {model or family: list dollars}, takes; spent AT, on that side of SPLIT."""
    w = w or weights()
    per = (w if at is None else scaled(w, at >= SPLIT))["per_usd"]
    return sum(x * per[of(k)][0] for k, x in usd.items())


def said(w=None, now=None):
    w = w or weights(now=now)
    owed = " (fitted before 2027-01-04 00:00Z and counted twice since: too few readings after it yet for a fit of their own)" if after(w) and w["at"] < SPLIT else ""
    each = ", ".join(f"{k.capitalize()} ${1 / a:.0f} ({1 / hi:.0f} to {1 / lo:.0f})" if lo > 0 else f"{k.capitalize()} ${1 / a:.0f} (from {1 / hi:.0f})"
                     for k, (a, lo, hi) in w["per_usd"].items())
    return (f"list dollars in 1 % of a week, 95 % intervals: {each}{owed}; fitted {((now or time.time()) - w['at']) / 86400:.0f} days ago on {w['readings']} readings, "
            f"{w['held_out']:.2f} % missed on hours left out; {NOT_SETTLED}")


# ---- the fit

def price(model, prices):
    """A model's own price where PRICES has its very name (claude-opus-5), else its family's (claude-opus); None for a model of no family there."""
    name = re.sub(r"(-\d{8})?(\[\w+\])?$", "", model or "")
    return prices.get(name) or next((p for k, p in prices.items() if not k[-1:].isdigit() and name.startswith(k)), None)


def calls(since, projects, prices):
    """[(when, family, list dollars)] of every answer kept from SINCE on, each once: sessions, their agents, reviews, audits and
    compactions (whose own calls stand in calls.jsonl.record)."""
    best, floor = {}, time.strftime("%Y-%m-%dT%H:%M:%S", time.gmtime(since))
    for name in ("*.jsonl", "calls.jsonl.record"):
        for file in glob.glob(os.path.join(projects, "*", "**", name), recursive=True):
            try:
                if os.path.getmtime(file) < since:
                    continue
                rows = open(file, "rb")
            except OSError:
                continue
            model = None
            with rows:
                for row in rows:
                    if b'"usage"' not in row and b'"model_call"' not in row:
                        continue
                    try:
                        e = json.loads(row)
                    except ValueError:
                        continue
                    at, a = str(e.get("timestamp") or ""), e.get("attachment") or {}
                    if e.get("type") == "assistant":
                        m = e.get("message")
                        m = m if isinstance(m, dict) else {}
                        model_of, use, key = m.get("model"), m.get("usage"), (m.get("id"), e.get("requestId"))
                    elif isinstance(a, dict) and a.get("type") == "model_call":
                        if isinstance(a.get("sent"), dict):
                            model = a["sent"].get("model")
                        came = a.get("came") if isinstance(a.get("came"), dict) else {}
                        model_of, use, key = model, came.get("usage"), ("compaction", came.get("requestId") or e.get("uuid"))
                    else:
                        continue
                    p = price(model_of, prices)
                    if not p or not isinstance(use, dict) or at < floor:
                        continue
                    made = use.get("cache_creation") or {"ephemeral_1h_input_tokens": use.get("cache_creation_input_tokens")}
                    n = (use.get("input_tokens"), made.get("ephemeral_5m_input_tokens"), made.get("ephemeral_1h_input_tokens"), use.get("cache_read_input_tokens"), use.get("output_tokens"))
                    usd = sum((x or 0) * y for x, y in zip(n, p)) / 1e6
                    if usd > best.get(key, (0, "", 0))[2]:  # (an answer's rows are copied, some with their counts at nought)
                        best[key] = (time.mktime(time.strptime(at[:19], "%Y-%m-%dT%H:%M:%S")) - time.timezone, of(model_of), usd)
    return sorted(best.values())


def solve(a, b):
    n = len(b)
    m = [[*r, x] for r, x in zip(a, b)]
    for c in range(n):
        p = max(range(c, n), key=lambda r: abs(m[r][c]))
        if abs(m[p][c]) < 1e-12:
            return None
        m[c], m[p] = m[p], m[c]
        for r in range(n):
            if r != c:
                q = m[r][c] / m[c][c]
                m[r] = [x - q * y for x, y in zip(m[r], m[c])]
    return [m[i][n] / m[i][i] for i in range(n)]


def least(xs, ys):
    """Least squares with no weight under 0: every choice of the weights that are not 0 tried (there are three)."""
    k = len(xs[0])
    xx = [[sum(r[i] * r[j] for r in xs) for j in range(k)] for i in range(k)]
    xy, yy = [sum(r[i] * y for r, y in zip(xs, ys)) for i in range(k)], sum(y * y for y in ys)
    best = (yy, [0.0] * k)
    for n in range(1, k + 1):
        for some in itertools.combinations(range(k), n):
            b = solve([[xx[i][j] for j in some] for i in some], [xy[i] for i in some])
            if not b or min(b) < 0:
                continue
            w = [0.0] * k
            for i, x in zip(some, b):
                w[i] = x
            left = yy - sum(w[i] * xy[i] for i in range(k))
            if left < best[0]:
                best = (left, w)
    return best


def fitted(usage, spent, now):
    """The weights that make the readings USAGE [(when, %)] of the dollars SPENT [(when, family, usd)], or None: the levels of each week
    on the dollars summed, each week with a level of its own; the intervals and the miss by leaving out 12 h at a time."""
    usage = [u for u in usage if u[0] >= now - SPAN_S and (u[0] >= SPLIT) == (now >= SPLIT)]  # (Stage 1866: one side of SPLIT alone)
    total, sums, i = [0.0] * len(FAMILIES), [], 0
    for at, _ in usage:
        while i < len(spent) and spent[i][0] < at:
            if spent[i][0] >= usage[0][0]:
                total[FAMILIES.index(spent[i][1])] += spent[i][2]
            i += 1
        sums.append(total[:])
    weeks = [[]]
    for k, (_, u) in enumerate(usage):
        if weeks[-1] and u < usage[weeks[-1][-1]][1]:  # (a reset)
            weeks.append([])
        weeks[-1].append(k)

    def fit(parts):
        xs, ys = [], []
        for part in parts:
            if len(part) < 2:
                continue
            mx, my = [sum(sums[k][f] for k in part) / len(part) for f in range(len(FAMILIES))], sum(usage[k][1] for k in part) / len(part)
            xs += [[x - m for x, m in zip(sums[k], mx)] for k in part]
            ys += [usage[k][1] - my for k in part]
        return (*least(xs, ys), len(ys)) if ys else None
    whole = fit(weeks)
    if not whole or len(usage) < 3:
        return None
    blocks = []
    for week in weeks:
        cur = week[:1]
        for k in week[1:]:
            cur.append(k)
            if usage[k][0] - usage[cur[0]][0] >= BLOCK_S:
                blocks.append((week, cur))
                cur = [k]
    ests, misses = [], []
    for week, out in blocks:
        a, z = out[0], out[-1]
        got = fit([w for w in weeks if w is not week] + [[k for k in week if k <= a], [k for k in week if k >= z]])
        if not got:
            return None
        ests.append(got[1])
        misses.append(sum(w * (sums[z][f] - sums[a][f]) for f, w in enumerate(got[1])) - usage[z][1] + usage[a][1])
    n = len(blocks)
    if n < 2:
        return None
    per = {}
    for f, name in enumerate(FAMILIES):
        mean = sum(e[f] for e in ests) / n
        wide = T95.get(n - 1, 2.2 if n > 9 else 3.2) * math.sqrt((n - 1) / n * sum((e[f] - mean) ** 2 for e in ests))
        per[name] = [round(x, 6) for x in (whole[1][f], max(0.0, whole[1][f] - wide), whole[1][f] + wide)]
    return {"at": now, "readings": len(usage), "blocks": n, "rms": round(math.sqrt(max(0, whole[0]) / whole[2]), 3),
            "held_out": round(math.sqrt(sum(m * m for m in misses) / n), 3), "per_usd": per}


def doubts(fit):
    """Why FIT is not to be kept, or []."""
    if not fit:
        return ["too few readings to fit"]
    out = []
    if fit["readings"] < READINGS or fit["blocks"] < BLOCKS:
        out.append(f"{fit['readings']} readings and {fit['blocks']} blocks of 12 h, of the {READINGS} and {BLOCKS} wanted")
    if fit["held_out"] > HELD_OUT:
        out.append(f"it misses hours left out by {fit['held_out']:.2f} % (at most {HELD_OUT})")
    out += [f"{k}'s interval is too wide ({lo:.4f} to {hi:.4f} % a dollar)" for k, (a, lo, hi) in fit["per_usd"].items() if lo <= 0 or hi / lo > WIDEST]
    return out


def refit(folder, root, projects, prices, now=None, due=True):
    """What was done, in words: fitted anew once a week (DUE), kept where it can be trusted."""
    now = now or time.time()
    old = kept_fit(folder)
    if due and now - max(old["at"], old.get("tried", 0)) < (TRY_S if old["at"] < SPLIT <= now else REFIT_S):
        return ""
    usage = T.readings(root, folder)[0]
    fit = fitted(usage, calls(max(now - SPAN_S, usage[0][0]), projects, prices), now) if usage else None
    why = doubts(fit)
    kept = {**old, "tried": now} if why else fit
    with open(path(folder) + ".new", "w", encoding="utf-8") as f:
        json.dump(kept, f, indent=1)
    os.replace(path(folder) + ".new", path(folder))
    return "the meter's weights stay as they were: " + "; ".join(why) if why else "the meter's weights are fitted anew: " + said(fit, now)


def rates(usage, spent, now, hours=24, w=None):
    """(% an hour by the meter's own readings, by the weights) over the last HOURS; None where it has no two readings of one week."""
    got = [u for u in usage if u[0] >= now - hours * 3600 - 1800]
    rise = sum(b[1] - a[1] for a, b in zip(got, got[1:]) if b[1] >= a[1])
    span = sum(b[0] - a[0] for a, b in zip(got, got[1:]) if b[1] >= a[1]) / 3600
    w = w or weights(now=now)
    by = sum(pct({family: x}, w, at) for at, family, x in spent if at >= now - hours * 3600)
    return (rise / span if span >= hours / 2 else None), by / hours


def self_test():
    import random
    import tempfile
    rnd = random.Random(1726)
    true, now = {"opus": 0.0165, "sonnet": 0.026, "fable": 0.042}, 1798515300
    spent, usage, level = [], [], 3.4
    for h in range(9 * 24):  # nine days, a reset in them; each family's hour its own
        at = now - (9 * 24 - h) * 3600
        if h == 100:
            level = 0.2
        usage.append((at, int(level)))
        for f, most in (("opus", 40), ("sonnet", 14), ("fable", 9)):
            x = rnd.random() ** 2 * most * (0.2 if (h // 24 + FAMILIES.index(f)) % 3 == 0 else 1)
            spent.append((at + 60, f, x))
            level += x * true[f]
    got = fitted(usage, spent, now)
    for f, x in true.items():
        a, lo, hi = got["per_usd"][f]
        assert abs(a - x) < 0.1 * x and lo < x < hi, (f, x, got)
    assert got["rms"] < 0.35 and got["held_out"] < 0.7 and doubts(got) == [], got
    # one family's work alone all along: another's weight cannot be told, and the fit is not kept
    lone = [s if s[1] == "opus" else (s[0], s[1], 0.0) for s in spent]
    assert any("sonnet's interval" in d for d in doubts(fitted(usage, lone, now)))
    assert "readings and" in doubts(fitted(usage[-30:], spent, now))[0] and doubts(None)
    # a sum by each family's own weight; the words
    w = {"at": now - 86400, "readings": 9, "held_out": 0.4, "per_usd": {"opus": [0.02, 0.01, 0.04], "sonnet": [0.04, 0.02, 0.05], "fable": [0.05, 0.0, 0.1]}}
    assert abs(pct({"claude-opus-5-6": 50, "claude-sonnet": 25, "fable": 20, "claude-haiku-5-5": 25}, w) - 4.0) < 1e-9
    assert "Opus $50 (25 to 100), Sonnet $25 (20 to 50), Fable $20 (from 10); fitted 1 days ago" in said(w, now) and "twice" not in said(w, now)
    # (Stage 1866) SPLIT: a dollar's per cent twice what it was; spent before it, as before; said until readings after it make a fit
    two = scaled(w, True)
    assert abs(pct({"opus": 50}, two) - 2.0) < 1e-9 and abs(pct({"opus": 50}, two, SPLIT - 1) - 1.0) < 1e-9 and abs(pct({"opus": 50}, w, SPLIT) - 2.0) < 1e-9
    assert "Opus $25 (12 to 50)" in said(two, SPLIT + 60) and "counted twice since" in said(two, SPLIT + 60) and scaled(two, False)["per_usd"] == w["per_usd"]
    assert abs(rates([], [(SPLIT - 60, "opus", 50.0), (SPLIT + 60, "opus", 50.0)], SPLIT + 3600, w=w)[1] - 3.0 / 24) < 1e-9
    move = SPLIT + 4.5 * 86400 - now  # (the same nine days, SPLIT in their middle, each dollar after it taking twice)
    late, level, j, over = [], 3.4, 0, [(a + move, f, x) for a, f, x in spent]
    for a, _ in usage:
        while j < len(over) and over[j][0] < a + move:
            level += over[j][2] * true[over[j][1]] * (TIMES if over[j][0] >= SPLIT else 1)
            j += 1
        late.append((a + move, int(level)))
    new = fitted(late, over, now + move)
    assert new["readings"] == sum(a >= SPLIT for a, _ in late) and not after({**new, "at": SPLIT - 1}) and after(new), new
    assert all(abs(new["per_usd"][f][0] - TIMES * x) < 0.2 * x for f, x in true.items()), new
    # a model's own price, else its family's
    own_price = {"claude-opus": 1, "claude-opus-5": 2}
    assert [price(m, own_price) for m in ("claude-opus-5-6", "claude-opus-5", "claude-opus-5-20260701", "claude-opus-5[1m]", "claude-opus-5-5-20260901", "gpt", None)] == [1, 2, 2, 2, 1, None, None]
    # the last day: the meter's own rate and the weights'; a reset between two readings is no fall
    hourly = [(now - 24 * 3600 + 3600 * i, (90 + i // 2) if i < 12 else (i - 12) // 2) for i in range(25)]
    own, by = rates(hourly, [(now - 3600, "opus", 120.0), (now - 90000, "opus", 999.0)], now, w=w)
    assert abs(own - 11 / 23) < 1e-9 and abs(by - 0.1) < 1e-9, (own, by)
    assert rates(hourly[:3], [], now, w=w)[0] is None
    with tempfile.TemporaryDirectory() as d:
        # the records: an answer copied counts once, at its largest; an agent's, a review's and a compaction's count
        iso = lambda t: time.strftime("%Y-%m-%dT%H:%M:%S.000Z", time.gmtime(t))
        answer = lambda i, model, n, at=now - 60: {"type": "assistant", "timestamp": iso(at), "requestId": f"r{i}", "message": {"id": f"m{i}", "model": model, "usage": {"output_tokens": n}}}
        files = {"-p/s.jsonl": [answer(1, "claude-opus-5-6", 0), answer(1, "claude-opus-5-6", 1000), answer(2, "claude-sonnet-5-5", 1000), answer(3, "claude-opus-5-6", 9, now - 9e5)],
                 "-p/s2.jsonl": [answer(1, "claude-opus-5-6", 1000), {"type": "user"}], "-p/s/subagents/agent-a.jsonl": [answer(4, "claude-sonnet-5-5", 500)],
                 "-p-inbox-reviews-tree-1/r.jsonl": [answer(5, "claude-fable-5-2", 1000)],
                 "-p/s/subagents/model-calls/calls.jsonl.record": [{"attachment": {"type": "model_call", "sent": {"model": "claude-opus-5-6"}}},
                                                                   {"timestamp": iso(now - 50), "uuid": "u", "attachment": {"type": "model_call", "came": {"requestId": "c", "usage": {"output_tokens": 100}}}}]}
        for name, rows in files.items():
            os.makedirs(os.path.dirname(os.path.join(d, name)), exist_ok=True)
            with open(os.path.join(d, name), "w") as f:
                f.writelines(json.dumps(r) + "\n" for r in rows)
        prices = {"claude-opus": (0, 0, 0, 0, 20), "claude-sonnet": (0, 0, 0, 0, 10), "claude-fable": (0, 0, 0, 0, 40)}
        read = calls(now - 3600, d, prices)
        assert sorted((f, round(x, 4)) for _, f, x in read) == [("fable", 0.04), ("opus", 0.002), ("opus", 0.02), ("sonnet", 0.005), ("sonnet", 0.01)] and abs(read[0][0] - now + 60) < 1.5, read
        # too little to stand on: the weights stay, and it is not tried again for a week
        folder = os.path.join(d, "reviews")
        os.makedirs(folder)
        assert weights(folder) is FIRST and refit(folder, d, d, prices, FIRST["at"] + 60) == ""
        later = FIRST["at"] + REFIT_S + 60
        assert "stay as they were" in refit(folder, d, d, prices, later) and weights(folder)["per_usd"] == FIRST["per_usd"]
        assert weights(folder, SPLIT)["per_usd"]["opus"][0] == 2 * FIRST["per_usd"]["opus"][0] and kept_fit(folder)["per_usd"] == FIRST["per_usd"]
        assert later > SPLIT and refit(folder, d, d, prices, later + TRY_S + 60) != "" and refit(folder, d, d, prices, later + TRY_S + 120) == "", "once a day"
        assert kept_fit(folder)["per_usd"] == FIRST["per_usd"]
        refit(folder, d, d, prices, later, due=False)
        assert refit(folder, d, d, prices, later + 3600) == "" and "stay" in refit(folder, d, d, prices, later + 3600, due=False)
    print("meter: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    import review_audit as A
    if argv[:1] == ["--fit"]:
        print(refit(A.G.folder(), A.inbox_root(), A.G.PROJECTS, A.PRICES, due=False))
        return 0
    if argv[:1] == ["--rate"]:
        now = time.time()
        own, by = rates(T.readings(A.inbox_root(), A.G.folder())[0], calls(now - 86400, A.G.PROJECTS, A.PRICES), now)
        print(f"usage over the last 24 h: {'not told' if own is None else f'{own:.2f}'} % an hour by the meter (whole per cents), {by:.2f} by the weights")
        return 0
    print(said())
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
