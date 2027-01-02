# Stage 1886: two checks of Stage 890 get their limits back

**Why:** the shadow review of Stage 890, after its land, named 13 places (`reported:1798379413`). Read in the code on 2027-01-02: three were mended since (Stages 1655, 1795), eight are no
fault, and two tests had let something go without a limit. Tests only: nothing of the game changes.

| test | since Stage 890 | now |
|---|---|---|
| `test_demo_record.cpp`, the distillate | dissolved oxygen allowed at any mass | under 1 mg, as the dissolved carbon dioxide. 25 g of water under air holds some 0.2 mg |
| `test_tube.cpp`, a bubble at rest in a tube | in air its crossings (18 in 300 steps) only printed | at most 18 in air; 6 under nitrogen, as before |

The 18 is explained in `docs/TDD_830_DISSOLVED_OXYGEN.md`: one quantum of the bubble's oxygen dissolves, and water enters at both mouths for what it leaves. Run for this stage: 14 in air, none under nitrogen
(https://github.com/AlonKellner/chem-game-v2/actions/runs/53232368965). The limit is the 18 first measured; water running in and out would be some 900.
