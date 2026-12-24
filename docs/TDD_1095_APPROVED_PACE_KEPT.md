# TDD 1095: an accepted cost survives a merge

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-24)

Main's `battery` read 1.63 of its record after Stage 909 landed. Sep bisected it: 909 had halved it, and its cost, 16.35 G
instructions, was accepted (inbox request 624) and written with its `work_why`. The merge of main into 909 (15b8d88ab) put
main's 10.57 G back: main had changed `worst` in that entry since they parted, a CPU's figure that no two runs give alike,
so both sides had "changed" battery and main's entry was taken whole. The train's next step (`land.one_side`) takes one
side's entry whole too. Steps and figures heal, as the train measures the experiment again; an acceptance does not, as no
run makes one, and `check_pace.py --update` raises no ceiling without it.

Every version of `data/pace.json` on main since 2026-12-19 (82) was searched for a `work_why` no longer there: battery's
is the only one. Stage 1094 (Sep) restores it.

## What

A pace entry's work ceilings and why they were accepted (`work_all`, `work_most`, `work_why`, at 10x and at 100x) are one
group, merged three-way: where one side alone changed the group it is that side's, whichever side the rest of the entry is
taken from; where both did, or neither, main's. The experiment is marked as before, so the train still checks or makes
its records, and the pace is held to the ceilings as before.

| Where | Test |
|---|---|
| `tools/merge_records.py` `work_kept`, in the driver | `--self-test`: 909's case with either side as main; main's alone, both sides', neither's; without the rule the first two fail |
| `tools/land.py` `one_side` | `self_test_503`: main's record taken, the branch's accepted ceiling kept |

Replayed on 909's own three versions of the file, the driver keeps battery at 16.35 G with its `work_why`, and no other
entry is other than one side's.

## Left

A step count accepted by the user (780's `torricelli`) is not in the group: steps are measured again on the train's build.
