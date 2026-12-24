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
- Zhang and others (2015, Atmos. Chem. Phys. 15, 12159) say Querry's absorption is higher than Longtin's (1988) above 550 nm. Longtin's numbers not found.
- The USGS library (Kokaly and others 2017) refused every request (403) on 2026-12-24, so no measured powder's reflectance is had to hold the model to.
- The specks' size in Khewra's salt: no measurement found. Red halite of the Khorat Basin (Minerals 2017, 7, 245): plates 1 to 10 um across.

## 3. The specks' size decides the colour (an estimate, spheres by Mie in salt, 159 mg Fe/kg)

| diameter, um | taken in a mm at 430 nm | 530 nm | 630 nm | 680 nm |
|---|---|---|---|---|
| 0.2 | 1.11 | 1.07 | 0.37 | 0.21 |
| 1 | 0.151 | 0.161 | 0.145 | 0.117 |
| 3 | 0.043 | 0.045 | 0.047 | 0.045 |
| 10 | 0.012 | 0.012 | 0.013 | 0.013 |

A speck of 1 um or more takes in all that meets it, red too: the salt would be grey. Stage 1177's designed 1 um does not make pink salt pink. Finer
specks do, or thin plates (light crosses a plate's thickness, not its width). Open: which, from a source and not fitted to the colour wanted.
