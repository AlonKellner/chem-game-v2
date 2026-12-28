# Mixtures' two sources, read again (Stage 1720)

What `data/mixtures.json` (Stage 1622) takes from two documents, side by side with what the documents say. Nothing is interpreted
beyond the table; no number of the data was changed. Fetched 2026-12-28 (UTC), untrusted files in their own directories, text by
`_tools/pdftext.swift` (PDFKit), numbers compared by `python3 -I` (a script outside the repository, JSON path as argument).

| Source | URL | sha256 | Files |
|---|---|---|---|
| Picard, Davis, Gläser, Fujii, Metrologia 45 (2008) 149-155, doi 10.1088/0026-1394/45/2/004 (NIST-hosted copy of the paper) | https://www.nist.gov/sites/default/files/documents/calibrations/CIPM-2007.pdf | `0266277b62e34253a36af817e70af4ffbe74f079ed7c35ce3770477c2ea822e3` | `~/Library/Caches/chem-game-v2/sources/mixtures_1720_cipm2007/CIPM-2007.pdf`, `CIPM-2007.txt` |
| NIST Certificate of Analysis, SRM 2193b, issued 23 December 2024 | https://tsapps.nist.gov/srmext/certificates/2193b.pdf | `da4aef6b4faf3ecdbad35563ff7de7332429f2c9e659cd5eed063cf3e686bd45` | `~/Library/Caches/chem-game-v2/sources/mixtures_1720_srm2193b/2193b.pdf`, `2193b.txt` |

Both are open copies (HTTP 200, no login). The files stay in the cache folder where the repository keeps sources, not in git.
Page numbers below are the journal's (PDF page 1 = journal p. 149) and the certificate's own "Page n of 3".

## Dry air (`mixtures.json/mixtures/air/proportions`)

Source: Table 1, "Composition of dry air taken as reference for the air density evaluation" (p. 151), column "Mole fraction xi"; units mol/mol
(the paper writes mmol mol-1 in the text); conditions: dry air, CO2 at the "background of 400 umol/mol" if not measured (p. 151, below the table).
The table gives no uncertainty per gas; the data's `tolerance` values are not from it (see the last rows).

| Quantity | Source: where, value, units | Ours | Verdict |
|---|---|---|---|
| N2 mole fraction | Table 1, p. 151: 0.780 848 | `fractions` nitrogen x 0.780848 | same |
| O2 mole fraction | Table 1: 0.209 390 | oxygen x 0.209390 | same |
| Ar mole fraction | Table 1: 0.009 332; text p. 150: xAr = 9.332(3) mmol/mol (KRISS; LNE 9.330(16) on p. 150 intro) | `omitted` argon x 0.009332 | same |
| CO2 mole fraction | Table 1: 0.000 40; p. 150: "default value of 0.000 40" for laboratory air; p. 151: "if not measured, one normally assumes a background of 400 umol/mol" | carbon_dioxide x 0.000400 | same |
| Ne | Table 1: 18.2e-6 | neon 0.0000182 | same |
| He | Table 1: 5.2e-6 | helium 0.0000052 | same |
| CH4 | Table 1: 1.5e-6 | methane 0.0000015 | same |
| Kr | Table 1: 1.1e-6 | krypton 0.0000011 | same |
| H2 | Table 1: 0.5e-6 | hydrogen 0.0000005 | same |
| N2O | Table 1: 0.3e-6 | nitrous oxide 0.0000003 | same |
| CO | Table 1: 0.2e-6 | carbon monoxide 0.0000002 | same |
| Xe | Table 1: 0.1e-6 | xenon 0.0000001 | same |
| Total of the fractions | p. 150, text under eq. (3): sum xi = 1 - 2.9e-6, "presumably due to minor rounding errors in [12]"; the twelve fractions of Table 1 add to 0.9999971 (computed) | `total` 0.9999971 (the twelve of ours add to 0.9999971, computed) | same |
| Year of the CO2 value | the paper is 2008 (published 18 February 2008); the 400 umol/mol is the paper's carried-over default ("as in the previous CIPM formulas", p. 150), not a measurement of a year | `rule` calls it "the source's assumed background for laboratory air"; `source` picard2008cipm; no year number in the data | same (no year is stored; the doc's "higher today" is not in the source and is not checked here) |
| Uncertainties of the fractions | none per gas in Table 1. Only: u(xAr) = 3e-6 (3 umol/mol), u(S) = u(xO2) = u(xCO2) = 60e-6 (Table 2, p. 152), where S = xO2 + xCO2 = 0.209 79 (eq. 2; 0.209390 + 0.000400 = 0.209790, computed) | none stored | not in the data (nothing to compare) |
| `tolerance` 0.01 / 0.03 / 0.5 and `foreign` 0.01 | not in the source | stated choices (DATA_SOURCES.md, Stage 1622) | not a source's number; nothing to verify |
| `ignore: steam` | the table is dry air (xv, the water vapour, enters the formula separately, eq. 1) | steam left out of the count | consistent (dry basis) |

## Limewater (`mixtures.json/mixtures/limewater`)

Source: Certificate of Analysis of SRM 2193b, p. 2, "Preparation of the Saturated Ca(OH)2 Solution": "By this procedure, approximately 1 week is required to
obtain a truly saturated solution (0.0203 mol kg-1). After 1 day of mixing the excess Ca(OH)2 with water, the solution pH is lower than that of the saturated
solution by approximately 0.02 pH units. After 2 days, the difference decreases to approximately 0.01 pH units." Conditions: water free of CO2 (boiled or deionised),
about 5 g of Ca(OH)2 (from ignited SRM calcium carbonate) in about 1 kg of water, shaken four times a day, kept at 25 C in a thermostated bath, filtered before use.

| Quantity | Source: where, value, units | Ours | Verdict |
|---|---|---|---|
| Saturated Ca(OH)2 concentration | p. 2: 0.0203 mol kg-1, at the 25 C of the bath ("maintain the bottle at 25 C"), "approximately" one week | `rule` text and sources.json: 0.0203 mol/kg at 25 C | same |
| `min` (molality) | not in the source | 0.01827 mol/kg = 0.9 x 0.0203 (computed 0.01827) | a stated choice, arithmetic of the source's 0.0203 checked; "nine tenths" is ours |
| Day-of-mixing shortfall | p. 2: pH about 0.02 lower after 1 day, 0.01 after 2 days | docs: "a day's mixing leaves a pH 0.02 low" | same |
| Model's own saturation 0.01981 mol/kg, "2.4 % under" | n/a (the model's); (0.0203 - 0.01981)/0.0203 = 0.0241 (computed) | sources.json, DATA_SOURCES.md | the 2.4 % is right as arithmetic; 0.01981 itself is the runner's value, not checked here |
| Certified pH(S) at 25 C | page 1 table: 12.453, u[pH(meas)] 0.0024, u[pH(S)] 0.0055, U95 0.011 | not in `mixtures.json`; the Stage 76 gate's (DATA_SOURCES.md): 12.453 | same (that gate's 13.218, 12.815, 12.453, 12.129, 11.709 at 5, 15, 25, 35, 50 C equal the table's rows) |
| Title / name | "Calcium Carbonate (used as saturated calcium hydroxide solution) (pH Standard)"; the word "limewater" is not in the certificate | `id` limewater, scientific "calcium hydroxide solution, near saturation at 25 C" | the name is ours; the certificate says "saturated Ca(OH)2 solution" |
| `foreign` 0.01 | not in the source | a stated choice | nothing to verify |

## What was not verified

- The paper's copy is NIST's hosting of the IOP/BIPM article, not a BIPM or IOP file: the BIPM's own copy was not fetched or compared. The certificate is NIST's own.
- Whether the PDFs' text layers match their images was not checked by eye; the numbers were read from the extracted text (Table 1 and the certificate's table read cleanly; the paper's
  eq. (2) text extraction is garbled ("xO2 ... xCO2"), its value 0.209 79 read as printed).
- The unit of the certificate's 0.0203 is "mol kg-1" as printed: whether per kg of water or of solution is not stated there (the data takes it per kg of solvent, as molality).
- The paper's reference [12] (the source of the other mole fractions) and [11] (KRISS) were not fetched.
- The model's saturation (0.01981) and the Stage 76 pH gate were not re-run here; this stage ran no simulation.

## Read from the page images (the Judge, 2026-12-28)

Two reads stand in this file, and they are different. **The text-layer read** is the tables above: the builder's, made from text extracted with PDFKit, including the certificate's pH(S) table (page 1). **The page-image read** is the Judge's own, recorded as his message: "rendered the PDFs' pages as images and read them (not the text layers or the builder's table), with the sha256 of both files [as listed above]: CIPM-2007 p.151 Table 1: all twelve mole fractions equal data/mixtures.json's digit for digit; p.150: the sum is 1 - 2.9e-6, as our total 0.9999971; CO2 0.000 40 is the default for laboratory air; eq. 2 reads xO2 + xCO2 = 0.209 79. SRM 2193b p.2: 0.0203 mol kg-1 for the truly saturated solution, the bottle kept at 25 C; the pH 0.02 low after a day. NOT checked by him: the certificate pH(S) table on p.1 (Stage 76's, not used by mixtures). The certificate does not say per kg of water or of solution; at this strength they differ by about 0.15 %, far inside our nine tenths."

So the pH(S) table was compared from the text layer only; "not checked" is the Judge's statement of his own read, not of the builder's.
