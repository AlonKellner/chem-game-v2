# TDD 1269: the smooth blame searches what is new

Tooling only: no behaviour of the lab, no limit of a test, no schedule and no record moves.

After a red walk of main, `smooth-blame.yml` builds and walks earlier commits to find the land that made each row (Stage 657). It was
made for the few rows that a day's lands bring. Main has about 200 standing, and each search took them all: the six searches from 12-23 03:40
to 12-24 10:00 were all cancelled. 51561068820's three jobs ran to their limit of 5 h 40 min, 1,023 runner-minutes, and placed 0 of
214 rows (found by Watch).

| Phase | What | Test |
|---|---|---|
| 1 | `smooth_blame.py plan_rows`: a row is `standing` where the walk before that judged its experiment had it | `smooth_blame.py --self-test` |
| 2 | `to_search`: the experiments of the other rows alone; none where they are more than twelve (`BLAME_EXPERIMENTS_MOST`). Each row left says why, in `blame.json` as in the summary, which counts the standing ones by experiment | the same |

**On the last four walks** (`plan` run on each, nothing built):

| Walk | rows | standing | new | of experiments | searched |
|---|---|---|---|---|---|
| 51433215016 | 192 | 191 | 1 | 1 | 1 |
| 51493504968 | 207 | 187 | 20 | 4 | 4 |
| 51547666528 | 214 | 208 | 6 | 2 | 2 |
| 51606771943 | 198 | 157 | 41 | 16 | none |

What is lost: a standing row is no longer searched for by itself, and none of them was found when it was. Asked for by name (a push to
`smooth-blame/ID`, or the workflow's `ids`), an experiment's rows are searched, the standing ones too. That a search of a few experiments ends
within its limit is not shown yet; the next red walk shows it.
