# TDD 975: pace --split: main plays the whole experiment, its samples split at the cut

Tooling and the headless tool's pace only: no behaviour of the lab and no record moves.

## Why (Torch, 2026-12-23 13:21; the Inbox's A on q663, the user's re-cut rule exact)

Stage 753 adds `gas_layer` to each cell's save. Its re-cut alum parts resume from points that are saves carrying it, and main's build refuses them: "the resume point's lab: the save is not one: cells[6].gas_layer: not a key of cell". So the re-cut rule's "main's build on the same cut" could not be measured. The same holds for every stage that adds a saved field.

| Phase | What | Test |
|---|---|---|
| 1 | `chem_tool pace ID --split` plays the whole experiment and gives each sample to the part it falls in. A part ends after its point's step, or at the point's ticks for a point in a step's wait; there the next part's samples count from, as `--part K + 1` counts them. Output is a line a part in `--part`'s form, with `"split": true`. | alum on main's own cut, `--part 0..3` against `--split`: samples 96/68/64/91, all_steps 6164/4080/3840/5781, most_steps and the 100x steps identical part by part; work_all within 0.08 % |
| 2 | check_pace parts_figures (Stage 873's, the re-cut tool's and the train's): parts are played from their points first, the fastest way. An experiment any of whose parts this build cannot play is played whole with `--split`, and that is said. Where that fails too, each failing part and the split are named with what they said. | check_pace --self-test |
