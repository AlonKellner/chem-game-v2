# TDD 1129: main's own holds after a land go ahead in the slots, as the train's records do

Tooling only: no behaviour of the lab and no record moves.

## Why

Each branch's land holds its pace beside main's own figures (Stage 1074). Where main's are not counted yet, main's slowness counts against the branch. At 05:36 on 12-24, main's hold had waited 69 minutes behind 20 other runs. Meanwhile 1080's and 1075's lands, both riding one game train of ten, failed on main's known syringes and took themselves out, which would have voided that train (Stage 1035). In the 12 hours to 05:45, pace holds used 50 of the Mac's 110 slot-hours and waited 17 hours in all.

| Phase | What | Test |
|---|---|---|
| 1 | main_holds runs its holds with SLOTS_TRAIN=1: ahead of every waiting run but the user's own, never ahead of what already runs nor past the cap (Stage 981). MAIN_HOLDS_FIRST=0: as before. | main_holds self-test |
