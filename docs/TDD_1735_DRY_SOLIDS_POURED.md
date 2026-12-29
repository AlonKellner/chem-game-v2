# TDD 1735: a dry solid is poured as a liquid is (the user's note 14, step 2)

Session Year1. On main (850248caeb). The user's play note 14 of 2026-12-27: "The 'tip in X' option should be dropped. It breaks many experiments, and makes filtering
irrelevant." The Judge's order (told to the user): "dry solids are poured like a liquid: the same gesture and bar, in grams. The word 'tip' disappears." Step 1 is Stage 1689
(grains under liquid are not tipped). Step 3 (a cake off its paper) waits for Flow's note 15; step 4 (the command `tip` removed) is last.

## What is there already (read in the code, 2026-12-29)

- **The held pour takes a dry powder**: nothing until its flat section passes the lip, all of it at the full tilt (Stage 31, `pour_starts`, `pour_tilt`; `test_pour.cpp:264`), and
  its pour bar shows its heap, gaps and all, in mL (Stage 475, `ItemView::held_ml`).
- **The menu does not**: `vessel_over_vessel` (`actions.cpp`) gives "pour" only with a liquid; a dry solid has a chip of its own, "Tip <solid>" (`tip:<species>`, `tip:solid`), and its press is
  the command `tip`, which moves the amount at once. A held "tip" chip does nothing (`chips_press`: "a later stage's").
- **`pour` with an amount** (`cmd_pour`) is in mL of liquid alone: a vessel with no liquid is refused ("holds no liquid").
- A chip `gentle` has no meaning for a powder.

## The design

1. **One chip, "pour"**, for a vessel that holds a liquid or a dry solid (not a slurry's grains apart from their liquid: Stage 1689's rule stays, a slurry's pour is its liquid's). Named `pour`, so every rule of the
   pour's chip (a click: all of it, or what is typed; held: by hand, with the bars) is the powder's too. The `tip:` chips go from the screen; "pour gently" is given for a liquid alone.
   A piece (a lump, fewer than `SETTLING_GRAINS`) in a liquid keeps a chip of its own, by its name and without the word: what it is called is the Judge's to rule (proposed: "put in <name>").
2. **`pour {from, to, g}`** (and `all`, `about`): the solids of a vessel with no free liquid, each in its share. The amount goes over the lip by the held pour's own law, step by step, and stops at `g`, as `ml` does
   for a liquid (`pour_left_m3`, by the heap's volume for that mass). No second mechanism: nothing moves at once.
3. **Typed grams**: where what would be poured is a dry solid the number typed is in grams, the field says "g", and the chip "pour 2 g". Where a liquid is there it is mL, as now.
4. **The bar in grams**: for a dry solid the pour bar's target says grams ("1.2 g to be left"), its height still the heap's volume. The target bar the same.
5. **The word**: every "tip" that means this act, on the screen, in the tutorials, the puzzles and the lessons, becomes "pour" (a burette's or a pipette's tip stays). The recorded plays that press `panel:tip:*`
   press `panel:pour`.
6. **`data/tutorials/separate.json`, step 5**: "the stirring keeps the powder up, and much of it goes with the liquid" is false. Measured on main's code, the tutorial played as a person plays it: of 0.951 g of
   copper oxide in the beaker, 0 g is on the paper after the pour (0.15 g of water left with it); all of it goes at step 6. The text says so instead.

## To settle before the code

- How long a powder's amount takes over the lip against `tip`'s none: 248 scripted `tip`s stay as they are (step 4), but the tutorials' clicks (68 of them) will take lab time, so records whose clock moves are found first
  (`make records-scope`), and told in the ask.
- A crystal heap that sticks or a block (packed over 0.63, §11) does not pour: what the chip says then.
- The taken amount's exactness: `tip` gives a typed 2 g exactly (or by a hand's spread, `about`); a pour's last step must stop at it as a liquid's does.

## To hold (tests first, at a person's pace)

The chip over a dry powder is "pour" and no `panel:tip:` is on any frame; a click pours all of it, over frames; typed grams pour that mass; held, the bars show and let go stops it; mass conserved; a slurry's
pour is its liquid's; a lump in water keeps its way; every tutorial and puzzle solution that tipped still completes (Stage 1689's sweep, over the new clicks); no text on any bench says "tip" of this act.
