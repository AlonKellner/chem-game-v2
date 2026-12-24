# Stage 1040: the works the game cites, in one registry

The user, 2026-12-23, through the inbox: citations kept in one central place, read by the game's credits. The design was
asked of the inbox first (request 876, answered A, with three additions), and Pack, who built Stage 674's licences, was
consulted (three suggestions, all taken).

## What

- `data/references.json`: one CSL-JSON item a work (the format citeproc, Zotero and Pandoc read), under `references`.
  Each has a stable id, author year word (`wagman1982nbs`), a CSL type (journal article, report, book, chapter, standard,
  dataset, software, thesis, web page and a few more; databases and tools as dataset or software, with a version or an
  access date), its authors or publisher or authority, year, title, where it is (container, volume, issue, pages,
  number), a DOI or URL. CSL's `custom` field holds:
  - `access`: how we hold the work (an open copy, an archive.org mirror, the abstract only, second-hand through another
    work, a maker's sheet, a database);
  - `licence`: the work's default terms, one of `data/sources.json`'s licences. An entry's own `licence` wins (Pack: one
    work can give free facts and also a figure under other terms).
- `data/sources.json`: each entry gets `"refs": [ids]` beside its free text, which stays. `"refs": []` says it names no
  work. The inbox's rule: every entry that names a work cites its id, whatever its kind; an estimated or design entry
  that borrows from a work cites that work too. Docs and code cite `[@id]`.
- `data/references_todo.json`: the entries with no `refs` yet, 763 at this stage. It only shrinks.
- `tools/references.py` (ctest `references`, and `references_self_test`) checks that:
  - every cited id resolves, whether in sources.json or as `[@id]` under docs/, native/, tools/ or the Godot scripts;
  - every reference is cited somewhere;
  - each reference is whole: an id of the right form, a known type, a title, a year, an author, publisher or authority,
    a well-formed DOI, a DOI or URL (a book, standard, thesis or chapter may have neither), a known access, and a
    licence that exists;
  - every entry has `refs` or is on the todo list;
  - the todo list names only entries that exist and have no `refs`;
  - the todo list holds nothing origin/main's lacks (where git can say).

  So the check is strict on all new work from today, and loosens nothing.
- `references.py cite KEY ID[,ID]` (`-` for none): a migration's tool. It writes the entry's `refs` into sources.json,
  keeping its lines as they are, and takes the entry's key off the todo list.
- `tools/credits.py`: `data/CREDITS.md` gains a References section, the cited works sorted by id, one line each (Pack:
  deterministic, so credits_drift holds it). `uncredited` still checks the free text until a batch is migrated.
- `make efficiency`'s line ends with "references to migrate N" (main's todo list), so the inbox can see it fall.
- `CITATION.cff`: how to cite the game itself.
- The C API (`chem_references_json`, embedded at build) waits for the credits screen.

## The grace for stages already made

The first train failed: Stage 881 (foam) had landed an entry without `refs`, and Watch counted 16 queued branches adding
about 160 more. The inbox asked for Watch's option A, after the user's rule warn, don't refuse:
- an entry that has no `refs` and is not on the todo list is a WARNING until 2026-12-26 01:00 UTC
  (`GRACE_UNTIL`), and a failure after it;
- each warning names the entry and the stage its text names, so its owner sees it at once.

A branch made after 1040 lands cites from the start (docs/WORKFLOW.md, "Works are cited by id"). 881's entry cites
Thakore et al. 2021 here.

The self-test checks the warning (with and without a stage named), the failure outside the grace, and the date's edge.

## The first entries

Two works: the NBS tables (Wagman et al. 1982, J. Phys. Chem. Ref. Data 11, Suppl. 2) and ISO 3585 (borosilicate glass
3.3; held second-hand, through the makers' sheets that quote it). They are cited by the 13 entries that name them and no
other work:
- the 11 NBS-tables-only entries (species' thermo rows, Stages 64 to 898);
- two ISO 3585 entries (`sound.json/wall`, `instruments.json/walls_g_cm3/glass`).

Entries that name these works alongside others stay on the list for their batches. The registry's own values (volumes,
years) are the works' facts, so `references.json/references/**` has its own entry, "own".

## Migration

One stage per batch of about a hundred entries, one DATA_SOURCES section at a time. A sonnet subagent proposes the
references from each entry's free text; I verify them; DOIs are checked against Crossref's public API (sent with a
generic User-Agent, no personal details). Each migration states its count, and the todo list's length in its land. The
user's paper cache stays out of the repository.

## Self-tests

- `references.py --self-test` fires on a corrupted registry for each rule: a ref that does not resolve (Pack's case), a
  reference cited nowhere, an `[@id]` in a doc, an entry neither cited nor listed, a listed entry with refs, a listed key
  that is no entry, a list that grew, each missing field and a malformed DOI, and a reference given twice. It also
  checks the rendered line, the cited set, and `cite` on a one-line and a multi-line entry (and its refusals).
- `credits.py --self-test`: the References section sorts by id.

Tooling and data provenance only: no number in data/ changes, no behaviour of the lab, no record moves.
