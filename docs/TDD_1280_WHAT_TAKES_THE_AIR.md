# Stage 1280: what takes the air away

T-SAFE-2's first half (`docs/roadmap/ROADMAP.md`, R-MISHAP-1), GAME_SPEC §13.25, after Stage 1220's two bars
(`docs/TDD_1220_WHAT_IS_BREATHED.md`). The Inbox's q1171 set three conditions on this work: the room's size and its air
changes cited, ammonia's evaporation held to a measured flux or Henry's law, and no experiment that works today made
impossible. This stage meets the first and the third; the second belongs to the hood's own stage, which is where
ammonia leaving an open vessel is measured against something.

## Why this comes before the hood

Stage 1220 ends with a promise its own code could not keep: "it fills only as the room's air is changed", and nothing
changed it. The room was a sealed jar — what was boiled into it stood there for the rest of the session, and the bar
could only fall. That is not a laboratory. So the vent comes first, alone, and the hood and the stop follow together.

The order is deliberate, not convenient. **The stop must not land before the hood.** A run that ends when the room's
air goes bad, in a lab with no way to keep it clean, would make experiments that pass today impossible — exactly what
q1171's third condition forbids. With the vent in and no stop, nothing becomes impossible: a fouled room recovers, and
the bench still only warns.

## The model

No new mechanism, which was the point. A gas edge's `convection` is already **a volume a second** (GAME_SPEC §4.3, the
kernel's own comment: "a volume a second by buoyancy carries the moles of the pressure it is at"), and
`Simulation::exchange_gases` drives the two ends toward equal fractions. So:

- the **vent** is an edge from the room's air to the outdoors whose convection is the room's own air as a volume times
  its air changes a second: `room_air_m3() * changes_per_h / 3600`.
- a room ventilated at that rate loses its contaminant as `exp(-rate * t)`, which is what a well mixed room does, and
  what the kernel's approach to equal fractions already gives. Nothing was special-cased to get it.
- the **outdoors** is a cell of a hundred rooms of clean air. A hundred and not a thousand for a plain reason: at a
  thousand rooms its own internal energy, in quanta of a nanojoule, stands within an order of what an int64 holds, and
  a conserved quantity near its type's end is a bug waiting for a hot day. A hundred leaves the room settling at a
  hundred and first of what it held — about 3 % of it an hour on, which a test of mine reads and names, and which is a
  building's own re-entrainment rather than a flaw. It is not a sink: a reservoir cannot hold matter, and a
  sink would break conservation (C1). What leaves the room is in it, and returns only in the small — as a building's own
  re-entrainment does.

The room's **size** is no number of the data. A room is whatever air its bench holds (`room.air_mol`, a thousand moles
by default, 24.0 m^3 at the room's pressure and temperature), so the vent is a *share* of that air a second and a bench
of any size changes its air at the same rate. That is how q1171's "the room's size cited" is met honestly: the size is
the bench's own and stated, and only the rate is OSHA's.

## The data and its source

`data/hood.json`, every number quoted from 29 CFR 1910.1450 Appendix A, OSHA's non-mandatory National Research Council
recommendations (`osha1990chemhygiene`, a US government work, read 24 December 2026), held by the gate test `measured:
OSHA's laboratory air, the room's changes and the hood's face (Stage 1280)`:

| what | the document's words | where |
| --- | --- | --- |
| the room's changes | "Rate: 4-12 room air changes/hour is normally adequate" | C.4(f) |
| the hood's face | "hood face velocity should be adequate (typically 60-100 lfm)" | C.4(g) |
| the hood a person is owed | "A laboratory hood with 2.5 linear feet of hood space per person" | C.4(b) |

The hood's two rows are read now though the hood is built next: they are one document's figures, read once, and the
test crosses them against a maker's hood (four feet of face with its sash eighteen inches up draws 590 to 775 cubic feet
a minute at those speeds, which is what such a hood is sold as).

I nearly took these numbers from memory. A search cast doubt on both — it reported that Appendix A is only a digest of
*Prudent Practices* and that the face velocity is "80-100 fpm" from a different standard. Reading the document itself
settled it: both figures are in it, verbatim, as printed above. The lesson is the repository's own rule — a number goes
in `data/` from its source, not from a summary of its source, and not from a search that summarises the summary.

## What a bench may say

- `room.air_changes_per_h`: its own rate, inside OSHA's 4 to 12, or **0 to seal the room** and keep everything it gives
  off. A rate outside that range is refused at open, with the range in the message.
- `room.air`: what its air already holds, mol by gas — a room already worked in, so a test of the vent need not boil
  anything first. Any gas of the table; a liquid or a solid named there is refused.

## Tests

`native/tests/game/test_vent.cpp` (the behaviour) and `test_hood_law.cpp` (the data's gate test):

- what stands in the room leaves at the rate OSHA gives: a tenth of an hour at six changes leaves 1/e of it, five time
  constants under a twentieth.
- the room's bar falls on fouled air and **fills again** over an hour, to over 0.95 — §13.24's promise, now kept. The
  test reads 15 ppm of ammonia, under its long-term limit of 25: at 60 ppm the bar reads 0, the limit passed twice over,
  and a bar resting on its floor says nothing about whether it fills.
- a sealed room keeps what it holds, to within a fiftieth, over an hour.
- a bench's rate outside the range is refused; 0 and the range's ends are taken.
- a sealed room is still sealed when its lab is opened again. The rate is saved with the lab, as the room's pressure
  and its seed are: without that, a room that kept what it gave off would open again changing its air six times an
  hour, and an experiment built on keeping it would quietly stop keeping it.
- **a room at OSHA's own rate still changes its air when its lab is opened again**, held to the first lab's digests
  step for step (§18: D2). This is the test the stage needed and did not have; what it caught is below.
- conservation: the room's ammonia and the outdoors' together are what the bench began with, to a thousandth, while the
  room's own falls under a quarter of where it started.

## What a loaded lab forgot, and how a passing test hid it

A save holds a bench's rate only where it differs from the room's own, so the field is absent from every ordinary
save. The member it fills was declared `double air_changes_per_h = 0.0`, so **absent meant a sealed room**: a lab
loaded from a save stopped changing its air altogether. It now defaults to `hood::room().changes_per_h`, so what is
absent and what is written say the same thing.

Three gates that read no stored record said so plainly — `capi_c_smoke` ("a saved lab did not load as itself"),
`chemsim_resume` ("run --from: another lab", "step: another lab") and `chem_tool_save_at` — and `lab_state_declared`
added that `outdoors` and `vent` were declared in no record at all; both are now saved as the cells and edges they
are. The fault reached beyond pace: **every saved game** would have reopened with the room sealed.

The part worth keeping in mind is how it got past the stage's own tests. Two tests here cover save and load, and both
called `lab::Lab::open` on a save. `open` takes a bench and refuses a save, so each failed at its first `REQUIRE` and
neither had ever exercised the path it was written for — including the sealed-room one, written in this stage
*because* the rate looked like something a save might drop. The worry was right, the test was written, and the test
could not have passed for the right reason. Both now call `lab::Lab::load`, and the new one compares digests rather
than a reading within a tolerance: at a tenth of an hour the difference a lost vent makes is far inside any tolerance
a reading would have been given, which is why `alum`'s part 1 drifted from its point by thousandths of a resolution
instead of failing outright.

## A room's volume is its air's, each step

The vent's flow is the room's air volume (`nRT/P` over the gases in the room cell) times its changes a second, taken
afresh each step. A fan moves a fixed volume, so a room whose air thickens with steam should not have its fan speed
up; the room's own size would be the truer figure. The two differ by about a thousandth — a room holds on the order
of a thousand mol of air and a boiling beaker adds of the order of one — so this is recorded as a known simplification
rather than mended at the cost of moving every digest again. If it is ever wanted exactly, the room's volume becomes a
saved field (it cannot be re-derived at load, the air having changed since the bench was read) and the flow is set
once instead of each step.

## q1171's third condition: is any experiment made impossible?

No. The condition the user set on this track is that no experiment that works today stops working, which is not the
same as no reading moving — the vent moves a great many readings on purpose. The gate answers it: on the mended build
every experiment gate, every session and every walk passes, and the only two entries that fail are `credits_drift`
(a generated file, since written) and `pace_points` (records to be made). Each experiment still reaches its own goals
with the room's air changing around it.

What the moved readings are, in the demo's worst case: the beaker's conductivity 1.3212 to 0.9395 uS/cm and its pH
5.4450 to 5.5930, 57.8 and 2.9 resolutions. Those are the beaker's own readings, not the world's totals. A boiled
beaker in a ventilated room keeps evaporating, because the room's air never saturates, and it takes back less of what
it gave off, because the room's air is carried outside; so it ends a little lower in dissolved gas and a little nearer
neutral. That is ventilation behaving as it should, and it is why the bars of §13.24 can fall and then fill again.
`alum`'s bath moves most of all (437.3 g of water to 441.4, 22.9 g of ice to 18.7, 413 resolutions): the vent keeps
replacing the cold air over the ice with air at the room's temperature, so more of the ice melts.

## Records

This section has been wrong twice, so it is worth setting the order down plainly.

1. The digests were first called void, for the save mend. That was wrong: a verify play opens a bench and never loads
   a save, so no straight play's digest could move, and the gate's digest entries duly passed against the records
   committed before that mend.
2. Then a second fault turned up, and it did move them. Every item taken out of the cabinet was arriving with a stray
   cell of its own named `<item>.outdoors`, a thermal edge from it to the room and a gas path from the room's air to
   it, because taking a supply out copies a template lab's cells and shares only the room, its air and the mains. So
   every bench that takes an item out of the cabinet moved, for a reason that was no part of this stage. The outside
   is shared now, a test of this stage's own holds it, and the digests are made again from that build.

The points and the parts were void throughout, a point being a saved lab.

**The digests.** Made from the build that has both mends in it. Six experiments carry readings beyond their
resolution, and they are listed for the user by `make approvals`: `triiodide` (5140 readings moved, the most by 41.1 of
its resolution), `flames` (3369, 1.1), `separating_funnel` (515, 2.94), `ethanol_rises` (224, 36.4),
`partial_molar_volume` (119, 1.46) and `magnesium_oxide` (84, 2.41). The stage goes on: records land first and
approvals follow, as the user settled on 12-19.

An earlier run of these records, before the stray-cell mend, listed eight experiments and a different set of them
(`demo` at 1028 readings, `alum` at 2756, `ammine` at 9008). Those figures were the stray cell's as much as the vent's
and are not this stage's; they are written here only so that nobody matching the two runs thinks a figure was quietly
dropped.

**The sessions.** `demo` and `pressure` made again; 23 of `pressure`'s lines are beyond their resolution and listed
with the rest.

**The points and the parts.** Void and made afresh, for the reason above. With Stage 1300's tool (a part now ends at
the first moment at or past its point, not only on it) `alum`'s four parts measure [6464, 3840, 3720, 5981] steps
against the whole's 19922 and `solubility`'s three [2392, 2235, 2484] against 7235. Nothing refused.

**The pace.** `carbonate` 1.29 and `hydrate` 1.31 of their recorded work, the longest part 1.26, in the burner steps
alone, measured twice and once by Watch. The inbox accepted both under its pace authority (q1315) as this stage's own
cost and not a debt, and its reason is written beside each ceiling in `work_why`. Nothing else moved: `magnesium_oxide`,
`spin_law` and `spectra` read over once and held when counted again, and `sedimentation_velocity` is as dear on main.

(Nothing remains here. The vent moves the air of every
experiment that puts anything into the room, so digests are expected to move; the readings beyond their resolution go
to `make approvals`, and the pace figures Watch measured — `carbonate` 1.29 and `hydrate` 1.31 of their recorded work
against a limit of 1.25 — go to the inbox with their reason once they are measured again here.)

## ammine's room warning, gone (the inbox, for the user's approval)

Stage 1220 gave `ammine` a warning at 2704 s: the room's bar fell past half of itself and said so. Under this stage
the warning is not there -- `bench/verify/ammine.readings.jsonl` carries a `warning 1 s` reading on main and carries
none here -- and that is the vent working, not a notice lost.

The arithmetic, from measured numbers only. The bar warns at `warn_share` 0.5 (`data/breath.json`), and the room's
share is the sum of each gas's `ppm / rel_ppm`, so for ammonia alone the warning stands at **12.5 ppm** (half of
NIOSH's REL of 25). Main's own record therefore measures the source: a sealed room reached 12.5 ppm in 2704 s, a mean
of **4.62e-3 ppm/s**. The vent takes air out at 6 air changes an hour, `k = 6/3600 =` **1.667e-3 /s**, and a room fed
at a steady rate against a first-order loss settles at `source / k`:

| | the room's ammonia | of the REL (25 ppm) | of the STEL (35 ppm) | the bar |
| --- | --- | --- | --- | --- |
| sealed, at 2704 s (main) | 12.5 ppm | 0.50 | 0.36 | 0.50, warns |
| vented, settled (this stage) | **2.8 ppm** | 0.11 | 0.08 | 0.89, quiet |

So the room settles near a ninth of its bar instead of climbing past half of it, and no warning is due.

**Measured, not only reckoned.** A probe opened `data/benches/ammine.json` with nothing done to it -- the bottle of
solution standing open, no gestures -- and read the room's ammonia each minute for twenty:

    1 min 1.221 ppm    5 min 1.534    9 min 1.744   13 min 1.886   17 min 1.981
    2 min 1.311        6 min 1.595   10 min 1.785   14 min 1.913   18 min 2.000
    3 min 1.393        7 min 1.650   11 min 1.822   15 min 1.938   19 min 2.017
    4 min 1.467        8 min 1.699   12 min 1.855   16 min 1.961   20 min 2.032

It **settles**, which is the whole claim: each minute adds about 0.91 of what the minute before added, so the rise is
the saturating exponential a steady source against a first-order loss gives, and it is heading to about 2.2 ppm rather
than climbing without limit. The bench standing open is a smaller source than the experiment played out (nothing is
poured or warmed here), so 2.2 ppm measured and the 2.8 ppm reckoned above for the experiment's own source sit either
side of each other as they should. Both are a fifth of the warning's 12.5 ppm.

**How much would it take to warn through the vent?** The warning needs 12.5 ppm, which against this `k` needs a source
of 2.08e-2 ppm/s -- **4.5 times** ammine's measured mean. That is the margin, and it is worth saying plainly because
it is not large: an experiment that gives off ammonia five times as fast as this one still warns, and should. The vent
has not switched the warnings off; it has moved where they begin.

**Against q1149 and q1171.** Both hold. No experiment is made impossible (q1171's first condition): ammine runs to its
end, its readings move within their resolutions, and the stage's own records show nothing of ammine beyond its
resolution. Exposure is survivable by the physics rather than by a rule (q1149): nothing here caps, clamps or hides a
reading -- the room's ammonia is lower because 6 air changes an hour of clean air carry it out of the building to the
`outdoors` cell, and the same conservation that holds for everything else holds for it. The gas is not deleted; it is
somewhere else, and C1 proves it.

What this does **not** say: that a person at this bench is safe in the lungs. The lungs' bar is a dose over time, and
2.8 ppm breathed all day is not nothing. It is under the long-term limit, which is what the REL is for, and that is
the claim being made here -- no more.

## What the vent cost, and why (found by Watch, 2026-12-25)

Watch measured this stage against main and found it had made `spectra` **1.9 times main's cost** -- 1.28 to 1.30 of its
own record against main's 0.675 -- in an experiment that holds nothing but lamps and has no vent in it worth the name.
`sedimentation_velocity` was up too, 1.27 at 100x against main's 1.13. A room's air changing six times an hour has no
business touching either, so the cost was not the physics: it was how the physics was written.

**The fault.** `set_vent()` ran **in every step**, from `lab_step.cpp`. Each time it took a census of the air cell to
work out the room's volume, and wrote `world().set_convection(vent, flow)` whenever the figure had drifted by more than
a millionth. With the vent itself moving air in and out of the room, that figure drifted on nearly every step -- so
nearly every step wrote to a world edge, and a world whose edges change cannot keep a cache of anything that rests on
them. The experiments that paid most were the ones that cache most and vent least.

**The mend, which is also the better model.** What a fan moves is a **volume**, and a room's volume does not change with
what stands in it. So `room_m3` is taken once, at the bench's opening, from its air at its own temperature and pressure,
and the vent's flow is set **once**:

```cpp
const double flow = air_changes_per_h <= 0.0 ? 0.0 : room_m3 * air_changes_per_h / 3600.0;
```

`room_air_m3()` is gone with the per-step census. This is not a cheaper approximation of what was there -- it is what
OSHA's six air changes an hour actually means. The old code made the flow follow the air in the room, so a room that had
breathed out some of its air would vent more slowly, which no fan does.

**Nothing here was found by me.** Watch measured it, named the two experiments and gave the figures against main. A
stage's own author sees its tests pass and calls it done; what this one cost elsewhere took somebody whose work is
looking.

## The sessions' records, and what the vent did NOT move (that title is withdrawn below: it moves 42 readings)

The gate failed three entries -- `chemsim_run`, `chem_tool_tables_in_play` and `pressure_session` -- which are one
record wearing three names: `bench/sessions/pressure.jsonl` was not this build's.

**Two causes, and the smaller one was mine.** Watch found it: the file on the branch was made with the vent at 09:56,
main was merged at 10:16, and the records pass of 11:21 left that file out -- so the file was simply older than the
merge, and that alone fails the gate. The sequencing was the fault, not the physics.

**What the digest difference actually is.** I first wrote that the pressure session's trace changes from its first
command because the room's air is replaced every step. Watch corrected that and the correction is right: command 0's
digest is taken at step 0, before the air has changed even once. What is there at step 0 is the vent's `outdoors` cell
and its edge, both in the world, and the two new fields `outdoors` and `vent`, which the digest reads. The moving air
can only show in later commands. (`room_m3` is not in it: at that commit it was declared nowhere, so it was in no table
and the digest never read it; it is declared `Derived` now, which the digest does not read either.)

**And the readings -- WITHDRAWN, 2026-12-25, and the third time one base fooled me.** I wrote here that *every
reading stayed within its instrument's resolution*: 306 moved in the pressure session, the most by 0.133 of one, and
1026 in the demo session, the most by 0.00916; and that **nothing here needs the user's approval**. That is wrong, and
the fault is the one this document already records twice over: **the base was the branch's own record copy, made with
the vent in it at 09:56.** A vented run held to a vented record moves barely at all. Held to MAIN's own records, which
is the comparison that means anything, the same two sessions move like this:

| session | readings moved | BEYOND their resolution | the worst |
|---|---|---|---|
| pressure | 403 | **24** | 46.05 of one |
| demo | 1217 | **18** | 57.84 of one |

So this stage **does** move the sessions' readings past what their instruments can read, 42 of them, and they **do**
need the user's approval. Both are queued (`make approvals`, under `stage-1280`). The sentence about the stopper
popping where it popped still holds -- no threshold moved, nothing bursts at a different place -- but it was never the
whole account, and I should not have written "nothing needs approval" from a figure measured against my own output.

**What moved, and why it is one thing and not forty-two.** Every reading that went beyond its resolution, in both
sessions and in the seventeen experiments alike, is either a **conductivity** or a **pH**, in the same cells, moving in
the directions that go together:

| where | pH | conductivity |
|---|---|---|
| pressure, flask | 5.65265 -> **5.77300** (12.03) | 1.56304 -> **1.20315** uS/cm (46.05) |
| demo, beaker | 5.44196 -> **5.59008** (14.81) | 1.31611 -> **0.93548** uS/cm (57.84) |

A sealed room's air gathers the carbon dioxide that everything in it gives off; open water takes that up as carbonic
acid, and the ions it comes apart into are what a conductivity meter reads. Vent the room and its air sits at the
outdoor level instead, so there is less carbonic acid in the water: **the pH rises and the conductivity falls, together,
by the one cause.** The pair `ethanol_rises` shows it in the seventeen too (conductivity 0.2751 -> 0.2251 uS/cm while
pH 5.9074 -> 5.9949).

**And they move TOWARD the book's own numbers** -- but only the beaker may be read that way, and Watch was right to
stop me giving the flask as plain water. The two are at different temperatures, which is the whole of the difference:

| | its temperature | pH | reads | what H+ and bicarbonate carry there |
|---|---|---|---|---|
| demo, beaker (cmd 23) | 19.77 C | 5.5901 | 0.9355 uS/cm | **0.939** |
| pressure, flask (cmd 17) | **78.93 C** | 5.773 | 1.2031 uS/cm | about 1.1 |

The beaker is the clean case: water left in ordinary air settles at about **pH 5.6**, and at 19.8 C the hydrogen ions
that pH implies (2.570 umol/L), with the bicarbonate they come with, carry 0.939 uS/cm against the 0.9355 read -- four
parts in a thousand. The sealed room had it at pH 5.44 and 1.32 uS/cm, more acid and more conducting than water in a
real room ever is. That reading moved to where a first-year's own beaker sits.

The flask is **the same chemistry hot, not a different chemistry**. At pH 5.773 a 25 C reader would expect 0.67 uS/cm
and finds 1.203, which looks like something else dissolved in it; it is not. The flask holds nothing but water and the
air's own gases -- the only ions the record reads there are the carbonic system, and **its charges balance**: hydrogen
1.4841e-7 mol against bicarbonate 1.3694e-7 plus hydroxide 1.1460e-8, which comes to 1.4840e-7, closing to a part in ten
thousand. (Hydrogen is 8 % over the bicarbonate alone, and that 8 % is the hydroxide, which at 79 C is no longer
negligible: Kw is near 2e-13 there, so neutral water is pH 6.35 and this flask's 5.773 is mildly acid, as carbonic acid
makes it. Watch's reading.) -- but it stands at 78.93 C, where those ions
carry close to twice what they carry at 25. So the flask is not evidence that the vent lands on the book's water-in-air
figure; it is consistent with it once its own temperature is allowed for. (Earlier in the same session, at 100.4 C, the
flask reads pH 6.147: at that temperature 6.14 is NEUTRAL water, not an acid one.)

(One reading is worth naming though it needs no approval: the condenser's film of water, 0.0101 g -> 0.00064 g, 0.945
of one resolution. It is sixteen times less water, and a balance still cannot see it -- less vapour in a vented room
leaves less to condense.)

## A save from before the vent (the crash Watch found, and q1429's answer)

Watch found the gate's `lab_tests.layers_boil_line.2` crashing with SIGSEGV on a Linux runner at
061ef2755, where it opens the user's own two-layer save. **Every local run passed**, including that
exact ctest entry in 0.61 s.

The cause is a save written before this stage. Such a save carries no `outdoors` and no `vent`
field, so both ids stay at `CellId`'s own `-1`, and `Lab::view()`'s `gases_of` handed that `-1` to
`World::snapshot_cell`, which indexed its vector with **no check at all**:
`cells_[static_cast<size_t>(-1)]` reads off the FRONT of the array. Undefined, and it behaves by
machine: on this Mac the memory happens to be readable and it returns harmless rubbish, on a Linux
runner it faults. That is the whole of why a Mac could not see it.

My first reading of it was wrong and worth recording: I saw `add_cell("outdoors")` standing
unconditionally at `lab.cpp:395` and told Watch the mechanism might not hold. It does —
**`Lab::load` never calls `Lab::build`**, so that line never runs for a save. Right about the line,
wrong about which function reaches it.

Reproduced on a Linux runner BEFORE mending (run 51794957341:
`test_layers_boil_line.cpp:38: FATAL ERROR: test case CRASHED: SIGSEGV`), so the guard is not a
plaster over something unproven; with it, the same filter passes.

**q1429 chose option B**: the save is migrated as it opens, not merely guarded. `Lab::load` now adds
the outdoors cell, its edge and the vent when the fields are absent, before the checks against
cells, and works `room_m3` out there. The outside is a hundred rooms of the SAME ATMOSPHERE AND NONE
OF THE FUMES (`OUTSIDE_ROOMS`, named once in `lab_impl.hpp` because `Lab::build` and `Lab::load` must
agree), at the room's own temperature — which the save carries exactly, the room being a reservoir
(`lab.cpp:307`), in `meta.reservoir_temperature`.

Two faults of my own inside that migration, both found by measuring rather than by reading:

- **The vent had no flow.** The outdoors read `1133.1922995913` mol at load and
  `1133.1922995913` after half an hour — the same to thirteen figures. `set_vent()` was never called.
- **Calling `set_vent()` for every save would have been far worse.** `room_m3` is `Derived` and
  saved nowhere, so it stands at 0 for a save that already carries its vent; working a flow out of
  that 0 would have STOPPED THE VENT OF EVERY SAVE THIS STAGE HAS EVER WRITTEN. It is gated behind
  `vent_made`, so only the vent this load just made is given a flow. The save/load rule (lab.14.x) is
  what would have caught it; it is now a case in `test_vent.cpp`.

q1429 also asked for the load to say so, and it does: an **Event**, not a Warning, since nothing is
wrong and nothing of theirs is lost — "this lab was saved before the room had a vent: it is
ventilated from now on". The room they come back to is not the room they left, and what it has held
since they saved will thin out as they watch.

### An assertion of mine that proved nothing

My first new case passed **with and without the guard**, 124 assertions either way: I checked by
removing the guard instead of assuming. A green tick there would have implied cover it does not give.
The case that does hold the behaviour asserts the experiment's own gases reach the outside
(1133.19 → 1182.04 mol); an earlier draft asserted only that `outdoors_mol.count("nitrogen") == 1`,
which passes whether the vent works or not, and I nearly left it at that. The room's TOTAL cannot be
asserted to fall at all: that save is boiling, and its air grows 1000.67 → 1030.37 mol regardless.

## The kernel's own fault, and the 1014 reads behind it (Stage 1408, Chem)

q1429 asked for the kernel bug to be fixed in this stage by name, so `snapshot_cell` now asserts its
index (`CHEM_ASSERT`, with a case in `test_error_sink.cpp` that provokes both a `-1` and a
past-the-end id and reads them back through the sink).

Switched on, it fired **1014 times** across three test cases that have nothing to do with the vent:
`set_checking`'s D1 case, "a salt bridge taken off", and the Daniell multimeter. All three passed
before and after, for the same reason 1280 passed locally.

I offered Chem the wrong lead — "a thing removed, its id left at `-1`" matched my own fault, so I
guessed the salt bridge's teardown and offered to take it as Stage 110's. **Chem found it in one
line**: `Lab::Impl::past_tested` (Stage 880, the warning when a salt goes past where its dissolving
was tested) reads the cell before it asks whether there is one, and an item with no cell of its own
passes `-1`. They proved it by compiling every caller with a check naming file and line, which is a
better instrument than reading test names.

Their three-line mend is carried here (`ea2c3f6a47`, authorship kept) rather than landed separately,
and it had to be: **`CHEM_ASSERT` aborts whenever `CHEM_ASSERT_ABORTS` is set**, which is any build
with `NDEBUG` off, so landing the assert alone would abort every debug build of those two files on
the first of the 1014. I had the assert on a branch for an afternoon without seeing that, because the
RelWithDebInfo build I measured in only reports and carries on — which is exactly why I counted 1014
firings instead of meeting one abort. Verified together here: **1014 → 0, three cases, 47 assertions,
all pass.**

## The nine degrees that were not the vent's, and the record copies behind them (2026-12-25)

Watch read the gate on 30a9eefa5 and asked a good question before I made a record again: copper_cycle's beaker at step
12 was recorded at 75.791 C and read 66.353 C, and nine degrees is not a draught. It is not, and it was not the vent at
all. The whole of it was a record copy older than main's, carried on this branch since 12-22.

Four things I measured before I found that out, each of which says something worth keeping about what the vent does and
does not do:

| what | beaker celsius at step 12 |
|---|---|
| the record this branch carried | 75.791 |
| vented, 6 air changes an hour | 66.353 |
| **sealed, `air_changes_per_h: 0`** | **66.320** |
| the room-to-outdoors heat edge zeroed, vented | 66.353 |
| both off (sealed, and no heat edge) | 66.320 |
| **main's own source, built in this tree** | **66.320** |

Sealing the room moves that reading by 0.03 C, inside its 0.1 resolution. So the vent's air is not what moved it, and
neither is the 1000 W/K edge this stage hangs between the room and the outdoors: either path alone holds the room near
20 C, which is why taking away one changed nothing and why a single-variable probe could not see it. Main's own source,
built in this tree, gives 66.320 to the digit -- the same as this branch. The gap was never between the vent and no
vent; it was between the code and a record file made before Stage 1179 re-made main's at 09:32 and before the 16:10
train re-made them again.

Two things follow for anyone else carrying a long-lived branch:

1. **A merge of main does not bring main's records.** This branch merged main at 3a4af754de and HEAD still held the
   12-22 copy of copper_cycle.readings.jsonl. 188 files under bench/verify differed from main, 82 of them readings.
   `git checkout origin/main -- bench/verify bench/sessions` is what brings them, and it stages them, so
   `git diff --cached --stat` is worth reading afterwards to see it named nothing else.
2. **`verify --check bench/verify` reads the tree it runs in.** I ran main's own binary against this branch's record
   copy and read the disagreement as main's fault, and said so to Watch; main's record matches main's code exactly. The
   label was wrong on every number, and the numbers were right. Watch found it from git in one reply.

Against main's own copy, this stage moves copper_cycle by 1070 readings, the most by 2.47 of its resolution (the funnel
at step 12, 60.284 C to 60.531 C) where against the old copy it read 200. Those are this stage's, and they are listed
for the user.

### What the vent's own hand on the glass actually is

Worth recording, since it is the stage's own physics and I had it as a false lead before the sealed control killed it as
the CAUSE: the vent does reach into an open vessel's headspace, and the readings show it. At step 12 the beaker's steam
falls from 0.081 g to 0.024 g and its hydrogen from 0.0026 g to 7e-7 g, while its nitrogen and oxygen nearly double. A
just-drained beaker is mostly gas, so what it reads is what its headspace holds. Earlier, at steps 6 to 10, the same
exchange makes it +1.2 C HOTTER, because what leaves is hydrogen, which carries heat out of a headspace far better than
air does. The vent cools a vessel full of steam and insulates one full of hydrogen. Both are real; neither is nine
degrees.

## state.1: what an old save must still hold (Watch, 2026-12-25)

`test_state.cpp`'s state.1 pins the digest of three saves from before Stage 177. The vent gives every lab an outdoors
cell and an `air_changes_per_h`, so those digests move -- and Watch's objection is the right one: a digest written down
afresh would pass just as happily if the load had LOST something of theirs. A moved number is not a test.

So the case now says what it means, beside the digest rather than instead of it (the digest check is unchanged, against
the same three pinned values): it reads the save it loads, sums every species the save holds over its own cells, and
requires the loaded lab to hold the same amount of each, outside the vent's own outdoors cell -- the one thing the
migration adds. A load that dropped a vessel's contents fails it whatever its digest says. There is no new number in
the case: both sides are read from the file under test.

## What holds the outdoors at the day's temperature (and the four hours it took to find out)

**A stage that makes the room finite must read this section before it does so.**

`native/game/src/lab.cpp` carried a heat edge from the outdoors to the room reservoir, at 1000 W/K, for this stage's
whole life. It is gone, and these are the measurements that took it out -- an hour of a burner at full valve under an
open beaker, which boils the beaker dry (229.95 C, 12.16 mol of steam into the air):

| the bench | the outdoors after that hour |
|---|---|
| the edge at 1000 W/K, as designed | 20.000079 C |
| the edge at 0.0 | 20.000140 C |
| **the edge removed** | **20.000140 C** -- identical to the digit |
| and the AIR's own 1000 W/K tie loosened to 0 as well | 20.007527 C |

Liquid water outside, in every one of them: **0**.

**What follows from them, which is the part a later stage needs.** The outdoors needs no edge of its own because the
burner's heat never reaches it: it goes from the vessels to the room's RESERVOIR by the vessels' own edges, and a
reservoir is infinite. The room's air is tied to that reservoir at 1000 W/K too, so the air cannot warm either, and
the vent therefore moves air at the day's temperature into an outdoors at the day's temperature. Steam carries nothing
on that journey, because steam gives up its latent heat only where it condenses: the outdoors holds some 1053 mol of it
against a hundred rooms of air, about 1 % of a mole fraction, where 20 C saturates at 2.3 % -- and most of that 1053
was its own humidity before the burner was lit. **So it is the room's reservoir, not any edge, that keeps the outdoors
at the day's temperature. Make the room finite and every figure in this table changes.**

An edge that changes nothing a player, a record or a test can see is one more thing to read, to save and to step: the
simplest model that is right is the one to keep (the user's own rule). Chem chose its removal, 2026-12-25.

**How it was found, and what it cost.** From 18:46 to 23:0x the line read `0.0` with a `// PROBE` marker -- a probe of
mine from the copper_cycle heat-edge experiment above, live in the tree when I merged main and swept into `4ff4048927`
by a `commit -a`. Not one test in the suite failed for it. Chem read the line. It cost nothing in the end, because an
edge of nought conducts nothing: the records made in those hours are records of the bench this stage ships, and
`verify` against them is what proves it (0 readings moved).

Two checks were written for this and both are gone with the edge, which is the honest outcome: a case that holds the
outdoors within 0.1 K of the room passes whether the edge is there, zeroed, removed, or the air's tie loosened as well
-- it guards no mechanism, because no single conductance is what holds the outdoors. (One line of it is worth keeping
as a caution: I wrote "21.3 C" into that case's comment as the loosened figure, from a back-of-envelope sum, before
measuring it. It is 20.0075 -- three orders out, because the sum assumed heat reaches the air at all. A guessed number
in the voice of a measurement is worse in a test file than nowhere.)

## The records this stage moves, and what moves them (made again 2026-12-25, on main's own base)

Made once on the merged tip with main's `bench/verify` and `bench/sessions` as the base, so every reading below is this
stage's own and not a copy's age. 17 experiments move; the worst of each, in its own resolution:

| experiment | readings moved | the worst | experiment | readings moved | the worst |
|---|---|---|---|---|---|
| dumas | 234 | 70.9 | flames | 3381 | 6.9 |
| demo | 1028 | 57.8 | freezing_ideal | 61 | 6.65 |
| triiodide | 5140 | 41.1 | ammine | 7183 | 4.84 |
| ethanol_rises | 224 | 36.4 | freezing_point | 151 | 3.85 |
| alum | 2516 | 13.2 | extraction | 3373 | 3.59 |
| antacid | 670 | 12.1 | separating_funnel | 515 | 2.94 |
| heating_curve | 212 | 7.32 | magnesium_oxide | 310 | 2.6 |

All 17 are listed for the user beyond their resolution (`make approvals`), to approve after the land, as the rule says.

**What moves them is one reading in the main, and it tells its own story.** The worst move in nearly every experiment is
a conductivity (`uS/cm`) in an open vessel, and the direction is the same wherever the vessel holds plain water:

    dumas         unknown    5.17e-5 -> 3.34e-5 uS/cm   (down)
    demo          beaker       1.3212 -> 0.9395  uS/cm   (down)
    ethanol_rises tube_a       0.2751 -> 0.2251  uS/cm   (down)
    ethanol_rises tube_a       5.9074 -> 5.9949  pH      (UP)

Conductivity falling while pH rises in the same vessel at the same step is what a room with less carbon dioxide in it
does to open water: less dissolves, so there is less carbonic acid, so there are fewer ions to carry a current and the
water is less acid. That is the vent doing exactly what it is for -- the room's air is changed for the outdoors' --
and the two readings move in opposite directions, which a drift or a lost reading would not do.

**The exception, named rather than explained.** `triiodide`'s funnel_2 goes the OTHER way, 140.515 to 176.812 uS/cm, up
by 41 of its resolution. The carbon dioxide story does not account for a rise and I have not measured what does. It is
not claimed here. It is in the list the user approves, and if it wants an answer before that, it is one run away.

### The one before the record was made again

Worth keeping, because its figure looks alarming out of context: the first list this branch made carried a move of
**2704 of its resolution** in `ammine`. That reading is the room's own warning (`warning 1 s`), recorded at 2704.00011
on main and 0 here, so the "2704 resolutions" is the warning's own timestamp in seconds against a one-second
resolution -- the warning not happening at all, which is the section above this one, with its arithmetic and its
twenty-minute probe. Once the record was made again the figure is gone and ammine's worst is 4.84, a water bath's mass.

## Not landed: a bench refuses to open, and that is this stage's own (2026-12-26)

The stage was signed (inbox request 1599, provisional) and queued, and then TWO SEPARATE RUNS found faults. The
section below first said the train run found the enthalpy overflow: that was wrong, and reading the train's own log
corrected it. The overflow is from Watch's run 51889896999 (1280 alone on main's dad45160b); THE TRAIN failed on two
different tests, set out in the section after this one. Both are this stage's, and no record or figure excuses either. Written here before any work on it, so the next turn starts from the fault and not
from my memory of it. **Watch found it; we are over the usage budget until about 09:00 UTC, so it is recorded and left.**

**`lab_tests.flame_out.2` (`test_flame_out.cpp:39`): "the bench cannot be built: a cell's enthalpy does not fit the
integer range".** Energy is an integer in 1e-9 J (GAME_SPEC's conserved quantities are integers), so some cell's
enthalpy has grown past what that integer holds. Watch's reading, which I have not yet checked: the outdoors, or a room
of air the test sets up, is now too large a cell to hold -- which is this stage's doing, since this stage is what gave
the room its air and its changes.

**Why it outranks everything else owed here: NO BENCH MAY REFUSE TO OPEN.** This is not a reading that moved or a pace
that slipped; it is the lab failing to start. A stage that makes a bench unopenable is not landable whatever its
records say, and the provisional sign-off does not cover it -- the sign-off was given on evidence that did not include
this.

**What the next turn does, in this order:**

1. **Find WHICH cell overflows**, not which test fails. The test is the messenger.
2. **Ask whether any real lesson or puzzle comes near the limit** -- Watch's point, and the one that matters more than
   the test. A room-sized cell of air is not peculiar to `flame_out`; if the margin is thin, every bench with a big
   room is near it, and a limit that a test trips today is a limit a player trips tomorrow.
3. Only then the mend, and it is a kernel question (an integer range against a cell's size), not a knob to widen.

**Also owed, and smaller:** main took Chem's Stage 1532 (the solver's mend) at 03:11, AFTER these records were made, so
sulfate (3.59 of its resolution), copper_cycle (4.6) and alum's part 0 (another digest) must be made again on main
merged, and whatever is past its resolution against MAIN's records listed. Since the overflow mend is code, the whole
goes back through Chem for a re-ask; the sign-off already given does not carry across a code change.

## What the TRAIN actually failed on, which is not the overflow (2026-12-26)

`train.gate.cb4602c77.log`, the local tier, queued 03:09, on its way 03:33, **failed 03:42**. Two tests, neither of
them `flame_out`:

**1. `lab_tests.condensation_lab.4`** (`test_condensation_lab.cpp:279`), and it is a CONSERVATION check:

    CHECK( (steam_before - air_steam()) * WATER_G == Approx(out_g + in_g + mouth_g) )
    values: 0.052716393783075036 == Approx( 0.0871671336728051 )

More dew is accounted for than steam left the air, by about 1.65 times: 84.36 mg on the outside, 0.0096 mg inside,
2.79 mg by the mouth. The reading to test first is that THE VENT IS A SOURCE AND A SINK THE TEST DOES NOT COUNT -- in
a vented room `steam_before - air_steam()` is no longer all the steam that moved, because air left and came back. If
so the test's accounting is short, not the kernel's conservation. That is a hypothesis and it is not yet checked.

**2. `merges_keep_lines`**, and this one needs care:

    merge: !! the merge 4ff404892 lost 1 line(s) the branch added to native/game/src/lab.cpp with no conflict:
    'b.add_edge(impl->outdoors, impl->room, PHASES_NONE, 1000.0);'

**The line's absence from `lab.cpp` is DELIBERATE.** Lines 398-401 of that file say so in capitals -- "NO HEAT EDGE
FROM THE OUTDOORS TO THE ROOM, and it needs none: the bench's heat goes from its vessels to the room's reservoir by
their own edges, so the outdoors never warms enough to matter" -- with the measurement behind it in this document and a
warning to any later stage that makes the room finite. My own check after the merge found `grep -c "outdoors,
impl->room"` = 0 with that comment present, and that reading was RIGHT.

**But `lab_save.cpp:786` still adds the edge.** So a bench LOADED from a save gets a heat edge that a bench BUILT fresh
deliberately does not, and the same JSON yields two different worlds. That asymmetry is the real finding here, and it
is a candidate cause for readings that differ between a built and a loaded bench.

**Two questions for the next turn, in this order:**

1. **Was the removal from `lab.cpp` mine or the merge's?** The comment is deliberate; whether the LINE went with a
   commit of mine or was dropped by merge 4ff404892 is a `git log -S` question, and the answer decides whether
   `merges_keep_lines` caught a real loss or is reporting an intended removal.
2. **Which of `lab.cpp` and `lab_save.cpp` is right?** If the built bench needs no such edge, the saved bench needs
   none either, and `lab_save.cpp` carries a line the design has since rejected.

The overflow from Watch's run stays first in the order regardless: a bench that refuses to open outranks a bench that
opens differently.

## Which cell overflows, and why the answer is a second fault (2026-12-26, 09:xx UTC)

Watch's question was "which cell, and whether any real lesson or puzzle comes near the limit, not only this test". Both
answered, by reading rather than running.

**The cell is THE OUTDOORS, and carbon dioxide is what fills it.** The path is `lab.cpp:396-397`:
`air_of(impl->outdoors, OUTSIDE_ROOMS * air_mol)` then `b.set_temperature(impl->outdoors, room_kelvin)`, and the
temperature is what trips it -- `world.cpp:634` refuses when `energy_from_joule` cannot hold the cell's enthalpy.
Energy is an integer in 1e-9 J, so the range is **+/- 9.223 GJ**, and carbon dioxide carries `hf_kj: -393.51`
(`data/species.json`), which dominates everything else in the sum.

`test_flame_out.cpp`'s helper builds a room of 1000 mol at `co2 * 1e6` ppm, and its one caller asks for 0, 0.10 and
**0.25**:

| the room's CO2 | its CO2 | the outdoors' CO2 (x100) | its enthalpy | against the range |
|---|---|---|---|---|
| 0 % | 0 mol | 0 mol | 0.000 GJ | 0 % |
| 10 % | 100 mol | 10,000 mol | -3.935 GJ | 43 % -- fits |
| **25 %** | 250 mol | **25,000 mol** | **-9.838 GJ** | **OVERFLOWS, 1.067x** |

**The threshold, which is Watch's real question:** the outdoors overflows past 23,439 mol of CO2, so past **234.4 mol
in the room** -- 23.4 % of a 1000 mol room, 11.7 % of a 2000 mol one. Ordinary air at 420 ppm is 293 times under it, so
no ordinary lesson is near. But 10 % already spends 43 % of the range, so ANY bench that fills a room with carbon
dioxide -- smothering a flame, a carbonate and an acid in a shut room -- is on the way to it, and the margin is a factor
of two, not of a hundred. **Note also that the ROOM itself never comes near: at 25 % it spends 1.07 %. Only the
multiplication by 100 makes this reachable at all.**

### The second fault, and it is the cure for the first

`air_of` applies the BENCH'S OWN `co2` share (`lab.cpp:312`, the room's `co2_ppm`) to whatever cell it fills -- so the
outdoors is given **the room's carbon dioxide, a hundred times over**. That contradicts this stage's own comment four
lines above it: "The outdoors is a hundred rooms of CLEAN air, so what goes out is held, not destroyed (C1), and comes
back only in the small."

It is not clean. And the consequence is worse than an overflow:

**A room at 25 % CO2 vents into an outdoors at 25 % CO2, so the vent clears nothing.** The whole point of this stage is
that the room's air is changed at OSHA's rate; against an outdoors that is a copy of the room, the exchange moves
nothing at all, and the stage silently does not do what it says. The overflow is the loud symptom of a quiet fault.

**So the mend is to make the outdoors what it is documented to be: atmospheric air, `ROOM_CO2_PPM` = 420 ppm, not the
room's share.** Then its CO2 is 42 mol for a 1000 mol room -- **-0.0165 GJ, 0.18 % of the range** -- and 1.71 % even for
a 10,000 mol room, so no bench can overflow it by its carbon dioxide however much the room holds. It is not a knob
widened to make a test pass: it is the design as written, implemented.

**Still to settle before the code:** whether the outdoors should take the room's HUMIDITY either (water vapour carries
`hf` of -241.8 kJ/mol, so 3 % of 100,000 mol is -0.73 GJ, 8 % of the range -- it fits, but it is the same question), and
whether `lab_save.cpp:781`, which multiplies every held species by `OUTSIDE_ROOMS`, has the same fault for a loaded
bench. On today's reading it does, and that is the same built-versus-loaded split as the heat edge above.

## The three faults mended, and the mend that was itself too wide (2026-12-26)

The train of 03:42 named three failures, and all three are this stage's own. They are mended; what follows is what each
turned out to be, including the one where my first mend was worse than the fault.

**The overflow.** `air_of` took the bench's own carbon-dioxide share for every cell it filled. The outdoors is a hundred
rooms, so it was given a hundred times the room's carbon dioxide: at the quarter share `test_flame_out` asks for, 25,000
mol and −9.838 GJ against the integer range's ±9.223, and the bench refused to be built. The threshold is 23,439 mol in
the outdoors, 234.4 mol in the room — 23.4 % of a 1000 mol room. Ordinary air at 420 ppm is 293 times under it, which is
why nothing had met this before.

**The heat edge, which `merges_keep_lines` reported as a lost line.** The line's absence from `lab.cpp` is deliberate and
says so in capitals, with the measurement behind it. What the gate had actually found was the copy left behind in
`lab_save.cpp`, which still added the edge — so a bench built and the same bench loaded were two different worlds. The
edge is gone from the load path. The gate was right to shout; it was pointing at the other end.

**The dew's balance.** `(steam_before − air_steam()) × WATER_G` against the dew gave 0.0527 against 0.0872: the room's air
had lost *less* than the dew that formed. Nothing was destroyed — the vent kept bringing steam in from the outdoors while
it condensed, and a sum that stops at the room cannot see it. The balance is now drawn round the whole world's air. It is
wider in scope, not looser in tolerance: the epsilon is the same 0.01, and steam genuinely destroyed still fails it.

### The mend that was too wide, and how asking the right question found it

My first mend gave the outdoors the atmosphere's 420 ppm for *every* bench. It passed its tests. It was wrong, and what
found it was asking which records it could move rather than assuming the answer was "few".

Only two benches in the repository set `co2_ppm` at all, and both set it to **zero on purpose**: `ksp` and `salts_ph`,
which idealise carbon-dioxide-free air so that carbonic acid cannot spoil a solubility product or a salt's pH. Both are
recorded. The mend would have vented carbon dioxide into precisely the two benches built to exclude it.

So the defect was never the inheritance. `co2_ppm` carries two meanings: a bench writing 0 describes the air of its whole
world; a bench filling a room with a quarter means a local condition and wants ordinary air outside. One field cannot be
both. The bench now says `outdoor_co2_ppm`, defaulting to the room's own share — every bench in the repository unchanged,
no golden moved by today's mends, and `test_flame_out` asking for the ordinary air it always meant, which is what cures
the overflow.

**And I had overstated the fault.** I wrote, in a commit message and to two sessions, that the vent "cleared nothing".
That is true only of a bench whose declared baseline is already the thing you want cleared — `test_flame_out` alone. For
every ordinary bench the baseline is 420 ppm, what a reaction gives off sits above it, and the vent cleared it correctly
before this stage touched anything. The real fault was the overflow, and only that. The sentence is withdrawn.

### What the numbers say

The condensation cases: 17 test cases, 696 assertions, none failed.

| | the room's air loses | the outdoors loses | together | the dew |
|---|---|---|---|---|
| sealed (`air_changes_per_h` 0) | 86.78 mg | 0 mg | 86.78 mg | 86.78 mg |
| vented (OSHA's rate) | 52.72 mg | 34.08 mg | 86.80 mg | 87.17 mg |

The same dew either way, drawn from one place or two. That agreement is the clearest evidence that the wider balance
hides nothing: shut the vent and the old form is exactly true again, which is the case the sealed test now holds.

### What the Inbox asked for, because the number was seen first

A sealed case beside the vented one, where the old form still holds exactly; and a corrupted trace, where the balance is
told the air gave up a twentieth less than it did and must refuse it, and likewise a twentieth more. Both are written.
The second is what makes it a check rather than a formality: it is tight enough to see a 5 % loss, not only a gross one.

### Two lessons worth keeping

A syntax check that does not carry the build's own flags proves less than it appears to. Mine was a bare `-fsyntax-only`;
the build rejected `lab_save.cpp` on `-Wshadow -Werror` for a local that shadowed a `json saved` further up the function.
I now check with `-Wall -Wextra -Wshadow -Werror`.

And a grep read through `head -4` is not a census. I counted four `air_of` call sites and changed three; there are seven,
and one of them uses the `held` map I had called dead. The compiler found them. The same habit — a truncated view taken
for the whole — is what produced the over-wide mend above, and asking "which records does this move?" is the question
that catches it.

### A share of the dry air, which cost a test run to learn

The save round-trip test failed on its first run, and the kernel was right. It expected 250,000 ppm of carbon dioxide
inside and 420 outside; it read 247,404.27 and 415.64 — both low by exactly the same factor, 0.989617.

That factor is the room's humidity. A bench's `co2_ppm` is a share of the **dry** air: `air_of` gives carbon dioxide
`co2 * dry`, where `dry` is what is left once the vapour is taken out. `ppm_of`, the helper the vent's tests already
had, divides by the wet whole. At 45 % relative humidity and 20 °C the vapour is 0.010385 of an atmosphere, so the dry
share is 0.989615 — against 0.989617 observed, which leaves nothing else to explain.

Both helpers are right for their own question, and the test file now says so. `ppm_of` measures a gas given off *into*
the air against the whole a breather breathes, which is what a short-term limit means. `dry_ppm` measures a share the
bench *declared*, which is what `co2_ppm` means. The new tests use the second and at a tighter tolerance than the one
that failed: 0.001 where 0.01 had been written.

Worth carrying into the safety stages: a gas's short-term limit is a share of the air as breathed, so it is `ppm_of`'s
question and not this one. Mixing them would be a 1 % error in an ordinary room and more in a humid one.
