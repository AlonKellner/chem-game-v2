# TDD 420: a column's field (Stage 420)

T-SEP-1 of the separation track (`docs/roadmap/SEPARATION.md` §6; R-SEP-1). The user, 2026-12-12: "Signed off, land it
and start T-SEP-1". GAME_SPEC §6, the vertical dimension's "Its field".

**Bit:** no digest, record or session moves. Every law reads standard gravity's own bits until a field is set, and
nothing in the lab sets one yet. The bench centrifuge (T-SEP-3) is the first thing that will.

## 1. What was there

Standard gravity was a constant of its own in each file that read it: some 60 uses, 9.80665 written 20 times in the
game's code (and 980.665 for cm/s² three times). Nothing gave a vessel an acceleration of its own, so a centrifuge's
ω²r had nowhere to go.

## 2. Design

**One constant.**
- `chem::STANDARD_GRAVITY` (`chem/quantity.hpp`, the header every layer reaches) is the CGPM's value, exact by
  definition.
- Every other copy of the value is gone from the game's code: 980.665 is now `100.0 * chem::STANDARD_GRAVITY`, which
  is the same double.
- ctest `one_gravity` (`tools/check_one_gravity.py`, with its self-test) fails on a copy written again outside
  comments and tests. A test's expectation keeps its own arithmetic.

**A column's field.**
- A column's top carries `CellMeta::field` (a₀, m/s², at its liquid's surface) and `field_gradient` (w₂, 1/s², its
  rise a metre deeper): a(d) = a₀ + w₂ d. A swing bucket's field is exactly this: a₀ = g cos θ + ω²R sin θ,
  w₂ = ω² sin² θ.
- They are set by `World::set_field(top, surface, gradient)`. A surface field of nought or less, or one not finite, and
  a gradient below nought or not finite, are refused (`BadValue`); a refusal changes nothing.
- They are a rate set before each step, as `stirring` is. In `src/state_tables.cpp` they are declared derived, so they
  are not saved or digested.
- `chem::field_at(top, depth)` returns the surface's field itself where there is no gradient, so every law at
  standard gravity computes its old bits.

**Who reads it** (each law at the depth it acts at; exact for a field linear in depth):

| Law | Where | Depth |
|---|---|---|
| A stirrer's exchange, g Δρ v d | `strata.cpp`, stirred mixing | between the two layers' middles |
| A stream's buoyancy where it meets a denser layer | `strata.cpp`, the jet | that layer's top |
| The work lifting what a stream entrains | `strata.cpp`, the jet | halfway from the layer's middle to the top's |
| A split vessel's sides: each height's head | `strata.cpp`, sideways | the integral of ρ a down to it: a₀ Σρ dh, plus w₂ Σρ dh d_mid where it grows |
| A split vessel's threshold to overturn | `strata.cpp`, sideways | half the depth |
| Bubbles' stirring as they rise | `sim.cpp` | halfway up their rise |
| An electrode's natural convection (Grashof) | `circuit.cpp`, `Contact::field` | the wetted length's middle |

**Who keeps the constant.** What joins vessels: a conduit's and a tube's head, a crossing's fall and Z1 (`closure.cpp`,
`tube.cpp`, `conduit.cpp`, `invariants.cpp`). What falls through the room: streams, drops, rivulets, flames, a brim.
A vessel in a holder will take no conduit or tube (T-SEP-2, T-SEP-3).

**The lab's own readers of a vessel's contents keep the constant for now** (no vessel has another field until
T-SEP-3):
- the stirrer's hold-up of grains (`lab_pouring.cpp`), which Stage 316's settling column replaces;
- the walls' Rayleigh number into the liquid (`walls.cpp`), which waits for Stage 411's change there to land;
- boiling at a floor (`bubbles.cpp`), a surface's capillary length (`surface.cpp`), the swirl's cone (`contents.cpp`).

## 3. Tests

| Test | What it holds |
|---|---|
| `column: field: a column feels standard gravity until its field is set ...` | The default and its own bits at any depth; every refusal; a swing bucket's linear field; 30 steps under a gradient, every invariant on every step |
| `column: field: stirred at twice standard gravity ...` | At 2 g and 2 mW a column ends, to the bit, as one at g and 1 mW does (each exchange costs twice, the turning pays twice). Nickel down in the blue after half a second: 4.83 mmol at g, 2.42 at 2 g, 0.65 at 2 g growing with depth |
| `sides: field: at four times standard gravity a split vessel's current runs twice as fast ...` | Rotunno et al.'s 0.4746 √(g′H) at 4 g: 3.7645 mL a step against 3.7638. Growing with depth it runs faster still, a minute under every invariant |
| ctest `one_gravity`, `one_gravity_self_test` | One constant |

## 4. Phases

| Phase | What | Status |
|---|---|---|
| 420.1 | GAME_SPEC §6 "Its field" | Done |
| 420.2 | The constant, the field, its readers in the kernel, the tests | Done |
| 420.3 | The lint | Done |
| 420.4 | The records: the commit gate's goldens and the sessions unchanged (Bit) | In progress |
| 420.5 | Docs: this, CHANGELOG, ARCHITECTURE, the roadmap's rows | Done |
| 420.6 | The user's sign-off | Done (2026-12-12, "Signed off, land it and start T-SEP-2") |

## Open

- **The lab's readers of a vessel's contents** (§2) take the vessel's field in T-SEP-3, when a centrifuge first sets
  one. The walls' Rayleigh number comes after Stage 411 lands; the settling laws after Stage 316.
- **The room's plume** (`lab/plume.hpp`'s `g = 9.81`, Stage 369's steam) is a struct's default for the room's air,
  held by its test at 9.81. Moving it to the constant moves the steam's pictures by 0.03 %. Left as it is; it is not
  a column's.
