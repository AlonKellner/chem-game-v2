# TDD 1938: the reads after landing reach the audit, and a landing is a fix only where it says so

Tooling only. Decision 5 of the audit of 2027-01-02, given to Watch by the Judge, with the recount that the audits of 2026-12-31 and 2027-01-01 decided (idea 24). On Stage 1924.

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

`strategies.jsonl` had six begun and three ended, by `review_audit.py strategy`.

Tests: `landing_kind.py --self-test` (the subjects above); `review_audit.py --self-test`: `read_since`, and the two new columns in the trend's row.
