# Stage 557: instruments and the panel's pour change gradually (SM1 fixes part 2, R-SMOOTH-1)

Stage 547 §5 left three things that change at once in what is drawn: an instrument's step sideways, a vessel put back
tilted, and the pour from the panel. The user, 2026-12-17: "proceed with your recommendations".

## 1. What jumped, and why

| What | Why |
|---|---|
| A spectrophotometer steps ten pixels sideways as a cuvette is put in it (`beer`) | It is drawn with its middle under what stands on it, and on its own squares otherwise |
| The panel's pour: the vessel over the other's mouth, turned by 109 degrees, in one frame, and back in one | The command turns it fully for its first step and upright after its last |
| A vessel put back while it pours is upright at once | The same |
| A cuvette let go over a spectrophotometer, a flask over a balance: behind its case at once (`beer`, `dumas`, `battery` and others; found by this stage's first walk) | In the hand it is a layer nearer the eye; let go, it was on the bench's layer, behind what it was still over |
| A stopper hangs where its flask stood while the flask is carried, and is on it again as that is put down (`dumas`) | What stands on a vessel was placed by where the vessel stands, not by where it is drawn |
| A meter's lead ends where a carried beaker's rod stood, and is on the rod at once as the beaker lands (`galvanic_cell`, 131.6); a beaker's dew is where the beaker stands while it glides (`ammine`, `dumas`) | What is drawn from a vessel (a lead's end, a pour's stream, a coat, a hose) took where the vessel stands, not where it is seen |

Not so, though Stage 547 said it: that the panel's pour itself is instant. Since Stage 527 it runs beside the frames and
its level is seen to rise. The walk (Stage 526) has no thread, so for it the whole pour is one frame: those rows stay.

## 2. What was made

- **An instrument stays on its own squares** (the user, at the look: "the cuvette is the smaller object"): what is put on
  it is drawn at its middle, half a square from where the lab sets it where the widths differ by an odd number of
  squares; the hand holds it by the square under the pointer where it is drawn. The lab leaves an instrument on its own
  squares as what was on it is taken off, where they are free (before: from where that had stood, a square over). An
  instrument moved otherwise goes to its new place over 0.15 s, by Stage 547's way from the hand to the bench.
- **A flame flattens only under what is on its own layer** (the user, at the look): what is in hand or on its way from it
  is before the flame, and is no floor for it. Put over it, the flame flattens at once, as before.
- **The panel's pour**: the vessel goes from the hand to its pouring place, upright, over 0.15 s; then the command is given
  to the stepping thread, and the vessel turns as it begins; ended, it goes from where it is drawn to its own place, and
  turns back on the way. The command is one command still, its steps its own, so a journal, a replay and a record are as
  they were. Anything that asks for the lab meanwhile has the command given at once (a save, a close).
- **What is let go is set down from above**: over 0.15 s to above its place, on the hand's layer (Stage 547 did so only
  where a part of it was past the view's edge), and down over 0.1 s on the bench's (on the hand's while a part of it is
  past the view's edge there, but for one whose place is past it too: `combustion_ideal`'s flask over its burner). Above, nothing of it is behind an
  instrument or the bench's edge, and a glass foot has nothing dark near it: a ray sees through a vessel what is on the
  layers behind its own and nothing of its own, so a foot on the hand's layer has the pan under it in it, and on the
  bench's has not. Kept on the hand's layer until it stood, a vessel lost that at every put-down (the second walk: 59 rows
  new or worse, 22 of them main's own). Higher than half its width was not tried.
- **What is taken up comes nearer gradually** (`Nearness`): its body's depth, from the bench's plane to the hand's.
- **What is taken up rises first** (the user approved it, 2026-12-18; Open 6): on the bench's layer, in its place, by as far
  as the hand has moved from the press, until it is clear of where it stood (a glass vessel half its width; a thing
  standing in a vessel until its foot is over that one's mouth; anything else at once). Then it is the hand's, its
  nearness begins, and it goes to the pointer over 0.15 s. Let go before, it is set down on the bench's layer. A carried
  thing follows the pointer only from there: the tests that held it to the pointer from its first pixel hold it from
  its rise (`ui` Stage 21, `smooth` Stage 547, `kept.3` counted from the hand's plane). The panel's pour starts from
  where the vessel is seen.
- **What stands on, in or over a vessel is drawn with it**, in the hand and as it lands; and what is drawn from a vessel
  (a meter's lead, a pour's stream, a coat of dew or steam, a hose) goes from where the vessel is seen, on its layer.
- **A stand, a clamp or a tripod stays where its thing stood** while that thing rises: none follows its rise, to snap
  back as the hand takes it (a pipette's clamp 3 px, a beaker's tripod half its width: `hardness` 3, `gravimetric` and
  `sulfate` 20, `alum` 20, `ammine` 23, `quota` 12 and 13, `ksp` 6, `separate` 9, `copper_cycle` 10 and 11, by 78.1 each).
- **A vessel drawn at an instrument's middle, taken up and put back where it was, stays**: the grab keeps how far it was
  drawn from its footprint, and its own place is judged by it (`antacid` played as a person: a flask clicked was put a
  square over, which a tutorial refuses).
- **A turn on its way needs nothing of the lab**: the scene lays a vessel's liquid for the turn its body is drawn at.

Whoever draws to no display (a script, a test, the walk) has the pour done in its press, as before.

## 3. Measured

| | Way | Largest step in a frame |
|---|---|---|
| A spectrophotometer under a cuvette, at 60 frames a second | 10 px | 1.7 px |
| The acid from the hand to the flask and home, at 120 | 493 px | 39 px |
| A stopper from its place on its flask, the flask carried 240 px | 240 px before | under 0.001 px |

## 4. Open

1. The walk sees a panel's pour as one frame (§1).
2. The pour runs as fast as the machine runs it, some tenths of a second for seconds of the lab's clock: not slower on a
   slower scale.
3. A solid tipped from the panel is in the other vessel at once.
4. A flame takes a sample's colour at once.
5. A flask taken off a balance has its pan in its foot at once (`dumas` step 3: by 55 on the eye metric, 78 before).
6. What is taken up is on the hand's layer at once, at the bench's plane: a stand's top or a gauze is in its foot at once,
   and a thing taken out of a vessel is in front of its liquid at once (a thermometer out of its beaker, a pipette out of
   the iodine, a beaker out of a bath). So is a click whose pointer moves a little, as a person's does: it takes up and
   puts down in place. Main has the same moments, each the thing 120 px nearer at once; this stage's walk finds them
   larger in a smaller area, and by the thing's name (`mountain` 3, `boiling_point` 5 and 6, `solubility` 4,
   `thermometer` 3, `redox_titration` 15, `ammine` 11). Done: what is taken up rises first (§2), the user's choice.
7. (Done at the look: a flame flattens only under what is on its own layer.)
8. What rises out of a vessel tall enough reaches the band over the room, and is on the hand's layer there at once:
   `titration` and `titration_curve` 5 (a pipette, by 34.7), `siphon` 4 (the syringe at 60 mL, by 138.6 where the
   record's was 77.3). Recorded with the user's approval (2026-12-19), for the next SM1 stage.

## 5. The walk against main's

Every experiment walked on this stage and on main at the same base (8b0445f4c): 79 rows new or worse against the
record on this stage, 76 on main, 60 of them shared. Of the 19 the stage alone has, 8 are main's same moments under the
thing's own name (`flames` 22 and 28, `charles` 7, `vapour` 6 and 7, `ammine` 11, `separating_funnel` 16, `capillary`
2, each no larger than main's); 6 are Open 6; `combustion_ideal` 2 is mended (§2); `vinegar` 7 (13.9) and `ksp` 10
(12.0) are a flask beside a burette's stand as a pipette is let go into it. Main has 16 rows the stage has not: the walk's
threshold sees a little noise.

Again with the rise, on main 5a8aeba29 merged (2026-12-19): 73 rows new or worse on this stage, 78 on main walked at
5a8aeba29 itself. Main's 24 the stage has not are mended by it (taken up and put down: `dumas` 11 and 12,
`magnesium_oxide` 2 and 20, `specific_heat` 8, 14 and 17, `settle_or_spin` 8, `combustion` 9, ...). The stage's own 19
are recorded, the user's approval (2026-12-18 for groups A to C, 2026-12-19 for the rest): `flames` 22 and 28,
`iodine_clock` 7 and 13 and `rates` 4 and `standardise` 2 (standing rows under another body's name), `mixtures` 4 to 6
(main's own under the vessel's name, smaller), `quota` 4, `standardise` 3, `redox_titration` 15 and 16, `vinegar` 7,
`ksp` 10, and Open 8's three. Main's 54 left are its own (smooth.yml has failed on them since 2026-12-16), for the next
SM1 stage.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | Instruments, the panel's pour, a vessel put back turned; their tests | done |
| 2 | Every lab entry and every experiment's walk | done: the lab tests pass on the runners; the walk against main's at the same base (§5) |
| 3 | The user's look | 2026-12-18: "looks really good"; the instrument stays, the flame's floor on its own layer (§2) |
| 4 | Signed off | 2026-12-19: "Approved, land and proceed"; the stage's own 19 rows recorded (§5) |
