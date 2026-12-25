#!/usr/bin/env python3
"""The works the game cites, in one registry (Stage 1040, docs/TDD_1040_REFERENCES.md; the user, 2026-12-23: "I want
citations to be included in the game credits ... a central way of accessing them").

data/references.json holds one CSL-JSON item a work (the standard citeproc reads, so any style renders from it), under
"references". Each has a stable id (authorYEARword: wagman1982nbs), its type, authors or publisher, year, title and where
it is (container, volume, pages, DOI or URL), and under CSL's "custom": `access`, how we hold it (an open copy, an
archive.org mirror, the abstract only, second-hand through another work), and `licence`, the work's default terms
(data/sources.json's licences; an entry's own licence wins: one work can give free facts and a figure under other terms).

Cited by id: a data/sources.json entry's "refs": [ids] beside its free text, which stays; `[@id]` in docs and code.
An entry with "refs": [] says it names no work. An entry with no "refs" yet is on data/references_todo.json, the
not-yet-migrated list: it may shrink, never grow (a key main's list lacks is refused).

  references.py              the check (ctest references): every cited id resolves, every reference is cited, each is
                             whole (its type one of TYPES, a title, a year, authors or a publisher, a DOI well-formed),
                             every entry has refs or is on the todo list, the todo list names only entries without refs
                             and nothing main's lacks
  references.py todo         how many entries are left to migrate
  references.py cite KEY ID[,ID]   (a migration's) the entry keyed KEY (its first data pattern) cites IDS (none: "-"):
                             its "refs" written into sources.json as its lines stand, its key off the todo list
  references.py --self-test  each rule fires on a corrupted registry
"""
import datetime
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REFERENCES = os.path.join(ROOT, "data", "references.json")
TODO = os.path.join(ROOT, "data", "references_todo.json")
SOURCES = os.path.join(ROOT, "data", "sources.json")
TYPES = ("article-journal", "report", "book", "chapter", "standard", "dataset", "software", "thesis", "webpage",
         "paper-conference", "patent", "manuscript")
ACCESS = ("open copy", "archive.org mirror", "abstract only", "second-hand", "maker's sheet", "database", "bought", "library",
          "unstated")  # (Stage 1046: "unstated" where the entry never said how it was read; "library" only where it was)
ONLINE = ("webpage", "dataset", "software")
ID = re.compile(r"^[a-z][a-z0-9]*[0-9]{4}[a-z0-9]*$")
DOI = re.compile(r"^10\.\d{4,9}/\S+$")
CITE = re.compile(r"\[@([a-z][a-z0-9]*[0-9]{4}[a-z0-9]*)\]")  # (an id's own form: `[@id]` in prose is no citation)
GRACE_UNTIL = "2026-12-26T01:00:00Z"  # (the inbox, Watch's A: stages made before this check warn until then, then fail)
CITED_IN = ("docs", "native", "tools", "engines/godot/scripts")
TEXT = (".md", ".cpp", ".hpp", ".py", ".gd", ".glsl")


def load(path, default=None):
    try:
        with open(path, encoding="utf-8") as f:
            return json.load(f)
    except FileNotFoundError:
        return default


def key_of(entry):
    """A sources.json entry's key: its first data pattern (each entry's own: the patterns do not overlap)."""
    return entry["data"][0]


def fields(pattern):
    """(Stage 1184) The data a pattern names, its {a,b} written out: "x/{a,b}/c" is x/a/c and x/b/c."""
    m = re.search(r"\{([^{}]*)\}", pattern)
    if not m:
        return {pattern}
    return {f for one in m[1].split(",") for f in fields(pattern[:m.start()] + one + pattern[m.end():])}


def cited_in_text(roots=CITED_IN, root=ROOT):
    """{id: [where]} for each `[@id]` under ROOTS."""
    got = {}
    for top in roots:
        for d, dirs, files in os.walk(os.path.join(root, top)):
            dirs[:] = [x for x in dirs if not x.startswith(("build", ".")) and x not in ("extern", "third_party")]
            for name in files:
                if not name.endswith(TEXT):
                    continue
                path = os.path.join(d, name)
                if os.path.abspath(path) == os.path.abspath(__file__):
                    continue  # (its own examples)
                try:
                    text = open(path, encoding="utf-8").read()
                except (OSError, UnicodeDecodeError):
                    continue
                for m in CITE.finditer(text):
                    got.setdefault(m[1], []).append(os.path.relpath(path, root))
    return got


LABELS = os.path.join(ROOT, "data", "labels.json")


def data_cites(labels_path=LABELS):
    """(Stage 1510) {id: [where]} for the works the data itself cites outside sources.json: each of data/labels.json's
    rules by its `refs` (the compendium's labels: their rule and its works side by side), and the rules that cite none."""
    got, bare = {}, []
    try:
        labels = json.load(open(labels_path, encoding="utf-8")).get("labels", [])
    except (OSError, ValueError):
        return got, bare
    for rule in labels:
        if not rule.get("refs"):
            bare.append(f"labels.json {rule.get('id')}: a rule with no refs (the works it is from, by id)")
        for r in rule.get("refs", []):
            got.setdefault(r, []).append(f"labels.json {rule.get('id')}")
    return got, bare


def findable(item):
    """(Stage 1046) Where a reader finds the work: a DOI or URL; a journal's name with its volume or pages; for any other
    printed work, a publisher, authority or number; or, held second-hand, the work it was read through (its access
    names it: "second-hand: via ..."). An online work (a web page, a dataset, software) by its publisher, too."""
    if item.get("DOI") or item.get("URL"):
        return True
    if item.get("container-title") and (item.get("volume") or item.get("page")):
        return True
    if item.get("type") != "article-journal" and (item.get("publisher") or item.get("authority") or item.get("number")):
        return True
    access = (item.get("custom") or {}).get("access", "")
    return access.startswith("second-hand") and len(access) > len("second-hand: via x")


def whole(item):
    """What a reference lacks ([] when whole)."""
    said = []
    if not ID.match(item.get("id", "")):
        said.append(f"id {item.get('id')!r}: author, year, word (wagman1982nbs)")
    if item.get("type") not in TYPES:
        said.append(f"type {item.get('type')!r}: one of {', '.join(TYPES)}")
    if not str(item.get("title", "")).strip():
        said.append("no title")
    parts = (item.get("issued") or {}).get("date-parts") or [[]]
    if not parts[0] or not isinstance(parts[0][0], int):
        said.append("no year (issued.date-parts)")
    if not item.get("author") and not item.get("publisher") and not item.get("authority"):
        said.append("no author, publisher or authority")
    if item.get("DOI") and not DOI.match(item["DOI"]):
        said.append(f"DOI {item['DOI']!r} malformed (10.NNNN/...)")
    if not findable(item):
        said.append("not findable: a DOI or URL; a journal's name with volume or pages; a publisher, authority or number;"
                    " or, for a work held second-hand, the work it is read through")
    m = ID.match(item.get("id", ""))
    year = re.search(r"[0-9]{4}", item.get("id", ""))
    if m and year and parts[0] and isinstance(parts[0][0], int) and int(year[0]) != parts[0][0]:
        said.append(f"id's year {year[0]} is not its year {parts[0][0]}")
    access = (item.get("custom") or {}).get("access", "")
    if not any(access.startswith(a) for a in ACCESS):
        said.append(f"custom.access {access!r}: how we hold it, one of {', '.join(ACCESS)}")
    return said


def stage_of(entry):
    """The stage an entry's text names first ("(Stage N)"), or None."""
    m = re.search(r"Stage ([0-9]+)", json.dumps(entry, ensure_ascii=False))
    return m[1] if m else None


def in_grace(now=None):
    now = now or datetime.datetime.now(datetime.timezone.utc)
    return now < datetime.datetime.fromisoformat(GRACE_UNTIL.replace("Z", "+00:00"))


def problems(refs, sources, todo, text_cites, main_todo=None, warned=None, grace=False, main_cited=()):
    """Every rule's failures ([] when all hold). An entry with no refs and not on the todo list goes to WARNED instead
    while GRACE holds (the stages made before this check: they cite after it, by GRACE_UNTIL)."""
    said = []
    items = refs.get("references", [])
    ids = [i.get("id") for i in items]
    for d in sorted({i for i in ids if ids.count(i) > 1}):
        said.append(f"reference {d}: twice")
    licences = set(sources.get("licences", {}))
    for item in items:
        said += [f"reference {item.get('id')}: {w}" for w in whole(item)]
        lic = (item.get("custom") or {}).get("licence")
        if lic and lic not in licences:
            said.append(f"reference {item.get('id')}: custom.licence {lic!r} not one of sources.json's licences")
    known = set(ids)
    cited = {}
    todo_keys = set(todo.get("entries", []))
    keys = set()
    for e in sources.get("entries", []):
        k = key_of(e)
        keys.add(k)
        if "refs" in e:
            for r in e["refs"]:
                cited.setdefault(r, []).append(f"sources.json {k}")
            if k in todo_keys:
                said.append(f"todo: {k} has refs now: take it off data/references_todo.json")
        elif k not in todo_keys:
            line = f"sources.json {k}: no refs (the works it names by id; [] where it names none)"
            if grace and warned is not None:
                warned.append(f"{line}; Stage {stage_of(e) or '?'}'s: cite by {GRACE_UNTIL} (tools/references.py cite KEY IDS)")
            else:
                said.append(line)
    for r, where in text_cites.items():
        cited.setdefault(r, []).extend(where)
    for r, where in sorted(cited.items()):
        if r not in known:
            said.append(f"[@{r}] cited in {where[0]}{' and more' if len(where) > 1 else ''}: no such reference")
    for i in sorted(known - set(cited)):
        said.append(f"reference {i}: cited nowhere")
    for k in sorted(todo_keys - keys):
        said.append(f"todo: {k} is no entry of sources.json")
    if main_todo is not None:
        grew = sorted(todo_keys - set(main_todo))
        since = [k for k in grew if fields(k) & set(main_cited)]  # (Stage 1184) its data cited on main: this branch is behind
        if since and warned is not None:
            warned.append(f"todo: {since[0]}{' and more' if len(since) > 1 else ''}: cited on main since; merge main in")
            grew = [k for k in grew if k not in since]
        if grew:
            said.append(f"todo: {len(grew)} not on main's list ({grew[0]} ...): the list only shrinks; cite the entry's works")
    return said


def of_main(path):
    """Main's PATH read as JSON, or None where git cannot say."""
    r = subprocess.run(["git", "show", f"origin/main:{path}"], cwd=ROOT, capture_output=True, text=True)
    try:
        return json.loads(r.stdout) if r.returncode == 0 else None
    except ValueError:
        return None


def main_todo():
    """Main's todo list's keys, or None where git cannot say (no main, or main has none yet)."""
    kept = of_main("data/references_todo.json")
    return None if kept is None else kept.get("entries", [])


def behind_main(ref=None):
    """(Stage 1184) Whether this tree may be behind main: not on a train (land/..., main merged into it), nor where git
    says main is in it. A runner's checkout has no history to say: behind, and the train's gate holds it after."""
    if (ref if ref is not None else os.environ.get("GITHUB_REF_NAME", "")).startswith(("land/", "main")):
        return False
    return subprocess.run(["git", "merge-base", "--is-ancestor", "origin/main", "HEAD"], cwd=ROOT, capture_output=True).returncode != 0


def main_cited():
    """(Stage 1184) The data main's entries with refs name, where this tree may be behind main; else none. (By its fields
    and not by its key: a stage that cites an entry may change what it covers, as 1096 did.)"""
    if not behind_main():
        return set()
    return {f for e in (of_main("data/sources.json") or {}).get("entries", []) if "refs" in e for d in e["data"] for f in fields(d)}


def cited_refs(sources, refs, text_cites=None):
    """The references cited, sorted by id (credits.py renders them)."""
    ids = {r for e in sources.get("entries", []) for r in e.get("refs", [])} | set(text_cites or {})
    return sorted((i for i in refs.get("references", []) if i.get("id") in ids), key=lambda i: i["id"])


def names(item):
    people = item.get("author") or []
    said = [p.get("family", p.get("literal", "")) + (", " + " ".join(n[0] + "." for n in p["given"].split()) if p.get("given") else "")
            for p in people]
    if len(said) > 3:
        said = said[:1] + ["et al."]
    return "; ".join(said) or (item.get("authority") or item.get("publisher") or "")


def rendered(item):
    """One reference as a line: authors (year). Title. Container volume(issue), pages. Publisher. DOI or URL."""
    year = item["issued"]["date-parts"][0][0]
    where = item.get("container-title", "")
    if item.get("volume"):
        where += f" {item['volume']}" + (f"({item['issue']})" if item.get("issue") else "")
    if item.get("page"):
        where += f", {item['page']}"
    if item.get("version"):
        where += f" (version {item['version']})"
    link = f"https://doi.org/{item['DOI']}" if item.get("DOI") else item.get("URL", "")
    bits = [f"{names(item)} ({year}). {item['title'].rstrip('.')}" + (f" ({item['number']})" if item.get("number") else "") + "."]
    bits += [where.strip() + "."] if where.strip() else []
    bits += [item["publisher"] + "."] if item.get("publisher") and item.get("author") else []
    bits += [link] if link else []
    if item.get("accessed"):
        bits.append(f"(accessed {'-'.join(str(p) for p in item['accessed']['date-parts'][0])})")
    return " ".join(bits)


def cited_text(text, key, ids):
    """sources.json's TEXT with the entry keyed KEY citing IDS: a "refs" put last in it, its own lines kept as they are
    (one line an entry, or one a key)."""
    lines = text.split("\n")
    mark = json.dumps(key, ensure_ascii=False)
    at = [i for i, l in enumerate(lines) if l.lstrip().startswith(('{"data": [' + mark, '"data": [' + mark))
          or (l.strip() == '"data": [' and i + 1 < len(lines) and lines[i + 1].lstrip().startswith(mark))]  # (its patterns a line each)
    if len(at) != 1:
        raise ValueError(f"{key}: {len(at)} entries start with it")
    i = at[0]
    refs = '"refs": ' + json.dumps(ids, ensure_ascii=False)
    if lines[i].lstrip().startswith("{"):  # (one line)
        body = lines[i].rstrip()
        comma = body.endswith(",")
        body = body.rstrip(",")
        if '"refs": ' in body or not body.endswith("}"):
            raise ValueError(f"{key}: refs already, or not one line")
        lines[i] = body[:-1] + ", " + refs + "}" + ("," if comma else "")
    else:
        j = i
        while not lines[j + 1].strip().startswith("}"):
            j += 1
        if any('"refs": ' in l for l in lines[i:j + 1]):
            raise ValueError(f"{key}: refs already")
        lines[j] = lines[j].rstrip() + ","
        lines.insert(j + 1, lines[i][:len(lines[i]) - len(lines[i].lstrip())] + refs)
    return "\n".join(lines)


def cite(key, ids, sources_path=SOURCES, todo_path=TODO):
    text = open(sources_path, encoding="utf-8").read()
    new = cited_text(text, key, ids)
    entry = next(e for e in json.loads(new)["entries"] if key_of(e) == key)
    assert entry["refs"] == ids
    open(sources_path, "w", encoding="utf-8").write(new)
    todo = load(todo_path, {"entries": []})
    if key in todo["entries"]:
        todo["entries"].remove(key)
        with open(todo_path, "w", encoding="utf-8") as f:
            json.dump(todo, f, indent="\t", ensure_ascii=False)
            f.write("\n")


def self_test():
    sources = {"licences": {"facts": {}, "own": {}},
               "entries": [{"data": ["a.json/x"], "measured": "Wagman 1982", "refs": ["wagman1982nbs"], "licence": "facts"},
                           {"data": ["a.json/y"], "design": "ours", "refs": [], "licence": "own"},
                           {"data": ["b.json/z"], "measured": "someone", "licence": "facts"}]}
    item = {"id": "wagman1982nbs", "type": "article-journal", "title": "The NBS tables", "issued": {"date-parts": [[1982]]},
            "author": [{"family": "Wagman", "given": "Donald D."}], "container-title": "J. Phys. Chem. Ref. Data", "volume": "11",
            "URL": "https://example.org/x.pdf", "custom": {"access": "open copy (NIST)", "licence": "facts"}}
    refs = {"references": [item]}
    todo = {"entries": ["b.json/z"]}
    assert problems(refs, sources, todo, {}) == [], problems(refs, sources, todo, {})
    import tempfile  # (Stage 1510) the labels' refs: each cites its works; a rule with none is said
    with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
        json.dump({"labels": [{"id": "acid", "rule": "r", "refs": ["wagman1982nbs"]}, {"id": "salt", "rule": "r"}]}, f)
    got, bare = data_cites(f.name)
    os.unlink(f.name)
    assert got == {"wagman1982nbs": ["labels.json acid"]} and bare == ["labels.json salt: a rule with no refs (the works it is from, by id)"], (got, bare)
    assert problems(refs, sources, todo, {}, main_todo=["b.json/z", "c"]) == [], "shrunk: fine"

    def fires(what, r=refs, s=sources, t=todo, c=None, m=None):
        got = problems(r, s, t, c or {}, m)
        assert any(what in g for g in got), (what, got)
    import copy
    s2 = copy.deepcopy(sources)
    s2["entries"][0]["refs"] = ["nobody2000x"]
    fires("[@nobody2000x] cited in sources.json a.json/x: no such reference", s=s2)  # (Pack: a ref that does not resolve)
    fires("reference wagman1982nbs: cited nowhere", s=s2)
    fires("[@ghost1999a] cited in docs/x.md", c={"ghost1999a": ["docs/x.md"]})
    fires("sources.json b.json/z: no refs", t={"entries": []})
    fires("todo: a.json/x has refs now", t={"entries": ["b.json/z", "a.json/x"]})
    fires("todo: q.json/q is no entry", t={"entries": ["b.json/z", "q.json/q"]})
    fires("the list only shrinks", m=[])
    behind = []  # (Stage 1184) b.json/z, on this branch's list, cited on main since it was made
    assert problems(refs, sources, todo, {}, [], behind, main_cited={"b.json/z"}) == [], "a branch behind main is not failed"
    assert behind == ["todo: b.json/z: cited on main since; merge main in"], behind
    assert fields("x/{a,b}/{c,d}") == {"x/a/c", "x/a/d", "x/b/c", "x/b/d"} and fields("x/y") == {"x/y"}
    wide = {"licences": sources["licences"], "entries": sources["entries"][:2] + [{"data": ["b.json/{y,z}"], "licence": "facts"}]}
    assert problems(refs, wide, {"entries": ["b.json/{y,z}"]}, {}, [], [], main_cited={"b.json/z"}) == [], "main cites part of it"
    assert problems(refs, sources, todo, {}, [], [], main_cited={"q.json/q"}), "a key main has not cited: still fails"
    assert problems(refs, sources, todo, {}, [], []), "on a train (main_cited none): still fails"
    assert not behind_main("land/train-2") and not behind_main("main"), "a train has main in it: held in full"
    for bad, what in (({"DOI": "doi:10.1/x"}, "malformed"), ({"type": "blog"}, "type 'blog'"), ({"title": ""}, "no title"),
                      ({"issued": {}}, "no year"), ({"author": []}, "no author"), ({"id": "Wagman82"}, "id 'Wagman82'"),
                      ({"custom": {"access": "somehow"}}, "custom.access"), ({"URL": "", "container-title": ""}, "not findable"),
                      ({"issued": {"date-parts": [[1983]]}}, "id's year 1982 is not its year 1983"),
                      ({"custom": {"access": "open copy", "licence": "free"}}, "custom.licence 'free'")):
        broken = {"references": [dict(item, **bad)]}
        fires(what, r=broken, s=sources if "id" not in bad else s2)
    fires("reference wagman1982nbs: twice", r={"references": [item, item]})
    journal = {k: v for k, v in item.items() if k != "URL"}
    assert findable(journal) and not findable(dict(journal, **{"container-title": ""}))
    assert findable(dict(journal, **{"container-title": "", "custom": {"access": "second-hand: via Linke 1965, vol. II"}}))
    assert not findable(dict(journal, **{"container-title": "", "custom": {"access": "second-hand"}}))
    assert findable({"type": "webpage", "publisher": "Fluke"}) and not findable({"type": "article-journal", "publisher": "X"})
    assert rendered(item) == "Wagman, D. D. (1982). The NBS tables. J. Phys. Chem. Ref. Data 11. https://example.org/x.pdf"
    assert [i["id"] for i in cited_refs(sources, refs)] == ["wagman1982nbs"] and cited_refs(s2, refs) == []
    many = dict(item, author=[{"family": n} for n in "ABCD"])
    assert names(many) == "A; et al."
    assert CITE.findall("as [@wagman1982nbs] and [@iso1998borosilicate] say, cited as [@id]") == ["wagman1982nbs", "iso1998borosilicate"]
    one = '\t"entries": [\n\t\t{"data": ["a.json/x"], "licence": "facts"},\n\t\t{\n\t\t\t"data": ["b.json/{y,z}"],\n\t\t\t"licence": "own"\n\t\t}\n\t]'
    three = '\t\t{\n\t\t\t"data": [\n\t\t\t\t"c.json/q",\n\t\t\t\t"c.json/r"\n\t\t\t],\n\t\t\t"licence": "own"\n\t\t}'
    assert cited_text(three, "c.json/q", []) == three.replace('"licence": "own"', '"licence": "own",\n\t\t\t"refs": []'), cited_text(three, "c.json/q", [])
    two = cited_text(cited_text(one, "a.json/x", ["wagman1982nbs"]), "b.json/{y,z}", [])
    assert two == '\t"entries": [\n\t\t{"data": ["a.json/x"], "licence": "facts", "refs": ["wagman1982nbs"]},\n\t\t{\n\t\t\t"data": ["b.json/{y,z}"],\n\t\t\t"licence": "own",\n\t\t\t"refs": []\n\t\t}\n\t]', two
    for k in ("a.json/x", "q.json/q"):
        try:
            cited_text(two, k, [])
            raise AssertionError(k)
        except ValueError:
            pass
    warned = []
    assert problems(refs, sources, {"entries": []}, {}, warned=warned, grace=True) == [] and len(warned) == 1, warned
    assert "Stage ?'s: cite by 2026-12-26" in warned[0], warned
    staged = copy.deepcopy(sources)
    staged["entries"][2]["measured"] = "(Stage 881) someone"
    warned = []
    problems(refs, staged, {"entries": []}, {}, warned=warned, grace=True)
    assert "Stage 881's" in warned[0], warned
    fires("sources.json b.json/z: no refs", t={"entries": []})  # (after the grace: fails)
    utc = datetime.timezone.utc
    assert in_grace(datetime.datetime(2026, 12, 25, 23, tzinfo=utc)) and not in_grace(datetime.datetime(2026, 12, 26, 1, tzinfo=utc))
    print("references: self-test ok")
    return 0


def main(argv):
    if argv[:1] == ["--self-test"]:
        return self_test()
    refs, sources, todo = load(REFERENCES, {"references": []}), load(SOURCES), load(TODO, {"entries": []})
    if argv[:1] == ["cite"] and len(argv) == 3:
        cite(argv[1], [] if argv[2] == "-" else argv[2].split(","))
        return 0
    if argv[:1] == ["todo"]:
        print(len(todo.get("entries", [])))
        return 0
    warned = []
    cites, bare = cited_in_text(), []
    data, bare = data_cites()  # (Stage 1510) and the labels' refs
    for r, where in data.items():
        cites.setdefault(r, []).extend(where)
    said = bare + problems(refs, sources, todo, cites, main_todo(), warned, grace=in_grace(), main_cited=main_cited())
    for w in warned:
        print(f"WARNING references: {w}")
    warned = [w for w in warned if not w.startswith("todo:")]
    if warned:
        print(f"WARNING references: {len(warned)} entries without refs, warned until {GRACE_UNTIL}; they fail after it")
    for s in said:
        print(f"!! references: {s}")
    print(f"references: {len(refs.get('references', []))} works, {len(todo.get('entries', []))} entries left to migrate"
          + ("" if not said else f"; {len(said)} problems"))
    return 1 if said else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
