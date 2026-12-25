# Stage 1342: four faults Playtest's beginners found in the cards and the labels

Playtest's beginner players, on standard_addition and job (main bff954172), found four faults of the tutorials and their
data (GAME_SPEC §13.2, §13.10). Each is a test first (`native/tests/game/test_tutorial_faults.cpp`), then fixed. The
hover that tells nothing while a thing is in hand is Screen's, not this stage's.

| Phase | What | Where |
|---|---|---|
| 1 | The four faults as tests, red | `test_tutorial_faults.cpp`; `Ui::record_button` |
| 2 | The data and `now_of` fixed | `data/benches`, `data/puzzles`, `data/tutorials`, `src/conditions.cpp` |
| 3 | GAME_SPEC §13.2 ("The button the card names", "On the screen"), §13.10 ("Label types"); docs | here, CHANGELOG, ARCHITECTURE |

## The faults

1. **"Right-click the empty cuvette"** (step 11 of standard_addition and job; ammine's "A cuvette of it" had the same
   words) stopped a player with the beaker in hand: nine cuvettes, and the screen shows none as "empty". The card now
   names it by its given label as the screen shows it: `right-click the cuvette labelled "for the sample + 0.100 mM"`,
   `"for x = 0.5"`, `"for your sample"`. How a card's text gives its carry a button (Stage 691, `tutorial.cpp`
   `name_buttons`) reads "pick up" and the first "right-click"/"click" after it; for a step of one carry the words after
   it do not choose, so the right button stays the right one (Stage 1091's refusal was a rewording that lost its
   "right-click"). Test: every card's `labelled "..."` is the given label of a vessel its play carries to, at most the
   40 characters a label shows whole; the three cards each name theirs.
2. **A given label that says "empty"** stayed on the cuvette full, at pH 1.24 ("empty cuvette, for + 0.100 mM"). A given
   label stays all through, so it says what the vessel is for or was given, never that it is empty. Test: no item's
   given label on a bench or a puzzle (894 of them) has the word "empty". Relabelled, 17: standard_addition's a2 "for the
   sample + 0.100 mM", job's m5 "for x = 0.5", ammine's sample "for your sample"; carbonate's and hydrate's dish "dish,
   dried"; the gas syringes of hydrogen_volume, molar_volume and peroxide (3) "a gas syringe"; separating_funnel's flasks
   "flask A, its glass 120.00 g" and B's; siphon's lower beaker "to fill" (round_flask's word); puzzles no_room's "B",
   clean_chalk's "beaker", cloud's and wait_pour's "cup". Ids are as they were (tests and plays name ids).
4. **"+ absorbance" on the card, "+ A" on the button.** The button's text is the one name (a player matches the card's
   quoted words to the screen's). Test: in every step that plays a record button, each quoted `"+ ..."` of its card is
   that button's text (`Ui::record_button`, the readout's `record_name`). It found five more beside the 21 of job, kc and
   standard_addition: glassware's "+ reading" ("+ T") and "+ g/cm3" ("+ density"), metal_unknown's "+ g" ("+ mass", 2).
5. **"the pipette at its mark (now -5.01 mL)"** meant 5.01 mL short of it. `now_of` says a mark's offset in words:
   "5.01 mL short of the mark", "0.30 mL over the mark", within a hundredth in thousandths (the 13 tutorials' checks
   hold within 0.002 mL), "at the mark" at 0.000. `shown` is as it was elsewhere (the notebook's number, Stage 1158's
   unit rule). Test: both signs, the thousandths and the mark.

## Records

No digest moves: an item's label is not digested (`state_tables.cpp`), and no record reads a card's text (verify's
records name steps by their titles, unchanged). The cards' words move `data/times.json`'s `reading_s` within its test's
1 %: standard_addition 340.5 to 343.5 s (+0.9 %), job 357.5 to 359.5 s, ammine 588.0 to 589.5 s; kc, glassware and
metal_unknown none (a word for a word). Their minutes are as they were. The three entries are made again here (`make
times-record ID='standard_addition,job,ammine'`): moved within the reading's resolution.
