# Stage 1511: a mix tipped whole; a dish boiled dry says no water is left

**Why**: Playtest's finding (2026-12-25, beginner players, reproduced from a fresh start). A vessel holding a mix of
solids carried over the funnel, right-clicked: the pour panel offered each solid by name ("Tip pink_rock_salt"), and that
one press sorted the mix, solving puzzles 10, 13, 14, 23, 28, 51, 54, 62 and 75 without the chemistry (69 too: aluminium
hydroxide tipped out of a wet flask). And puzzle 27: salt water boiled dry in the dish said "dish boiled dry: nothing is
left for crystals to grow from", which players read as "there was no salt", the very answer the puzzle asks for.

**The rule** (Puzzle, the puzzle lead): a hand cannot pick one solid out of a mixed heap. Wherever a vessel holds more
than one solid species (walls aside), every player's route offers one tip chip, "the solid", which tips all of its solids
together, in proportion. Everywhere: puzzles and the free bench, secret or not; one general rule, no flag. A vessel of a
single solid keeps the chip naming it (by instruments, "the solid", as Stage 50). No threshold: a trace beside a heap
makes it a mix, or tipping the heap by name would leave the trace behind, a separation by hand.

**What changed**:
- `lab::actions` (`native/game/src/actions.cpp`): one tip chip at most, `tip:solid` for a mix (or by instruments),
  `tip:<species>` for a single solid. Up to three named chips before.
- The pour panel's press (`ui_press.cpp`): `tip:solid` sends `tip` with no `species` on every bench (the lab's own: the
  solids in proportion to their masses, Stage 50). Before, only by instruments or on a secret bench.
- The text player (`text_player.cpp`): `click panel:tip:<species>` where the panel offers `panel:tip:solid` is refused:
  "tip the solid (panel:tip:solid): a mix goes as a mix, every solid in its share" (Screen's wording: what happens, not what cannot).
- Every other player's route reads the same chips, so it closes with them: the keys and the element tree (`ui_names.cpp`),
  `Ui::locate`/`press` and the C API's `cg_ui_locate`, the hand player and `chem_tool play`, the plays. The lab's `tip ...
  species` command is unchanged; no player's route reaches it but through a chip.
- The notice (`lab_step.cpp`): "<id> boiled dry: no water is left". It names nothing held, so a secret's limits keep.
- `data/tutorials/demo.json`: the crystals' two tips (the flask over the funnel, the funnel back) click `panel:tip:solid`,
  "tip in the solid": the flask keeps a trace of undecomposed malachite beside the pentahydrate (`test_demo_record.cpp`).

**Tests** (`native/tests/game/test_mix_tips_whole.cpp`, failing first):
- puzzle 13 at a person's pace (each glide half a second, every frame drawn): the powder carried over the funnel, the
  right button: the only tip chip, on every frame of the way and once pinned, is `panel:tip:solid`; pressed, 6 g of pink
  salt and 1 g of saltpetre both on the paper;
- the text player on puzzle 13's bench: no named chip in its look; `click panel:tip:pink_rock_salt` is refused with the
  reason and does nothing; `click panel:tip:solid` tips both;
- a beaker of salt alone: `lab::actions` and the screen name `tip:sodium_chloride`, and it tips;
- a free bench (not a puzzle, not secret), salt and sand: `tip:solid` alone, `Ui::press("panel:tip:quartz")` finds
  nothing, and the press tips both;
- puzzle 27: 2 mL of salt water boiled dry in the dish: "dish boiled dry: no water is left", no notice says "nothing is
  left", and the salt is in the dish.

**Puzzles to look at**: none of the walk-throughs (`test_puzzles*.cpp`) relies on a pick from a mix: their named tips
are from jars of one solid, or every solid of the mix in turn. Uncertain: 14 (`test_puzzles.cpp:721`, the pink salt
tipped from the flask, where white salt may have come out of the full brine beside it: then the solid takes it too, and
the goal names no white salt) and 77 (`test_puzzles_1337.cpp:115`, the copper oxide from the dish, beside a trace of
unburnt copper at most).

**Records**: the demo's walk (its two crystal tips now carry the malachite's trace) and any record holding the boiled-dry
notice's words may move; made again on the train and listed.
