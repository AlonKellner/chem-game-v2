# TDD 1080: a bench for trying the drop plumes

The user's request (2026-12-23): "I can't do it with titration because I can't add supplies there. Please create an
experiment for me specifically for testing the plumes feature, with everything ready in advance for my experimentation."
Stage 716's plumes (TDD 716 §5) are what is tried. No behaviour of the lab and no record moves.

## 1. The bench

`data/benches/drop_plumes.json`, the experiment `drop_plumes`, "Drop plumes, to try": no tutorial. Eight 50 mL burettes,
already on their vessels (the bench's `setup`), every tap shut.

| From the left | Burette (40 g of water, or 30 g of the liquid) | Into |
|---|---|---|
| 1 | copper(II) sulfate, 1 mol/kg | 200 g of water, stirred |
| 2 | copper(II) sulfate, 0.2 mol/kg | 200 g of water, still |
| 3 | potassium permanganate, 0.05 mol/kg | 95 g of water in a 100 mL measuring cylinder |
| 4 | potassium permanganate, 0.005 mol/kg | 800 g of water in a 1 L beaker |
| 5 | iron(III) chloride, 0.5 mol/kg | 200 g of water |
| 6 | sodium hydroxide, 1 mol/kg | 200 g of water with 5 mg of phenolphthalein |
| 7 | ethanol ("not yet": lighter than water) | 200 g of water |
| 8 | cyclohexane ("not yet": does not mix) | 200 g of water |

The last two draw no plume: Stage 716's plume is a drop that sinks into a liquid it mixes with.

The walk of SM1 leaves it out by name, as it does the free lab (`tools/smooth_record.py`): with every tap shut nothing
happens by itself. `data/shares.json` names it unmeasured: it has no tutorial.

## 2. Phases

| Phase | What | State |
|---|---|---|
| 1080.1 | The bench and its entry in the experiments' list | done |
| 1080.2 | The person-paced test (`test_drop_plume_bench.cpp`), the sources, the docs | done |
| 1080.3 | The user's look | to come |
