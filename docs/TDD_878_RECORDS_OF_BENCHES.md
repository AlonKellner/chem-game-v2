# TDD 878: records made of the experiments with a bench only

Tooling only: no behaviour of the lab and no record moves.

## Why (Sep, 2026-12-23, run 51218638393)

`make records` on stage-850 exited 1 with every experiment passed but two that are not its own, prism and tubes: "the
catalogue names no bench that can be read". They are scenes of optics alone (`scene` in `data/experiments.json`, no
`bench`). Run over the whole catalogue `chem_tool verify` passes over them; since Stage 458 `records_fan.py` runs each
experiment by itself, and a catalogue of one entry with no bench is an error.

| Phase | What | Test |
|---|---|---|
| 1 | `ids_of` gives the experiments with a bench | records_fan's self-test: a catalogue with one scene among two benches |
| 2 | `ID=` naming one that has no record to make, or no experiment at all, is refused by name. `record` passed over such a name and exited 0 | the same: a scene, and a name mistyped beside a good one |
