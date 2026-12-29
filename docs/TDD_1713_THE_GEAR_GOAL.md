# Stage 1713: the first goal of puzzle 2a is to put the gear on (the user, 2026-12-28)

**Why:** "In 'Carry it safely', the puzzle doesn't say anywhere to put on my gear. The first goal should be 'put on your gloves' ... Also, there
should be a highlight toward the glove icon." The acid asks the gloves, the coat and the goggles (Stage 1708), so the first goal names all three.

**What changed**
- Goal quantity `worn` (measure: gloves, lab_coat, goggles or gas_mask): 1 while that piece is on the person, 0 otherwise (conditions.cpp, lab_items.cpp).
- A bench goal with no `slot` and no `item` is a goal of the person (slot 0; the bars' goals already read so): it has no home in the outbox
  (lab.cpp; the schema's `slot` is no longer required). It is met while its terms hold, and unmet again when the gear comes off.
- Puzzle 2a (`carry_safely`): the first goal `gear_on`, "gloves, coat and goggles on" (terms `worn` for each); the three beaker goals keep their slots 1 to 3.
- The screen rings each gear icon that an unmet, unlost goal's `worn` term points at and that is not on (`Ui::Impl::gear_pointed`), the ring's
  alpha eased 0.4 s in and out with a smoothstep (SM1; `ease_gear_hint`, drawn in `paint_gear`). General: any goal that reads `worn` is pointed
  at, not a branch on the puzzle. The element's value for a piece asked reads "not worn, a goal asks it".
- Hints: the first says to put the gear on first; the third says "the three beaker goals" are lost with a fallen bar.
- 1708's review minors: the glass threshold tested at 54 and 58 C; the GHS reserve wording says the reserve is weighed only at the extreme
  pH values (it could class an extreme-pH liquid lower, and the lab never does); the Tests paragraph and `wall_groups`; `read_view.valid = false`
  after `move`'s pretend set-down.

**Tests** (`test_puzzle_2a.cpp`): the first goal is `gear_on`, unmet at the start; each of gloves, coat and goggles reads "not worn, a goal asks it" and
the mask "not worn"; put on at a person's pace one by one, the goal is unmet until the third, each piece stops being asked as it goes on; taking one
off asks it again. The existing cases count four goals.

**Mends from Judge's review of the pictures:** (1) the lift's and the put-down's words (the person's gear) are also told by the Stage 1698 notice line (`LabView::person_said`, counted by `person_said_n`; the screen sets `message` once for each), whole, since a Warning in the notices panel is read by nobody with the panel shut; the clock menu's foot is unchanged. (2) The person's goal is drawn first in the top bar with the others (`paint_goals_pill`) and has no chip (`strip_goals` takes slotted goals only). (3) The rings sit on the words beside them ("eyes", "body") because the bars' own icons do on main; the ring is 3 px outside the icon and moves nothing: left to Screen's S6.

**Records:** puzzle 2a's own record, if any, is named in the ask.

**Fail-first: cases that stand on main**

passes on base: worn_throughout: heat asks the gloves only past CENELEC's 56 C one-minute glass threshold (Stage 1708): the case is 1708's own, which stands on main; this stage only moves its two temperatures to 54 and 58 C, where the threshold is 56.

passes on base: puzzle 2a: undo does not take back what reached the hands, so the lab does not offer it (Stage 1644): the case is 1644's own, which stands on main; this stage only makes it read the hot goal by id (the front goal is the gear's now), a mend of its honesty, not a new behaviour.

Tests added in review: the ring drawn frame by frame; two more goals of the person with a goal asking a piece off; a one-second frame raising the ring only a step.

The lift's and put-down's words name the vessel by its label where it has one ("hydrochloric acid, 1 M", "hot water"), its id otherwise (`lab_safety.cpp`); Stage 1708's quoted words follow. `tools/pass_budget.json` is main's file (the shader's growth is Stage 1710's).
