# Stage 1708: carrying the acid requires the gear worn (the user's note 3, 2026-12-27)

**Why:** "'Carry safely' doesn't ask or require me to put on my safety gear." Stage 1701 made the words ask for it; only the gloves were
required, since the eyes' and the body's bars take no harm on this bench (a harm of 0, lab_safety.cpp). This stage requires the rest, by a
general goal quantity and not a branch on the puzzle: what was worn through a hazardous hold.

**What changed**
- `worn_throughout` (goal quantity; `item` the carried vessel, `measure` a piece's id: gloves, lab_coat, goggles, gas_mask): 1 where that piece
  was on at every step of the item's LAST HAZARDOUS HOLD, or the hold did not ask it; 0 where it was not on, and 0 where the item never had a
  hazardous hold (a goal that asks a carry is not met by a hazardous vessel never held; the goal's `on_mark` term already says it stands).
- A hold asks only the pieces the BENCH OFFERS (`gear`): a lesson that puts out no gear (neutralisation, any bench before puzzle 2a) asks none, holds no record and says nothing, so no lesson's reading moves (the gate's `verify_golden.neutralisation` moved when the lift notice was said on every bench; found by Watch, 2026-12-28).
- A hold is hazardous where it asks something of the person, read from the lab at each step it lasts, never listed by puzzle:
  **heat** where the gripped wall is past CENELEC Guide 29 Table A.1's one-minute burn threshold for its material's group (`wall_groups` in `data/burn.json` maps each shock material to a group; 56 °C for glass; a wall with no group takes the lowest threshold of all; a warm beaker asks nothing; whatever is worn); **corrosive** where the
  vessel's liquid reads pH <= 2 or >= 11.5 (UN GHS Rev. 10 3.2.2.5, `docs/DATA_SOURCES.md` "What a held vessel asks of the person").
- What it asks is GHS P280's, in `data/burn.json` "guards": heat asks the gloves; a corrosive the gloves, the lab coat and the goggles. P280 also
  names face protection and hearing protection; **the game has no face shield and no ear defenders, so a corrosive asks the three pieces it has**.
  The mask (P284, respiratory) is asked by no hold hazard: the air's harm is the room's, not a held vessel's, so 2a is solved without it.
- The record: a per-item hold record, saved (not digested); a save from before loads with none. A hazardous hold opens a NEW record at its first
  hazardous step (the lift itself), replacing the last; a hold that asks nothing (the beaker emptied, then lifted) never replaces it. Gear put on or
  taken off after a step never changes the steps before it: put on after the lift does not count for that hold, a later hold with it on does, and
  taking it off after the carry does not undo it. The emptied beaker (poured out whole in 2a, the pour required to succeed, so no pH can be read of it) is played: it asks nothing and the bare hold's record stands. The gloves' bar rule (1644: a burn through bare hands stays lost) is unchanged.
- Words, "warn, don't refuse": at the lift, once per hold, a notice names what is missing ("You lifted "hydrochloric acid, 1 M" without: gloves, goggles,
  lab coat. Holding it asks these worn."); at the put-down, once, which were worn and which not ("While you carried "hydrochloric acid, 1 M", worn: gloves; not
  worn: goggles, lab coat."). The goal's terms read "goggles worn while you carried it: not worn" piece by piece.
- Puzzle 2a: the acid goal asks `worn_throughout` for the gloves, the coat and the goggles; its solution (PZ1) is unchanged (it wears the three pieces, then moves: a `move` of what is not in the hand is a carry in one
  command, lifted, carried and set down in that step, with the gear as it stands); 1701's second hint and explanation say what is true (the lab's rule for a liquid of pH 2 or below, which pieces it asks, that gear put on
  after the lift does not count, and that the mask is not asked).

**What it does not say**
- The GHS lets a weakly buffered liquid of extreme pH be classed lower (acid/alkaline reserve, 3.2.2.5): the lab models no reserve, so it reads
  the pH alone, as the GHS does where no reserve data are available. A dilute buffer at pH 2 asks the three pieces.
- No splash or spill harm yet (Mishap's): the eyes' and body's bars still take no harm; the goal reads the gear, not the harm.
- No face shield or ear defenders; no hazard reads the mask (a breath hazard of a held vessel is not item-specific).
- A hold's first step is the lift itself; a vessel that turns hazardous mid-hold (heated or acidified in the hand) starts its record when it does.

**Tests** (`test_worn_throughout_1708.cpp`): 2a's acid reads pH <= 2 from the lab and the P280 table is as stated; gloves only: NOT solved; gloves,
coat, goggles: solved, without the mask; each piece left out once fails; bare hands fail, put on after the lift fails and a later hold with it
passes; taken off after the carry still passes; the emptied-beaker case; a never-held vessel reads 0; the hot water asks the gloves alone; the heat threshold (a beaker at 54 C asks nothing, at 58 C the gloves); a bench that offers no gear asks nothing; the wall groups' thresholds; a save
holds the record and a fresh save writes none.

**Records:** none moved by the quantity itself; puzzle 2a's own record (if any) is named in the ask.

**Fail-first: cases that stand on main** (each on a line of its own):

passes on base: puzzle 2a: at a person's pace: gloves put on by the pill, each beaker carried to its mark in turn, the three goals met after their 2 s and the four bars whole (Stage 1615): only reworded in its set-up (it now puts on all three pieces, which the acid goal asks); what it judges, the three goals met after 2 s and the four bars whole, is unchanged, and on main it passes with either set-up; the new requirement is judged by `test_worn_throughout_1708.cpp`'s cases, which fail on main.

passes on base: puzzle 2a: a puzzle solved in gloves, then a bare hand on the hot beaker: the loss is said, and no start again (Stage 1644): only reworded in its set-up (the three pieces on before the solve, then only the gloves come off); its judgement, that a solved puzzle is not unsolved by a later burn, is unchanged and holds on main too.

passes on base: worn_throughout: a hazardous vessel never held reads 0, and a harmless one's reading is 0 too (Stage 1708): a guard of the quantity's base case (never held reads 0); on main the quantity is unknown and the reading is absent, which the test's helper reads as 0, so the case cannot tell them apart; the cases that play the carry judge the behaviour.
passes on base: worn_throughout: a later hold of the emptied beaker does not overwrite the bare hold (Stage 1708): a guard of the rule that a hold which asks nothing leaves the record: on main nothing records, so the unrecorded 0 reads the same; it fails only with the record and a wrong early replacement
passes on base: worn_throughout: a bench that offers no gear asks nothing of any hold (Stage 1708): a guard that the bench's gear limits the asks (the neutralisation's records stand); on main no hold asks anything, so the notice is absent there too
