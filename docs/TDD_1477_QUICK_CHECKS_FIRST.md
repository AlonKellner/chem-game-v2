# Stage 1477: the quick checks before a gate is asked

Tooling; no behaviour, no record, no limit moves, and the gate runs every check it ran. Watch asked, 2026-12-25, why branches were
gated again and again.

## Counted

The branches with four gates or more, 2026-12-25 01:00 to 21:00 UTC: 26 branches, 136 gates that followed another on the same branch,
109 runner-hours. Why each ran again, by what the one before failed on and what changed since:

| Why | gates | runner-hours |
|---|---|---|
| a fault of the branch's own that the gate found | 38 | 29.4 |
| **quick checks of documents or sources alone** | **20** | **16.1** |
| main merged and nothing else, no conflict in code | 16 | 14.1 |
| `chem_tool_play_puzzle` broken on main (mended by Stage 1298) | 12 | 11.8 |
| new code after a pass | 17 | 11.7 |
| main merged with a conflict in code | 10 | 10.3 |
| after a cancelled gate | 7 | 4.9 |
| tests in files the branch itself changed, alone | 7 | 4.7 |
| failed again on a test it had failed | 4 | 2.8 |
| the same commit again | 3 | 1.4 |
| GitHub, or not sorted | 2 | 1.6 |

Branches of two or three gates had 77 more repeats, not sorted.

Main merged alone stays gated (Watch): 2 of the 16 failed, one on `label_actions.4` after a merge git made by itself.

## The change

- **`tools/quick_checks.py`**, run by a session's ask (`commit_gate.ask_here`: `make gate` on GitHub, `make remote-check` where it asks
  a gate, `make play-ready`) before it waits for the trains. A failure is said in the check's own words, with its mend where they
  lack it, and no gate is asked. The conductor's own asks run none.
- **Which checks** is read from ctest's list, `native/CMakeLists.txt`, each time: every entry that runs a script on the sources and
  needs nothing built, 33 today. One added or renamed there is run with no change here. Two are left out by name, each with its
  reason (`LEFT`).
- **On what the gate judges**: the commit merged with main as it is now, or alone where the merge conflicts or marks a record to be
  made again (`.github/actions/merge-main`'s rule), in a checkout of its own. The marks that main's merge drivers leave go with it.
- **A check that cannot run here** (no tool, over 60 s) is said and stops nothing. `QUICK_CHECKS=0` asks all the same.
- **A gate asked meanwhile** (`under_way`; Year1's report): just before it dispatches, an ask reads GitHub itself for a gate of the
  commit that waits or runs. Stage 1367's 8eb737a85 was gated twice: its ask waited nine minutes for the trains, and the shared
  reader's answer, up to ten minutes old near GitHub's limit, did not show the gate asked meanwhile.

## Held to the day's gates

Each commit merged with main as it stood when its gate was asked:

- **20 of 20** gates that had failed on quick checks alone are refused, with the fault named: 16.1 runner-hours of gates that followed.
- **0 of 40** gates that had passed, drawn at random, are refused.
- **13 s** an ask in the median, 37 s at most, on the Mac with other sessions at work; four checks at once, no slot taken.

The first version read the commit alone, and refused one passed gate of 40 (Stage 1230): `references` holds a branch to main's list
of today, and the branch was behind it.

## Tests

`quick_checks_self_test`: a fault said with its mend; a check skipped, missing or too long stops nothing; a branch behind main, one
that conflicts, one whose merge marks a record; no checkout and no mark left behind; the entries found in ctest's list.
`commit_gate_self_test`: a fault stops the ask, a judged commit runs none, the switch; a gate that waits or runs is found, one ended or
another workflow's is not.
