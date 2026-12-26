# Stage 1513: the goal strip (a bench's "handed in / anywhere" goals on the HUD)

**Status: design, for the user's choice (mock-ups `evidence/designs/goal_strip/`, README there). Nothing built yet.**

## 1. The need

Playtest's beginner round and Puzzle (2026-12-25): seven puzzles have goals tied to no item, and those goals have no
label on the bench: 5, 52, 57, 64, 74, 76 and 77. They are told only in Storage's slots, behind the storage booknote;
the players of 57 and 76 could not tell what was wanted. Puzzle confirmed all seven are bench-level by design. This
TDD calls them **"handed in / anywhere" goals**: a game goal with a `slot` and no `item` (GAME_SPEC §13.5).

| Puzzle | Bench file | Its handed-in goals (name as the data has it) | Secret |
|---|---|---|---|
| 5 | `nothing_takes.json` | "all the sand handed in, and nothing else" (its other two goals are on cups: they have their HUD goal labels) | no |
| 52 | `sharp_or_deep.json` | "all of the chalk dissolved in one cup" (either cup) | `secret: true` |
| 57 | `everything_back.json` | "the table salt, dry and alone"; "the chalk, alone"; "the rust, alone" | no |
| 64 | `copper_from_blue.json` | "red copper metal" (at least 0.5 g) | no |
| 74 | `red_out_of_black.json` | "clean red copper" (at least 0.4 g) | no |
| 76 | `three_metals.json` | "the brown solid, alone"; "the blue solid, alone"; "the white solid, alone" | no |
| 77 | `copper_round.json` | "at least 0.9 g of red copper" | no |

The user's standing word (R-UI-4, U13, 2026-12-21): "tutorials and puzzles give goals their bars; green and checked at
100 %". A goal on a bench vessel already has its HUD goal label (Stage 1245: arrow tag, dotted, target sign) whose ring
tells its progress (Stage 1246). A goal on a slot has nothing on the bench. The goal strip is that missing half: **a HUD
element listing the open bench's handed-in goals, each with its words and its bar.**

## 2. What it shows

- One **chip** per handed-in game goal, in the bench's goal order. A goal with an `item` is never in the strip (its
  label carries it); a player's own goal (`goal1`, ...) is not either (it is theirs, in Storage). A bench with none has
  no strip and no element.
- **The chip** (both variants), 320 x 52 px at the screen's own pixels, the same at every zoom (as Stage 1245's labels
  and Stage 1427's rows):
  - opaque fill `signs::FILL` 0x23272d, a 1 px edge 0x4a525c (Stage 1427's two constants, shared), corner radius 3;
    its edge `GOOD` (0x78c88c) once met. Nothing translucent, blurred or glowing: HUD, drawn after the optical pass.
  - the goal type's **target sign** (label_types.hpp's goal: Sign::Target), 16 px, at 8 px in, in 0x8fb8e0 (the goal
    blue lightened to read on a dark chip): the same sign that marks a goal on a vessel, so a player reads both as goals.
  - its **words**, the goal's name, 14 px `INK`, one line, cut with an ellipsis at 36 characters (the tree and the
    ring say all of it; the seven's longest, "all the sand handed in, and nothing else", is 41).
  - its **bar**, 8 px high, 224 px long, track 0x3a4048, fill 0x8fa6bd (a neutral steel: no colour for direction,
    Stage 1427 §5); `GOOD` and full when met.
  - its **state** at the right, 13 px: "open" (`DIM`) while nothing is handed in to its slot; "NN %" (`INK`) or "n of m"
    (§5) while something there falls short; a 16 px tick box (0x1a8a3a, white tick, as the mystery label's) and "met"
    in `GOOD` once met. The words match the Storage slot's own ("open", "not met", "met"): colour is never alone.
- **A press on a chip** opens Storage pinned, scrolled to the goal's slot (the slot is where it is handed in). **A
  drop of a carried vessel onto a chip** hands it in to that slot, as a drop onto the slot does (§13.5 "A drop onto a
  slot on the screen hands it in there"). Both are gestures, played by Playtest through the gesture CLI before sign-off
  (the user's 2026-12-25 rule); the drop is an open question (§10).

## 3. Where

The screen is 1920 x 1080: the top bar 0..64 (its buttons at y 14..50: experiments, pause, the clock's speed, check,
reset, notebook, the clock at x 1120, safety 1436..1546, debug, notices to 1910); the room 64..1080; the bench
400..1520 x 440..1040; booknotes Supplies (0, 308) and Storage (0, 768) on the left, the details (1808, 308) on the right,
each 112 x 47; the view's "fit"/"whole" button at (1850, 70, 64, 28). Panels open beside their booknotes: Supplies at
x 124..364, Storage 124..1244 x 760..1060, the details 1276..1796 full height with the tutorial's card at its head
(1276..1796 x 64..566), the notebook 736..1266, the debug view 124..644.

- **Variant A, a strip along the top**: the chips side by side, 8 px apart, centred on the screen, their top 8 px under
  the top bar (y 72..124). Three chips: 976 px, x 472..1448. Clear of "fit" (x 1850) and of the bench at 1x (the bench's
  squares begin at y 440; only the tallest glass, `TALL_MOST` 400 px, with its labels over it could reach y 124, and
  none of the seven benches has one).
- **Variant B, a stack in the top-left corner** (recommended, README): the chips one over another, 6 px apart, at x 12,
  their top at y 76. Three chips: 320 x 168, to y 244; Supplies' booknote begins at y 308 (64 px clear). Four fit (to
  y 302); a fifth would wrap into a second column at x 344 (none of the puzzles has more than three).
- **Panels**: the strip is laid in the room's free span between open panels, never under one. While a left panel is
  open (Supplies, an opened circuit, the debug view), B's stack stands 12 px right of it (x 376 under Supplies, x 656
  under debug); A's strip is centred in the free span and wraps into two rows where its chips do not fit (with the
  notebook and the details open the span is x 12..724: two a row). Storage open hides the strip (its slots show the
  same goals, in full), fading out over 0.15 s. The tutorial's card is on the right, in the details: B never meets it;
  A moves left of it. A moving strip eases as labels do (most of the way in 0.15 s, at most 1500 px/s: Stage 1245's
  `SPEED`).
- **The bench's HUD labels and icon rows** (Stages 1245, 1427): the strip's rect is one more obstacle their placement
  keeps clear of, as of each other (a label goes a tier down rather than under the strip). A vessel's picture passing
  under it (zoomed in, or carried) is covered by it, as by the top bar: the strip is opaque.
- **The spoilt bench's card** (Stage 1209) and the menu are over the strip; under them it is not drawn or told.

## 4. How progress is measured

The lab computes it (Stage 1227's `Goal::progress`); the screen only draws. One change to the lab:

- **A handed-in amount begins at 0.** Today a slot's term begins where its quantity is first read, at the slot's first
  hand-in (`lab_items.cpp`, `goal_progress`: `t.from = *v` on the first reading). For a handed-in goal that is wrong:
  hand in 0.54 g of copper first and 77's bar stands at 0 %, then moves only for copper added after. PUZZLES.md §8 rule
  3 says the bar "starts at 0 % at the puzzle's start", and at the start the slot holds nothing: 0 g. So **a term on a
  slot goal whose measure is an amount (g, mol, mL) and whose compare is `at_least` or `above` begins at 0**, what an
  empty slot holds; every other term (an impurity's `at_most`, a temperature, a colour) keeps Stage 1227's first
  reading. 77 with 0.54 g pure copper handed in: 0.54 / 0.9 = 60 %.
- Per goal kind, the chip shows:
  - **an amount asked for, pure** (57, 64, 74, 76, 77; §8's "the grams asked for, pure, on the paper"): the least
    term's progress, so an impure hand-in stands at its impurity's way to its limit; a percent.
  - **all of something dissolved** (52): the least term's progress (on 52, §5's count instead).
  - **a box** (5, §8: "a box, judged when the solid is handed in"): no partial at all: "open", then "not met" or "met",
    the bar empty or full. A goal says this in its data, `"shown": "box"` (PUZZLES.md §8, Smooth's plan: "bar", "box",
    "check"); default "bar". 5's sand goal is the one of the seven that needs it: a live bar there would tell which
    solid nothing takes.
  - **held for a time** (`for_s`, none of the seven): Stage 1227's half terms, half time.
- **Rule 1 of §8 holds by construction**: a slot goal reads only what is handed in, so nothing counts until it is on
  the paper and in the slot (§8's row for 67, 68, 69 and 76: "nothing until it is on the paper"). **Rule 2 holds**: the
  strip points at no vessel. **Rule 4** (held half a minute) is the goal's own `for_s`, not the strip's.

## 5. Secrets: can a goal's progress leak?

**Yes, today's progress can.** `goal_progress` reads the truth (`reading` of the item's species) and its least term
is a proportion of a named species' amount in the hand-in. On a bench whose Limits keep contents (§13.10 `secret`), a
bar would tell how many grams of a hidden species a vessel holds; its impurity terms would tell which substances it
holds. The Storage slot already withholds its "now" values under `card_values: false`, but not by `secret`
(`ui_paint.cpp` `paint_slots`: open check, §10).

**The design (Puzzle's rule, 2026-12-25):** on a bench where Limits hide what a goal's term reads (contents: a species'
or an ion's amount; pH; volume; also pressure and conductivity, as §13.10 keeps them), **that term's bar shows no
amount, only not met or met, and the chip fills by terms met** ("2 of 3"): segments, one a term, 4 px apart, not a
continuous bar, so it reads as a count and never an amount. A term on something the bench tells freely keeps its
proportional bar: total weight ("N g in it", R-LESSON-2, Stage 1424) and temperature, told secret or not.

- Which quantity a term reads maps to §13.10's classes: a species' g or mol, a spectrum, a colour of a hidden
  quantity: `contents`; `ph`; mL: `volume`; `pressure`; `conductivity`; a vessel's total weight: `mass` (told unless a
  rule keeps it). A colour by name (Stage 1223) and a label (Stage 1249) are what the eye sees: free.
- **The strictest rule on the bench applies to any hand-in**, not only to the vessels a rule names: a hidden liquid
  poured into an unnamed cup and handed in must not get a bar its first vessel would not.
- `card_values: false` (a goal's card shows no live value) is the same as hidden for every term: counts only.
- §8's boxes go further than counts: where even "n of m" would tell (5; and the secret benches §8 lists, 27, 37, 38,
  44, 45, 50 "one box on the goal line", 41 "one box for all four", 18, 58 "a box on each cup", 56, 53), the goal is
  `"shown": "box"`: no count. Of these only 5 has a handed-in goal among the seven; 27 to 58's are slot or jug goals
  and take the same chip when they are written as handed-in goals.
- **The seven under this rule**: only 52 is secret. Its two terms are both contents (Ca²⁺ at least 0.0198 mol,
  CaCO₃ at most 0.01 g), so its chip counts: "0 of 2", "1 of 2", met. "1 of 2" tells only what the eye can see (solid
  chalk left in the cup, or no chalk ever put in), never which cup is which acid. 57, 64, 74, 76 and 77 tell their
  contents freely (no limits in their files or catalogue entries): proportional bars, 77 at 60 % in the mock-up. 5 is a
  box (§4).
- A solved secret bench (`secret_solved`) tells all: its chips go back to proportional bars, over 0.15 s.

## 6. Completion and SM1

Nothing on the strip changes at once (SM1, the smoothness invariant):

- A bar's fill eases toward its progress (most of the way in 0.15 s, at most a full bar in 0.5 s), never jumping; a
  segment fills over 0.15 s.
- Met: the fill turns `GOOD` and the edge with it, crossfaded over 0.25 s (`signs::HAND_FADE_S`); the tick box fades in
  over the same 0.25 s and the state's words crossfade ("54 %" to "met"). No pulse, flash or glow.
- No longer met (the slot emptied, the salt grew damp): the reverse, over the same times, and the notice the lab
  already sends ("goal no longer met: ...").
- The strip fades in over 0.15 s as the bench opens with goals (a bench just opened shows it at once, Stage 1245's
  rule), and out when Storage opens or a card covers it. The chips' places move at Stage 1245's ease.
- SM1's checker sees the strip as HUD (a screen element, not a rendered body): its pixels are judged by these limits,
  not by the bench's.

## 7. The element tree (a11y)

A group `"goals"`, after the top bar's and before the bench's, one element a chip: name `goal:<id>` (as `Ui::locate`
finds it), role `Item` (read-only: `actions` "press" opens Storage at its slot, and "drop" where §10 asks
for it), its label the goal's whole name ("the chalk, alone"), its value its state: `"open"`, `"50 %"`, `"1 of 2 terms
met"`, `"not met"` (a box), or `"met"`. The value changes with the bar's target, not its eased fill. Hidden by a panel
or a card, it is not in the tree (as labels: `covered_by`). Tab reaches the chips after the top bar's buttons; Enter
on one presses it.

## 8. Files to change (when built)

- `native/game/src/lab_items.cpp` (`goal_progress`: a slot goal's `at_least`/`above` amount begins at 0; a goal's
  `terms_met` count beside `progress`) and `native/game/include/lab/lab.hpp` (`Goal::terms_met`, `Goal::terms`'s
  count, `Goal::shown`).
- `native/game/src/lab.cpp` where goals parse (the optional `"shown": "bar" | "box" | "check"`),
  `native/game/src/schema_tables.cpp` (its key), `data/schema/chem-bench-2.json` (regenerated), `data/puzzles/
  nothing_takes.json` (`"shown": "box"` on `sand_out`).
- `native/game/src/limits.cpp` (`hides_for_goals(term)`: the class a term reads and whether the bench's strictest rule
  keeps it, with `card_values`).
- New `native/game/src/ui_goal_strip.cpp` (layout in the free span, paint, ease, press, drop), `ui_impl.hpp` (its rect
  and state; Stage 1427's chip constants shared in one place), `ui_labels.cpp` (the strip as an obstacle),
  `ui_a11y.cpp` (the group), `ui.cpp` (`Ui::locate("goal:<id>")`), `ui_paint.cpp` (the draw call, after the labels).
- Tests (`(Stage 1513)`): `native/tests/game/test_goals.cpp` (77's 0.54 g at 0.6 on its first hand-in; 52's counts;
  the box; a secret bench's term counts and a solved bench's bars); `test_ui.cpp` (the chips' places in A or B, the
  free span with each panel open, Storage hiding it, the tree's values, the press, the drop); an SM1 walk of a hand-in
  meeting a goal; a self-test that a secret bench's chip drawn with a proportional bar is caught.
- Docs: GAME_SPEC §13.5 (the strip) and §13.10 (goals under secrets), `docs/ARCHITECTURE.md` (the new file),
  REQUIREMENTS R-UI-4's row, CHANGELOG.

No record moves: goals are not digested; the screen's records move only where a walk's frame shows a bench with a
handed-in goal (a moved picture, listed for the user).

## 9. What it replaces and stands beside

Storage's slots stay as they are (the full terms, the "now" values, the editor). The strip is their summary on the
bench. The HUD goal label on a vessel (Stage 1245) stays for item goals. Stage 1427's icon rows share the chip's fill,
edge and type sizes.

## 10. Open questions for the user

1. **A or B?** (Recommended B, the corner stack: README.)
2. **Dark chips or the goal label's own look?** The goal labels on vessels are light (0xe4eef9, blue edge, arrow tag);
   Stage 1427's rows are dark. The mock-ups use dark chips with the goal's target sign. Or light arrow-tag chips, so a
   goal looks alike wherever it is?
3. **Drop onto a chip hands in?** Convenient (Storage is behind a booknote), but a new way to hand in.
4. **Percent or grams?** The mock-ups say "60 %"; the goal's own words already carry "0.9 g". Grams ("0.54 / 0.9 g")
   where the bench tells contents freely?
5. **Goals with an item too?** Should the strip list every game goal (item goals as well, a second way to read them)
   or only the handed-in ones, as proposed?
6. **Open check, not this stage's**: does Storage's slot show its terms' "now" values on a secret bench (52)? It
   withholds them under `card_values: false` only; if `measure` reads the truth there, 52's slot tells calcium's moles.

## Puzzle's review (2026-12-25)

Approved for the user. A handed-in amount starts at 0 g (the data's intent: "at least 0.9 g" measures from an empty
slot). The secret rule keys on `Limits::hides` per vessel and uses Stage 1517's `secret_class` (ui_paint.cpp: a term to
§13.10's classes), not a second mapping: 1513 builds on 1517. Stage 1517 also mended a live leak found here: puzzle 52's
slot drew its calcium amount.

## The user's answers (q1559, 2026-12-26 ~09:25 UTC: "recommendations approved")

1. **B**, the corner stack. 2. **Dark chips**. 3. **No drop-to-hand-in**: Storage's slot stays the one road (§2's drop is
not built; a press opens Storage at the slot). 4. **Percent**. 5. **Only the vessel-free goals** (handed in to a slot).
6. Settled by Stage 1517 (the slot keeps a secret).

## As built

- Since Stage 779 the top bar is the clock's pill and its menu; the corner stack stands at (12, 76) as designed, clear of
  Supplies' booknote (y 308), right of an open Supplies or circuit panel (12 px from its edge) or the debug view
  (x 656), easing there at Stage 1245's ease. Four chips a column, then a second column 12 px right.
- Names: `goals:<id>` (the slot's own `goal:<k>` is its editor's button). The strip is told and pressed only while it
  shows (not under Storage, a spoilt bench's card or the menu).
- Counted chips: where any term reads what the bench keeps of the slot's hand-in (`Limits::hides(held, class)` with
  Stage 1517's `secret_class`, now shared from `ui_paint.cpp`), or `card_values` false: segments, one a term, filled in
  turn by the count met, words "n of m" (the tree: "n of m terms met").
- Tests (`native/tests/game/test_goal_strip.cpp`): the lab's 60 % from an empty slot; at a person's pace the chips'
  places, names and states, the fill eased, a press opening Storage at its slot and the strip fading under it; the box's
  "not met"; puzzle 52's "0 of 2 terms met" and no percent drawn.
- Records: none of the goals' own; a recorded walk or screenshot of a puzzle bench with a handed-in goal shows the strip
  (listed with the gate's results).

## Records moved

- `separate`'s share "the copper oxide in the mixture" moved, 0.000033 to 0.000133. Its handed-in amount is now
  measured from the empty slot's 0, not from what the slot first read. It is marked pending
  (`bench/verify/shares_pending.txt`) and measured again on main after the land.
- Stage 1574 is folded in (Playtest's find, playing 1438's `ideal_sides` over this branch): with a shadow lab standing,
  the strip covered the real/ideal/both switch. Its top now eases under the switch's row (`docs/TDD_1574_STRIP_UNDER_SWITCH.md`).
