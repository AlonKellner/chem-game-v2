# Stage 1575: a dipped salt comes into the flame from nought

GAME_SPEC §13 "The flame test", SM1 (q1746, q1762). The user's word (q1762 (a), 2026-12-27): a salt dipped on a loop comes
into the flame by physics: the drop dries and heats in the flame's gas, the salt leaves by its vapour pressure, so the light
rises from nought, flashes, then fades as the salt is spent. The seven flame tests read at the dip's peak, every limit
unchanged. The flames lesson's clock runs while the loop dries and feeds (as the tap's fill does, Stage 1412).

## 1. The mechanism

`lab::flame::loop_after` (`native/game/src/flame.cpp`), in steps of 1/480 s:

1. **Heat.** The wire (a calibrated 4 mm loop of 0.5 mm platinum wire) takes heat from the burnt gas as the safety burner's
   thermocouple does (Stage 608: Churchill and Bernstein's cylinder across the stream, Churchill and Chu's free
   convection); wet, its drop's film across the loop too. The drop's water warms and boils at the table's own boiling point.
2. **Radiation (the last term, §3).** The hot wire radiates to the room: epsilon(T) sigma A (T^4 - T_room^4).
3. **Leaving.** Each salt's chloride leaves its crust at its JANAF vapour pressure over the wire's temperature: Hertz and
   Knudsen's free evaporation in series with diffusion across the wire's film into the flame (resistances add), the
   film's Sherwood number the Nusselt cylinder's with the Schmidt for the Prandtl number, its D Fuller, Schettler and
   Giddings's (Stage 519). The film is the slower resistance by far (a metre a second across a film against hundreds
   leaving a crust): it sets the rate.
4. What is in the flame fades at `fade_s` (3 s).

## 2. Data and sources (in `data/flame.json` `model/loop`; entries in `data/sources.json`; `docs/DATA_SOURCES.md`)

| Number | Source | Gate |
| --- | --- | --- |
| loop 4 mm | Albers and Fletcher 1983 | `measured: a dipped loop is a calibrated 4 mm loop ...` |
| platinum 21.452 g/cm3, 132.561 J/(kg K) | Wikipedia, Platinum (citing Arblaster 2018); no primary table loaded | same |
| wire 0.5 mm | declared estimate: no flame-test loop's wire gauge was found (Wikipedia, supplier pages read) | none (`design`) |
| vapour pressures, 7 chlorides | NIST-JANAF, log Kf at 1000, 1200, 1400 K | `measured: each salt's vapour pressure over the loop ...` |
| diffusivity | Fuller, Schettler and Giddings's law, estimators.json constants; salt vapours at chlorine's 38.4 volume (declared) | `measured: a dipped loop's salt crosses its film ...` |
| emissivity of platinum | Foote, "The emissivity of metals and oxides. III. The total emissivity of platinum ...", Bull. Bur. Standards 11 (1915) 607-612, Table 1 (0 to 1700 C, +-0.01), read 2026-12-27 | `measured: a hot platinum wire radiates Foote's total emissivity ...` |

## 3. Why the radiation term, and why it was written before its run

`flame_loop_wire` declared the wire's radiation left out (a tenth or so of what the gas gives it above 1000 K). After the
film's diffusion limit was added, the sodium walk of the flames lesson (step 5) fell from 3 SM1 violations at 6.9 to 1 at
4.40 (SM1 allows 4). A hot wire radiates; that is physics the stage had declared omitted, independent of that walk. Its
source (Foote's Table 1: 0.124 at 1000 C, 0.162 at 1500 C) was read before this term was coded, and the term is
the table as it stands (no scale, no fit). No other term is added if sodium is still above 4; the number is told and the
limit is the user's.

## 4. The seven tests, read at the peak (the loop spent)

Filled from the run after the radiation term: see section 5.
