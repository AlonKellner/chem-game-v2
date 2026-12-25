# TDD 1404: the calculator's screen: what two substances do, on a substance's page

GAME_SPEC §13.32 (its screen), §13.28, §13.26, §13.27. The user's item 51: "a chemistry calculator, which given two
molecules tells me their reaction". Stage 1391 made the prediction (the lab's side, a hidden test tube run as a `Job`);
this stage draws it, as the inbox approved in q1384, with Screen's review of the mock-up
(`~/Library/Caches/chem-game-v2/wip/calculator/calculator.png`, `gen.py` beside it).

| Phase | What | Test |
|---|---|---|
| 0 | The mock-up, to Screen first; its three changes taken (below) | |
| 1 | `lab::predict`: `refused`, `how_added`, `terms_of` (`Term`), `facts_of`, `shown`, `note_of` (`Note`) | `test_calculator_screen.cpp` |
| 2 | The page's box: "with …" and its search, the conditions, how each goes in, "work it out" | `test_calculator_screen.cpp` |
| 3 | The `Job` off the frame, "working" past 0.3 s, the answer eased in (SM1) | `test_calculator_screen.cpp` |
| 4 | The answer: names and grey names, the three kinds of none in words, every number's source, the notebook | `test_calculator_screen.cpp` |
| 5 | Offered where `calculator_allowed`; the calculator tab's line to the compendium | `test_calculator_screen.cpp` |
| N | Sign-off | |

## Where it is

On a substance's page (§13.28), in its calculators, after Stage 1295's three: a box "what it does with another
substance". **No notebook tab**: Stage 1368 (in flight) made tabs 5 to 7 short ("log", "metal", "pH") so the row ends
before the close ×; the pH tab ends 480 px into the 530 px notebook and the × begins at 484, so no eighth tab fits and the
× is not moved. So the calculator can be found (Screen), the notebook's calculator tab carries one line, "what one
substance does with another: on its page (the compendium)", its last word a link that opens the compendium's list
(`notebook:calc:compendium`).

## The box

- **"with …"** (`page:predict:with`, a field's look: its choice in the accent, or "with … a substance you have met"
  dimmed) opens a search over the page (`page:predict:search`; its choices `page:predict:pick:<species>`, at most 8):
  `compendium::rows` over the memory with what is typed, the compendium's own search (names' words, the formula as written
  and in lower case, the labels), less what may not be asked (`predict::refused`: an ion, a gas, water, a wall) and the
  page's own substance. It fades in and out as a card (`cards::share`); a press outside shuts it; Enter takes the first, Esc
  shuts it. Its names take a press first (`tier_of` -1, as a tubing's menu).
- **The conditions**, Stage 1391's defaults written in the fields as the page opens: 25 °C, 10 min, 1 kg of water, 0.1 mol
  of each, and "added" nothing, acid or base (0.1 mol). The fields are the page's own (`page:calc:celsius`, `minutes`,
  `water`, `mol_a`, `mol_b`, `add_mol`: typed as §13.28's are).
- **How each goes in**, said plainly as the tube sets it out (`predict::how_added`, beside `tube_bench` so the two cannot
  part): "silver nitrate in 0.9 kg of water; table salt poured in, dissolved in 0.1 kg of water"; a solid "tipped in, as a
  solid"; a liquid "poured in, as a liquid"; an acid or base "with 0.1 mol of hydrochloric acid added". Stage 1391 found
  that how the second goes in changes what it does; the screen says it.
- **Toggles and the action** (Screen): a chosen toggle is drawn in the accent's outline, as the other chosen chips; the
  filled green is kept for the action alone, "work it out" (`page:predict:run`, dimmed until a second is chosen).
- A page whose own substance may not be asked (an ion, a gas, water) shows the box with why, and no controls.

## Running

"work it out" starts a `lab::predict::Job` (Stage 1391: a worker of its own) on the tables the lab was opened on (the
build's, or a set the screen keeps for its life: a job let finish after its lab is gone, or its knobs moved, reads nothing
freed), the player's memory and the sources. Each frame `pred_follow` polls it. **Working**: past `PRED_WORKING_S` (0.3 s) of the screen's
clock with no answer, "working it out: the lab runs a hidden test tube …" fades in over `FOCUS_FADE_S` with a turning
quarter; it fades out as the answer comes. **The answer eased in**: it fades in over 0.3 s where it is; the box's foot and
every part under it (the reactions' hook, the sources) move as the result area's height eases from what was shown to
what is laid, linearly, at most `PRED_PX_S` (420 px a second, 7 px a frame at 60 Hz), never at once (SM1); a part of the
answer below the eased foot fades over 14 px and is found by `Ui::locate` only once whole and faded in. **Never waited
for**: asked again, or the page left, before a job is done, it is let finish beside the frame (`pred_dropped`) and its
answer dropped; a running job keeps the screen's frames coming (`at_rest`), and the Ui's end waits for the last.

## The answer

The tree holds it whole in words (`page:predict:result`, a region; its value every line). By kind:

- **reacts**: "They react", then each net process that joins the two and was seen (`predict::shown`): its equation, the
  arrow "->" (no drawn arrow is on this base), each term (`predict::terms_of`: the two asked first, then a species of that
  formula in that phase, then a neutral one of it in any phase, the met first) a name of §13.26 with its formula after it
  as a small subscript (its card on a rest) or, not yet met, a grey name; an ion or a formula unit the table has not, its
  formula; its ionic form; then "how far" (of its scarcer reactant), "heat" (per mole of its equation, gives out or takes
  in; or not known), "forms" (each product that falls out or leaves), and "the liquid" (its colour by daylight before and
  after).
- **unknown (a)**: "Nothing the lab knows joins them": none of its N reactions takes of both; "That is the reach of this
  lab's engine, not a claim about nature."
- **slow (b)**: "It would go, but slowly": the reaction's own equation; an hour at 25 °C and at 80 °C, how far; "too
  little to see" in the minutes asked.
- **back (c)**: "It would go back": its equation; K at the asked temperature and Q in the tube; "it goes forward only
  while Q is under K".

**Every number carries its source's marker** (`page:source:predict:share:<n>`, `predict:heat:<n>`, `predict:reach`,
`predict:cold`, `predict:hot`, `predict:k`, `predict:q`), as §13.28's facts do: `predict::facts_of` makes each a
`page::Fact` (its `how`, and each value it stands on by its `data/sources.json` path: a reaction's rate law, each term's
formation enthalpy, a salt's dissolving), and the marker's box and the tree say how it was worked out and its works from
the registry (`data/references.json`'s short forms). Unlike a page's facts, an engine's number is shown whatever its
sources: a value it stands on with no entry is named in the box ("with no entry of its own in data/sources.json:
data/reactions.json"). Q is the tube's own (its amounts at the end): its box says so, and no data.

**To the notebook**: "write it in the notebook" (`page:predict:note`) writes `predict::note_of` (a label of at most 24
characters, the two formulas; reacts: how far, "% reacted"; slow: the hour at 80 °C; back: log10 K; none known: 0), told
once to the tree's reader as §13.28's calculators are.

## A product not yet met: the rule

The inbox's words: "a product not yet met is named; say how it is drawn before its card is opened". **The rule**: a
substance in the answer not yet met is drawn as its name and its formula in a plain grey (`UNMET`, 0xa8aeb5: 5.5 to 1
against the box, the formula's smaller subscript in the same grey; tested at 4.5), regular, not the accent, with no hover:
a rest opens nothing. A press on it (or Enter on it: `page:predict:unmet:<species>`, its tree value "not yet met: press to
open its card") opens its card, pinned, beside it; a card opened is read, so it is met (§13.27, `meet_card`), and from the
next frame it is a name of §13.26 where it stood (the same place: its painted box is kept, `pred_unmet_boxes`, so the
card follows that word). Why not "met when the answer is read": §13.27 meets what a card shows, not every word on the
screen, and a prediction names products the player has not seen; the press is the player's own choice to look.

## Where offered

Only where `predict::calculator_allowed(bench, where)` is true: a bench's `"tools": ["calculator"]` where it says; else
in the free lab and the tutorials, never in a puzzle. Kept by the bench's text and whether a puzzle is shown. Stage 1295's
calculators stay in a puzzle.

## Accessible

Each control is an element of the tree in the group `page` (one stop of Tab, the arrows between): `page:predict:with`
(On while its search is open), `page:predict:search` (a text field), `page:predict:pick:<species>`, the fields
(`page:calc:...`, text fields with their values), `page:predict:add:<none|acid|base>` (On when chosen),
`page:predict:run`, the answer's markers, grey names and `page:predict:note`; the answer's met names are the names'
group (§13.26). The order is Screen's: with, its search, each condition, the added, work it out, then the answer's parts.
`Ui::locate` finds each where it is wholly in view (and, of the answer, shown).

## Records

None moved: nothing of the lab changes (the lab gains words and facts read from a result; the prediction is Stage
1391's). No experiment opens a page's calculator, so no digest, pace, frame time or smooth row moves.

## Tests (lab_tests, `test_calculator_screen.cpp`)

All "... (Stage 1404)", at a person's pace (`Hand`: a glide, a rest, a press where the screen shows it):

- the flow (Screen's, in one case): a page opened from the compendium's list, the calculator scrolled to, the defaults
  and how it goes in shown, "with" chosen by typing its formula, a condition set (5 minutes), "work it out", the answer
  ("They react", how far, falls out, the markers read by the tree), the grey silver chloride pressed (its card opens, it
  is met, it is a name where it stood, its card still open), written to the notebook and told once;
- the working state: copper(II) sulfate pentahydrate into sodium hydroxide (some 3 s: the data's longest), nothing in
  the first 10 frames, "working" past 0.3 s, no frame over 250 ms while it runs, and the reactions' hook under it watched
  frame by frame: down more than 60 px, never more than 10 px a frame, never back (SM1);
- why not in words: plastics (a, its reach), zinc in iron(II) sulfate (b, an hour at 25 and 80 °C), salt and saltpetre
  (c, K against Q): each title and words in the tree, each marker with its source (a measured, estimated or calibrated
  entry for the law's and Gibbs energy's numbers), a marker's box opened;
- an unmet product drawn without a link: grey, 4.5 to 1 against its box (the name and its formula), no card on a rest,
  `name_at` its grey name, the tree's value;
- offered: in a puzzle (pour_apart) the box is not on the page but Stage 1295's calculators are; with the puzzle's bench
  given `"tools": ["calculator"]` it is; the calculator tab's line, and its link to the compendium.

Written first against the screen's names, then made to pass.
