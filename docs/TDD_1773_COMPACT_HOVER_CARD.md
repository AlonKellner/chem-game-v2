# Stage 1773 — S3, the compact hover card

Screen's redesign S3 (the user, 2026-12-27: "the bar to the side, and controls or anything additional at other positions around the
vessel"). Judge's design, with its five looks and its hidden rule.

## Behaviour

- A vessel's hover card holds its layers bar alone, with its mL (`paint_item_card`, `bar_only`). Its name, reading and rows come back
  with the debug panel's "facts" switch (`Ui::set_card_facts`; off as opened; button `facts`).
- The contents title (`contents_title`: one rule: every species of any phase that is not the air's gas and stands above 2e-5 mol per kg of the contents counts; one counted: its name; water and one more: "ammonia in water" (a salt's ions together by `made_label`'s unit); else "a solution in water" where water is the most, else "a mixture"; never one name for a mixture) stands above the vessel, on the hover; it belongs to
  the hover, not the label layer. It is drawn in `paint_item_card` (a pill over the vessel's top), not through `ui_labels.cpp`.
- A slot of the layers' column rested on 0.2 s opens a second card: the layer's contents title first, then "layer 2 of 2, the bottom"
  smaller (no title: as before); its compounds below, each a link to its compendium page. An empty vessel shows its empty bar and no text.
- Look 1: the card's width is its content's: one even margin (`CARD_PAD`, 14 px) at every side around the writing, the bar and its
  numbers. Look 3: the second card's width is its widest line's, measured by `lab::typeset::width` (the font's real advances), plus two
  margins; a line cut to fit is cut by the same measure. Look 4: the slot the pointer rests on is outlined while the second card is open.
- Layer borders clear even between two layers of one colour.
- HIDDEN (`view.secret && limits.hides(vessel, what)`): contents hidden: no title above the vessel, the second card says "hidden" with no compound and no link, and the debug facts' layer rows name none; volume hidden: the bar's mL is the word "hidden".
- Look 2 (the card begins past the icons) is not done here. The icons beside a vessel are the reaction signs' badges (`ui_signs.cpp`,
  GAME_SPEC §13, "beside the vessel's top-right corner"); Judge opened their own row ("badge row and card don't collide", 01-05).
  A card 82 px from the vessel instead of 48 lost the pointer on its way over (a neighbour under the card's body takes the pointer,
  Stage 1764's rule 4), so the gap stays 48 px.

## Counts for the ask

- Cards of things other than vessels, over the 80 puzzles' opening benches: balloon (2 of 2 have one), burner (23 of 23), balance
  and mark (none). Each keeps its card as it was; only the vessel's changes.
- Texts that send a player to a card's reading: 19 steps in 14 tutorials (see the review's mend below; the first count, 5, was wrong). They send the player to the details panel on the right (where the
  temperature, pH and mass stand from now on): neutralisation, demo, solution_heat (temperature), dilution (pH), seed (crystals, their
  number and mass). Each tutorial's reading time grew a little, and `data/times.json` was made again for the five (reading_s, before
  to after: demo 912.5 to 916.0, dilution 127.5 to 129.5, neutralisation 175.0 to 177.0, seed 183.5 to 187.0, solution_heat 261.0 to 264.5;
  demo's screen_s 257.9 to 260.0, the rest unmoved). Each walked once to its end with facts off: owed, see the ask.
- Cards that cover another item's centre, over every vessel of the 80 benches: old card 439 of 527, new card 432 of 527. The new card
  is narrower but the benches stand close: more than a few remain, so, as Judge's rule says, the proposal is brought and nothing is
  built here (a card placed where it covers nothing, or the neighbours' hover rule, is its own stage).
- Draw order: the hover cards were painted under a lesson's guide; their commands are now moved after it, once (not drawn twice: fades would
  darken). `test_hover_outline.cpp` holds it: the card's last text after the guide's last frame, and as many bars' words as without a lesson.
- A top bar's words "eyes" and "hands" overran their pill and ran into the next gear (on main too): `PERSON_BAR` 128 to 108, a test measures
  the words with the text metrics.
- The element tree: the title stood above a hovered vessel was told by no element (`a11y_gaps` fizz found it); the vessel's element now tells it
  (`vessel_title`, shared with the painter).

## Tests

- `test_bar_boundaries.cpp`: the second card at a person's pace (slot rest, row, press, page); the secret benches' test (every bench
  with `limits.secret`, facts off and on: no compound of a hidden vessel on either card, the title or the elements; the vessel's
  own label written by the puzzle excepted); the second card's words keep one margin at both sides over every puzzle's vessels.
- `test_hover_outline.cpp`: the card holds its layers bar alone, facts off; its name and rows, facts on.
- The older tests keep the player's default (facts off). The 21 cases that read a vessel's rows switch the facts on in their own first lines
  (hovercard, hover_outline's pointer cases read the card by its layers bar instead, card_style, card_hand, booknotes, bar_boundaries,
  tables_front, compendium_compounds, dropper); `test_main.cpp` is as on main.
- The secret test's solved half: a bench with `limits.secret` and a goal met; unsolved, no compound name and the volume "hidden"; solved,
  the title, the volume and the second card's compound ("H2O") stand.

## The review's mend (one mend, one review)

- **A solution's title** names what is dissolved (`made_label`'s unit, "sulfuric acid in water"), never "water"; where `made_label` cannot name one
  unit, the rule of the title above (Judge 12-31); a table case over every vessel of every shipped bench holds that a single name is never given to a vessel holding another species above the limit. Test: a beaker of 1 M sulfuric acid, title and second card in the element tree.
- **Tutorials**: the texts that sent a player to read a vessel by pointing (the card told it in main) now say "Right-click" (the details panel
  opens by the right button and reads the thing): 19 steps in 14 tutorials (boiling, capillary, copper_cycle, copper_ore, demo, dilution,
  neutralisation, precipitate, rate, seed, separate, solution_heat, vacuum, yield; a balloon's card and a bar's are as before). Their
  `reading_s` remade: each within 1.0 s of before (the Mac's record; times.json lists them).
- **The second card** is in the element tree: `slot-card:card` (a region: its title, which layer, how many compounds were not listed) and
  `slot-card:<n>` (a button: the compound's words, "opens its page"); its press is refused under what is drawn over it (the notebook, the
  panels, the notices, the debug view) and for the right button, as a knob's.
- **Draw order** in a lesson: the guide's commands go in before the hover cards (not the cards to the very end), so a card stands over the
  arrows and under the panels; the tables' panel range moves with them.
- **A hidden volume** is hidden in the facts' rows too ("liquid: hidden", gas without its mL); test over both switches.
- **Honest tests**: the two-layer case runs with the facts off as well (steady, no flicker, goes once the pointer leaves; only the row texts
  left out); the 4x case has a compact-card twin.
- GAME_SPEC §13.1 tells the compact card, the title, the second card, the hiding rule and the facts switch; the unused default switch
  (`set_card_facts_default`) is gone; the second card lists 8 compounds and says how many are left out.
- The second review: the title decision is by what is dissolved, not by a mass share (0.1 M weak acids and bases, a 0.65 % mixture); `slot_card_press`
  now reads the press's own buttons (`m.mods` set before the call); the facts' rows print no mL of a hidden volume (liquid, solids, layer);
  the guide is rotated under the cards only while no notebook is open (a frame round the notebook's parts stays over it, as on main);
  "N more not listed" is drawn as the card's last line.

## Judge's two (2026-12-31)

- The title above a vessel stands directly above a drawn label (a goal's) it would meet, at that label's x, eased by the label's own alpha: no jump (case "the vessel's title stands above a goal's label").
- A vessel whose contents the bench keeps has one slot over its filled part: the second card stays under the pointer and says "hidden" and nothing else, no count of layers (the secret bench case).
- Found by the first: pure water was titled "a solution in water" (its dissolved oxygen, `oxygen_aq`); the air's gases dissolved are the air's still.

## Round 4 (Judge's one rule, 2026-12-31)

- The title is one rule by amounts (2e-5 mol per kg of the contents, any phase, the air's gases left out): one species its name; water and
  one more "X in water" (a weak acid or base with its own ions, 80 % or more of the dissolved moles in one species, too); else "a solution in
  water" where water is the most, else "a mixture". A table case asks every vessel of data/benches and data/puzzles of its amounts.
- A kept vessel's slot opens by the drawn slots (`slot_layers`) and outlines no layer.
- The guide's frame stays over a panel (notebook or part editor); one case each (test_tutorial.cpp).
- The hidden-volume case rests on the middle, the liquid and the bar.

passes on base: tutorial: with the notebook open, a vessel's card stands under the guide's frame on its page (Stage 1773): main has no such card under the pointer (it had the old rows), so the guide stood on top; the case holds that the new card does not cover the frame (a guard, not a fix).
passes on base: tutorial: with a part's editor open, a vessel's card stands under the guide's frame on its button (Stage 1773): the same guard for the part editor, where main's guide also stood on top; the stage's new card must not take it.

## After the final review (b19a335c2)

Mended without a fifth review: the title cut a name's own bracket ("copper(II) sulfate sulfate (CuSO4) in water"): now the name is what stands before the formula's last " (" (a case reads "copper(II) sulfate in water"); carbon dioxide counts from 1e-4 mol/kg (fizzy water is "carbon dioxide in water"; the room's saturation, ~1.4e-5, does not); two comments said right.
Owed to style2, said in the ask: "X in water" is for water and one more at any amounts (96 % ethanol reads "alcohol in water"); the Stage 1764 neighbour-under-the-card case is run with the facts on only; the guide under cards is moved under the clock pill's fill too (the review's draw-order finding); a dissolved Ca(OH)2 is "a solution in water" (its ions are not one retired unit).
