# TDD 425: a vapour deposits on a cold wall (Stage 425)

The user's ask: Stage 382's Open "A deposit on a cold surface" (a cell is one temperature: crystals came back only
where the whole cell cooled, never on a cold flask's floor over a warm beaker, the demonstration's), then "Approved,
land and proceed" (2026-12-12) with this stage recommended. Their choices (2026-12-12):

- **Any cold wall**: any wall ring (Stage 53) a gas touches, colder than its vapour's saturation, takes a deposit, a
  solid held by the ring's cell (GAME_SPEC §11 "Deposits"): a beaker's own upper walls, a flask of ice water resting
  on its mouth. One law, no lid's special case.
- **Iodine first**: the law is any vapour's, switched on by a reaction's data; iodine's now. "Generalized condensation
  should be one of the next stages" (the user): water's dew and every vapour's condensing on cold glass, liquid or
  solid, follow this one (Next).

**Bit:** a behaviour change only where iodine is (a reaction's new key; a ring's cell holds nothing but glass
elsewhere, and its rate is zero with no vapour). A digest moves where a bench holds iodine; the sessions with none
keep theirs (to be checked: a save that lists a ring's species).

| Phase | What | Status |
|---|---|---|
| 425.1 | Spec and data: the analogy (Chilton and Colburn, Lienhard eq. 11.73) and its source's rows, the gate at Example 11.13; `iodine_sublimation` deposits on walls; bare glass takes the first molecule (a simplification) | Done |
| 425.2 | The kernel: a wall's face (`Edge::deposit`, `LinkKind::Wall`), its coefficient the lab's; the vapour moved along it and made solid in the ring's cell, back where the ring holds it and is warmer than the gas's saturation (`deposit_on_walls`); WD1 | Done |
| 425.3 | The lab: each ring's face in a gas (its dry span, a dry floor; a stood vessel's outside in the other's gas) its coefficient from its air-side heat coefficient; a deposit in the view; a cold test tube stood in a warm beaker (the cold finger). The user (2026-12-12): "Cold finger now, flask next" | Done |
| 425.4 | The pass: a ring's deposit drawn on its glass (its solid's colour and thickness), the GPU's and the truth's | |
| 425.5 | The experiment "Iodine on a cold flask"; a person-paced screen test | |
| 425.6 | The user's look; records; docs | |

## 1. The law (§8, §11)

A wall's face meets a gas whose vapour of species `X` is at concentration `c` (mol/m^3; the cell's, uniform). At the
face the gas holds `X` at `c_w`, its saturation over `X(s)` at the wall's temperature `T_w` (the reaction's
equilibrium there, as Stage 382's `c_eq`). What crosses the face, mol/s:

    N = h_m A (c - c_w)

`A` the face's area, `h_m` its mass-transfer coefficient. The flow that carries the heat between that face and that
gas carries the vapour too: the heat and mass transfer analogy (Chilton and Colburn), for the same geometry and flow,

    h_m = h / (rho c_p) Le^(-2/3),   Le = alpha / D

`h` the face's heat coefficient as the lab has it today (Churchill and Chu on a vertical ring, a disc facing down or up),
`rho c_p` and `alpha` the gas's, `D` the vapour's diffusion coefficient in it (Stage 382's, Takahashi's). Iodine in air
at 25 °C: `D` 0.081 cm^2/s, `alpha` 0.22 cm^2/s, `Le` about 2.7, `Le^(-2/3)` about 0.52.

- `N > 0`: the vapour deposits. On bare glass too: the first molecule is taken (no nucleation barrier: a
  simplification, `data/simplifications.json`; iodine deposits on glass at slight supersaturation).
- `N < 0`: the deposit sublimes back into the gas, only while the ring holds some (bare glass gives nothing).
- The latent heat is the ring's (the solid is made in its cell), so a cold wall warms as it takes the vapour.
- What the deposit does to the wall's heat (a crust's resistance, §11) is left out: iodine's 0.45 W/(m K) through a
  tenth of a millimetre is 0.2 % of a glass wall's resistance (a simplification).

## 2. Where (the lab, §6)

Each ring's contact with its vessel's top cell, over the liquid's surface (the dry span), and each ring's facing gas
(Stage 71: a vessel stood in another's gas), and a vessel resting on another's mouth: its floor's base faces the gas
of the vessel under it (no longer the room). The round flask of ice water on a beaker is the demonstration's.

## Next

- **A flask of ice water resting on a beaker's mouth** (the user, 2026-12-12: "Cold finger now, flask next"): a vessel
  resting on a mouth wider than it seals, its floor facing the gas under it, the mouth's exchange through the gap.

- **Condensation on cold walls, every vapour** (the user: one of the next stages): water's dew on an ice-cold flask in
  the room's 45 % humid air, a liquid film or drops on a ring; the same law, liquid where the wall is over its triple
  point.
