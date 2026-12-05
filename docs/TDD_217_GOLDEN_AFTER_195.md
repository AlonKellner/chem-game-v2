# TDD 217: The golden records made again after Stage 195 (Stage 217)

A fix to main (`docs/WORKFLOW.md`: "fix it on a branch and land the fix"). Stage 204 kept each experiment's strict run
as a golden record (`bench/verify/`), and made them on a build that did not yet hold Stage 195 (a gas's share of a
step 6 %, not 2 %: an approved behaviour change), which landed beside them. On main 14 of the 72 records moved beyond
their readings' resolution, so their `verify_golden` entries failed and every land's checks with them.
**Bit:** no code changes; 14 records made again (28 files); every other digest, record and format as it was.

## 1. The evidence

- **All of it Stage 195's.** Main with Stage 195's merge reverted (`git revert -m 1 5b579cf6d`, nothing else) plays
  all 14 to their records digest for digest. f8 found the same for hydrate and carbonate with the old share.
- **Nearer the truth, where it was measured** (f8, against a tenth of the step, `LAB_GUIDE_SCALE=0.1`): hydrate's dish
  at "Until it is white" 438.6 C recorded, 488.8 now, 494.3 at short steps; carbonate's 501.83, 502.65, 501.53.
- **What moved** (`ctest -R verify_golden` on main a1d6c5cd6; readings beyond their resolution, and the most):

| Experiment | Readings moved | The most (resolutions) | Where |
|---|---|---|---|
| alum | 2,688 | 1,806 | the ice bath: 31.8 g of ice at step 28, 13.8 recorded |
| ammine | 5,270 | 698 | the dilution's water, 247.8 g, 254.8 recorded |
| carbonate_curve | 748 | 644 | the burette's fill: 6.4 g more in the acid's flask |
| hydrate | 64 | 502 | the dish's temperature as its water leaves (above) |
| antacid | 575 | 416 | the burette's fill: 4.2 g; the flask's pH 9.05, 9.75 recorded |
| copper_cycle | 1,022 | 181 | |
| vacuum | 171 | 172 | |
| activity_series | 943 | 74.9 | |
| siphon | 107 | 9.5 | |
| carbonate | 28 | 8.15 | the dish (above) |
| quota | 532 | 5.07 | |
| demo | 876 | 1.61 | |
| vapour | 76 | 1.57 | |
| magnesium_oxide | 76 | 1.48 | |

- The large moves are where a step ends on a check over a pour or a melt (a burette filled by hand until its mark, a
  bath's ice as a step's time passes): a longer gas step moves the moment the check holds, and what was poured by
  then. Every run still passes its tutorial and its report.
- **The user's approval** (2026-12-05, in this session): "Approve, re-record": hydrate and carbonate, and any other
  record the full check finds moved by Stage 195 alone, listed here.

## 2. What was done

- `chem_tool verify ID --record bench/verify --approved` for the 14, on main; `ctest -R verify_golden`: all 72 pass.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 217.1 | The cause (main without 195), the 14 made again, all 72 checked, land | Done |

## Open

- **A stage that moves a behaviour re-records the golden records** (`make verify-record`) before it lands, as it does
  the sessions'; a land does not replay the catalogue (Stage 204's choice), so main's verification is where a missed
  one shows. Stage 195 landed before the records did, so neither saw the other.
