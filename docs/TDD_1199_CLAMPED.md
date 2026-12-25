# Stage 1199: a clamped vessel

Puzzle system 6 (the limited bench), its clamps: `~/Library/Caches/chem-game-v2/inbox/puzzle-systems.md`; the user's
17 (anchored vessels), covered by the clamp (the inbox, relaying iteration 2's notes); walkthrough 22, "One burner, a
little water" (`docs/roadmap/PUZZLE_WALKTHROUGHS.md`), whose two cups are clamped so that 12's trick of sharing does
not apply. The inbox's answer to q1084 5(a): clamped = no lift; pour, heat and stir are OK.

## What it does

- A bench vessel may say `"clamped": true` (GAME_SPEC §13.10). The lab keeps it on the item (`Item::clamped`), shows
  it on the view (`ItemView::clamped`) and saves it (a state field since 1199, written only when true, so a bench
  without a clamp saves and digests as before).
- `Lab::Impl::run` refuses, before any handler, a command that lifts or moves what it names when that is clamped:
  the `LIFTS` mark (`move`, `place`, `stow`, `trash`) and `LIFTED` (`weigh`, `insert`, `load`, `remove`, `invert`,
  `shake`, `stand`). `names_clamped` reads only what is lifted (`item`, `vessel`, `items`), never where it goes: a
  clamped cup is poured into and has things stood in it. The refusal is `clamped_not_lifted`, "is clamped to the
  bench: it is poured, heated and stirred where it stands", and changes nothing (the digest is the same).
- The screen: a click on a clamped vessel chooses it and does not take it in hand, so no put-down is ever refused.
- Pours (scripted and held), `heat` (the burner goes under it) and `stir` are untouched.

## Tests

`native/tests/game/test_clamped.cpp`:
- every lifting command refused with the reason and the digest unchanged, a group with it in too; a free cup still
  moves; poured into and from, stirred and heated where it stands; the clamp kept by a save; a clamp that is not true
  or false refused;
- the screen at a person's pace (`lab::Pupil`): the pointer clicks the clamped cup (chosen, no hand busy), clicks the
  bench elsewhere (it has not moved), and clicks the free cup (in hand).

## Records

No record moves: no bench in `data/` clamps a vessel, and the field is written only when true. The bench's JSON
Schema gains the optional key (`make schema`): a declared schema is a golden (the inbox's 1112), for the user after
landing.

## Left for later

Supply counts (a cabinet's exact stocks, cup counts, "no more water") are the rest of system 6. Walkthrough 22 as a
puzzle in `data/puzzles/` waits for Stage 1174's catalogue to land.
