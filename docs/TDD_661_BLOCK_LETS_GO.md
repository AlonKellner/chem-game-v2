# TDD 661: a block melts from its faces: it lets go of its glass and floats up whole (Stage 661)

T-LIQ-21's rest (`docs/roadmap/ROADMAP.md`; Stage 554's Open: "a block melts through its whole, not from its faces in").
GAME_SPEC §11 "A block melts from its faces", §18 H4. The inbox, on the user's behalf (2026-12-21, questions 104 and 105):
the plan as recommended; the kernel unchanged; one saved flag; a drain's draw treats it as any floating solid; an
invariant with its self-test; every experiment the floor and float path reaches walked; a look at a frozen tube warming
in the room.

## 1. What was wrong

A tube of water frozen through in the ice-salt bath, then stood in the 20 °C room: from 394 s its 8.7 mL of ice melts at
0 °C, 3.3 mL in the next 1,050 s, and all that time it stayed a block held to its floor (share 1.00, nothing off its floor),
its meltwater standing over it. Stage 554 held a block "where it froze, whatever its liquid would bear" (`floored_of`'s
`aground`), and nothing ever let it go.

Real ice in a tube melts first where heat comes in, at the glass. Once wet there it is frozen to nothing, and ice floats.
(By Archimedes, the water a melted sleeve gives stands exactly as high as the draft of the ice it came from: the plug
floats as soon as anything more of it melts.)

## 2. The law

- **Held while frozen to its glass.** A block lets go once what has melted of it is more than a film one molecule thick
  over the glass it touches:
  - what melted: the step's reactions' own extents (Stage 554's `came_out_m3`, negative where solid went into a liquid),
    summed while it is held (`Item::melted_m3`), so short steps let it go as long ones do;
  - the glass it touches: its floor and its wall up to its top (a frustum's side between the two radii);
  - the molecule: its liquid's, the cube root of its mean molar volume over Avogadro's number (0.31 nm for water).
  For the tube, about 1.2e-6 mL: it lets go in the step its melting starts. No tuned number.
- **Then one free piece** (`Item::let_go`, saved): its share as it was; it floats where its liquid bears it (Stage 485's
  `floored_of`, the hold lifted), rises as the one piece it is (Stage 650's rise time with a sphere of its bulk across,
  not its grains: about 0.5 s for the tube, drawn a pixel a picture), is drawn at its waterline (Stage 645), and still
  neither pours as grains nor is lifted by a stirrer.
- **Held again** once no liquid is left beside it (it has frozen to its glass through).
- **A solid denser than its liquid** (cyclohexane's) lets go too, and stays on its floor, as a borne solid would.

## 3. What it touches

- **The kernel: nothing.** The melt's rate is the cell's heat flow, as before; energy and amounts go only through the
  kernel's primitives.
- **One path of matter in the lab:** what a drain at a vessel's floor draws (`lab_draw`, by `rests_of`) no longer takes a
  floating block first: the same as for any floating solid since Stage 485.
- **State:** `let_go` and `melted_m3` (since 661), absent from every record (no block melts in one).

## 4. Tests

- `freezing: a block lets go of its glass once its faces melt, and floats up whole, its share kept, with no jump`: the
  tube above, second by second. Held, nothing off its floor, until it melts (394 s); let go in that step; all of it
  afloat by 438 s (44 one-second pictures, a pixel each); the most a second moved of it 0.023 of it; its share within 1e-4
  throughout (the room's frost on it); H4 at every step; saved as it lets go and gone on with: the same digest.
- `freezing: H4 fires on a block off its floor while held, and on one let go with nothing melted`: the self-test, each
  corruption caught.
- Stage 554's and 532's freezing tests and Stages 645 and 650's float tests unchanged.

## 5. Walked

- **Every golden record** (`make remote-check RE='^verify_golden\.'`, run 50796408708): all 97 entries pass. No reading
  and no digest moves: no experiment's record holds a block that melts.
- **Every experiment's SM1 walk** (`make smooth-check`, run 50795727316): 33 rows new or worse against the records, and
  none of them this stage's. Half were already in main's own nightly walk at c6509e5a3 (run 50715737092); the other
  twelve experiments' (alum, ammine, charles, demo, extraction, freezing_ideal, freezing_point, hardness, heating_curve,
  mixtures, precipitate, separating_funnel) walked again on main at this branch's base (14576b6b5) give the same rows,
  every one. They came with today's landings after main's last walk; told to the inbox.

## 6. Phases

| Phase | What | State |
|---|---|---|
| A | The finding (the probe), the plan (inbox questions 104, 105) | done |
| B | The law, its state, H4 and its self-test, the rise as one piece | done |
| C | Documents: GAME_SPEC §11 and §18, the simplification's row, the roadmap (T-LIQ-21 and T-LIQ-4 done) | done |
| D | Walks of every experiment (nothing of this stage's), records (none moves), the look; signed off by the user (inbox request 117) | done |
