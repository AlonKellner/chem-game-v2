#!/usr/bin/env python3
"""A merge driver for the data's JSON (Stage 118, docs/WORKFLOW.md, "Merging main"): a three-way merge of the values,
written as main's text with the branch's changes spliced in, so the formatting stays as it was written.

  merge_tables.py BASE OURS THEIRS PATH     # git's merge driver (%O %A %B %P): the result into OURS; 0 merged, 1 not

Two stages that each append to a table (data/species.json's species, reactions.json's reactions, sources.json's
entries ...) touch the same lines, and git's line merge conflicts there every time. Here the merge is of the values:
- an object's members by key; an array's elements aligned in order by who they are (an object's "id", "symbol" or
  "name", a Pitzer pair's cation and anion; anything else by its value), and in a stretch both sides differ in, an
  unnamed element paired with the one in its place (an entry edited in place is that entry, changed);
- what one side changed and the other did not is taken; what both changed alike, once; what both changed unlike, a
  conflict, left to git's own line merge (its markers, as without the driver);
- a path's "{a,b}" list in a string (data/sources.json's), changed on both sides with the rest alike: merged as a
  list of names;
- what both added at one place: main's first, then the branch's. A table's order is its ids (the tables grow only at
  their end, and a save made with fewer species still loads), and main's ids are the ones already given out;
- (Stage 1937) a named element one side MOVED stays moved: put after what precedes it on that side, as an added one is. Until
  then the branch's moves were lost without a word (1914's "Not that one" went back behind the gases). Moved by both sides to
  two places, or a list's section (data/puzzles.json's) parted in two that neither side parted: a conflict, always stopped at.

Main is THEIRS when a branch merges main in (the usual way: ours is the branch), OURS when main is checked out.
The result is main's text, each value the branch changed replaced by the branch's text of it, each element or member
the branch added put after what precedes it in the branch (past main's own additions there), with main's separator:
nothing else in the file moves.
"""
import difflib
import os
import json
import re
import subprocess
import sys


class Node:
    __slots__ = ("kind", "start", "end", "value", "members")

    def __init__(self, kind, start, end, value=None, members=None):
        self.kind = kind        # "object", "array" or "scalar"
        self.start = start      # the value's span in the text
        self.end = end
        self.value = value      # the parsed value
        self.members = members  # [(key or None, Node, where the member's text starts)]


class Parser:
    """JSON with each value's span in the text (strict JSON, as json.loads reads it)."""

    def __init__(self, text):
        self.t = text
        self.i = 0

    def ws(self):
        t, i = self.t, self.i
        while i < len(t) and t[i] in " \t\r\n":
            i += 1
        self.i = i

    def string_end(self, i):
        t = self.t
        j = i + 1
        while t[j] != '"':
            j += 2 if t[j] == "\\" else 1
        return j + 1

    def value(self):
        self.ws()
        t, i = self.t, self.i
        c = t[i]
        if c == "{":
            return self.container("}", True)
        if c == "[":
            return self.container("]", False)
        if c == '"':
            end = self.string_end(i)
        else:
            end = i
            while end < len(t) and t[end] not in ",]} \t\r\n":
                end += 1
        self.i = end
        return Node("scalar", i, end, json.loads(t[i:end]))

    def container(self, close, is_object):
        t = self.t
        start = self.i
        self.i += 1
        members = []
        self.ws()
        if t[self.i] == close:
            self.i += 1
            return Node("object" if is_object else "array", start, self.i, {} if is_object else [], members)
        while True:
            self.ws()
            at = self.i
            key = None
            if is_object:
                end = self.string_end(self.i)
                key = json.loads(t[self.i:end])
                self.i = end
                self.ws()
                if t[self.i] != ":":
                    raise ValueError("expected ':'")
                self.i += 1
            node = self.value()
            members.append((key, node, at))
            self.ws()
            if t[self.i] == ",":
                self.i += 1
                continue
            if t[self.i] != close:
                raise ValueError(f"expected '{close}'")
            self.i += 1
            break
        value = {k: n.value for k, n, _ in members} if is_object else [n.value for _, n, _ in members]
        return Node("object" if is_object else "array", start, self.i, value, members)


def parse(text):
    p = Parser(text)
    node = p.value()
    p.ws()
    if p.i != len(text):
        raise ValueError("trailing text")
    return node


class Conflict(Exception):
    pass


class Stop(Conflict):
    """(Stage 1937) A conflict git's line merge may not see (an entry moved to two places would be there twice): never merged."""


def same(a, b):
    """Equal as JSON values (true is not 1; 16.40 is 16.4)."""
    return json.dumps(a, sort_keys=True) == json.dumps(b, sort_keys=True)


def identity(value):
    """Who an array's element is: an object by its name, anything else by its value."""
    if isinstance(value, dict):
        for k in ("id", "symbol", "name"):
            if isinstance(value.get(k), str):
                return (k, value[k])
        if "cation" in value and "anion" in value:
            return ("pair", json.dumps(value["cation"]), json.dumps(value["anion"]))
    return ("value", json.dumps(value, sort_keys=True))


def ident_of(node, key, child):
    return ("key", key) if node.kind == "object" else identity(child.value)


def named(ident):
    return ident[0] != "value"


def match(base, side):
    """For each of a side's members, the base member it is (its index), or None: added."""
    if base.kind == "object":
        where = {k: i for i, (k, _, _) in enumerate(base.members)}
        return [where.get(k) for k, _, _ in side.members]
    bid = [identity(c.value) for _, c, _ in base.members]
    sid = [identity(c.value) for _, c, _ in side.members]
    out = [None] * len(sid)
    for op, i1, i2, j1, j2 in difflib.SequenceMatcher(None, bid, sid, autojunk=False).get_opcodes():
        if op == "equal":
            for d in range(i2 - i1):
                out[j1 + d] = i1 + d
        elif op == "replace":  # (unnamed ones in a stretch both differ in: each the one in its place, changed)
            for i, j in zip([i for i in range(i1, i2) if not named(bid[i])], [j for j in range(j1, j2) if not named(sid[j])]):
                out[j] = i
    # a named one not aligned (moved, or in a changed stretch): by its name, wherever it is in base
    first = {}
    for i, b in enumerate(bid):
        if named(b):
            first.setdefault(b, i)
    taken = {x for x in out if x is not None}
    for j, sj in enumerate(sid):
        if out[j] is None and named(sj) and first.get(sj) is not None and first[sj] not in taken:
            out[j] = first[sj]
            taken.add(first[sj])
    return out


def moved(base, side, where):
    """(Stage 1937) The base members (their indices) SIDE has in another order than BASE: of an array's named ones (WHERE, match()'s), all
    but a longest run still in base's order; of two such runs, the one that leaves out entries SIDE also changed (one put in another
    section is the one that moved, not its neighbour)."""
    if side.kind != "array":
        return set()
    seq = [(b, c) for b, (_, c, _) in zip(where, side.members) if b is not None and named(identity(c.value))]
    rank = sorted(b for b, _ in seq)
    first = next((i for i, (b, _) in enumerate(seq) if b != rank[i]), None)
    if first is None:
        return set()
    last = next(i for i in range(len(seq) - 1, -1, -1) if seq[i][0] != rank[i])
    seq = seq[first:last + 1]  # (what stands before and after is where it was)
    best = []  # of the runs that end at each: (its length, how many of it are unchanged), and the one before
    for i, (b, c) in enumerate(seq):
        n, kept, before = max(((best[j][0], best[j][1], j) for j in range(i) if seq[j][0] < b), default=(0, 0, None))
        best.append((n + 1, kept + same(c.value, base.members[b][1].value), before))
    stay, i = set(), max(range(len(seq)), key=lambda i: best[i][:2])
    while i is not None:
        stay.add(seq[i][0])
        i = best[i][2]
    return {b for b, _ in seq} - stay


def precedes(where, b):
    """The base member before B on the side WHERE is of, None where B is first."""
    known = [x for x in where if x is not None]
    return known[known.index(b) - 1] if known.index(b) else None


def parted(values):
    """(Stage 1937) The sections a list's entries name (data/puzzles.json's) that stand in more than one run."""
    if not values or not all(isinstance(v, dict) and isinstance(v.get("section"), str) for v in values):
        return set()
    runs = [v["section"] for i, v in enumerate(values) if i == 0 or values[i - 1]["section"] != v["section"]]
    return {s for s in runs if runs.count(s) > 1}


BRACES = re.compile(r"\{([^{}]*)\}")


def list3(base, ours, theirs):
    """Three lists of names merged: theirs' order, what ours removed gone, what ours added after what precedes it in
    ours (past theirs' own additions there)."""
    out = [x for x in theirs if x in ours or x not in base]
    anchor = None
    for x in ours:
        if x in base or x in theirs:
            anchor = x if x in out else anchor
            continue
        pos = out.index(anchor) + 1 if anchor in out else 0
        while pos < len(out) and out[pos] not in base:
            pos += 1
        out.insert(pos, x)
        anchor = x
    return out


def merge_braces(base, ours, theirs):
    """A path's '{a,b,c}' lists (data/sources.json's), changed on both sides: the same text outside its lists on all
    three, each list merged as a list of names; None when the rest differs."""
    parts = [BRACES.split(s) for s in (base, ours, theirs)]
    if len({len(p) for p in parts}) != 1 or len(parts[0]) < 3:
        return None
    b, o, t = parts
    if any(b[i] != o[i] or b[i] != t[i] for i in range(0, len(b), 2)):
        return None
    out = []
    for i in range(len(b)):
        if i % 2 == 0:
            out.append(b[i])
        else:
            out.append("{" + ",".join(list3(b[i].split(","), o[i].split(","), t[i].split(","))) + "}")
    return "".join(out)


def merge_words(base, ours, theirs):
    """A string both sides edited (a note's prose, an entry's design): merged word by word where the edits do not
    overlap, an insertion at one place main's first; None where they overlap."""
    tok = lambda s: re.findall(r"\s+|\w+|[^\w\s]", s)
    b, o, t = tok(base), tok(ours), tok(theirs)

    def edits(side):
        return [(i1, i2, side[j1:j2]) for op, i1, i2, j1, j2 in
                difflib.SequenceMatcher(None, b, side, autojunk=False).get_opcodes() if op != "equal"]
    oe, te = edits(o), edits(t)
    for i1, i2, _ in oe:
        for k1, k2, _ in te:
            # (overlapping changes of base's words; two insertions at one place do not overlap: both kept)
            if max(i1, k1) < min(i2, k2) or (i1 == i2 and k1 < i1 < k2) or (k1 == k2 and i1 < k1 < i2):
                return None
            if (i1 == k1 and (i1 != i2) and (k1 != k2)):
                return None
    out, pos = [], 0
    for i1, i2, words, _side in sorted([(a, b_, w, 0) for a, b_, w in te] + [(a, b_, w, 1) for a, b_, w in oe],
                                       key=lambda e: (e[0], e[1] != e[0], e[3])):
        if i1 < pos:
            return None
        out += b[pos:i1] + words
        pos = i2
    return "".join(out + b[pos:])


def merge(base, ours, theirs, otext, ttext, btext=""):
    """The merged text of this value, built on theirs' (main's) text."""
    if same(ours.value, base.value):
        return ttext[theirs.start:theirs.end]
    if same(theirs.value, base.value) or same(ours.value, theirs.value):
        return otext[ours.start:ours.end]
    if base.kind == ours.kind == theirs.kind == "scalar" and all(isinstance(n.value, str) for n in (base, ours, theirs)):
        merged = merge_braces(base.value, ours.value, theirs.value)
        if merged is None:
            merged = merge_words(base.value, ours.value, theirs.value)
        if merged is not None:
            return json.dumps(merged, ensure_ascii=False)
    if base.kind != ours.kind or base.kind != theirs.kind or base.kind == "scalar":
        raise Conflict()
    om, tm = match(base, ours), match(base, theirs)
    o_of = {b: j for j, b in enumerate(om) if b is not None}
    t_of = {b: k for k, b in enumerate(tm) if b is not None}
    # (Stage 1937) what ours moved is taken out of theirs' order and put where ours has it, below
    o_moved, t_moved = moved(base, ours, om) & set(t_of), moved(base, theirs, tm)
    for b in o_moved & t_moved:
        if precedes(om, b) != precedes(tm, b):
            raise Stop(f"{identity(base.members[b][1].value)[1]} was moved on both sides, to two places")
    o_moved -= t_moved
    moving = {}
    # theirs' members in order, each kept, merged or dropped: [text, (where from), value]
    result = []
    for k, (key, child, at) in enumerate(theirs.members):
        b = tm[k]
        if b is None:  # (theirs added it)
            result.append([ttext[at:child.end], ("new", ident_of(theirs, key, child)), child.value])
        elif b in o_of:
            merged = merge(base.members[b][1], ours.members[o_of[b]][1], child, otext, ttext, btext)
            entry = [ttext[at:child.start] + merged, ("base", b), None]
            if b in o_moved:
                moving[b] = entry
            else:
                result.append(entry)
        elif not same(child.value, base.members[b][1].value):
            raise Conflict()  # (removed by ours, changed by theirs)
        # (else removed by ours: dropped)
    for b, (_, bchild, _) in enumerate(base.members):
        if b not in t_of and b in o_of and not same(ours.members[o_of[b]][1].value, bchild.value):
            raise Conflict()  # (removed by theirs, changed by ours)
    # ours' additions, each after what precedes it in ours, past theirs' own additions there (main's first)
    added_by_theirs = {e[1][1]: e[2] for e in result if e[1][0] == "new"}
    anchor = None
    for j, (key, child, at) in enumerate(ours.members):
        if om[j] is not None and om[j] not in moving:
            anchor = ("base", om[j])
            continue
        ident = ident_of(ours, key, child)
        if om[j] is None and ident in added_by_theirs:  # (both added it: once, or a conflict if unlike)
            if not same(added_by_theirs[ident], child.value):
                raise Conflict()
            anchor = ("new", ident)
            continue
        pos = 0
        if anchor is not None:
            pos = next((i + 1 for i, e in enumerate(result) if e[1] == anchor), None)
            if pos is None:  # (what preceded it is gone: after the nearest earlier one still there)
                pos = len(result)
                for jj in range(j - 1, -1, -1):
                    if om[jj] is not None:  # (one moved and not yet put is never before j)
                        hit = next((i + 1 for i, e in enumerate(result) if e[1] == ("base", om[jj])), None)
                        if hit is not None:
                            pos = hit
                            break
        while pos < len(result) and result[pos][1][0] == "new":
            pos += 1
        result.insert(pos, moving[om[j]] if om[j] is not None else [otext[at:child.end], ("ours", j), child.value])
        anchor = result[pos][1]
    texts = [e[0] for e in result]
    if theirs.kind == "array":
        if any("section" in t for t in texts):
            new = parted([json.loads(t) for t in texts]) - parted(ours.value) - parted(theirs.value)
            if new:
                raise Stop(f"section {', '.join(sorted(new))} would stand in two places: a side moved or added an entry by a neighbour that left")
        texts = once(texts, [[json.dumps(c.value, sort_keys=True) for _, c, _ in side.members] for side in (ours, theirs)])
    return join(base, theirs, ours, btext, ttext, otext, texts)


def once(texts, sides):
    """(Stage 1315; Playtest and the Inbox, 2026-12-25) An array's merged elements TEXTS, an object no side (SIDES: each
    one's values) has twice there once, the first kept. An entry without a name is paired by its place, so one main moved
    while the branch still had it was taken for main's new one and for the branch's: 1230's merge of main at 78cf5df70
    held data/sources.json's tutorials/pour_apart.json entry twice, and its train failed data_sources."""
    seen, out = set(), []
    for text in texts:
        value = json.loads(text)
        key = json.dumps(value, sort_keys=True)
        if isinstance(value, dict) and key in seen and all(side.count(key) < 2 for side in sides):
            continue
        seen.add(key)
        out.append(text)
    return out


def join(base, theirs, ours, btext, ttext, otext, texts):
    """The container's text: theirs' brackets, the space inside them and its separator (ours' where only ours
    changed them from base's, or where theirs has none), the members' texts between."""
    if not texts:
        return ttext[theirs.start] + ttext[theirs.end - 1]

    def gaps(node, text):
        sep = text[node.members[0][1].end:node.members[1][2]] if len(node.members) >= 2 else None
        lead = text[node.start + 1:node.members[0][2]] if node.members else None
        tail = text[node.members[-1][1].end:node.end - 1] if node.members else None
        return sep, lead, tail
    picked = []
    for b, t, o, d in zip(gaps(base, btext), gaps(theirs, ttext), gaps(ours, otext), (", ", "", "")):
        if t is None:
            picked.append(o if o is not None else d)
        elif o is not None and b is not None and t == b and o != b:
            picked.append(o)
        else:
            picked.append(t)
    sep, lead, tail = picked
    return ttext[theirs.start] + lead + sep.join(texts) + tail + ttext[theirs.end - 1]


def merge_texts(btext, otext, ttext, main_is_ours=False, stops=None):
    """The merged text, main's first; None when the values conflict (or a side is not JSON); STOPS (a list) is given why a
    Stop's did, which git's line merge must not settle."""
    if main_is_ours:
        otext, ttext = ttext, otext
    try:
        b, o, t = parse(btext), parse(otext), parse(ttext)
    except (ValueError, IndexError):
        return None
    try:
        body = merge(b, o, t, otext, ttext, btext)
    except Conflict as e:
        if stops is not None and isinstance(e, Stop):
            stops.append(str(e))
        return None
    text = ttext[:t.start] + body + ttext[t.end:]
    json.loads(text)  # (what is written reads)
    return text


def on_main():
    try:
        head = subprocess.run(["git", "symbolic-ref", "-q", "HEAD"], capture_output=True, text=True).stdout.strip()
    except OSError:
        return False
    return head in ("refs/heads/main", "refs/heads/master")


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    base, ours, theirs = argv[:3]
    path = argv[3] if len(argv) > 3 else ours
    read = lambda f: open(f, encoding="utf-8").read()
    stops = []
    text = merge_texts(read(base), read(ours), read(theirs), main_is_ours=on_main(), stops=stops)
    if text is None:
        # git's own line merge, its markers in the file, as without this driver
        rc = subprocess.run(["git", "merge-file", "-L", "ours", "-L", "base", "-L", "theirs", ours, base, theirs]).returncode
        if rc != 0:
            print(f"merge_tables: {path}: both sides changed the same value; git's line merge left its markers", file=sys.stderr)
        for why in stops:
            print(f"merge_tables: {path}: {why}: settle it by hand, whether or not there are markers", file=sys.stderr)
        return 1 if rc != 0 or stops else 0
    with open(ours, "w", encoding="utf-8") as f:
        f.write(text)
    mark_written(path, read(base), read(theirs), text)
    return 0


# (Stage 1111; Flow: 944 and 827 each added a simplification, and GAME_SPEC §20 and the data took them in different
# orders) the documents written from a data file: where a merge took that file's changes from both sides, the document
# is named in the budget mark (tools/merge_budget.sh's), to be written again on the merged data (the train, make budgets)
WRITTEN_FROM = {"data/simplifications.json": "GAME_SPEC.md"}


def mark_written(path, base, theirs, merged, mark=None):
    """PATH merged from both sides (the merged text neither base nor theirs): its document marked; the mark's path."""
    doc = WRITTEN_FROM.get(path)
    if doc is None or merged in (base, theirs):
        return None
    mark = mark or os.environ.get("CHEM_BUDGET_MARK") or os.path.join(
        subprocess.run(["git", "rev-parse", "--git-dir"], capture_output=True, text=True).stdout.strip(), "budget_rewrite")
    have = open(mark).read().split() if os.path.exists(mark) else []
    if doc not in have:
        with open(mark, "a") as f:
            f.write(doc + "\n")
    print(f"merge_tables: {path} merged from both sides: {doc} to be written again on the merged data ({mark})", file=sys.stderr)
    return mark


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
