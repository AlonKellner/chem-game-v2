# TDD 1938: the reads after landing reach the audit, and a landing is a fix only where it says so

Tooling only. Decision 5 of the audit of 2027-01-02, given to Watch by the Judge, with the recount that the audits of 2026-12-31 and 2027-01-01 decided (idea 24). On Stages 1924 and 1927.

## The reads after landing

No review is bought before a landing since 2026-12-31 (Stage 1786); a landing is read after it (Stage 1788). The audit did not see those reads: it compared each stage it looked at with "no review", though 54 had been read.

- `AUDIT/landed.jsonl`, `AUDIT/landed_findings.jsonl`: the two records, copied as the others are, the names of people taken out.
- `AUDIT/landed_reads.tsv`: a line a stage read: when, whose, by which model, the lines read, its share of the dollars, its blockers, majors and minors, and how many are open, mended and refuted.
- The comparison of a looked stage is given what the read after its land found, each finding with its fate.

## The count

`tools/landing_kind.py` called a stage a fix for any of "red", "wrong", "fail", "leak", "broke", "restor", "put back". Three approved game stages of 12-30 and 12-31 were counted so: 1760 ("Only the red"), 1758 ("began
within and broke"), 1772 ("lost red"). Now only words that say a landed stage is mended: fix, fixes, fixed, fix forward, mend, mends, mended, repair, repairs, repaired, bug, regression, broke main, known
failure, finding C-, ledger X-. ("Repair" and "bug" are kept beyond the audit's list: 1894 says "A repair" of itself, and it is one.) A mend whose subject has none of these words counts as the game's; `fixes.tsv` still names it where it names its stage.

- `landings.tsv` and `trend.tsv` say which non-fix game landings changed words alone: of the game's own files only the puzzles', tutorials', labels' and names' data, and there only lines whose value is a sentence. A number, an id or a thing on a bench is more than words.
- `trend.tsv` has the count by the rule before beside the new one. That column goes after 2027-01-09.
- **The figure rises by the recount alone.** By day, old and new: 12-28 19 and 21, 12-29 17 and 21, 12-30 7 and 8, 12-31 24 and 28, 01-01 30 and 37. It is no gain.

## What a train may not leave out

The Judge, 2027-01-02. Train e10e3211f failed on `verify_golden.alum.3`. Made again as ac608ea5d, its gate was green, and no shard had run that test: it was left out for its time. A train's tip names the records that
its branches change (`Gate-Must:`, Stage 814), and entries that a train failed on are owed by its branches (Stage 841). Both missed it: no branch had changed alum's record, a merge had put its points in doubt; and a train
that fails on golden records alone is made again before its failures are kept.

- The experiments whose points a merge puts in doubt, or whose records it marks, are named on the tip (`doubted`).
- The golden parts a train failed on are owed by its branches before it is made again (`records_moved`), so each later train that carries one of them runs them until one passes.

`strategies.jsonl` had six begun and three ended, by `review_audit.py strategy`.

## A parted play's debt over a new cut

The same train made alum's points again, and every part of it came out with no `owed`. Its last part, whose goal was 155 steps in a sample at 100x, stood at 1691 as if that were its goal. `check_pace.py --update` dropped a parted
play's old parts whenever its whole was made again, so `--make-parts` found nothing to hold the new ones to.

- The old parts now wait beside the whole (`parts_before`) until the new ones are made.
- A new part that lies within an old one that owed (by their samples) keeps that one's ceilings and its why; its own figures are what is owed. On the train's own figures this gives alum's last part back: 155 to reach, 1691 owed.
- A new part across a border of the old ones cannot be compared with them. That is said, and the whole's debt alone holds it (alum's parts 1 and 2).

Tests: `check_pace.py --self-test` (`self_test_1938`; fails without the change); `train.py --self-test`: 367 (a tip with no record changed names the two in doubt; fails without the change), 618 (what is owed), 841; `landing_kind.py --self-test` (the subjects above); `review_audit.py --self-test`: `read_since`, and the two new columns in the trend's row.
