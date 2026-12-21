# TDD 666: a new layer drawn growing as it arrives (Stage 666)

GAME_SPEC §11 (a pour's flow at the frame's clock, Stage 265), §12.8 and §18 SM1. The stirred blend time's first part:
the inbox's question 115 (A, 2026-12-21, on the user's behalf) split it in three stages, one each:

1. **This stage**: a new layer drawn growing as it arrives (the screen; no digest moves).
2. The kernel's blend-time law (Grenville's correlation, gated at its source's conditions; BL1 with its self-test), on in
   the game by default, `mixing.blend` off for tests and comparison.
3. The fresh layer drawn as a fading streak (a look at its sign-off: the starch's blue coming and going).

## 1. The rows

The lab lays a step's liquid whole. A gentle pour (Stage 47) lays its liquid as a layer of its own on what is there; a
vessel's first liquid is all there at its first step. Stage 265 draws the liquid on from its step only for a flow (two
steps' change of one sign, on the top layer); a layer that was not there is not a flow, and came into the picture in
one frame. The SM1 rows it made, owned by this stage:

| Experiment | Step | Row (by eye) | Whose |
|---|---|---|---|
| triiodide | 4 "Stopper it" | 117.7, 125.0 | Stage 644's Open (the starch's layer) |
| density_column | 5 "10 % on that" | 48.1 | the inbox's |
| specific_heat | 2, 6 | 13.2, 11.3 | the Mod/Liquids session's, under q102 |

## 2. The law

`note_flows` (each step, at `refresh`) keeps each vessel's layer count (`Flowing::count`: its layers, or one for a
one-layer vessel's liquid). Where a step has more than the last, each new one is noted with the lab's clock
(`Flowing::arriving`), counted from the floor (a layer laid is laid on top; those under it keep their place). A layer
gone, or one older than `ARRIVE_S`, is forgotten. A vessel seen for the first time is not arriving: what a bench opens
with is there.

`drawn_item` draws an arriving layer's share e = smoothstep(age / `ARRIVE_S`): its liquid, its dissolved and mixing
volumes and its contents (amounts, masses, volumes) times e, and the vessel's liquid and condensed volume less what
that takes, so its level comes up with it. A one-layer vessel's first liquid is scaled whole. `ARRIVE_S` is 0.3 s of the
lab's clock: at 1x some 18 frames, so a frame's share of the change is at most some 10 %, under what SM1 lets one frame
change in the walks' largest layers (a 10 mL layer over a 100 mL cylinder: 48.1 by eye at once). `arriving()` keeps the
screen composing while one is drawn (`unfolding()`).

The lab's layer is the lab's at once: the step's liquid, every reading, the notebook, the digest. Only the drawing eases.

## 3. Tests and walks

- `lab_tests` "smooth: a vessel's first liquid, and a layer laid on it, grow into the picture over a third of a second
  (Stage 666)": density_column's bench, the 26 % salt poured whole into the empty cylinder, then the 20 % laid on it
  gently; the cylinder's truth colour down its middle read each frame for 40 frames. Each change is seen (over 0.5) and
  no frame takes 35 % of it: with the change, 21 % and 15 %; without it (`comes` forced false), 100 % of each in one
  frame, and the test fails.
- Local walks, the first 1300 frames (`chem_tool smooth ID --frames 1300`): before, density_column 24.4 (step 3), 48.1
  (5), 11.1 (7); specific_heat 13.2 (2); triiodide 31.7 (3), 117.7 (4). After, each "SM1 holds".

- **When a layer comes.** It is dated from the frame that first shows it, not from the lab's step that made it: a
  command's steps (a pour's, a wait's, an advance's) all run between two frames, so the person sees none of them (dated
  by its step, the walks' rows all came back). Two picture tests read a layer one frame after the commands that laid it,
  and now let the screen run the 0.3 s first: `sides_optics` (Stage 112, after a 5 s advance) and `density_column`'s
  picture (Stage 485, four layers poured and waited on). Nothing they check changed.

The scope of the whole walk: every vessel that gains a layer or its first liquid, so every experiment that pours: all
93 (`make smooth-check`).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 666.1 | The arriving layer drawn growing; the test, failing without it | Done |
| 666.2 | All 93 walked; the rows gone recorded, main's new rows left as they are | |
| 666.3 | Docs, gate, the sign-off asked of the inbox with a look | |

## Open

- Part (2), the kernel's blend-time law: its plan asked of the inbox when this stage lands.
