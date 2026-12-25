# TDD 1268: the SM1 alarm reads the newest walk only, and a search that never ends is told

A red smoothness walk on main starts `smooth-blame.yml`, which searches for the land that made each row, and `tools/alarms.py` puts the rows
to the inbox by their owners. On 2026-12-24 at 21:33 the inbox was asked about 13 rows of 2026-12-22 02:06 (request 1240): every search since
had been cancelled at its limit of 5 h 40 min, three runners each, so the alarm went on reading the last one that had ended.

- `smooth_alarms`: an attribution counts only where it is of main's newest finished walk. A red walk with none stays the ledger's row
  (`main_red:smooth`), with its owner. A row marked `standing` (Stage 1269: the walk before had it too) is not told again, and new rows that
  no search placed are told with the reason.
- `tools/errors.py`: `smooth-blame` is among the workflows that must finish (`FINISH_H`, 30 h). Tried on GitHub's runs of that evening: no run
  finished for 60.9 h, 6 cancelled since. `samples`, main's daily check at every sample, is among those whose failure is told
  (`MAIN_WORKFLOWS`): it failed that morning on `next_body.8`, which was known (Screen's), and the ledger did not say so.

What the search costs, and what it searches, is Gate's stage.

Self-tests: `tools/alarms.py --self-test` (an older walk's rows; the run's id as text), `tools/errors.py --self-test`.
