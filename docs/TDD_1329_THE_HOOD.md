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

## Five runs to find out what a hood is

This stage was wrong five times before it was right, and every fault was in what I thought a fume hood was rather than
in the code that built one. The runners found each in turn, and the sequence is worth keeping, because four of the five
look like wiring faults and only the last one is.

**One: a face that hands the fumes back.** The face and the duct began as `PHASES_GAS` edges with a `convection` of the
room's draught. `Edge::convection` is documented as "the volume a second that crosses **each way**" -- it is two-way by
construction, so the hood breathed its fumes back into the room as fast as it took the room's air in. Containment came
out at 62x where the test asks 100x.

**Two: a stack that discharges at the intake.** With the face made one-way, the duct still emptied into the shared
`outdoors` cell -- the same cell the room's own vent draws its clean air from (Stage 1280). The hood was venting into
its own supply. A `stack` cell was added, with a wide edge to the room, so what goes up the duct is gone.

**Three: a pump with no work.** Both the face and the duct were then pumps, and both were refused in silence: a pump's
work is a reservoir's along an edge of its own (Stage 101, the bell jar's is the mains'), and I had passed `EdgeId{-1}`
for it and thrown away what `set_pump` returned. The hood stood there as a box with a hole in it. **The test caught
this only because it printed a number**: "the hood holds 0.028705603395 mol and the stack 0" -- a stack holding exactly
zero is not a leak, it is a fan that was never built. Without that `MESSAGE` I would have gone on reading the room's
0.152 ppm as a containment failure, which is what I had been doing for two runs.

**Four: an edge that names a cell the world does not have.** The work edges were added beside the hood, which is built
at the bench's own place in the file; the mains reservoir is made some seven hundred lines later, with the bell jar's
pump. One edge naming a cell that does not yet exist refuses the **whole bench**, so every test in the stage failed at
`Lab::open` with "an edge names a cell the world does not have". They are added with the bell jar's now.

**Five, and the real one: two fans in series is not a hood.** With both pumps working, `T3` failed at step 28731 --
"cell 1 is not above 0 K". The face swept its volume in and the duct swept its volume out, and nothing in the world
could balance them: the hood's own air was pumped down towards absolute zero. No amount of tuning the two rates fixes
that, because the shape is wrong.

**A hood is one fan and one opening.** The duct is the fan: a pump, one way, along an edge that is no gas path. The
face is the open sash: a plain gas path, so the room's air flows in to replace exactly whatever the fan takes, and the
hood can neither empty nor burst. The sash's diffusion is its own geometry -- the opening's area over one square's
depth.

What keeps the fumes in is then not a one-way face at all. It is what keeps them in in life: the fan carries the hood's
air away far faster than anything diffuses back out of the sash. That is a Peclet number, not a valve, and a real hood
at a face velocity of about half a metre a second has an enormous one. **Containment stopped being a thing I had to
contrive and became a consequence of the device**, which is the sign that the shape is finally right.

### What this cost, and the lesson I would keep

Five remote round trips, about an hour and a half of waiting, for a device anyone can describe in a sentence. Two of
them (three and four) were mine to avoid: a `set_pump` whose refusal I discarded, and an edge built before its cell.
The shape faults (one, two, five) were not findable by reading the code, because the code did exactly what I asked.

The thing that actually broke the deadlock was a test that **prints the quantities it is judging** rather than only
asserting about them. "The hood holds 0.0287 and the stack 0" is a diagnosis; `CHECK(clean < 0.01 * fouled)` failing at
0.152 against 0.0946 is only a complaint, and it sent me looking in the wrong place twice.

**That count was wrong when it was written.** Five became eight remote runs, and what ended it was not a run: see
"Three more runs, and the two minutes that ended them" below, and the cost section under it.

## Three more runs, and the two minutes that ended them

The section above was written after the fifth run and called the shape "finally right". It was not. Three more remote
runs followed, and then the thing that actually worked, which was not a run at all.

**Six: a sash with the diffusion of an open hole.** The fan now worked -- the hood held 0 mol and the stack had all of
it -- and the room still took 1/62 of what it would have. The leak was the sash, to which I had given the plain
diffusion of its opening: area over a square's depth, some 15 m of conductance, against which a fan of a fraction of a
cubic metre a second cannot win. That is not how a face works. A gas crossing a face against air coming the other way
decays over a length D/m_s, so what diffuses out is the plain opening times exp(-Pe), Pe = m_s * depth / D. **One
formula, no special case**: a face of no speed draws nothing and its sash is a plain hole (Pe 0, exp 1); a face at
OSHA's own speed passes nothing back (Pe 850); a weak fan sits honestly between -- 4e-8 of a hole at a centimetre a
second, 0.18 of one at a millimetre. D is a gas in air at room temperature, about 2e-5 m^2/s, and because the factor
underflows above roughly a centimetre a second, a factor of two either way in D changes nothing.

**Seven: a face with no conduit is not an opening at all -- it is one gas volume.** The Peclet factor barely moved the
number: 0.15287 ppm became 0.15214, where the test asks for a hundredth of the room's 9.46. The hood held 0 mol and the
stack 6.8e-5 while the room gained 0.0147, so the fumes were not diffusing out of the sash; they were never leaving by
diffusion. `world.hpp:178` had said so in one line all along, and I had read it for the conduit's sake and not for
mine: "with one, each end keeps its own pressure and it is no gas path; with none, what crosses runs to **one pressure
at once**". So the sash was given a conduit of its own, its bore the circle of its opening.

**Eight: a change that makes no difference to fifteen digits.** The conduit did not move the room's figure either:
0.15214147439205244 ppm before it and 0.15214147439205244 after, identical to fifteen digits, with no refusal logged
and no assertion fired. **A change that makes no difference to fifteen digits is a change to something that was never
in the path** -- three runs in a row I had changed the face, and the last two had changed nothing. So the next run
diagnosed instead of fixing: both cases printed where the ammonia actually sits, in the room, the hood, the stack and
outdoors, with and without a hood. My own TDD says, two sections up, that a test which prints the quantities it judges
is what broke the last deadlock, and I had gone back to reading a ratio anyway. The figures said at once what no ratio
could: of 0.0147 mol given off, about 2e-4 sat in the room, the hood and the stack together, and the rest had left
through the **room's own vent** (Stage 1280) to outdoors, in both labs. The accounting was wrong, not the hood.

**Then it was built locally, and two faults fell out in two minutes.** Both physical, neither findable from a ratio:

- **The hood was an elastic cell.** A fan on an elastic cell does not lower its pressure, it *shrinks* it. The hood
  held 0 mol of gas in all -- a hard vacuum, where a beaker gives off almost nothing (5.7e-8 mol in 600 s against the
  room's 9.5e-3) and a cell's temperature has no meaning. Which is exactly what `T3`'s "cell is not above 0 K" had been
  telling me **five runs earlier**. A fume hood is a box of a fixed size: rigid, at the volume this stage already
  computes, so pumping it lowers its pressure and air comes in through the sash.
- **With the hood rigid, the fan emptied the room**, 1000 mol to 0 in 200 s, because it throws 0.17 m^3/s out of the
  building and nothing put it back. Every real lab must return the same air or the room goes to a negative pressure and
  its doors will not open. So the building's make-up air is a pump from outdoors at the fan's own rate.

**And one more, found the same way.** A vessel's mouth opens to the air it stands in, and a burner's own air moves with
it, when it is carried *along* the bench. `stand` has repointed since Stage 101; `place`, which is what a drag along
the bench ends in, never did. So a beaker set down inside the hood went on giving off into the room exactly as if it
had never moved: the room's ammonia came to 0.00324689283 mol either way, **the same to ten figures as a lab whose
beaker never left the bench**, which is how the fault was found.

**And a twelfth, found by reading my own changelog.** The entry for this stage claimed that a torn bag asked `air_at`,
among "the four paths" that reach the air by place. Checking that claim against the code, before the stage was asked,
showed two faults in one sentence: there were five paths by the entry's own list and six once a tap's sink joined them,
and the torn bag was not asking `air_at` at all -- `lab_step.cpp` named `air`, the room's, so a bag torn inside the
hood emptied into the room exactly as the carried beaker had. One rule by place had two exceptions in it, and both were
written down as though they were not. A claim in a document is worth checking against the code for the same reason a
figure is: it is the claims nobody checks that ship.

### What eight remote runs cost, against two minutes of a local build

This is the lesson of the stage, and it is worth more than the hood.

Eight remote round trips, each returning about one bit of information about a four-line question, and three of them
returning none at all, because the thing I was changing was not in the path. Then one local build, and two physical
faults in two minutes -- after which the stage was right.

The remote runner is the correct tool for a gate, which must run where CI runs. It is the wrong tool for a diagnosis.
A run that answers "still 0.152" tells me almost nothing and costs ten minutes; a local build that prints where every
mole sits tells me everything and costs one. **When three runs in a row do not move the number, stop running and start
printing**, and when the question is physical -- is this cell rigid, where does this air come from -- build it here.

Two of the faults had been shouting their own names for five runs: `T3`'s "cell is not above 0 K" was the elastic hood,
and `world.hpp:178` was the sash, in one sentence, in a file I had already read for another reason. An assertion that
fires with a message naming the physical condition is worth more than any amount of re-running, and I ignored two of
them while waiting on runners.
