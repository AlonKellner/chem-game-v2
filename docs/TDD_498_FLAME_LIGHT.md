# TDD 498: A flame's light from measured spectra (Stage 498; T-BURN-2)

## 1. The request

`docs/roadmap/BURNERS.md` T-BURN-2 (R-BURN-1; approved 2026-12-14, taken 2026-12-15: "proceed to the next stage"). The
inner cone's and the mantle's light were Gaussians placed by eye (`data/optics/media.json`, `flame_blue`,
`flame_mantle`): one blue at every valve. They become measured emitters: CH*, C2* (Swan) and CO2*'s continuum, C2* to
CH* by the equivalence ratio. Also named there: the hue where soot and mantle puff unlike each other, potassium's lilac,
copper chloride's blue. The picture alone: no instrument's reading moves.

## 2. What was read (2026-12-15)

| What | Source | Read as |
|---|---|---|
| CO2*'s continuum, 246 to 696 nm: each wavelength's rate as an Arrhenius fit | Raposo et al., "Flame Bands: CO + O chemiluminescence as a measure of gas temperature" (2021; DIFFER's open copy), Table S.1 | the table |
| C2's Swan bands: term values, rotational constants, Einstein coefficients | Brooke, Bernath, Schmidt and Bacskay, JQSRT 124, 11 (2013; arXiv 1212.2102), Tables 2, 3, 7 | the tables |
| CH A-X: constants | Huber and Herzberg, NIST WebBook | the table |
| CH*'s vibrational temperature, 4600 K | Carinhana et al., J. Braz. Chem. Soc. 19, 1326 (2008) | the text |
| C2*'s vibrational and rotational temperatures by equivalence ratio, a methane-air Bunsen flame | Chandra Sekharan, master's thesis, TU Delft, Fig. 50, Table 1 | the figure's points, the table |
| C2*/CH* by equivalence ratio, methane-air, 0.9 to 1.5 | Kojima et al., Combust. Flame 140, 34 (2005), as that thesis reprints it (Fig. 61): the original not read | the figure's points |
| A premixed methane flame's spectrum at 1.22, its detector's response | Nori, PhD thesis, Georgia Tech (2008), Figs. 3.5, B.1 | the figures' vector curves |
| A methane diffusion flame's spectrum | Giassi et al., NASA NTRS 20160010264 (2016), slide 5 | the figure's vector curve |

CORE, Spiral and PubMed Central refuse an automated reader: nothing of theirs was read.

## 3. What was found

- **The constants give the measured spectrum.** The three emitters, each from its constants and temperatures and each
  with one free amplitude, fit Nori's spectrum (over its detector's response, 396 to 522 nm) to 4.5 % of its peak
  (rms): CH*'s head at 430 and its shoulder at 435 nm, the Swan band at 468. Its C2* at 516 nm lies 1 nm short of the
  band's own place: his axis.
- **C2*/CH* agrees with Kojima's**: the fit's bands (500 to 518 over 418 to 442 nm) are 0.61 by energy, 0.72 by photons
  at 1.22; Kojima's 0.69. Delft's own ratios (peaks, its spectrometer not corrected) rise alike, two to three times as
  high.
- **The colour.** Today's cone is x 0.167, y 0.151 at every valve. Measured, it runs from (0.215, 0.207) at 1.0 to
  (0.215, 0.264) at 1.5: violet-blue to blue-green as the air is closed. CO2* alone is (0.220, 0.212).
- **A diffusion flame is not a cone's mantle.** Over a premixed cone the mantle burns carbon monoxide and hydrogen:
  CO2*'s continuum. A diffusion flame's blue is CH*'s, with a continuum a fifth as strong against it as the cone's
  (Giassi; his camera's filter cuts past 518 nm, so local ratios alone are taken).
- **Soot's light is not today's yellow.** A grey-to-1/wavelength soot at 1700 to 1900 K is orange (x 0.52 to 0.55, y
  0.41) against the room's daylight; `flame_soot` is (0.468, 0.466), Gaussians placed by eye. It is the soot's stage
  (T-BURN-6), and the user's eye: left as it is here (Open).

## Open

- Soot's colour, above.
