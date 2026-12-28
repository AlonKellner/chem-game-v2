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

reviews/rulings/<branch>.json: {"branch", "places": [{n, file, line, hunk, was, now, basis, ruling, why, request, words, words_in, at}],
"digest"}. `basis` "main": the hunk is of the branch against main; "own": of the stage's own earlier lines, which main never had."""
import hashlib
import json
import os
import re
import time

WORDS_LEAST = 12  # letters of a quoted word of the user's: a bare "yes" says nothing of what
WHY_LEAST = 20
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
        whole = rec["digest"] == digest(rec) and rec["branch"] == branch and all(p["ruling"] in ("pending", "allowed", "refused") for p in rec["places"])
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


def standing(places, against_main, text_of, judges):
    """What of PLACES still stands: [(the place, whether a ruling on it holds)]; one mended (what judged is back) is left out. A place
    whose text changed since comes as it is now, its old ruling not holding. TEXT_OF(file): its lines now, stripped."""
    out, seen = [], set()

    def put(p, holds):
        if p["hunk"] not in seen:
            seen.add(p["hunk"])
            out.append((p, holds))
    kept = {p["hunk"]: p for p in places}
    for p in places:
        if p["basis"] == "main":
            if any(h["hunk"] == p["hunk"] for h in against_main):
                put(p, True)
                continue
            for h in against_main:
                if shared(p, h, judges):
                    put(kept.get(h["hunk"]) or {**{k: h[k] for k in ("file", "line", "hunk", "was", "now")}, "basis": "main"}, h["hunk"] in kept)
            continue
        now = text_of(p["file"])
        if all(line in now for line in p["was"] if judges(p["file"], line)) and any(judges(p["file"], line) for line in p["was"]):
            continue  # (what it had is back)
        if all(line in now for line in p["now"]):
            put(p, True)
        else:
            h = key(p["file"], p["was"], [])
            put(kept.get(h) or {**{k: p[k] for k in ("file", "line", "was")}, "now": [], "hunk": h, "basis": "own"}, h in kept)
    return out


# ---- asked, and ruled on

def pend(branch, new, ask):
    """The places NEW ([place with its why]) put as pending, each once, and the inbox asked of them by ASK(places) -> the request's
    id: that id, or None where all were there."""
    places = load(branch)
    have = {p["hunk"] for p in places}
    put = []
    for p in new:
        if p["hunk"] not in have:
            have.add(p["hunk"])
            put.append({**p, "n": len(places) + len(put) + 1, "ruling": "pending", "at": time.time()})
    if not put:
        return None
    save(branch, places + put)  # (kept before it is asked: a place not asked of is still pending)
    n = ask(put)
    save(branch, places + [{**p, "request": n} for p in put])
    return n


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
        put.append({**{k: v for k, v in p.items() if k not in ("ruled_why", "ruled_at")}, "ruling": "pending", "at": time.time(),
                    "earlier": [*p.get("earlier", []), {**old, **({"mend": p["mend"]} if "mend" in p else {})}], "mend": mend})
    n = ask(put)  # (asked first: where that fails the places stay refused)
    new = {p["n"]: {**p, "request": n} for p in put}
    save(branch, [new.get(p["n"], p) for p in load(branch)])
    return n


def told(p, most=12):
    """A place in words, for the inbox and the author."""
    short = lambda lines: "\n".join(f"      {line[:200]}" for line in lines[:most]) + (f"\n      (and {len(lines) - most} more)" if len(lines) > most else "")
    return (f"PLACE {p['n']}: {p['file']}:{p['line']}{' (of the stage own lines, never on main)' if p['basis'] == 'own' else ''}\n    was:\n{short(p['was']) or '      (nothing)'}\n"
            f"    now:\n{short(p['now']) or '      (nothing)'}\n    the reviewer: {p.get('why') or ''}"
            + "".join(f"\n    REFUSED before (request {e.get('request')}): {e['ruled_why']}" for e in p.get("earlier", []))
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


def rule(branch, request, n, ruling, words="", why="", stage=None):
    """The inbox's ruling on place N of REQUEST (of STAGE), once: the place. ValueError where it may not be given."""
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
    else:
        raise ValueError("a ruling is allowed or refused")
    p.update(ruling=ruling, ruled_why=why.strip(), ruled_at=time.time())
    save(branch, places)
    return p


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
