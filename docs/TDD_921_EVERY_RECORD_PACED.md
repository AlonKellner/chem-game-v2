# Stage 921: every experiment with a golden record has a pace record, or says why not

Watch, 2026-12-23: `data/pace.json` held 72 experiments and 100 had a golden record. The other 28 had no pace record,
so nobody would see them grow slower, as battery did unseen for five hours. Most came after about 12-12; no reason was
written anywhere, so new experiments' records had stopped including the pace, not left it out by choice.

## What

- `tools/check_pace.py --covered`, ctest `pace_covered`: every experiment with a tutorial and a golden record
  (`bench/verify/ID.jsonl`) has a pace record, or its reason in `data/pace.json`'s `"unpaced"` (id: why). A new one
  cannot be forgotten. `uncovered()` in the self-test.
- The 28 surveyed on the Mac (`tools/pace_survey.py`, the record's machine, under `tools/slots.py` with
  `LOCAL=only REASON='records'`), then `check_pace.py --update`: 24 recorded; none is played in parts. A first record
  sets the start: it holds against slowdowns from here on, but it is taken on today's main, so a slowdown already
  landed there is in it (Stage 704 made layered liquids dearer the night before; Watch and the inbox). Watch measured
  the 24 on a build from before 704 against these figures before the land. One survey: the hold is the instructions (Stage 676, the same within
  0.3 % under any load), and the CPU floor is held only where no count is.
- Four never complete under `chem_tool pace`: their tutorial waits past `WAIT_MOST_S` (20 000 lab seconds,
  `native/hosts/headless/pace.cpp`): `ethanol_rises` (ten days), `isopycnic`, `sedimentation_equilibrium` (two days),
  `spin_a_solution`. Their reason is written in `"unpaced"`. Their golden records still hold their digests.
- The three `_ideal` experiments (Stage 302's real-and-ideal pairs) pace like the others and are recorded.

No behaviour of the lab changes; no golden record moves. Each of the 24 experiments' `verify_golden` entry now plays
once for both its digests and its pace (Stage 399), as the other 72 do.

## Checks

- `pace_covered` fails on main before this stage (the 28 named), passes after.
- `verify_golden.entropy`, `boiling_point`, `nernst`, `glassware`, `thermometer_ideal` pass, paced.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `pace_covered` | done |
| 2 | The 28 surveyed: 24 recorded, 4 with their reason | done |
| 3 | Sign-off (the inbox, request 577) | done |
| 4 | Watch's measure of the 24 on a build before Stage 704 | done: 21 compared (henry, metal_unknown, standard_addition not in that build): steps the same in every one, work 0.72 to 1.06 of the record, the dearest sample 0.55 to 1.09 (spin_law the highest): 704 made none dearer, the records start clean |
| 5 | The gate on d22040d94 failed on `pace_covered` alone: `alkaline_earths` (Stage 828) landed meanwhile with no pace record. Main merged, it recorded (25 in all) | done |
| 6 | The gate on 4d29084ad failed on `pace_covered`: recording alkaline_earths by `--update` dropped `"unpaced"` (the writer kept only its own keys; Stage 923 mends it). The four reasons put back | done |
| 7 | Land PRIORITY=1 | |
