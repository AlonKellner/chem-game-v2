# TDD 306: one gate per stage (Stage 306)

The user asked on 2026-12-08 for a stage's whole path, done to landed, to be faster, taking the manual test as
seconds ("Let's try all of those ideas"); then, the same day: "prefer using trusting stages over waiting, and resolve
issues as new stages with fixes instead of reverting". This is the second of Stages 305-310.

**Bit:** tooling and the workflow's text only. Every digest, record and session stays as it was.

## 1. What was found

- **A stage had two full gates.** Before its sign-off, `make pre-land` merged main and waited for CI's full gate on
  the merge (15-30 min); at the sign-off, the train merged it again on main's newer tip and ran CI's full gate once
  more (19-53 min). Only the second gates what lands: main moves between them most of the time, and a pre-land under
  the train is made once (Stage 285), so the first was spent on a merge that never lands (Stage 285 measured 32 % of
  CI's runner-hours on such pre-lands). The pre-land was in the workflow's step 6, so the user's look waited on it.
- **The train already lands without a pre-land.** `make land` queues a signed-off branch whatever its pre-land; the
  train merges, versions and gates it on its own (Stage 276). The pre-land's one use left was to find a failure before
  the user looked, which the commit gate and CI's gate on each push already do for the branch's own change.
- **A merge's CHANGELOG stopped lands twice on 2026-12-08.** Stage 299's entry, put by hand below two newer versions,
  ended the conductor; then Stage 297, which had merged 299's branch, carried a copy of 299's Unreleased entry onto
  the train after 299 had landed, and the lint refused it ("Stage 299 heads a second entry"). Stage 318 made either a
  branch's own failure; neither needs a person.
- **The train's local tier came before CI's gate.** Over the 18 trains in `land/train.log`, the fast tier on the
  train's tip took 52-301 s (median 80 s, mean 110 s) before CI's run was pushed.

## 2. The design

- **The workflow** (CLAUDE.md, Stage Workflow 5 and 6; `docs/WORKFLOW.md` "Landing"): the user looks once `make
  play-ready` is done; at the sign-off `make land`, in the background, queues the stage; the train's CI full gate is
  the stage's one full gate. `make pre-land` stays, optional: for a stage whose merge with main is in doubt. Trusted:
  a train's failure is fixed on the branch and queued again with no new sign-off (as before, Stage 276); a failure
  found on main after a land is fixed forward by a new stage, never by a revert (the user's rule).
- **The train settles CHANGELOG.md** before it gives a stage its version (`land.settled_changelog`, in
  `versioned_texts`, so the pre-land's check and a land alone see the same): an Unreleased entry that is word for word
  a versioned one of its stage is dropped (the copy a merge of another unlanded branch brought); the stage's own
  Unreleased entry goes first; a blank line after every entry (a union merge joins two entries with none: 106 such
  places on main, put right once here). Each is said in the train's log. A second entry of a stage that is not a copy
  is still refused, the branch left out with its hint (Stage 318).
- **The train's local tier beside CI's gate** (`train.gates`): the fast tier runs on a thread while CI's run is
  pushed and waited for. Both pass: CI's verdict. The local tier fails: CI's wait ends at its next poll, its run is
  cancelled (at most its build job spent) and the train fails as before; a tier that cannot run is a failed one.

## 3. Tests

- `tools/land.py self-test`: a merged copy dropped, said; the stage's own entry moved first, said; a stage's second
  entry that is not a copy left, refused by the lint; a well-formed changelog unchanged; two entries with no blank
  line between them settled.
- `tools/train.py --self-test`: the refusal case is now one settling cannot fix (an edited copy); the gates side by
  side: both pass; the local tier fails while CI runs (CI's wait ended, its run cancelled); fails after CI passed
  (nothing cancelled); a tier that raises.

## 4. Measured

- The local tier before CI's push, 18 trains: median 80 s, mean 110 s, at most 301 s: what each train now saves.
- A stage's CI full gates: two (pre-land, train) to one.

## Open
