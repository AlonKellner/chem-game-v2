# TDD 1307: methyl orange, an indicator (Stage 1307)

Asked by Puzzle (2026-12-25) for puzzle 44, "two dyes, six cups": a dye that is red only in strong acid, so that water and a
base look alike. A dye of Stage 64's kind: two forms, one acid constant, a measured spectrum for each form.

## 1. How its constant's paper is chosen (written before any paper on it is read)

The constant is taken from one primary measurement, chosen by its method and conditions, not by its value:

1. The paper reports its own measurement. A handbook, a review, a compilation or a web page is not taken.
2. Made in water with no organic solvent, by spectrophotometry or by potentiometry, both forms' share of the dye read at each point.
3. At 25 C, or over a range of temperatures that includes it.
4. Given at zero ionic strength, or with the ionic strength and the activity correction stated, so that the game can be held to it at
   the paper's own conditions.
5. Of several that meet 1 to 4: first one that also measures the change with temperature (it gives the heat of ionisation too), then
   the later one.
6. The text itself is read. If the first by this order cannot be read, the next is taken, and this section says so.

The paper chosen is named here, with why, before its value is written into `data/`. The constant is then cited, documented and tested at
that paper's conditions. If it disagrees with anything else, it is not exchanged for another.

**What was known when this was written.** Two things, so that a reader can judge the rule:

- By mistake the author saw five rows of the evaluation's sealed set on this constant (2026-12-25, 03:25 UTC; told to the inbox at
  once). They are used nowhere and their values are not written here. The evaluation counts methyl orange's constant as seen.
- Puzzle's request gave an approximate value, and a web search's summary quoted one from an encyclopedia. The same search named one
  candidate paper by its abstract: Boily and Seward, J. Solution Chem. 34 (2005) 1387–1406, spectrophotometry in water from 10 to 90 C (named here at first as Suleimenov and Boily, wrongly: Crossref).
  By the abstract it would rank first under rule 5. The rule was written knowing of that paper, but not the constant it reports.

## 2. Its spectra

Open: a measured visible absorption curve of the red form and of the yellow one, from a source whose terms allow the use.

## Where the sources stand (2026-12-25)

No number is chosen yet: no primary paper could be opened from here, and nothing quoted by others is used.

- **The constant.** Two papers may meet the terms above, by what is said of them: Boily and Seward (2005), above, and Bolton, Ellis,
  Fleming and Lantzke, Aust. J. Chem. 26 (1973) 1005–1014 (constants from 5 to 50 C, with the heat of ionisation, by a search's
  summary). Their terms (25 C read, ionic strength stated) are to be seen in the papers themselves; then the rule above chooses.
- **The colours.** Inagawa, Saito, Sasaki and Uehara, Data in Brief 31 (2020) 105998, is said to hold spectra at several pH. Its
  range is not read yet (below).
- **A dataset that may serve for both** (the inbox's lead, later on 2026-12-25): Goto and others, "Raw UV-vis absorption spectra of pH indicator dyes",
  Mendeley Data, 10.17632/jp2j9hz6v9.2, CC BY 4.0: methyl orange's spectra at many pH, 25.0 ± 0.1 C, ionic strength 0.10 mol/L (NaCl), 10 mm cells. By its
  description it meets terms 1 to 4; its file is not opened yet (the site asks for a person). By rule 6 it is taken if the two papers above cannot be read.
- **Inagawa 2020 is open** after all (Europe PMC; CC BY): spectra at several pH in acetate, 1.0e-5 mol/L, 1 cm.
- **What is needed:** that one file, downloaded by a person. Until then puzzle 44 keeps methyl red.

## 3. How the dataset is read (2026-12-25, written before anything is computed from it)

The file came by the user's hand; its licence is CC BY 4.0 by the DOI's record (DataCite). The two papers named above could not be opened, so by rule 6
the dataset is taken, for the constant and for the colours. What had been seen when this was written: the sheets' names, the pH of each column (in
water: 2, 2.2, 2.5, 3, 3.5, 4, 4.5, 5, 5.5, 6, 6.5, 7) and the rows from 250 to 257 nm.

1. The sheet "in H2O" alone; "in EtOH" is not used (rule 2).
2. One constant and two spectra: at each wavelength A = (A_red h + A_yellow K') / (h + K'), h = 10^-pH, by least squares over every column and every
   nanometre from 350 to 650 nm together, each weighed alike. K' is the only number shared.
3. What is left unexplained is reported, with the constant from each half of the range (350 to 500, 500 to 650 nm) and with each column left out in
   turn. The spread of those is its uncertainty.
4. K' is a mixed constant at 0.10 mol/L. The game's own activities take it to zero ionic strength, as for the dyes it has.
5. The constant is not exchanged for another, whatever it turns out to be. The gate holds the game to K' at the dataset's own conditions.
6. The dye's strength is not in the file: if no source gives it, the shape of each spectrum is this file's and the scale another's, named.

## 4. What the dataset gives (2026-12-25)

By the steps of section 3: **pK' = 3.298** (25.0 C, 0.10 mol/L of NaCl, h by the pH). The residual is 0.0036 of absorbance in the mean square's root, 0.0058 in
the worst column (pH 3.5), of 1.34 at the most. The halves of the range give 3.320 and 3.289; with a column left out, 3.297 to 3.303. So 3.29 to 3.32.
The red form's peak is at 508 nm, the yellow one's at 464, their curves crossing at 471 (and near 351).

**The same steps on the dataset's methyl red**, a check on the dye already there: pK' 4.80 (4.70 and 4.82 by halves, 4.73 to 4.88 with a column left out; the
residual 0.026, seven times methyl orange's: two forms do not explain it as well). The game's 4.82 at zero ionic strength is near 4.71 at 0.10 mol/L: within that
spread. No change is made to it.

The dataset does not give the dye's concentration: the scale is open.

## 5. The scale of the colours (written 2026-12-25, before the second paper's spectra are opened)

Inagawa, Saito, Sasaki and Uehara 2020 (Data in Brief 31, 105998; CC BY 4.0) state the dye's concentration, 1.0e-5 mol/L, in a 1 cm cell, for a set of standard
solutions at several pH; their spectra are in the supplement (PMC's open bucket, PMC7363659.1/mmc2.zip, the file "2. Spectrophotometric spectra of standard
solutions"). Only that file's name and size have been seen.

1. The shapes are the dataset's: its red and yellow forms (section 3), each an absorbance at the dataset's unknown concentration c.
2. Each of Inagawa's standards is fitted, from 400 to 600 nm, as red's shape by one number and yellow's by another, by least squares. The two add up to
   1.0e-5 / c. The share of red is left free, since the buffer's strength is not stated.
3. c is from the median of the standards' sums; their spread is its uncertainty. A standard is left out only if it is not one of the two forms' mixtures by its
   residual, over 5 % of its peak, and is named here.
4. What each form absorbs is its shape over c. If the spread is over 10 %, the scale is called an estimate.

## 6. That scale is not taken (2026-12-25)

By section 5's steps, all eleven standards fit (the residual 0.9 % of the peak at most) and their sums agree within 1.8 %: c = 9.46e-6 mol/L. The shapes of the two
laboratories agree, and near its middle the dye turns at the same pH (3.29 at pH 3.5, 3.24 and 3.32 on either side; farther out the share of the lesser form is
too small to tell, and in the strongest acid it drifts to 2.8).

But the red form would then absorb 142,000 L/mol/cm at 508 nm and the yellow one 81,000 at 464, oscillator strengths of 2.2 and 1.9 over the visible band. The
dyes the game has, methyl red's two forms among them, are at 0.4 to 0.7. **The rule of section 5 did not foresee this, and it is departed from after its number
was seen**: the concentration the paper states (1.0e-5 mol/L, diluted from 3.8e-3 in ethanol) is not credible beside those; some three times that would be ordinary.
It is not corrected by guess: no factor of three is applied, and nothing of that paper's scale is used. Its agreement in shape and in pH stands.

So the scale needs a source that measured it: a calibration line, or the concentration of the first dataset's own article. The same oscillator strength is asked
of whatever is found, as a check: 0.3 to 1.2 for each form's visible band, written here before any is read.

## 7. How the scale is chosen (2026-12-25, before the papers below are read)

One form's absorption at one wavelength is enough: the dataset's shapes give the other's. A value counts if the paper measured it itself, in water with no other
solvent, surfactant or catalyst, against weighed concentrations, by a line (slope and R2 printed, or its points) or at a stated concentration and path, at a pH
where one form holds over 95 % (above pH 4.6 for the yellow, below 2.0 for the red) or in plain water (the sodium salt's, near neutral). A value quoted from
others does not count, nor one with an oscillator strength outside 0.3 to 1.2 (section 6). A path of 1 cm is taken where a common cuvette is used and none is
stated, and it is said. Of several, the median is taken, and their spread is its error. Seen before this was written: a helper's list of six numbers out of search
summaries, 12,000 to 25,100, none of them read in its paper; and that a calibration at 464 nm is in Iraqi J. Ind. Res. 2023, not its value.

**The first papers read**, by that rule: 25,320 at 465 nm (Sabatini and others 2021, water at pH 5.5, 0.5 to 20 umol/L, R2 0.99997), 19,652 at 464 nm (Iraqi J.
Ind. Res. 10(3), 2023, water, to 0.12 mmol/L, R2 0.9934) and 15,877 at 465 nm (Monteil and others 2016, water at pH 14, to 0.095 mmol/L, R2 0.9963). Not counted:
24,570 (Nagar and others 2019: given with a citation), 5,680 (its oscillator strength is 0.13), 20,800 and 74,000 (stated, not measured there).

Three are few for a median, and they are 1.6 apart. The first is the most careful line, but a rule of care written now would be written knowing its value. So the
median stays the rule and the sample is made larger, by one search fixed here before it is run: Europe PMC, open access, "methyl orange" with any of "molar
absorptivity", "molar extinction coefficient", "molar absorption coefficient", "molar attenuation coefficient", and "calibration"; every paper of its first 200 whose
full text PMC's open bucket gives, read by the same terms. What it adds is added, whichever way it moves the median, and no further search is made.

## 8. The scale taken: 19,652 at 464 nm (2026-12-25)

The search gave 47 papers, all read. Two more had measured lines of their own, and neither counts by the terms set before: 126,161 for the red form at 505 nm
(Molecules 31, 3672, 2026; oscillator strength 1.9, its pH not stated) and about 7,700 for the yellow at 465 (PLoS Biology 2019, e3000321, its data file; 0.18).
So the median of three is taken: **19,652 for the yellow form at 464 nm**, and by the dataset's shapes the red form's peak is 34,300 at 508. Oscillator strengths
0.45 and 0.53.

How sure it is: not very. The three run from 15,877 to 25,320, so it is an estimate, some -20 to +30 %. Every measurement met, the refused ones too, runs from
5,700 to 81,000 in the yellow form's terms, and **the median of all seven is the same 19,652**: the terms did not choose it. Two laboratories find some three to
four times more (Inagawa's, and the one of 126,161): that is not explained here. What it moves in the game is how deep the colour is at a given amount of dye,
not its hue's change nor the pH it turns at.

## After the sign-off: a pinned test that read the table's order (2026-12-25)

A train failed on `a membrane's crossing, pinned` (Stage 900): it folds every amount of a split vessel into one number, each with its species' place in the table. The dye's two rows stand in the middle of
`data/species.json`, so every later species' place moved, and the number with it. The branch's own gate does not run that entry.

The test now folds the species' id in place of its place. That the crossing did not move, on builds made without and with new species:

| Build | By place | By id |
|---|---|---|
| Stage 1167's, its species main's own | 16768116745455686852, 7993839227395172918, 13800877074852068631 (main's pins) | 7955602694360152168, 1300218545333918446, 14121148713665144103 |
| This stage's, the dye in the middle | 10028178900071305952, 13667219911867260626, 18214573880419679831 | the same three |
| Stages 890's and 1364's, one species more at the end | main's pins | the same three |
