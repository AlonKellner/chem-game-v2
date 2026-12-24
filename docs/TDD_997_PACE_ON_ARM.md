# TDD 997: the pace counted on GitHub's ARM runners

No behaviour of the lab, no limit and no record moves. Nothing refuses yet: the new job only reports.

What an experiment costs is held by the instructions its samples retire (Stage 676), which only the Mac counted: Stage 676
tried an AMD runner, which has no counter a job may read. In the 24 hours to 2026-12-23 18:20 the Mac ran `pace-hold` and
`pace-parts` 173 times, 228 minutes, and they waited 418 more for its slots. A slow branch was found on main, after its land.

**Measured, 2026-12-23** (runs 51387847458 and 51401823590). ARM runners (Neoverse-N2 and V3) count, three of three; an Intel one
did, two AMD ones did not. All 87 short experiments on two ARM machines (clang 20) and on the Mac (Apple clang 21), one commit:

| | |
|---|---|
| steps, samples | the same on all three, every experiment |
| one ARM machine against the other | 0.005 % apart in the median; 85 of 87 within 1 %; `manometer` 1.8 %, `boiling_point` 4.6 % |
| ARM against the Mac | 0.92 in the median, from 0.77 (`spectra`) to 1.005 (`isopycnic`) |
| ARM against `data/pace.json` as it is | none over the 25 % margin |
| time | build 5 to 8 minutes with no compiler cache, the experiments 4 to 5.5 |

Held to the records as counted, a slowdown of 36 % would pass in the median experiment and one of 63 % in `spectra`. So each
count is first divided by its experiment's own ratio (the inbox's answer to q853, (a)): `data/pace.json` stays the one limit,
its margin as it is.

| Phase | What | Test |
|---|---|---|
| 1 | `lab/work.hpp`: on Linux the processor's counter (`perf_event_open`, this process and its threads, outside the kernel), where the machine has one and allows it; elsewhere the thread's CPU time as before | the runs above |
| 2 | `check_pace.py --hold TOOL --arm`: counts over `tools/ci/pace_arm.json`'s ratios; an experiment with none is named and held to nothing. `--ratios` writes the table, with both compilers' names | `check_pace.py --self-test` |
| 3 | `pace-arm.yml`: after a land on main that can move a count, reports only. No branch runs it: there the Mac's hold stands (Flow's `LAND_PACE_BRANCH`), and never both | |

**Measured on this stage's own code** (run 51405698344, a Neoverse-N2, and the Mac at 965b28e95). One machine twice: 0.009 %
apart in the median of 332 counts, 95 of 100 within 0.7 %, the worst `boiling_point` 3.8 % and `manometer` 2.5 %. The 18 long
ones and parts count 0.94 of the Mac's in the median (0.91 to 0.995), the short 0.92 (0.70 to 0.99). The short take 5.3 minutes, the
long 6.1. `tools/ci/pace_arm.json` holds the 101 rows. GitHub bills these runs nothing (its `timing`: 0 ms; the repository is public).

**A planted slowdown** (run 51411611083, scratch): three tenths of each sample's own work done again for nothing, 1.300 times in the
median. Of the 83 short experiments that play to their end:

| Counted on | Over the 25 % margin |
|---|---|
| the Mac, no plant | 4, each with its `owed` (Stage 591) |
| ARM by the ratios, no plant | the same 4 |
| the Mac's counts times 1.3 | 70 |
| ARM by the ratios, planted | 69 of those 70, no other; `boiling_point` missed, the least steady |
| ARM as counted, planted | 31 |

The other 13 stay under the margin on the Mac too: they cost less now than their records.

To do before it may refuse, shown to the inbox first: a day's false alarms on main against what `main_holds.py` counts on
the Mac for the same tips. A ratio is measured again when either compiler changes.

And (Watch, Stage 1074): a land's hold lets an experiment through where main itself is as dear (`PACE_BESIDE`, main's own figures). This
job has none, and while it only reports it needs none. Before it refuses a branch it must have them, or say "main's own?".
