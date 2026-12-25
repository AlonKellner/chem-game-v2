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
  hour, and an experiment built on keeping it would quietly stop keeping it. A room at the lab's own rate saves as
  before.
- conservation: the room's ammonia and the outdoors' together are what the bench began with, to a thousandth, while the
  room's own falls under a quarter of where it started.

## Records

(To be filled before the ask: the vent moves the air of every experiment that puts anything into the room, so digests
are expected to move. They are made again on the runners and listed here, with the readings beyond their resolution
sent to `make approvals`.)
