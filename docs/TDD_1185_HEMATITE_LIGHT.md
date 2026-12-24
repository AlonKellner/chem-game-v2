# TDD 1185: hematite's own light, and pink salt coloured by its specks

Asked by the inbox on Stage 1177's sign-off (2026-12-24): the two reflectance bands of Stage 1177 are designed. Hematite's light comes from a
measurement, and pink rock salt's from the hematite in it, by the optics: no band of its own. The user judges the result by eye. Not built yet.

## 1. What there is

- `data/grains.json` `absorption` (Stage 490): a solid whose k is given is coloured by its own grains (`mie::grain_reflectance`), not its row. Hematite
  enters here with n and k at each wavelength; today n is one number, the sodium D line's, and the large grain's absorption is a weak absorber's.
- `data/grains.json` `inner` (Stage 490): spheres within a grain that scatter (a freezer's ice's bubbles). Pink salt's specks are the same thing with a k:
  they take light in as well. One mechanism for both; the bubbles must keep their bits.

## 2. The data

- n and k: Querry (1985), CRDC-CR-85034, ordinary and extraordinary, every 10 nm (refractiveindex.info, CC0). A randomly turned grain: (2o + e) / 3.
- Two others, read second-hand in a supplement's Table S6 (Atmos. Chem. Phys. 23, 7975, 2023, CC BY 4.0): Longtin and others (1988) and Bedidi and
  Cervelle (1993). The three disagree severalfold in k: at 470 nm 0.87 (Querry's ordinary), 0.27, 0.30; at 660 nm 0.05, 0.006, 0.17.
- The USGS library (Kokaly and others 2017) refused every request (403) on 2026-12-24, so no measured powder's reflectance is had to hold the model to.
- The specks' size in Khewra's salt: no measurement found. Red halite of the Khorat Basin (Minerals 2017, 7, 245): plates 1 to 10 um across,
  their thickness not given. Red beds' pigment (seen in search summaries only, not read): crystallites of some 60 nm; flakes of 0.2 to 1 um.

## 3. The size and the source together decide the colour (an estimate, spheres by Mie in salt, 159 mg Fe/kg)

What a millimetre of salt takes in at 470 nm, and that over what it takes at 660 nm (1: grey):

| diameter, um | Querry | Longtin | Bedidi and Cervelle |
|---|---|---|---|
| 0.06 | 1.40, 18 times | 0.50, 73 times | 0.51, 2.6 times |
| 0.2 | 1.15, 4.1 | 0.94, 30 | 1.04, 1.8 |
| 1 | 0.155, 1.2 | 0.161, 8.6 | 0.157, 0.9 |
| 3 | 0.044, 0.9 | 0.045, 3.1 | 0.044, 0.9 |
| 10 | 0.012, 0.9 | 0.013, 1.4 | 0.012, 1.0 |

Under 0.2 um the salt is coloured by every source; at Stage 1177's designed 1 um by Longtin's alone, and near grey by the other two. (This section's
first writing, with Querry's alone, said 1 um does not colour the salt: too strong.) Open, and to be settled by sources and not by the colour wanted:
which constants (read each original, how its sample was made and measured), and the specks' size.
