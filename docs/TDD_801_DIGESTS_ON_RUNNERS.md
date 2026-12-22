# TDD 801: the digest records are made on GitHub's runners

Tooling only: no behaviour of the lab and no record moves.

## Why (the user, 2026-12-22, inbox q371: "Flow: Recommendation approved")

The Mac was 78% busy from 18:30 to 19:50 and refused 29% of runs. Since 08:00 it spent 83 slot-hours. Re-making golden
records (verify-record) was the largest single use: 15.9 slot-hours (19%), 22 runs, every one over 2 minutes. Since
Stage 257 the lab is bit for bit the same on Linux. The timing records (times, pace) are the Mac's by nature
(8.1 + 7.3 slot-hours).

## The proof (2026-12-22, main 9ccc43899)

- Run 51155867679 played beer, dilution, freezing_ideal, copper_cycle, charles and alum on a runner against main's Mac
  records. All 6: "the same, digest for digest".
- Run 51158112445 re-made the records of 10 experiments on a runner (those 6, plus ammine, quota, solubility and yield),
  copied over main's: 20 of 20 digest and readings files byte-identical.
- 2 points files differed (alum's, solubility's). They are placed by the machine's CPU share ("cpu_share 0.25", the
  runner's "the CPU's shares now 0.33 0.65"): timing records, the Mac's.

| Phase | What | Test |
|---|---|---|
| 1 | `records_fan.py remote`: each experiment's `chem_tool verify ID --record bench/verify` on the runners (`remote.py cmd`), its `ID.jsonl` and `ID.readings.jsonl` written back, any other file refused (`from_runner`). A reading beyond its resolution is listed for the user here (LATER). | `records_fan --self-test`: files written, a points file refused, a move listed, an experiment with nothing back a failure |
| 2 | `remote.py` lets that command (`chem_tool verify ... --record bench/verify`) go to the runners; every other record still refused. | `records_fan --self-test`: the command allowed, `chem_tool times --record` refused; `remote --self-test` |
| 3 | `make verify-record`: on the runners by default (`RECORDS_REMOTE=1`). `LOCAL=only` or `RECORDS_REMOTE=0`: on this Mac, as before. Points: `make pace-parts` here (`make records` runs it next). | `make -n verify-record` both ways |

CLAUDE.md's line "Records are the Mac's and are written here; runners (Linux alone) only check" is to read: "Records
are the Mac's and are written here, but the digest records (`make verify-record`'s digests and readings), which are made
on the runners and written back (the user, 2026-12-22, inbox q371; proven byte for byte, runs 51155867679 and
51158112445); timing records (times, pace, points) and sessions stay the Mac's". That edit is the user's, or made on
the user's own word in the session.
