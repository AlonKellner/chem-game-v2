# Stage 531: a flame's limits

T-BURN-5 (`docs/roadmap/BURNERS.md`; R-BURN-3). Stage 523 set a Bunsen's gas and air apart; its flame stayed at its mouth
whatever the two were. Here it has the limits a real one has: it strikes back, it is blown off, it goes out.

## 1. The law

A premixed flame holds on a bore where its stream, slowest at the wall, is as fast as it. Near the wall the speed rises by
a gradient `g = 4 V / (π R³)`, and the gradient alone decides, whatever the tube: the flame strikes back under g_F and is
blown off over g_B, each the mixture's (GAME_SPEC §7, A flame's limits). Measured for natural gas in air in tubes of 7, 10
and 14 mm (Vozone; `docs/DATA_SOURCES.md`).

A lab Bunsen (13 mm, 1,750 mL/min of methane wide open) with its air wide open, φ 1.18: g_F 363, g_B 3,051 1/s.

| Valve | 0.05 | 0.1 | 0.12 | 0.2 | 0.3 | 0.5 | 1 |
|---|---|---|---|---|---|---|---|
| g, 1/s | 295 | 344 | 364 | 443 | 541 | 738 | 1,229 |
| | strikes back | strikes back | holds | holds | holds | holds | holds |

- **While its air goes with its gas it never crosses either line**: striking back wants φ under 1.36, an air of 86 % or
  more, where the gas has made g at least 1,090. So no bench, journal or record of before moves.
- **A Bunsen on its mains is never blown off.** The gas main's pressure gives 40 % of the stream it would take. The law is
  written and tested for the torches to come (T-BURN-13); no Bunsen reaches it.

## 2. What it does

- **Struck back** (`Item::GasFed::stands` 1). The same gas burns at the jet. No flame over the mouth, no light out of it.
  The burnt gas climbs the barrel and leaves it a share of its heat, `1 − exp(−Nu π k L / C)`: much of a low flame's,
  little of a full one's. The rest meets what stands over the mouth. It stays there however its valve is turned, as a
  real one does, until its gas is shut. Opened again, it lights at its mouth.
- **Out** (2). Its gas goes unburnt into the room's air. By `snuff` (a person blows it out, "blow out" on the screen), by
  being blown off, or where the room's oxygen runs out: less than half of its gas burns over a step. `light` holds a match to its mouth ("light").
- Both are warned of, neither refused. `light` and `snuff` are refused where they mean nothing: inside its barrel, lit
  already, out already.
- **The knob H12** (`burner.limits`) off: it burns at its mouth whatever its stream, as before this stage.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 531.1 | The law, its data and its source; `flame::holds`, `stream_at`, `left_by_barrel` | done |
| 531.2 | The lab: the state, saved and digested where it is not at its mouth; `light`, `snuff`; the knob; the report | done |
| 531.3 | The screen: no flame drawn where none is, two buttons, the readout's words | done |
| 531.4 | Tests (`test_flame_limits.cpp`), the records as they were | RECORDS |

## 4. Open

- **The barrel stays cold.** A struck-back burner's metal heats in a minute or two, which is why it is shut at once. Its
  share of the heat goes straight to the room's air here; nothing burns a hand.
- **A struck-back flame's air is what it was.** A real one draws less, and burns with a smell and some carbon monoxide.
- **A lifted flame** (off its rim, still burning) is not drawn: between holding and blown off there is nothing between.
- **It burns to the last of the room's oxygen.** A real flame goes out while there is still a good part of it left.
- **Gas in the room does nothing**: it does not collect under the ceiling, and cannot be lit.
- **A boil-over does not put a flame out**, though what runs over a brim is there to (Stage 264).
- A tutorial cannot ask whether a flame has struck back; its conditions are the valve's and the collar's.
