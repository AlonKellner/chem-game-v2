# TDD 99: Liquids of their own, and liquids that do not mix (Stage 99)

## The request

The first stage of the plan's second part (approved by the user on 2026-11-28: "liquids of their own, and liquids that
do not mix"), what every instrument of liquid in glass, of mercury and of floats stands on. Split with Stage 108
(`docs/TDD_108_LIQUIDS.md`), which gave each liquid its density, viscosity and rows, and NRTL for liquids that mix; it
left here: mercury's vapour, each liquid's compressibility and surface tension, and layers of liquids that do not mix.
The user's choice on 2026-11-30 ("Approved, proceed"): whether two liquids mix comes from the activity model fitted
to measured mutual solubilities, not from a table of pairs that never mix.

## The design

- **Mercury and dodecane** (GAME_SPEC §10): entries in `data/liquids.json`. Mercury's density Holman and ten Seldam
  1994's (Cook's density at 20 C, Beattie's expansion), its compressibility theirs, its vapour a species calibrated to
  Huber, Laesecke and Friend 2006's vapour pressure. Dodecane by Lemmon and Huber 2004's equation of state and Huber,
  Laesecke and Perkins 2004's transport, its vapour calibrated as Stage 108's vapours were.
- **Each liquid's compressibility**: `compressibility` in Kell's form, a cubic fitted to each reference equation of
  state's values at 1 atm. Stage 88's potential summed over a cell's liquids: every term of `Sealed` and `Pressed`
  that held `V_l κ` becomes a sum of each liquid's own, written so that one liquid's is Stage 88's to the bit.
- **Each liquid's surface tension**: `tension`, Mulero, Cachadiña and Parra 2012's terms; a cell's liquid's the mean
  by volume. Read by the tube's long bubble (Stage 98) and by boiling's bubbles.
- **Two liquids in a cell: the hull.** The pairs that split are used with their own NRTL parameters. A flash
  (Michelsen's convex `Q` for the liquids' shares, successive substitution for their γ) finds the liquids a cell's
  composition stands as; each species' activity is its activity in any of them. One Gibbs function still: the
  entropy `−R Σ n ln a` and every equilibrium read it through `ln γ` as before.
- **Solutes' solvent**: molality per 55.51 mol of the liquids that dissolve (`dissolves`), not of every liquid.
- **Layers** (GAME_SPEC §6): a column's alikeness counts liquids; neighbours that would be two liquids meet at a
  boundary (no merge as alike, no exchange by stirring), a cell of two liquids parts, each liquid species crosses
  between layers down its activity (Fick between layers that mix; to saturation across a boundary).
- **The lab**: mercury and dodecane as reagents; each layer's own medium in the picture; an experiment of liquids
  that do not mix.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 99.1 | Data: mercury, dodecane, the vapours' calibration, compressibilities, surface tensions, the pairs' solubilities; sources and gates | |
| 99.2 | Each liquid's compressibility and surface tension in the core; water to the bit | |
| 99.3 | The hull: two liquids in a cell, the solutes' solvent; the invariants (L1, L3) | |
| 99.4 | A column's layers of liquids that do not mix: alikeness, boundaries, parting, crossing; tubes' slugs | |
| 99.5 | The lab: reagents, the picture, boiling's bubbles, the experiment (strict, free, at a person's pace) | |
| 99.6 | Documents, the commit gate and the pre-land, the user's sign-off | |

## Measured

## Open
