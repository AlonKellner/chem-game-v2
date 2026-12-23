# TDD 1055: pace_held's build waits for its slot; citation files never hold a pace

Tooling only: no behaviour of the lab and no record moves.

## Why (Dev, 2026-12-23)

Stage 1023 made the pace hold run on every game branch's land. Two faults followed:

- **The build was refused on a busy Mac.** pace_held built chem_tool with `make -s chem-tool` without LOCAL=only. slots.py refused it as a run past five minutes, and the land said "chem_tool does not build: nothing queued" (stage-1052). The hold after it already passes LOCAL=only (Stage 682).
- **Citation batches triggered pace holds.** Stage 1040's registry, data/references.json and data/references_todo.json, is provenance alone, read by no build or run, yet each batch of it held a pace.

| Phase | What | Test |
|---|---|---|
| 1 | The build runs with LOCAL=only and a REASON, as the hold's own run does. | land self-test (pace_held) |
| 2 | The two files are in PACE_STILL. | land self-test (pace_moved) |
