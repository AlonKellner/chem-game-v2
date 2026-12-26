# Stage 1516: a merge loses no line, and a gate just asked is waited for

Ledger Q-21 and Q-15 (QA). Watch's assignment: "one function in land.py beside merges_said", run among the quick
checks and by `make conflicts`, replayed over main's merges before it fails anything; the driver mended first.

## Q-21: what happened

1475's merge with main (522e18c66) had no conflict in `native/CMakeLists.txt`, yet it kept one `    endforeach()` of two.
Each side had added a `foreach(...)` block ending in one. The branch's gate then failed at CMake's configure
("CMakeLists.txt:1534 (endif)"), nine minutes into a runner.

The cause is the repository's own merge driver, not git. `native/CMakeLists.txt`, ARCHITECTURE, REQUIREMENTS,
DATA_SOURCES, ROADMAP and GAME_SPEC merge through `added` (`tools/merge_added.py`). It resolved a place both sides
added to as `first + [l for l in then if l not in first]`. That drops every line of the second side that the first
side's block holds anywhere: a shared closing line, a brace, a blank line.

## The driver (`tools/merge_added.py` `combined`)

Watch's rule:

- Two blocks that are the same whole: kept once. So is one that holds the other whole, in order and together.
- That holding needs a line of the smaller block to say something of its own (`merge_added.holds`, the one rule
  the driver and the check share). A blank line, a line with no letter or digit (`}`), or one that only closes a block
  (`endforeach()`, `fi`, `done`) never makes a block held. Watch found this hole: a lone `endforeach()` one side added,
  held inside the other's block, was dropped, and the check had the same exemption.
- Otherwise both blocks are kept whole, a shared last line kept twice.
- One line of the second side is dropped for being in the first only in a list whose every line stands alone. Such a
  list is named by its path in `.gitattributes`, with the attribute `added-lines`, and never guessed. Today these are
  `docs/roadmap/REQUIREMENTS.md` and `docs/roadmap/ROADMAP.md`.
- A blank line is never what makes two blocks "the same", and in such a list it is never dropped.

Self-test: a lone `endforeach()`, `}` and blank line held in the other side's block are kept both times; two blocks ending in `endforeach()` keep both (this failed before the mend); blank lines between rows are
kept; a block inside the other's is kept once; and a list's shared row is kept once, but only where `added-lines` is set.

### An old copy of the driver

The drivers run from a copy in the git directory that every worktree shares (`.git/chem-drivers/`), not from a
worktree's `tools/`. Every `make` runs `tools/setup_git.sh`. Since Stage 1144 it installs main's copy
(`git show origin/main:tools/merge_added.py`), whatever the worktree holds. So the mended driver replaces the old one
in every session at the first `make` after this stage lands and `origin/main` is fetched. Until then a branch merges
with the old one, and the check below names any line it drops. To install it at once: `git fetch origin main && make
-n >/dev/null` in any worktree.

## The check (`tools/land.py` `merge_losses`)

For a merge commit M with parents P and Q, it takes:

- the base git's merge used: with more than one merge base (a criss-cross of merges), git's virtual base, the bases
  merged first. A merge whose bases conflict is not judged.
- each file both parents changed that:
  - merges again with no conflict,
  - has no driver of its own making (`tables`, `golden`, `keep`, `budget`, `records`, `pending`, `changelog`: their
    merges have checks of their own), and
  - M holds exactly as the drivers' merge writes it. A file whose author wrote it by hand after the merge is their
    choice, for example a stacked branch's older copy of a stage dropped for main's.

Not covered: a line lost by a driver of its own making. Each is held by its own check:
  - `tables`: the data's merge by value, checked by `check_sources` and the tables' tests;
  - `golden` and `keep`: the golden records, held by verify-check on the merged build;
  - `budget`: the shader's budgets, written again and held by `check_shader_budget`;
  - `records` and `pending`: the experiments' records, made again on the merge and held by the records' checks;
  - `changelog`: held by `lint_changelog` (ctest `changelog_form`).

Each side's added blocks are owed to M's diff against the other side. A block the other side's file already holds whole
is owed once, and is held by the other side.

`merges_lost` (ctest `merges_keep_lines`: `tools/land.py merges-lost ROOT`) holds every merge on the branch since main to
this. A line the tip holds more copies of than the merge left has been put back, so it is mended. It is among the quick checks (1477) with no change to them: they read
ctest's list.

`make conflicts B=stage-N` says the same of the trial merge with main: `merge: !! ... lost N line(s) ...`, exit 1.

Self-test (`self_test_1516`), in a scratch repository whose driver writes what the test says:
- a driver that kept one `end` of two is named;
- a driver that dropped a lone `endforeach()`, `}` or blank line, held in the other side's block, is named
  (`self_test_1516_lone`);
- one that kept both is not;
- the lossy text written by hand after a whole merge is not;
- the branch at the lossy merge fails `merges_lost`, and passes once the line is put back.

On this repository: 1475's merge 522e18c66 names `    endforeach()` from both sides. 1475's tip (0172715261), which
put it back, passes.

## The replay (main's last 200 merges)

The replay ran over every merge reachable from main's tip (`50db5b5a1`, 2026-12-25 23:50 UTC; 216 s on this machine).
Two merges of 200 are named, both for blank lines:
- 3a35f4a48 (Stage 1275's merge with main): two of `docs/DATA_SOURCES.md`;
- b79008f7e (Stage 1367's merge of stage-1411): two of `GAME_SPEC.md`, found once a lone blank was no longer held (the
  first replay, before that rule, named only the first).

The old driver's blank lines were found by their own trace: a heading with no blank line before it. There were 11 in
DATA_SOURCES and 3 in GAME_SPEC (§13.24, §13.26, §20). They are put back here. CommonMark draws such a heading all the
same, so nothing read wrong.

A first, broader pass flagged more. It counted every file and judged the merges by one merge base. Its other flags were
of three kinds:

- **Hand-written files** (the check now leaves these to their author). Four texts it flagged are gone from main today,
  and each was replaced by the very stage whose merge dropped it:
  - 1391's "the screen that draws it comes after", dropped by 1404, which draws it;
  - 1228's drag words, dropped by 1248, which carries a dragged item;
  - 1240's "no screen draws runs yet", dropped by 1254, which draws them.
- **Criss-crosses of merges**: lines both sides held, judged against one of two merge bases. The check now uses git's
  virtual base.
- **Conflicts resolved by hand**: never judged.

It is set to fail: its only flags on main's last 200 merges are the blank lines mended here, and 1475's merge fails it.

## Q-15: a gate just asked reads "none"

1481's `make remote-check` asked its gate, read "none" (GitHub had not yet listed the run) and failed at once. Asked
again, the same run was found and had passed. `gate_outcome` waits while the state is queued or running. Now it also
waits while it is "none", for `NONE_GRACE_S` (60 s), polling every 15 s, before it believes "none".

Self-test: "none" twice, then running, then ok, is ok (the old loop returned 1 at the first "none"). "None" throughout
ends at 60 to 120 s of the test's clock.

A "none" that stays past the grace is no gate failed: its last line says NOT ASKED and the code is Stage 1481's
`NOT_ASKED` (4), as Watch asked; 1481 landed first, so this stage makes it so.

## What it changes

No game, no record, no digest. `tools/merge_added.py`, `tools/land.py`, `tools/remote.py`, `.gitattributes` (the
`added-lines` lists), `native/CMakeLists.txt` (ctest `merges_keep_lines`), `docs/WORKFLOW.md`, `docs/ARCHITECTURE.md`.

## Mended after its sign-off: a train's shallow checkout

1516 was signed (request 1592) and rode train 3639d5350, which failed on it (run 51882312604). A train's shards check out
one commit (`fetch-depth: 1`). There `merges_keep_lines` said "a shallow checkout: nothing to read" and exited 77. The
commit gate checks out the whole history to merge main, so it never met this. The full gate counts a skip as failed,
and Watch's word was that a pass there would have been silent just where merges are made.

Now a shallow checkout reads its history first:
- it fetches main to the depth `MERGES_DEEPEN` (500 commits; its environment's word, if any), and deepens HEAD by as
  many;
- a merge whose parents still have no common base fails plainly: "cannot be read ... MERGES_DEEPEN=N reads further";
- with no main at all, it fails too. It never skips.

The self-test clones the scratch repository at one commit: deepened by 50 it names the lost line; deepened by 1 it
fails as "cannot be read". The old code fails this test, because it returned 77.

Its time: the probe (a whole merge with the drivers) now runs only for a merge in which both sides changed a file
left to judge. The drivers' own files are left out first, in one `check-attr` call. On the failed train's tip, 11
merges take 7.5 s (Watch measured 12.7 s before), about 0.7 s a merge.

