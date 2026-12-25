# Stage 1329: the hood over part of the bench

T-SAFE-2's second half (the vent is Stage 1280, landed with the room's air changed six times an hour). The roadmap
settles the mechanism: "a hood over part of the bench whose mouths vent to its duct". What the player sees and reaches
is asked of the inbox as q1334 (where it stands, whether it always draws, how a vessel shows it is inside, and what
stays on the room whatever it does), and nothing is built until that is answered.

## The mechanism, which needs nothing new

Written down before the answer because it holds whichever way q1334 goes, A1 or A2: the hood is **a chamber**, as a
bell jar is (`glass::Vessel::chamber`, Stage 101). Then:

- `Impl::gas_around(x)` already walks an item's `stands_in` chain and returns the cell of the first chamber it stands
  in, falling back to the room's air (`lab_vessels.cpp:1047`). A vessel in the hood therefore breathes the hood's own
  cell with no change to that function at all.
- `Impl::repoint_mouths()` already moves a mouth when the air around a vessel changes, taking it off at the pressure
  it stood at and joining it to the air it now stands in (`lab_vessels.cpp:1056`). Putting a flask into the hood, or
  taking it out, is the bell jar's path exactly.
- Nesting comes free: a tube in a beaker in the hood breathes the hood, because the chain is walked to its end.

What makes it a hood rather than a jar is where its air goes, and that is Stage 1280's own mechanism reused twice:

      the room's air  --[ the face: convection, w * h * 0.4064 m/s ]-->  the hood  --[ the duct ]-->  outdoors

Both edges carry a volume a second, as the vent does; the face's figure is `hood::drawn_m3_s(w, h)` from
`data/hood.json`, OSHA's 80 fpm (29 CFR 1910.1450 App A C.4(g)), already cited and gate-tested in Stage 1280. A jar is
sealed but for its stopcock; a hood is open at the front and draws the room's air through itself, which is why nothing
that evaporates inside it reaches the room, and why it costs the room nothing to have one.

## What stays on the room (q1334's part D)

Four things reach the room's air by their own path rather than through a vessel's mouth, so a hood over them does
nothing until each is given its own stage: a spirit burner's vent (`lab.cpp:513`), a burner's zone (`lab.cpp:578`),
a puddle on the bench (`lab_puddles.cpp:157`) and a torn bag (`lab_step.cpp:940`). They are named here so that the
first player to stand a burner in the hood and still foul the room meets a known limit and not a mystery.

## Tests, records, the ask

To be written. The stop with its bench reset is the other half of T-SAFE-2 and comes after the hood, never before it:
a stop with no way to keep the air clean would make an experiment that works today impossible (q1171).

## What q1334 settled, and what was built from it

The inbox answered within the user's q1149 (4): **A1**, the hood a part of the bench the bench itself declares, never
carried; **B1**, always drawing at the sourced face velocity, the sash left to T-SAFE-5; **C1**, the player knows by
where it stands, the hood drawn around its cells, never colour alone, the outline given a shape of its own; and for
**D**, one general rule rather than four -- whatever enters the air inside the hood's cells goes up its duct, by place,
whatever path brought it there.

### Where it stands, and how wide

The bench says: `"hood": {"col": C, "cols": N}`, or `"hood": null` for a bench with none; saying nothing gets the
default. The default is **not a number chosen by eye**: it is as wide as OSHA says a person at the bench is owed,
`space_per_person_m` 0.762 m (29 CFR 1910.1450 App A, C.4(b), cited since Stage 1280), in the bench's own squares --
0.762 / 0.034043 m, so **22 of the 56 cells**, at the right edge. The inbox's picture said "four cells" of a bench
drawn sixteen wide; the real grid is 56, so four would be 13.6 cm of hood, too narrow for a beaker. Taking the width
from the datum rather than scaling the sketch keeps the one number in it sourced.

### The height of its face, which OSHA does not give

A speed across a face is m/s; a draw is m^3/s; so the face needs an area, and OSHA's appendix gives the speed and the
width but never the opening's height. It is now a cited number of its own: **0.4572 m, 18 inches**, from North
Carolina State University's *Design and Construction Guidelines, Division 23*, whose Chemical Hood Design Requirements
say "A mechanical sash stop is required to limit the maximum vertical sash height at 18\"" and "Chemical hoods shall
be designed to provide a continuous face velocity of 110 fpm at a sash height of 18\"". An institution's guideline is
a weaker source than the rest of `data/hood.json`, so `docs/DATA_SOURCES.md` says so in those words, and only the
**height** is taken from it -- the speed stays OSHA's 0.4064 m/s, not NC State's faster 110 or 100 fpm.

That gives a hood 0.749 m by 0.457 m, 0.342 m^2 of face, drawing **0.139 m^3/s** at OSHA's speed -- about 295 cfm, and
three and a half times the whole room's vent (0.04 m^3/s at 6 changes an hour on 24 m^3 of air), which is as it should
be: a hood moves far more air than the room does.

### One rule, by place

`Impl::air_at(col)` is the whole of part D: **the hood's air where the hood stands over that column, the room's air
everywhere else.** Five places ask it, and no path has a rule of its own:

| what reaches the air | where it asks |
| --- | --- |
| a vessel standing in no chamber | `gas_around`, after the `stands_in` walk fails (`lab_vessels.cpp`) |
| a spirit burner's zone, plume and bottle vent | `lab.cpp`, where the burner is built |
| a gas burner's zone and plume | `lab.cpp`, the same |
| a puddle on the bench | `lab_puddles.cpp`, by the puddle's own `x_cm` |
| a torn bag | already `gas_around`, so it came free |

Nesting comes free with it: a tube in a beaker in the hood breathes the hood, because the chamber walk runs first and
the place is asked only at its end. And carrying a *vessel* in or out needs no new code -- `repoint_mouths` already
moves a mouth when the air around a vessel changes, which is how a bell jar has worked since Stage 101.

Carrying a **burner** does need its own line, and this is a gap the first build of the stage had: a burner's zone, its
plume and a spirit bottle's vent are joined to the air when the bench opens, and nothing moved them afterwards, so a
burner carried into the hood went on burning into the room. `repoint_places()` is the sibling of `repoint_mouths()`
that fixes it -- for each item, each of those edges joined to an air cell that is no longer the air at its place is
taken off and joined where it stands, carrying its phases, its exchange, its convection and its conductance with it,
and put back unchanged if the join is refused. It runs wherever `repoint_mouths` runs: at a bench's opening, at a
command that moves something, and when a vessel comes out from under a bell jar.

### What it looks like

`ui_paint.cpp` draws a frame around the cells and a row of teeth along its open front, with the word "hood" above it:
a shape, not a colour, as C1 asks. `Ui::locate("hood")` finds it by name, so the screen is tested natively like the
rest of it, and `LabView::hood_from/hood_to` is what both of those read.

## Tests

- `test_hood_law.cpp`: the new number at the guideline's own conditions -- 18 inches as metres, the face a person is
  owed, the draw that follows, and no opening drawing nothing rather than everything.
- `test_hood.cpp`: a bench has a hood as wide as a person is owed; a beaker of ammonia solution inside it leaves the
  room's air clean while the same beaker on the left fouls it; a bench that says `null` has none; a hood off the edge
  of the bench is refused; and the ammonia is in the hood and the outdoors, not destroyed (C1), and no less of it
  leaves the beaker for being inside one.
- `test_hood_carry.cpp`, at a person's pace: the player finds the hood by name on the screen, picks the beaker up,
  walks it across the bench a frame at a time, sets it down inside -- and from then the room gains no more, while the
  hood's own air does; carried out again, the room begins to gain once more.

## The save, and Stage 1280's bug not made twice

Stage 1280's own fault was a field whose absence from a save meant one thing and whose member default meant another:
`air_changes_per_h` was left out when it held the room's own rate, and the member defaulted to 0, so every saved lab
reopened **sealed**. The test that should have caught it never ran the save path at all.

Here the pair is honest. `hood_from` defaults to -1, which means *no hood*, and the save writes it only when a hood
stands on the bench; so a save without it is a bench with none, which is exactly what the default says. The cell and
both edges are the world's own, saved with its cells and edges, and three `ref`s say which they are. `air_at` asks
only those saved fields, so a loaded lab draws as the one it was saved from.

The test runs the save path for real -- opened, run, saved, loaded, both run on together and compared digest for
digest, and the loaded room checked to be still clean -- and the no-hood bench is loaded back as a no-hood bench
rather than gaining the default.

One difference worth naming rather than discovering later: a save written **before** this stage has no `hood_from`, so
it loads as a lab with no hood, even where opening its bench afresh would now give it the default one. That is the
right way round -- a save records the world as it was, not as a new bench would be built today -- but it does mean an
old save does not grow a hood by being loaded.

## What the runners found, and the two things it changed

The hood passed its own reading of itself and failed on a bench. Both faults were in the same place -- how a hood's air
is made to move -- and both are worth writing down, because each one was a general mechanism used wrongly rather than a
missing special case.

### A fan is not a draught (the face and the duct)

The first run put a beaker of strong ammonia inside the hood and found **more** of it in the room than the same beaker
with no hood at all: 15.2 ppm against 9.46. The cause is in `Edge::convection`'s own words -- "the volume a second that
crosses **each way**". The room's vent (Stage 1280) is entitled to that, because either way is the same clean air; a
hood's face is not, because the volume coming back carries exactly what the hood exists to take away.

So the face and the duct are **pumps**, the bell jar's own mechanism (Stage 101): each sweeps its volume one way, and an
edge a pump sweeps along is no gas path, so nothing diffuses back up it. Two in series at the same volume leave the
hood's own air neither gathering nor emptying. No new mechanism was added and no rule written for hoods alone: a fan is
a fan, and the engine already had one.

### A stack does not discharge at the window

With the face mended, the room still held **0.152 ppm against 9.46** -- the hood containing its fumes 62 times over,
where the test asks for a hundred. **The limit does not move**: it was written before any number was seen, and the rule
is that such a limit is never loosened. So the remainder had to be explained, and it was not a leak at the face.

It was the room **breathing its own exhaust**. The duct discharged into the same `outdoors` cell that the room's vent
exchanges with, so the path was hood -> duct -> outdoors -> vent -> room: diluted by the outdoors' hundred rooms of air,
then carried back in at six air changes an hour. 9.46 / 100 is 0.095 ppm, and the room measured 0.152 -- the right order
for that path and for no other.

**A real building does not do this and is not permitted to.** A stack takes a hood's air above the roof and away from
the building's fresh-air intake; that separation is what a stack's height is *for*. So the duct discharges into a
`stack` cell of its own, and what goes up it stays there. The view carries `stack_mol`, and C1's reading test reads the
stack where it read the outdoors.

**What that simplifies, said plainly**: nothing in the game gives the outdoors weather, a wind, or a place. A stack that
leads nowhere back is not a model of the sky -- it is the statement that a hood's exhaust does not return within an
experiment's time, which is true of every lab built to code and false of a lab whose stack is short or whose intake is
beside it. If the game ever models a yard, a wind or a window, the stack should discharge into it and a badly sited
stack should foul the room, because that is a real mishap and this track is about real mishaps.
