# TDD 140: A battery of Daniell cells (Stage 140)

## The request

The third of the three electrochemistry stages the user approved on 2026-12-02 (`docs/TDD_110_CELLS.md`; the user's
choices: a Daniell stack and an LED; porous-pot cells). Its core (the diode) was made final first on its branch, for the
refactor session's core lane to branch from (agreed 2026-12-03).

## Phases

| Phase | Work | State |
|-------|------|-------|
| 140.1 | The core: `Circuit::Element::Kind::Diode` (its saturation current and ideality, its series `ohms`), Shockley's junction and an inner node; its V I the room's | done (6a0e8661) |
| 140.2 | Data: a red LED, the Kingbright WP7113ID (its forward curve, spectrum, intensity), gated at its datasheet's points | done |
| 140.3 | Lab: kinds `led` and `resistor` (terminals, the circuit, readings, report, save, conditions, schema); the screen (their jacks, the LED's lens and glowing core, the resistor's body); a lead from a rod's clip; a tutorial's `lead` | done |
| 140.4 | The experiment `battery`: one cell dark, two in series lit; strict, as a person, free; its pace recorded; pictures | done |
| 140.5 | Docs, the commit gate and the pre-land, the user's sign-off | docs done; awaiting the user |

## Measured

- Kingbright WP7113ID datasheet (DSAF0012 Rev V.14A, read): 627 nm peak, 45 nm wide, 40 mcd at 10 mA, its intensity in
  proportion to its current; its forward curve (p. 3, digitised). Shockley's law fitted from 1 to 20 mA with an ideality
  of 3: 5.6×10⁻¹³ A, 7.0 Ω, within 16 mV. Gated: `measured: the LED's forward voltage follows the Kingbright
  WP7113ID's curve from 1 to 20 mA, within 20 mV`.
- The model's porous-pot cells: about 330 Ω inside each, so two light the LED at 1.7 mA at 1.80 V (`battery: two
  porous-pot Daniell cells in series drive a diode its Shockley current at its drop`, to a microvolt of Shockley's).

## Decisions of my own, to raise at sign-off

- **The plan's discharge through a resistor with the zinc weighed** is not in the experiment: two cells light the LED at
  a couple of milliamperes, and ten minutes of it dissolve about a milligram of zinc. The experiment shows one cell
  dark and two lit; the resistor is in the lab for a later step.
- The LED's brightness against the room's light is a design (§20), its spectrum and its proportion to the current
  measured.
- An ideality of 3 (the curve's best of the physical ones; a free fit drifts to 4 or 5): under 1 mA its voltage is an
  extrapolation.

## Open

- The discharge through a resistor, volts and amps logged against time, the zinc weighed: a later step.
- An LED's light lights nothing else in the room (its glow is its own core's).
- A porous pot's resistance inside not read against a beaker cell's measurement.
