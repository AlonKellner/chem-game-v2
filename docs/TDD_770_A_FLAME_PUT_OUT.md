# TDD 770: a flame put out by the gas it draws (Stage 770; plumes, the candle's law)

GAME_SPEC §7 (A flame put out), §6 (Gas layers), §20 (`flame_put_out_adiabatic`). After Stage 753 (a gas's layer).

The user, 2026-12-21 (the plumes track): a heavy gas poured from a vessel falls; the candle put out by poured carbon
dioxide is its lab stage (q223). The inbox, on the user's behalf (q317 and q321, 2026-12-22): **A2**, the flame entrains
what it must to find its oxygen, and goes out by thermal extinction at a critical flame temperature. Its conditions:

1. the critical temperature from methane's and heptane's limits, sourced, never fitted to ethanol; ethanol's measured
   20.8 % the gate, at a tolerance stated before it was run (4 %, absolute);
2. where entrainment moves burners in ordinary air, the readings go to the approvals, saying which and why;
3. the going out eased over FLAME_S, no SM1 row;
4. a burner standing in a vessel through the general vessel-in-vessel path, no special case.

The inbox, 2026-12-22 (on this stage's scope): **split**. This stage is the law alone; standing a burner in a vessel
(condition 4: an outside profile for any item, `stand` taking it, its edges following its holder's gas, the view, the
gesture, the glass about its flame) is its own stage after, the candle in a beaker its look.

## 1. Phases

| Phase | What | Where |
|---|---|---|
| 1 | The measured limits, their sources, the gate | `data/flame.json` spirit.extinction, `data/sources.json`, `docs/DATA_SOURCES.md` |
| 2 | The law: a fuel by its formula, its adiabatic temperature in a gas, the critical temperature, a fuel's limit | `lab/flame.hpp` `Fuel`, `fuel_of`, `adiabatic_k`, `critical_k`, `air_with_co2`, `co2_limit` |
| 3 | A spirit burner goes out in the gas it draws | `lab_spirit.cpp` `spirit_starved`, `spirit_lit` |
| 4 | Docs, the ask | — |

## 2. The law

A diffusion flame draws the gas around it until it has the oxygen its fuel burns with (`drawn = O2 need / x_O2` moles
of gas a mole of fuel), and heats all it draws: carbon dioxide and steam made, the gas's others (its oxygen burnt).
Its adiabatic temperature, from the gas's own,

  T_ad = T + (hf_fuel − c hf_CO2 − h/2 hf_H2O(g)) / (c cp_CO2 + h/2 cp_H2O + Σ_{s≠O2} drawn x_s cp_s),

the table's enthalpies and heat capacities (at 298 K, constant), nothing dissociated. It goes out where T_ad falls
under the critical flame temperature (the thermal theory of extinction: Macek; Takahashi, Linteris and Katta).

**The critical temperature is the model's own: 2333 K.** It is the mean of methane's T_ad at carbon dioxide's measured
cup-burner limit (15.7 %) and heptane's (20.7 %), each by this law. The literature's critical temperatures are 1600 to
1700 K: those are a real flame's, with dissociation, heat capacities rising with temperature, radiation and stretch.
This law's T_ad is higher than a real flame's at every mixture, by much the same; taking the constant by the same law
from the limits keeps the limits, not the temperature. (Confirmed to the inbox, 2026-12-22.)

**The offset, written down (the inbox, at the sign-off, request 640).** 2333 K stands some 700 K over the literature's
adiabatic flame temperature at cup-burner extinction, about 1600 K (Beyler; Macek). The law's T_ad is offset, not the
limits: its likely causes are nothing dissociated (CO2 and H2O dissociating take a few hundred kelvin off a flame near
2300 K) and every heat capacity at 298 K, constant (cp of CO2, H2O and N2 rise some 30 to 40 % by 2000 K). Deriving the
critical temperature from methane's and heptane's limits by the same law keeps the model self-consistent, and ethanol's
measured limit holds (19.0 % against 20.8 %), but a temperature read from this law is not a flame's: roadmap T-BURN-14
checks it against a sourced value.

**The gate**: ethanol's limit by this law, 0.190, against its measured 0.208 (VdS via the SFPE handbook; secondary, in
`docs/DATA_SOURCES.md`), within the 0.04 stated before the run. Methane's by the same constant: 0.167 (its own 0.157).
In ordinary air ethanol's T_ad is 2836 K, 500 K over: no burner in the room's air comes near it.

## 3. A spirit burner

`spirit_starved(x)`: the gas at the other end of its zone's air edge (the room's air today; a vessel's or a bell jar's
gas once it can stand in one), read at its flame's height by the cell's layer (`World::gas_at`, §6), its fuel the vapour
of its liquid (the table's gas whose liquid it is), burnt from that gas's temperature. `spirit_lit` is false while
starved: the wick is fed nothing, the zone cools under its autoignition within seconds, and a match struck there does
not keep it (it is starved while the match burns too). The state is read, never stored: nothing saved, nothing digested.

**A room of it**: a bench's room may hold carbon dioxide to half its air (`co2_ppm` to 500000; before, a tenth), so a
flame can be put out by the room's own air (the test's, and a teacher's bench) before it can stand in a vessel.

**Entrainment in ordinary air** (condition 2): the zone's air exchange is as it was; entrainment enters only the starved
test. No burner's behaviour moves: no record moves (the gate's verify-check and sessions-check hold every digest).

**The picture** (condition 3): a spirit burner's flame comes and goes over FLAME_S (0.25 s, `ui_compose.cpp`, Stage
664's SM1 rule): going out by the gas it draws is the same change of `lit`, eased the same; no SM1 row.

## 4. Tests

`test_flame_out.cpp` (lab_tests):
- the critical temperature from methane's and heptane's limits puts ethanol's out at carbon dioxide's measured share,
  within its stated band (0.190 against 0.208, band 0.04; critical over 1500 K and under ethanol's in air);
- a spirit burner burns on in air and in a tenth of carbon dioxide (a room of it), goes out past ethanol's limit (a
  quarter) and its zone goes cold: a match does not light it there.

## 5. Left to the next stage

A burner standing in a vessel or under a bell jar (the inbox's split): until then the gas a burner draws is the room's,
so the law is reached only in a room of carbon dioxide (a bench's `co2_ppm`). Its look is the candle: carbon dioxide
poured into a beaker a lit spirit burner stands in, its layer rising to the flame (Stage 753's profile), the flame out.
