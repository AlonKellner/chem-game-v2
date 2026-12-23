# TDD 868: a failed hold on main asked once a cause

Tooling only: no behaviour of the lab and no record moves.

## Why (the Inbox, 2026-12-23)

Main's pace hold failed on beer, salts_ph and kc (Stage 768). `tools/main_holds.py` (Stage 776) knew only that the hold had
failed, so it asked the inbox again after every land that ran it: requests 483, 484 and 485, one cause, its owner known.

A failure not asked stays in `holds.json` (`failed`) and `holds.log`, and in the error ledger (Stage 849), which stays open
until the hold passes. With no ledger, or no owner named in it, each failing run asks, as before.

| Phase | What | Test |
|---|---|---|
| 1 | `causes_of`: the experiments the hold's lines name, each with its worst ratio to the record; what check_pace says is known (owed) is none | main_holds_self_test |
| 2 | `ask_why`: asked where a cause is new, one is dearer by more than 0.05 of its record than when asked, no owner is named, or a stage the ledger's note names (`Stage N`) landed since the ask and it still fails | main_holds_self_test, each case, and that none is asked between them |
| 3 | The alarm names the experiments, their figures and why it is asked | main_holds_self_test |

The second condition was not asked for: without it a second slowdown of the same experiment would hide behind the first.
