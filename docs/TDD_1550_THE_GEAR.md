# Stage 1550: the safety gear, and the person's four bars

GAME_SPEC §13.24 ("Safety"). Asked for by the user (2026-12-26, q1586, through the Inbox) for puzzle 2a, "Carry it
safely": goggles, a lab coat, gloves and a gas mask, with a bar for the eyes, the body and the hands beside the lungs'
(Stage 1220), and one healing rule for all four.

## What it delivers, and what it deliberately does not

| piece | its bar | has a cause? |
|---|---|---|
| `gas_mask` | lungs | **yes, here**: the lungs' bar has fallen in bad air since Stage 1220, so a worn mask must stop it |
| `gloves` | hands | no — waits on the burn table (Stage 1551), where a hot wall burns a bare hand |
| `goggles` | eyes | no — waits on the spill stage, where a tipped vessel splashes |
| `lab_coat` | body | no — the same |

Three of the four pieces are therefore wearable and inert when this lands, and the stage says so rather than letting
itself look finished. That split is the Inbox's (gloves and the hot item first for 2a), and Chem's correction: I had
written that all four would be inert, which undersold the stage, because the mask's cause already exists.

A bar reaching nought warns and does nothing else. The stop at an empty bar waits for the hood (q1171).

## The one rule

All four bars take `breath::lungs_rate` — literally the lungs' law, not a second law that resembles it. For the three
with no cause yet that is `lungs_rate(0, 0)`, which is negative, so they fill and clamp at 1. Two things follow that
the puzzles depend on:

- **A healed bar reads exactly 1.0**, not 0.9999, because the law clamps. A puzzle marks a bench spoilt at "below 1",
  and a rounding tail would misfire it. Tested directly.
- **Harm stops the moment its cause stops**, since the rate is read fresh each step from the state. Taking a mask off
  in bad air starts the fall at once; putting it back on stops it and the bar fills again. Tested both ways.

## What a mask stops, and why that is a declared simplification

A worn mask takes away **all** of a stopped gas's harm. The gases it stops are named in `data/breath.json` (`mask`):
ammonia, bromine vapour, chlorine, hydrogen chloride and sulfur dioxide — which is every gas this lab gives limits for,
and they are acid gases and ammonia, the class a cartridge respirator is rated for.

This is declared in `data/simplifications.json` as `gas_mask_stops` rather than claimed as measured. It is **too kind**:
no breakthrough time, no cartridge class, no saturation, no face-seal leak, and a mask that never wears out. To be read
against NIOSH's respirator recommendations per chemical, which are open.

`passes` names what a filter cannot hold — carbon dioxide, which goes through a cartridge, and oxygen, since too little
of it is not cured by a mask at all. Neither has limits today, so the list changes nothing mechanically; it is there so
that a later stage giving them limits does not silently inherit a mask that wrongly stops them.

**A mask spares the person, never the room.** `breathed_air` now returns the room's bar computed from *every* gas and
filters only what reaches the person. The air is as foul as it is whatever is on your face, and the test holds the two
labs' `room_air` equal while their lungs differ.

## The readings, and the goal side that already existed

Six new quantities: `lungs`, `eyes`, `body`, `hands` (the person's, naming no item — whatever item a goal is judged on
is ignored), and `square_x`, `square_y` of a vessel.

Stage 1169 had already built the goal side, which I had not looked for and nearly spent a stage rebuilding:
`item` judges a vessel **where it stands** and its slot shows the goal with no hand-in, and `for_s` requires terms to
hold without a break. So the user's "a general place goal, reusable later" needed only the two readings. A goal takes
up to eight terms, so the bars fold into each place goal rather than needing a new kind of goal judged with nothing
handed in:

```
square_x between [..], square_y between [..], hands at_least 0.5, eyes at_least 0.5, body at_least 0.5, lungs at_least 0.5
```

**Nothing is read unless the vessel stands on the bench.** Not in the cabinet, the outbox or the trash, not on another's
mouth, not standing in one. Chem found the hole this closes: `for_s` alone does *not* catch a cup held still over the
mark, because every term would hold without a break. With the reading silent unless it stands, a cup carried across or
held above reads nothing and can never count as placed, and `for_s` times the putting down alone.

## Two names that were already taken

`hands` is the hand's count of amounts (Stage 340) and already a saved field, so the person's bars are `eyes_bar`,
`body_bar`, `hands_bar` in the lab and save as `bar_eyes`, `bar_body`, `bar_hands`. The reading is still `hands`: the
collision is internal and the puzzles never see it.

## The save

The three bars, their spoken levels, what is worn and what the bench offers, each written only when it differs from a
fresh bench — so every save made before this stage reads back unchanged. The bench's own `gear` is saved too, or a
loaded lab could take its goggles off and never put them on again.
