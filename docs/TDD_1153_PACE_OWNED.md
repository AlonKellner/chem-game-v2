# TDD 1153: a land's pace hold counts only the experiments whose own bench or tutorial a data-only branch changes

Tooling only: no behaviour of the lab and no record moves.

## Why (the Inbox's answer to q1071, 2026-12-24; the edge agreed with Gate)

The Mac's biggest wait is the lands' pace holds. In the 24 h to 10:00 on 12-24 they took 48 slot-hours, with 31 h of waiting, because every branch counts every short experiment. By the class of each branch's pace-moving files:

| Class | Slot-hours | Waiting (h) | Branches |
|---|---|---|---|
| native/ | 36.8 | 25.5 | 35 |
| shared data (species, reactions, optics, simplifications) | 2.8 | 3.6 | 5 |
| experiments' own files alone (1080: drop_plumes' bench and experiments.json, one 57-min hold on 5 slots; 1115: two tutorials) | 5.2 | 0.2 | 2 |
| none left on main (1046, 1052) and unknown | 3.1 | 1.3 | 4 |

`chem_tool pace ID` (pace.cpp:618) reads that id's entry in data/experiments.json, its bench and its tutorial, beside the shared data, and no session or play (Gate checked it).

| Phase | What | Test |
|---|---|---|
| 1 | `pace_owned(files, at_tip, at_base)`, a function of the changed files and two readers, with no worktree state, so the gate's ARM job can call it. Where every pace-moving file is data/benches/X.json, data/tutorials/X.json, data/sessions/X.json or data/experiments.json, it returns the experiments that own them. Owning means an entry's bench or tutorial, or the tutorial's own "bench", every owner of a shared one (lab.json: demo and free_lab). A changed experiments.json gives each id whose parsed entry differs between merge base and tip; anything outside its entries, or a file not parsed, holds every one. A bench or session no experiment owns holds nothing and is named. | land self_test_1153 |
| 2 | pace_held holds only the owned short experiments (check_pace.shorts), never with an empty ONLY=. Where none is left, nothing is held. With the ARM path (Stage 1118): unrated ∩ owned after a passed gate, owned after any other. The hold's key carries its `only` list, as since 1118. Main's own hold after a land is untouched. LAND_PACE_OWNED=0: every one, as before. | land self_test_1153 |
