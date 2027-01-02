"""A place that judges less than before is ruled on once (Stage 1696, docs/TDD_1696_RULED_ONCE.md; the inbox's order, request 1857).

The user's rule (2026-12-26): a test or a limit is loosened by the user's own recorded word alone. A reviewer cannot see that
record, so it blocked the same place at every round. Now make review puts such a place here as `pending` and asks the inbox once
(a request of kind "judge"); the inbox rules with

  inbox.py rule ID --place N allowed --words 'the user's words'     # (make inbox-rule ID= PLACE= RULING= WORDS= / WHY=)
  inbox.py rule ID --place N refused --why '...'

and nothing lands, by an override neither, while a place stands pending or refused (review_gate.lock). `allowed` needs words found
letter for letter in what the user said: user_words.md, which the Front alone writes, or a verdict the user gave. (Not taste.md: those are the
inbox's own notes. An older word that stands there alone is first put in user_words.md by the Front.) A ruling holds for the
place's exact text: changed after it, the place is pending again. (Stage 1703) A place refused whose mend was made elsewhere has its text
unchanged: its author asks once more, naming the commit and the line of the mend (make review-again); it is pending, the old refusal beside it.
(Stage 1705) `no_less`: a test only moved or reworded, by the inbox's own word that it judges no less than before (the user, 2026-12-28: "The rule
itself: Recommendation approved"), its reason kept and told to the user each week (weekly). Refused where a number was changed (loosens),
and from any session but the Judge's own, or from the one that asked.
(Stage 1786) `stricter`: a program lists every changed line of a test, one made tighter too, and no_less is refused where a number changed: the
Judge's own word that it judges more now, the old and the new figure and what would fail now in its reason (not_stricter). Kept in a list of its own
(AUDIT/stricter.txt) and told to the user each week beside the others. `listed`: a place the program put.
(Stage 1788) `reasonable`: a test made looser, by the Judge's own word (the user, 2026-12-31: "the Judge may approve test becoming looser if they think it is
obviously reasonable and does not require my attention. Otherwise, approval required."): the old, the new, what no longer fails and why that is plain in its
reason. Never of what the user keeps (users_own): a record, a known wrong, a skip, a test of measured data or of an invariant. A list of its own too.

reviews/rulings/<branch>.json: {"branch", "places": [{n, file, line, hunk, was, now, basis, ruling, why, request, words, words_in, at}],
"digest"}. `basis` "main": the hunk is of the branch against main; "own": of the stage's own earlier lines, which main never had."""
import difflib
import hashlib
import json
import os
import re
import time

WORDS_LEAST = 12  # letters of a quoted word of the user's: a bare "yes" says nothing of what
WHY_LEAST = 20
RULER = "Judge"  # (Stage 1705) the session, by the inbox's own list (sessions.tsv), that alone may rule no_less
RULINGS = ("allowed", "no_less", "stricter", "reasonable", "refused")
REASONABLE_LEAST = 100  # (Stage 1788) letters of the reason a looser test is plainly right
NO_LESS_LEAST = 60  # (Stage 1705) letters of the reason a place judges no less: what it checked, what it checks now, why nothing is lost
ELSEWHERE = "or, where the mend stands elsewhere, make review-again PLACE={} MEND=file:line COMMIT= WHY="  # (Stage 1703)


def root():
    import inbox
    return inbox.root()


def path(branch):
    return os.path.join(root(), "reviews", "rulings", f"{branch}.json")


def key(file, was, now):
    """A place by its exact text: its file, what stood there, what stands there now."""
    return hashlib.sha256(json.dumps([file, was, now]).encode()).hexdigest()


def digest(rec):
    return hashlib.sha256(json.dumps({k: v for k, v in rec.items() if k != "digest"}, sort_keys=True).encode()).hexdigest()


def load(branch):
    """BRANCH's places; [] where none was ever put. ValueError where the file is not as this tool left it: nothing lands on it."""
    if not branch or not os.path.exists(path(branch)):
        return []
    try:
        rec = json.load(open(path(branch), encoding="utf-8"))
        whole = rec["digest"] == digest(rec) and rec["branch"] == branch and all(p["ruling"] in ("pending", "lapsed", *RULINGS) for p in rec["places"])
    except (OSError, ValueError, KeyError, TypeError) as e:
        raise ValueError(f"the rulings of {branch} cannot be read ({type(e).__name__})")
    if not whole:
        raise ValueError(f"the rulings of {branch} were changed since tools/inbox.py wrote them")
    return rec["places"]


def save(branch, places):
    rec = {"branch": branch, "places": places}
    rec["digest"] = digest(rec)
    os.makedirs(os.path.dirname(path(branch)), exist_ok=True)
    with open(path(branch) + ".tmp", "w", encoding="utf-8") as f:
        json.dump(rec, f, indent=1, ensure_ascii=False)
    os.replace(path(branch) + ".tmp", path(branch))


# ---- where a place stands now

def shared(a, b, judges):
    """Whether the places A and B are one: a line that judges stands in both, as it was, or (nothing taken out) as it is now."""
    lines = lambda x, side: {line for line in x[side] if judges(x["file"], line)}
    return a["file"] == b["file"] and bool(lines(a, "was") & lines(b, "was") or (not lines(a, "was") and lines(a, "now") & lines(b, "now")))


def place(item, against_main, judges):
    """The place of ITEM, a hunk of any two commits, as it is kept: main's own hunk that holds it, else ITEM itself (its lines were
    the stage's own)."""
    exact = next((h for h in against_main if h["hunk"] == item["hunk"]), None)
    judged = lambda x, side: {line for line in x[side] if judges(x["file"], line)}
    near = lambda h: h["line"] <= item["line"] + len(item["now"]) and item["line"] <= h["line"] + len(h["now"])
    held = exact or next((h for h in against_main if h["file"] == item["file"] and near(h)
                          and (judged(item, "now") & judged(h, "now") or judged(item, "was") & judged(h, "was"))), None)
    return {**{k: (held or item)[k] for k in ("file", "line", "hunk", "was", "now")}, "basis": "main" if held else "own"}


CHANGED = "it was ruled on, and its text has changed since"


def present(p, then, now):
    """(Stage 1748) What stands now where the lines of P stood in THEN, the file as it was asked of ([] where it was taken out whole); None where
    P is not found there. NOW: the file's lines today. Both stripped."""
    n, at = len(p["now"]), p["line"] - 1
    if not n:
        return None
    if then[at:at + n] != p["now"]:
        found = [k for k in range(len(then) - n + 1) if then[k:k + n] == p["now"]]
        if len(found) != 1:
            return None
        at = found[0]
    low = high = None
    for what, a, b, c, d in difflib.SequenceMatcher(None, then, now, autojunk=False).get_opcodes():
        if what == "insert":
            if not at <= a <= at + n:
                continue
        elif b <= at or a >= at + n:
            continue
        elif what == "equal":
            c, d = c + max(at - a, 0), d - max(b - at - n, 0)
        low, high = c if low is None else min(low, c), d if high is None else max(high, d)
    return now[low:high] if low is not None else None


def standing(places, against_main, text_of, judges, then_of=lambda p: []):
    """What of PLACES still stands: [(the place, whether a ruling on it holds)]; one mended (what judged is back) is left out. A place
    whose text changed since comes as it is now, its old ruling not holding. TEXT_OF(file): its lines now, stripped; THEN_OF(place): those of its
    file where it was asked of. (Stage 1748) One of the stage's own lines comes with what stands there now, `found`; else `now` is empty."""
    out, seen = [], set()

    def put(p, holds):
        if p["hunk"] not in seen:
            seen.add(p["hunk"])
            out.append((p, holds))
    kept = {p["hunk"]: p for p in places}
    followed = {e.get("place") for p in places if p["basis"] == "own" for e in p.get("earlier", [])}  # (asked anew since: the later one tells)

    def before(p):
        """(Stage 1748) The ruling P had, and the text it was on, kept beside the place as it is now: shown, and ruled anew."""
        got = {k: p[k] for k in ("ruling", "ruled_why", "ruled_at", "request", "words", "now") if k in p}
        return {"earlier": [*p.get("earlier", []), {**got, "place": p.get("n")}]} if p["ruling"] in RULINGS else {}
    for p in places:
        if p["basis"] == "main":
            if any(h["hunk"] == p["hunk"] for h in against_main):
                put(p, True)
                continue
            for h in against_main:
                if shared(p, h, judges):
                    put(kept.get(h["hunk"]) or {**{k: h[k] for k in ("file", "line", "hunk", "was", "now")}, "basis": "main", **before(p)}, h["hunk"] in kept)
            continue
        now = text_of(p["file"])
        if all(line in now for line in p["was"] if judges(p["file"], line)) and any(judges(p["file"], line) for line in p["was"]):
            continue  # (what it had is back)
        if all(line in now for line in p["now"]):
            put(p, True)
        elif p.get("n") is None or p["n"] not in followed:
            stands = present(p, then_of(p), now)
            h = key(p["file"], p["was"], stands or [])
            line = next((k + 1 for k in range(len(now)) if stands and now[k:k + len(stands)] == stands), p["line"])
            put(kept.get(h) or {"file": p["file"], "line": line, "was": p["was"], "now": stands or [], "hunk": h, "basis": "own", **({"found": True} if stands is not None else {}),
                                **before(p)}, h in kept)
    return out


# ---- asked, and ruled on

def caller(env=None):
    """Who runs this: {"session": its id, "name": by the inbox's own list, "worktree"}, "" where it is not known."""
    import review_gate
    session = (os.environ if env is None else env).get("CLAUDE_CODE_SESSION_ID", "")
    return {"session": session, "name": review_gate.session_name(session, root()) if session else "", "worktree": os.getcwd()}


def pend(branch, new, ask):
    """The places NEW ([place with its why]) put as pending, each once, and the inbox asked of them by ASK(places) -> the request's
    id: that id, or None where all were there."""
    places = load(branch)
    have = {p["hunk"] for p in places}
    put = []
    for p in new:
        if p["hunk"] not in have:
            have.add(p["hunk"])
            put.append({**p, "n": len(places) + len(put) + 1, "ruling": "pending", "at": time.time(), "asked_by": caller()["session"]})
    if not put:
        return None
    save(branch, places + put)  # (kept before it is asked: a place not asked of is still pending)
    n = ask(put)
    save(branch, places + [{**p, "request": n} for p in put])
    return n


CARRIED = ("no_less", "stricter", "reasonable", "refused")  # (the Judge's own word; what the user allowed, they allowed for the stage they spoke of)
# (the Judge, 2027-01-02, of their own rulings on two counts of puzzles made floors: "wrong and must NOT be carried") by file and line put in
WITHDRAWN = (("native/tests/game/test_goal_labels_seen.cpp", "CHECK(goals >= 143);"), ("native/tests/game/test_labelwords_1815.cpp", "CHECK(bench >= 82);"))


def withdrawn(p):
    """Whether what the place P puts in was let through by a ruling the Judge has taken back: it is asked of again, wherever it stands."""
    return any(p["file"] == file and code(line) == put for file, put in WITHDRAWN for line in p["now"])


def ruled_before(branch, new, there_of, holds):
    """(Stage 1924; the user, 2027-01-02T09:20Z, question 7) Of the places NEW of BRANCH, those the Judge has ruled on already where they stand on another branch
    whose commit BRANCH holds (HOLDS(request): whether the commit that request asked of is an ancestor), each with that ruling, a refusal as a refusal:
    the same file, case, old lines and new lines, letter for letter (the place's key). The last ruling counts; a refusal given since on a commit not held
    has the place asked again. Not carried: a record's, one WITHDRAWN, and one that leans on checks elsewhere in the file where THERE_OF(file), its lines' code, has not each of them."""
    every, want = {}, {p["hunk"] for p in new if not p.get("record") and not withdrawn(p)}
    for name in sorted(os.listdir(os.path.dirname(path("x")))) if want and os.path.isdir(os.path.dirname(path("x"))) else []:
        try:
            theirs = load(name[:-5]) if name.endswith(".json") and name[:-5] != branch else []
        except ValueError:
            continue  # (what cannot be read rules nothing)
        for q in theirs:
            if q["hunk"] in want and q["basis"] == "main" and q["ruling"] in RULINGS and not q.get("record"):
                every.setdefault(q["hunk"], []).append((q.get("ruled_at", 0), name[:-5], q))
    asked, out = lambda q: (q.get("carried") or q).get("request"), []
    for p in new:
        had = sorted(every.get(p["hunk"], []) if p["hunk"] in want else [], key=lambda x: x[0])
        held = [x for x in had if x[2]["ruling"] in CARRIED and asked(x[2]) and holds(asked(x[2]))]
        if not held or (had[-1][2]["ruling"] == "refused" and had[-1] is not held[-1]):
            continue
        _, where, q = held[-1]
        if (q["file"], q["was"], q["now"]) != (p["file"], p["was"], p["now"]) or set(q.get("leans") or []) - there_of(p["file"]):
            continue
        said = {k: q[k] for k in ("ruling", "ruled_why", "ruled_at", "ruled_by", "leans", "request") if k in q}
        out.append({**p, **said, "carried": q.get("carried") or {"branch": where, "n": q.get("n"), "request": q.get("request")}})
    return out


def carry(branch, ruled):
    """(Stage 1924) The places RULED (ruled_before's) kept as BRANCH's: one line of each, for the ask."""
    places = load(branch)
    put = [{**p, "n": max([q["n"] for q in places], default=0) + k, "at": time.time(), "asked_by": caller()["session"]} for k, p in enumerate(ruled, 1)]
    if put:
        save(branch, places + put)
    return carried_on(branch, {p["n"] for p in put})


def carried_on(branch, numbers=None):
    """(Stage 1924) A line of each place of BRANCH (of NUMBERS alone, where given) whose ruling came from another."""
    return [f"{p['file']}:{p['line']} {p['ruling']}, carried from request {p['carried']['request']} ({p['carried']['branch']})" for p in load(branch)
            if p.get("carried") and p["ruling"] in CARRIED and (numbers is None or p["n"] in numbers)]


def carried_since(since):
    """(Stage 1924) Every place whose ruling was carried since SINCE, as (branch, place), the first first: what the daily audit draws three of."""
    got = []
    for name in sorted(os.listdir(os.path.dirname(path("x")))) if os.path.isdir(os.path.dirname(path("x"))) else []:
        try:
            got += [(p["at"], name[:-5], p) for p in load(name[:-5]) if p.get("carried") and p["at"] > since] if name.endswith(".json") else []
        except ValueError:
            continue
    return [(branch, p) for _, branch, p in sorted(got, key=lambda x: x[0])]


def lapse(branch, numbers):
    """(Stage 1871) The rulings NUMBERS of BRANCH hold no more: what they leaned on is gone. They stay as they were given, of no place that stands, so that each is asked
    of anew: all the branch's places."""
    places = [{**p, "hunk": p["hunk"] + f" lapsed {p['n']}", "ruling": "lapsed", "was_ruled": p["ruling"]} if p["n"] in numbers else p for p in load(branch)]
    save(branch, places)
    return places


def again(branch, numbers, mend, ask):
    """(Stage 1703) The places NUMBERS of BRANCH, each refused, put as pending once more for the MEND ({commit, file, line, text, why, at}) made
    since, the refusals kept beside them, and the inbox asked by ASK(places): the request's id. The caller has seen that they
    stand and that the mend is there. ValueError where one may not be asked again."""
    places = load(branch)
    put = []
    for n in dict.fromkeys(numbers):
        p = next((p for p in places if p["n"] == n), None)
        if p is None or p["ruling"] != "refused":
            raise ValueError(f"place {n} of {branch} is {p['ruling'] if p else 'not there'}: only one refused is asked again")
        if mend["at"] <= p["ruled_at"]:
            raise ValueError(f"the commit {mend['commit'][:9]} is older than the refusal of place {n}: the inbox knew it")
        old = {k: p[k] for k in ("ruling", "ruled_why", "ruled_at", "request") if k in p}
        put.append({**{k: v for k, v in p.items() if k not in ("ruled_why", "ruled_at", "ruled_by")}, "ruling": "pending", "at": time.time(), "asked_by": caller()["session"],
                    "earlier": [*p.get("earlier", []), {**old, **({"mend": p["mend"]} if "mend" in p else {})}], "mend": mend})
    n = ask(put)  # (asked first: where that fails the places stay refused)
    new = {p["n"]: {**p, "request": n} for p in put}
    save(branch, [new.get(p["n"], p) for p in load(branch)])
    return n


def unseen(p):
    """(Stage 1748) Whether what stands now at the place P was not found, so that nothing can be compared with what stood there."""
    return p["basis"] == "own" and p.get("why") == CHANGED and not p["now"] and not p.get("found")


def told(p, most=12):
    """A place in words, for the inbox and the author."""
    short = lambda lines: "\n".join(f"      {line[:200]}" for line in lines[:most]) + (f"\n      (and {len(lines) - most} more)" if len(lines) > most else "")
    return (f"PLACE {p['n']}: {p['file']}:{p['line']}{' (of the stage own lines, never on main)' if p['basis'] == 'own' else ''}\n    was:\n{short(p['was']) or '      (nothing)'}\n"
            f"    now:\n{short(p['now']) or ('      (not found: its text changed; read the file)' if unseen(p) else '      (nothing)')}\n    {'the program' if p.get('listed') else 'the reviewer'}: {p.get('why') or ''}"
            + "".join(f"\n    {e.get('ruling', 'refused').upper()} before (request {e.get('request')}{', as place ' + str(e['place']) if e.get('place') else ''}): {e.get('ruled_why') or e.get('words') or ''}"
                      + (f"\n    it stood then as:\n{short(e['now']) or '      (nothing)'}" if "now" in e else "") for e in p.get("earlier", []))
            + (f"\n    ASKED AGAIN, the mend said to be at {p['mend']['file']}:{p['mend']['line']}, of {p['mend']['commit'][:9]}: {p['mend']['text'][:200]}\n    the author: {p['mend']['why']}" if "mend" in p else ""))


def said(entry):
    """The user's words in an ENTRY of user_words.md, not its topic nor the Front's remark beside them: what stands in the quotation marks after
    the topic (to the mark that ends the entry or that a remark in brackets follows); where none opens there, its indented lines."""
    head = re.match(r"- \S+ \[[^\]\n]*\] *", entry)
    if not head:
        return ""
    rest = entry[head.end():].rstrip()
    if rest.startswith('"'):
        end = re.search(r'"(?=\s*(?:\(|$))', rest[1:])
        return rest[1:end.start() + 1] if end else ""
    return "\n".join(line for line in rest.split("\n") if re.match(r"\s{2,}\S", line))


# (Stage 1700) words that name nothing themselves: a quote made of these alone ("Recommendation approved") is about whatever was asked
BARE = frozenset("""a accept accepted again agree agreed ahead all allow allowed also alright an and answer approval approve approved approves as be both can
change changes confirmed decision do does done fine first for from go going good great have i in is it its let limit limits looks may me my no now of ok okay
on one ones option options please place places proceed recommend recommendation recommendations recommended request second sign signed so sounds sure take
test tests thank thanks that the them then these they third this those to two three us want was we will with yep yes you your""".split())


def bare(words):
    """Whether WORDS name nothing themselves, so that only what they answered says what they allow. A number with a point (a limit) names."""
    return all(w in BARE or re.fullmatch(r"\d|[a-z]", w) for w in re.findall(r"\d+(?:[.,]\d+)+|[^\W_]+", words.lower()))


def names(topic, request, stage):
    """Which TOPIC names, of what a ruling is on: 2 its REQUEST (q1868), 1 its STAGE (a number of its own: "Stage 1430", "Torch 1430"), else 0."""
    topic = re.sub(r"(?i)\b(?:inbox )?request (?=\d)", "q", topic)
    if request and re.search(rf"(?i)\bq{request}\b", topic):
        return 2
    return 1 if stage and re.search(rf"(?i)(?:(?<=\bstage-)|(?<![\w.-])){stage}(?![\w-]|\.\d)", topic) else 0


def words_in(words, request=None, stage=None):
    """Where the user said WORDS, letter for letter (white space aside): a place by name; "" where nowhere. (Stage 1700) What was said of REQUEST
    comes first, then of its STAGE, the latest of each; words that name nothing themselves (bare) count from those alone."""
    import inbox
    flat = lambda s: re.sub(r"\s+", " ", s).strip()
    want = flat(words)
    if len(re.sub(r"\W", "", want)) < WORDS_LEAST:
        return ""
    found = []  # (how near it is to what is ruled on, where)
    try:
        text = open(os.path.join(root(), "user_words.md"), encoding="utf-8").read()
    except OSError:
        text = ""
    for e in re.split(r"(?m)^(?=- \d{4}-\d\d-\d\dT[\d:]+Z |#)", text):
        if want in flat(said(e)):
            found.append((names(re.match(r"- \S+ \[([^\]\n]*)\]", e)[1], request, stage), f"user_words.md, {e.split()[1]}"))
    try:
        for row in open(os.path.join(root(), "verdicts.jsonl"), encoding="utf-8"):
            try:
                v = json.loads(row)
            except ValueError:
                continue
            # (a note is no verdict: whoever answers the inbox can write one, so its words count once the Front has them in user_words.md)
            if v.get("by") == "user" and v.get("verdict") != "note" and v.get("why") != inbox.UNSAID and want in flat(str(v.get("why") or "")):
                near = 2 if request and v.get("id") == request else 1 if stage and v.get("stage") == stage else 0
                found.append((near, f"verdicts.jsonl, the user on request {v.get('id')}"))
    except OSError:
        pass
    best = max((near for near, _ in found), default=0)
    if not best:
        return found[0][1] if found and not bare(want) else ""
    nearest = [at for near, at in found if near == best]
    return ([at for at in nearest if at.startswith("user_words.md")] or nearest)[-1]


NUMBER = r"(?:(?<![\w.])[-+]\s*)?(?<![\w.])(?:0[xX][0-9a-fA-F]+|(?:\d[\d']*\.?\d*|\.\d+)(?:[eE][-+]?\d+)?)[a-zA-Z_]*"
COMPARED = r"<=>|[<>=!]=|(?<![<>-])[<>](?![<>])"
CHECKS = re.compile(r"\b(?:CHECK|REQUIRE|WARN)\w*\s*\(|\bassert\w*\b|\bEXPECT_|\bASSERT_")
SPANS = re.compile(r"\b(\w*(?:epsilon|toler|within|margin|frames?|wait|hold|settle|sleep|timeout|advance|alarm|seconds|least|most|budget|limit)\w*)\s*[({=:]\s*([^;]*)", re.I)


def code(line):
    """LINE without its comment, what its strings say left out."""
    line = re.sub(r'"(?:\\.|[^"\\])*"', '""', line)
    return "" if re.match(r"\s*(?:#(?!\s*define)|\*)", line) else re.split(r"//|/\*|\s#\s", line)[0].strip()


def limits(line):
    """The limits LINE, code alone, holds something to: [(what kind, the text of it)], those with a number in them."""
    parts = re.split(f"({COMPARED})", re.sub(r"<[\w:]+(?:\s*[*&])?>", "", line))
    out = [("compared", op + re.split(r",\s*\"\"|&&|\|\||;", right)[0].strip().rstrip(") ")) for op, right in zip(parts[1::2], parts[2::2])]
    for m in SPANS.finditer(line):
        out += [(m[1].lower(), a.strip(" )")) for a in m[2].split(",")]
    return [(kind, re.sub(r"\s+", "", text)) for kind, text in out if re.search(NUMBER, text)]


def loosens(was, now, stands=lambda line: False):
    """(Stage 1705) Why the lines NOW, for WAS, may be a limit made wider: a line whose number or comparison alone changed, or what a check, a
    loop, a tolerance or a wait is held to, changed; or fewer checks than there were, of those that STANDS(line) does not find elsewhere in
    the file; "" where none is. Which way a number went is not asked: it errs on refusing."""
    old, new = [code(line) for line in was], [code(line) for line in now]
    gone, come = [line for line in old if line and line not in new], [line for line in new if line and line not in old]
    bones = lambda line: re.sub(COMPARED, "~", re.sub(NUMBER, "#", line)).replace(" ", "")
    for a in gone:
        for b in come:
            if bones(a) == bones(b) and re.sub(r"\s", "", a) != re.sub(r"\s", "", b):
                return f"a number or a comparison alone changed: {a[:120]} -> {b[:120]}"
    out, put = [line for line in gone if CHECKS.search(line) and not stands(line)], [line for line in come if CHECKS.search(line)]
    if len(out) > len(put):
        return f"{len(out)} checks taken out and {len(put)} put in: {out[0][:160]}"
    had, has = [x for line in gone for x in limits(line)], [x for line in come for x in limits(line)]
    for kind in dict.fromkeys(k for k, _ in had):
        a, b = (sorted(t for k, t in side if k == kind) for side in (had, has))
        if b and a != b:
            return f"what it is held to ({kind}) changed: {', '.join(a)[:120]} -> {', '.join(b)[:120]}"
    return ""


NEW_CASE = re.compile(r"\s*(?:TEST_CASE|SCENARIO)\w*\s*\(")


def replacing(was, now):
    """(Stage 1915; request 2392) NOW in two: the lines that stand for WAS, main's, and those of new cases put in with them, whose limits change none of
    main's: each from its TEST_CASE to the brace that closes it, or to the end. All of NOW stands for WAS where WAS has a case's head too (one renamed)."""
    own, new, depth, inside, opened = [], [], 0, False, False
    if any(NEW_CASE.match(line) for line in was):
        return list(now), []
    for line in now:
        if not inside and NEW_CASE.match(line):
            depth, inside, opened = 0, True, False
        (new if inside else own).append(line)
        if inside:
            s = code(line)
            depth, opened = depth + s.count("{") - s.count("}"), opened or "{" in s
            inside = not (opened and depth <= 0)
    return own, new


def elsewhere(was, own, new):
    """(Stage 1915) Why a line of main's (WAS) that stands no more among OWN, the lines in its place, but in a case NEW beside them, may be loosened: its number changed."""
    bones = lambda line: re.sub(COMPARED, "~", re.sub(NUMBER, "#", line)).replace(" ", "")
    have, others = {bones(code(line)) for line in own}, [line for line in map(code, new) if re.search(NUMBER, line)]
    for a in map(code, was):
        alike = [b for b in others if a and bones(a) == bones(b)] if bones(a) not in have else []
        if alike and not any(re.sub(r"\s", "", a) == re.sub(r"\s", "", b) for b in alike):
            return f"a number or a comparison alone changed: {a[:120]} -> {alike[0][:120]}"
    return ""


KNOWN = "native/tests/known_wrongs.json"
FIGURE = re.compile(r"(?<![\w.])(?:\d[\d']*\.?\d*|\.\d+)(?:[eE][-+]?\d+)?")


def figures(text):
    """The numbers of TEXT, each as a value."""
    return [float(m[0].replace("'", "")) for m in FIGURE.finditer(text)]


def not_stricter(was, now, why, stands=lambda line: False):
    """(Stage 1786; the Judge, 2026-12-31) Why the lines NOW, for WAS, may not be ruled made tighter; "" where they may. Numbers alone changed in
    lines else as they were, each old and new one in WHY with what would fail now; a limit seen to go the other way, a comparison changed or a check
    gone is refused, so what is tighter in one respect and looser in another is the user's."""
    old, new = [code(line) for line in was], [code(line) for line in now]
    gone, come = [line for line in old if line and line not in new], [line for line in new if line and line not in old]
    bones = lambda line: re.sub(NUMBER, "#", line).replace(" ", "")
    pairs, rest = [], list(come)
    for a in list(gone):
        if b := next((b for b in rest if bones(a) == bones(b)), None):
            pairs.append((a, b))
            gone.remove(a)
            rest.remove(b)
    if not pairs:
        return "no line has a number alone changed: which way it went cannot be told by two figures"
    if less := loosens(gone, rest, stands):
        return f"beside what is tighter, {less}"
    told = figures(why)
    for a, b in pairs:
        for x, y in zip(re.finditer(NUMBER, a), re.finditer(NUMBER, b)):
            u, v = figures(x[0].strip("+- ")), figures(y[0].strip("+- "))
            if x[0] == y[0] or not u or not v:
                continue
            if u[0] not in told or v[0] not in told:
                return f"WHY has not both figures, {x[0]} and {y[0]}, of: {b[:120]}"
            before = a[:x.start()].rstrip()
            under, over = bool(re.search(r"(?<![<])<=?$", before)), bool(re.search(r"(?<![->])>=?$", before))
            signed = lambda m, k: -k[0] if m[0].lstrip().startswith("-") else k[0]
            rose = signed(y, v) > signed(x, u)
            if not (under or over) and (m := re.match(r"\s*(<|>)=?(?![<>=])", a[x.end():])):  # (Stage 1788) the number left of the comparison
                under, over = m[1] == ">", m[1] == "<"
            if not (under or over):
                under = any(re.search(r"epsilon|toler|within|margin", m[1], re.I) and m.start(2) <= x.start() < m.end(2) for m in SPANS.finditer(a))
            loop = bool(re.search(r"\b(?:for|while)\s*\(", a))
            turned = bool(re.search(r"_FALSE|!\s*\(", a))
            if (under or over) and not turned and rose == (under != loop):
                return f"{'fewer turns of a loop' if loop else 'a limit made wider'}: {a[:120]} -> {b[:120]}"
    return "" if re.search(r"\bfail", why) else "WHY says what would fail now that passed before"


CASE = re.compile(r'\b(?:TEST_CASE|TEST_CASE_FIXTURE|SCENARIO)\w*\s*\((?:\s*\w+\s*,)?\s*"((?:\\.|[^"\\])*)"|^\s*(?:async\s+)?(?:def|func)\s+(\w+)')
KEPT_CASE = re.compile(r"^(?:measured|reference body|invariants|sweeps|smooth|carry|pace|golden|digest)\b", re.I)  # (the names' own convention: what they are of)
KEPT_FILE = re.compile(r"invariant|measured|sweep|smooth|carry|pace|golden|digest|verify|sources", re.I)
PUT_ASIDE = re.compile(r"should_fail|may_fail|\bskip|SKIP|\bpending\s*\(|expected_failures", re.I)
SPOKEN = ("GAME_SPEC.md", "docs/DATA_SOURCES.md")  # the catalogue of invariants, and the gates of measured data, each naming its tests


def aside(p):
    """(Stage 1871) Whether the program that lists the places says that a test may be put aside at P, or left early: what it says of them, not a word in the line."""
    return p.get("why", "").startswith(("a test may be put aside", "a way out put into", "a skip or a known wrong"))


BUDGETS = ("tools/shader_budget.json", "tools/pass_budget.json")
BUDGET_SAYS = ("the Judge may raise the drawing code's size where the drawing is measured to be no slower and the reason is written down (the user, 2027-01-02T09:20:14Z: \"Questions: "
               "Recommendations approved\"; the question of 05:46Z: \"from now on I may raise it myself when the reason is written down and the drawing is measured to be no slower\"). Anything slower is the user's")
MEASURED = re.compile(r"\d\s*(?:ms|us|fps|Hz|%)", re.I)


def budget_lacks(why):
    """(Stage 1924) What the reason WHY of a raised drawing budget leaves out: it says that the drawing was measured no slower, with the figures before and after."""
    if not (re.search(r"\bmeasured\b", why) and re.search(r"\b(?:no|not) slower\b", why) and len(MEASURED.findall(why)) >= 2):
        return f"WHY has not \"measured\", \"no slower\" and the drawing's two figures, before and after (ms, fps or %): {BUDGET_SAYS}"
    return ""


def users_own(p, text_of, spoken):
    """(Stage 1788; the user's word of 2026-12-31 leaves the Judge what is obviously reasonable; the bounds are the Judge's, the same day) Why the
    place P may be made looser by the user's words alone; "" where the Judge may rule on it. SPOKEN: the text of the documents that name tests.
    What cannot be told is the user's."""
    if p["file"] in BUDGETS:
        return ""
    if p.get("record") or p["file"] == KNOWN:
        return "a record or a known wrong"
    if KEPT_FILE.search(p["file"]):
        return f"{p['file']} holds records, measured data or invariants to their word"
    if aside(p):
        return "it puts a test aside, or a way out into one"
    if any(PUT_ASIDE.search(line) and line not in p["was"] for line in p["now"]):  # (the line whole: a decorator stands on one that begins with *)
        return "it puts a test aside"
    if m := next((m for line in [*p["was"], *p["now"]] if (m := re.search(r"\bcheck_(?:[A-Z]+\d+\w*|all)\b", line))), None):
        return f"it is of an invariant ({m[0]})"
    lines, flat = text_of(p["file"]), lambda s: re.sub(r"\s+", " ", s)
    if not lines or not spoken.strip() or not any(CASE.search(line) for line in lines):
        return "what test it is of cannot be told (no test in the file, or the documents that name the gates and the invariants cannot be read)"
    of = lambda line: next((a or b for a, b in CASE.findall(line)), None)
    every = [n for line in lines if (n := of(line))]
    around = next((n for line in reversed(lines[:max(p["line"], 1)]) if (n := of(line))), None)
    gone = [n for line in p["was"] if (n := of(line))]
    ends = next((k for k in range(min(p["line"], len(lines)) - 1, -1, -1) if of(lines[k]) or re.match(r"[})]", lines[k])), 0)
    inside = around is not None and bool(of(lines[ends]))
    named = lambda n: bool(KEPT_CASE.match(n) or flat(re.sub(r"\s*\(Stage[^)]*\)\s*$", "", n)) in flat(spoken) or re.search(r"\bcheck_[A-Z]+\d|\b(?:SM|C|D|T|RF|DL)\d+\b", n))
    for n in [*gone, *([around] if inside else every)]:  # (outside any case a line may hold every one of the file)
        if named(n):
            return f"\"{n}\" is a test of measured data or of an invariant"
    return ""


def not_reasonable(was, now, why):
    """(Stage 1788) What the reason WHY of a looser test leaves out; "" where nothing."""
    bones, told = lambda line: re.sub(NUMBER, "#", line).replace(" ", ""), figures(why)
    old, new = [code(line) for line in was], [code(line) for line in now]
    for a in [line for line in old if line not in new]:
        if b := next((b for b in new if b not in old and bones(a) == bones(b)), None):
            for x, y in zip(re.findall(NUMBER, a), re.findall(NUMBER, b)):
                if x != y and any(f and f[0] not in told for f in (figures(x.strip("+- ")), figures(y.strip("+- ")))):
                    return f"WHY has not both figures, {x} and {y}, of: {b[:120]}"
    return "" if re.search(r"\bfail", why) else "WHY says what no longer fails"


def spoken_of(text_of):
    """The documents of SPOKEN as the commit ruled on has them, and as main has: a name taken out of one is there still."""
    import review_gate
    out = []
    for name in SPOKEN:
        out += text_of(name)
        try:
            out += review_gate.git("show", f"{review_gate.MAIN}:{name}").splitlines()
        except (review_gate.Unknown, OSError):
            pass
    return "\n".join(out)


def rule(branch, request, n, ruling, words="", why="", stage=None, text_of=lambda file: [], by=None):
    """The inbox's ruling on place N of REQUEST (of STAGE), once: the place. ValueError where it may not be given. TEXT_OF(file): its lines at
    the commit ruled on, by which a check only moved is told from one taken out. BY: caller()."""
    places = load(branch)
    p = next((p for p in places if p["n"] == n and p.get("request") == request), None)
    if p is None:
        raise ValueError(f"request {request} asks of no place {n} of {branch}: " + (", ".join(str(p["n"]) for p in places if p.get("request") == request) or "none"))
    if p["ruling"] != "pending":
        raise ValueError(f"place {n} is {p['ruling']} already")
    if ruling == "allowed":
        if not (at := words_in(words, request, stage)):
            if bare(words) and len(re.sub(r"\W", "", words)) >= WORDS_LEAST:
                raise ValueError(f"not allowed: these words name nothing themselves, and no entry of user_words.md with this request ([q{request}]) or its stage in its "
                                 "topic has them, nor a verdict of the user's on either: they may be about another matter. The Front puts the user's answer there under that topic")
            raise ValueError(f"not allowed: these words of the user's ({WORDS_LEAST} letters at least) stand in no entry of user_words.md and no verdict "
                             "of theirs. Quote them as they stand there; an older word is first put there by the Front")
        p.update(words=re.sub(r"\s+", " ", words).strip(), words_in=at)
    elif ruling == "refused":
        if len(why.strip()) < WHY_LEAST:
            raise ValueError(f"a refusal says why ({WHY_LEAST} letters or more): the author reads it")
    elif ruling in ("no_less", "stricter", "reasonable"):
        by = by or caller()
        if by["name"] != RULER:
            raise ValueError(f"{ruling} is the {RULER}'s alone to give: this is {by['name'] or 'a session not in the list'} (sessions.tsv), in {by['worktree']}")
        if by["session"] == p.get("asked_by"):
            raise ValueError(f"not {ruling}: the session that asked does not clear its own place")
        if len(why.strip()) < NO_LESS_LEAST:
            raise ValueError(f"{ruling} says what it checked before, what it checks now and why nothing is lost ({NO_LESS_LEAST} letters or more): the user reads it")
        if unseen(p):
            raise ValueError(f"not no_less: what stands at place {n} now was not found, so nothing can be compared with what it checked before. Refuse it, saying "
                             "so: the author puts back what it checked, or asks again naming the line that checks it now (make review-again)")
        known = lambda lines: {line.strip().rstrip(",") for line in lines}
        if p["file"] == KNOWN and known(p["now"]) - known(p["was"]):
            raise ValueError(f"not {ruling}: a known wrong put in or changed is the user's alone to accept: allowed, by their words")
        if ruling != "reasonable" and aside(p):
            raise ValueError(f"not {ruling}: a test may be put aside here, or left early ({p['why']}). That is the user's alone to allow, by their words; else refuse it")
        own, new = replacing(p["was"], p["now"])
        if ruling == "reasonable":
            if theirs := users_own(p, text_of, spoken_of(text_of)):
                raise ValueError(f"not reasonable: {theirs}. Looser there is the user's own to allow, by their words")
            if len(why.strip()) < REASONABLE_LEAST:
                raise ValueError(f"reasonable says the old, the new, what no longer fails and why that is plain to one who does not know the reading ({REASONABLE_LEAST} letters or more)")
            if lacks := budget_lacks(why) if p["file"] in BUDGETS else not_reasonable(p["was"], p["now"], why):
                raise ValueError(f"not reasonable: {lacks}")
        elif ruling == "stricter":
            stands = {code(line) for line in text_of(p["file"])}.__contains__
            if less := "a record is not a line that judges: no_less, or allowed" if p.get("record") else elsewhere(p["was"], own, new) or not_stricter(p["was"], own, why, stands):
                raise ValueError(f"not stricter: {less}. What is looser in any respect takes the user's own words")
        elif not p.get("record") and (less := elsewhere(p["was"], own, new) or loosens(p["was"], own, {code(line) for line in text_of(p["file"])}.__contains__)):
            raise ValueError(f"not no_less: {less}. It may be a loosening, which takes the user's own words; else a refusal")
        p["ruled_by"] = by
        if ruling in ("no_less", "stricter") and not p.get("record"):  # (Stage 1871: the checks gone from here that stand elsewhere in the file: what the ruling leans on)
            there, here = {code(line) for line in text_of(p["file"])}, {code(line) for line in p["now"]}
            p["leans"] = [line for line in dict.fromkeys(code(line) for line in p["was"]) if CHECKS.search(line) and line not in here and line in there]
    else:
        raise ValueError(f"a ruling is one of {', '.join(RULINGS)}")
    p.update(ruling=ruling, ruled_why=why.strip(), ruled_at=time.time())
    save(branch, places)
    return p


def numbers(text):
    """(Stage 1748) The places of "7,11-13", in order, each once."""
    out = []
    for part in str(text).split(","):
        m = re.fullmatch(r"\s*(\d+)\s*(?:-\s*(\d+)\s*)?", part)
        if not m or int(m[2] or m[1]) < int(m[1]):
            raise ValueError(f"PLACE is a number, or numbers as 7,11-13: not {text!r}")
        out += range(int(m[1]), int(m[2] or m[1]) + 1)
    return list(dict.fromkeys(out))


def weekly(now=None):
    """(Stage 1705) Every no_less ruling since the last list, put at the end of for_user.md from Saturday (UTC) on, once a week: how many; None
    where the week's was made already. A week with none writes nothing there."""
    now = now or time.time()
    saturday = now - (time.gmtime(now).tm_wday - 5) % 7 * 86400 - now % 86400
    told_at = os.path.join(root(), "reviews", "no_less_told")
    os.makedirs(told_at, exist_ok=True)
    mark = os.path.join(told_at, time.strftime("%Y-%m-%d", time.gmtime(saturday)))
    earlier = [float(open(os.path.join(told_at, f)).read() or 0) for f in os.listdir(told_at) if f != os.path.basename(mark)]
    try:
        with open(mark, "x") as f:  # (made before the list: two at once write one)
            f.write(str(now))
    except FileExistsError:
        return None
    try:
        rows = no_less(max(earlier, default=0), now)
        count = len(rows)
        if tighter := no_less(max(earlier, default=0), now, "stricter"):  # (Stage 1786)
            rows += [f"\n{len(tighter)} more were ruled to judge more strictly than before:\n", *tighter]
        if looser := no_less(max(earlier, default=0), now, "reasonable"):  # (Stage 1788)
            rows += [f"\n{len(looser)} tests were made looser, which the Judge held to be plainly reasonable (your word of 2026-12-31):\n", *looser]
        if rows:
            head = (f"\n## {time.strftime('%H:%M', time.gmtime(now))} Tests ruled to judge no less than before: this week's {count}\n"
                    "Your rule of 2026-12-28 lets the Judge rule that a test only moved or reworded checks as much as before. These are all such rulings since the last list.\n"
                    "**Nothing is needed.** If one looks wrong to you, name its stage and place: it is then put back or asked of you.\n")
            with open(os.path.join(root(), "for_user.md"), "a", encoding="utf-8") as f:
                f.write(head + "".join(rows))
    except BaseException:
        os.remove(mark)
        raise
    return len(rows)


def no_less(since, until, ruling="no_less"):
    """The places ruled no_less (or RULING: stricter, Stage 1786; reasonable, Stage 1788) in (SINCE, UNTIL], the oldest first, each in words."""
    got = []
    for name in sorted(os.listdir(os.path.dirname(path("x")))) if os.path.isdir(os.path.dirname(path("x"))) else []:
        if name.endswith(".json"):
            try:
                got += [(p["ruled_at"], name[:-5], p) for p in load(name[:-5]) if p["ruling"] == ruling and not p.get("carried") and since < p["ruled_at"] <= until]
            except ValueError as e:
                got.append((until, name[:-5], str(e)))  # (said, not passed over)
    short = lambda lines: " / ".join(line[:160] for line in lines[:6]) + (f" / (and {len(lines) - 6} more lines)" if len(lines) > 6 else "") or "(nothing)"
    return [f"- **{branch}: {p}**\n" if isinstance(p, str) else
            f"- **{branch}, place {p['n']}**, {p['file']}:{p['line']}, ruled {time.strftime('%m-%d', time.gmtime(at))} by {p['ruled_by']['name']} in {os.path.basename(p['ruled_by']['worktree'])}\n  before: `{short(p['was'])}`\n  now: `{short(p['now'])}`\n"
            f"  {'why it is plain' if ruling == 'reasonable' else 'why nothing is lost'}: {' '.join(p['ruled_why'].split())}\n" for at, branch, p in sorted(got, key=lambda g: g[:2])]


def in_the_way(found):
    """Why the places FOUND (standing()'s) keep a stage from landing; "" where they do not."""
    out = []
    for p, holds in found:
        at = f"{p['file']}:{p['line']}"
        if not holds:
            out.append(f"{at} judges less and changed since it was ruled on: make review, which asks again")
        elif p["ruling"] == "pending":
            out.append(f"{at} judges less and waits for the inbox's ruling" + (f" (request {p['request']})" if p.get("request") else " (not asked yet: make review)"))
        elif p["ruling"] == "refused":
            out.append(f"{at} judges less, refused by the inbox: {p['ruled_why']}: put back what judged, {ELSEWHERE.format(p['n'])}")
    return "; ".join(out)
