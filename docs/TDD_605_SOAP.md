# TDD 605: soap

T-SEP-13, part 5 (`docs/roadmap/SEPARATION.md`; R-SEP-3, R-SEP-6), on Stage 581. The user's choices (2026-12-20):
**soap** as the next part; **sodium dodecyl sulfate** as the soap; **both, one law** (a spun cream and a salted one break by
the same law); **DLVO and one length** (the film's charge held fixed, its barrier and pressure DLVO's, and one length,
calibrated, that turns the film's strongest pressure into what a cream stands).

## Phases

| Phase | What | Status |
|---|---|---|
| 605.1 | The data: the soap's ion and its salt, its CMC, its adsorption, its charge; their gates | Done (§1) |
| 605.2 | The laws: the tension lowered, the film's barrier, what a cream stands | Done (§2) |
| 605.3 | The column: a soap in a column's water, its knob (M11) | Done (§3) |
| 605.4 | The experiment `soap`, strict, by hand, free | §4 |
| 605.5 | Found on the way: a shake carried into a centrifuge | Done (§5) |
| 605.6 | Records, docs, the sign-off | §6 |

## 1. The data

Every value, its source and its confidence: `docs/DATA_SOURCES.md` ("Sodium dodecyl sulfate (Stage 605)").

- **Two species**, at the end of `data/species.json`: the dodecyl sulfate ion `C12H25SO4-1(aq)` and its sodium salt
  (solid). The ion's enthalpy of formation is the sum of its parts: dodecanol's (NIST, −528.5 kJ/mol) and the hydrogen sulfate
  ion's (−893.162), less water's (−285.83); its entropy is set by the salt's solubility, 15 g in 100 mL at 20 °C (0.5188
  against 0.5201 mol/kg). Its volume Vass's, its diffusion Warren, Shin and Stone's.
- **Its crystallisation** at the soluble salts' surface rates (a stand-in, declared).
- **`data/solutions.json` `surfactants`**: the soap's row, read into the ion's `Surfactant`:

  | Value | | Source |
  |---|---|---|
  | `cmc_mmol_l` | 8.2 | NSRDS-NBS 36 (Mukerjee and Mysels), measured |
  | `salting` | 0.679 | its CMC with salt (Corrin and Harkins' slope), measured |
  | `cmc_curve_per_k2` | 2.61e-4 | its CMC's temperature parabola, measured |
  | `excess_umol_m2` | 3.07 | a full surface's excess, measured |
  | `adsorbs_l_mol` | 1519 | calibrated: Verhoeckx's 2.4 mN/m in 0.3 M salt |
  | `charged` | 0.0938 | calibrated: Urbina-Villalba's ζ, −78.6 mV at 7.5 mM, I = 10 mM |

Gates (`native/tests/test_soap.cpp`), each at its source's conditions:

| Gate | Game | Measured |
|---|---|---|
| Solubility at 20 °C, mol/kg | 0.5188 | 0.5201 |
| CMC at 25 °C, mM: no salt / 0.03 / 0.1 / 0.2 M NaCl | 8.2 / 3.174 / 1.486 / 0.934 | 8.2 / 3.132 / 1.491 / 0.90 |
| CMC from 10 to 40 °C | within 0.7 % | |
| Tension, cyclohexane, 0.3 M salt / none, mN/m | 2.440 / 10.73 | 2.4 / 5 to 11 |
| ζ at 7.5 mM, I = 10 mM, mV | −78.56 | −78.6 |
| DLVO barrier at 5 µm, 0.1 / 0.3 M salt, kT | 2108 / −33 | holds / merges (Krebs, Schroen and Boom) |
| What a cream stands × R, Pa m | 0.20002 | 0.1 to 0.4 (Kruglyakov; Tcholakova) |
| The ion's volume, cm³/mol | 250.02 | 249.75 (Vass) |

## 2. The laws

`chem/emulsion.hpp` (GAME_SPEC §6 Drops, Soap):

- `Film`: a soap in a water. What is free of it (`cmc_mol_m3`, Corrin and Harkins' CMC with the soap's own counter-ions and
  the others), the ionic strength, its counter-ions, the temperature and the water's dielectric constant.
- `lowered`: Szyszkowski's fall of the tension, 2RTΓ∞ ln(1 + K a), a the free soap's mean activity with its counter-ions;
  never under `LEAST_TENSION`, 0.1 mN/m.
- `barrier`: DLVO between two drops of radius R, the film's charge q F Γ∞ θ held fixed, Grahame's potential, weak overlap,
  Hamaker's 5.4e-21 J; its highest energy (kT) and its film's highest pressure (Pa), scanned over 401 steps.
- `holds_pa`: what a cream of drops d wide stands, Π_max L / R, L = 0.4986 µm (`HOLDS_M`), calibrated to 0.2 Pa m at 1 %.

Why the charge held fixed: at a fixed potential DLVO gives films that stand megapascals and grow stronger with salt. At a
fixed charge the barrier falls with salt and is gone between 0.2 and 0.3 M with nothing fitted, as Krebs, Schroen and Boom
measured.

In `emulsion::part`, where the film's barrier at the drops' size is over nought and its pressure too, the packed drops
merge only where the cream presses on them harder than `holds_pa`: Δρ a 0.9 d, d the cream's depth. A cream that stands
neither merges at the boundary nor grows. Where no soap is, nothing changes: the step's guards keep the old path bit for bit.

## 3. The column

- `strata.cpp`'s `film_of` sums each ion over a layer's aqueous species: the ionic strength, the first soap's amount, its
  counter-ions; `as_two` fills the pair's film from the layer that is water and lowers its tension (so Hinze's drops are
  finer, and Henschke's merging takes the lowered tension).
- **Knob M11, `mixing.soap`** (`Ideal::Soap`, a column top's bit; in the textbook preset): off, a soap lowers no tension and
  holds no film.

Tubes of 8 g of water and 3 g of cyclohexane, capped, shaken 6 s (`native/tests/game/test_soap_emulsion.cpp`):

| Tube | Drops | Then |
|---|---|---|
| no soap | 862 µm | clear at 40 s |
| 13 mM soap | 366 µm | a cream that never clears; its boundary at 5.62 mL |
| 13 mM soap, 0.43 M salt | 162 µm | clear at 130 s |
| 13 mM soap, 0.30 M salt | 187 µm | clear at 115 s |
| 13 mM soap, spun at 3000 rpm | 366 µm | 8.007 mL clear of 8.015 after 2 min, under a thin cream |

The spun tube keeps a thin cream, as a real one does: under it its films stand what little presses them. With the knob
off, the soapy tube's drops are the plain one's, and it clears as the plain one does.

## 4. The experiment

`soap` (`data/benches/soap.json`, `data/tutorials/soap.json`): four capped centrifuge tubes of 8 mL of water under 4 mL of
cyclohexane, A, B and C with 30 mg of the soap dissolved (13 mM), D with none; a test tube of 3 M salt water; the bench
centrifuge and a tube of water to balance it.

1. Predict: how many times smaller the soapy drops are (Hinze's law, (50/11)^0.6 = 2.5).
2. Salt tube B (all 2 mL of the salt water); cap the four; log their boundaries and the rotor's rpm.
3. Shake each, six seconds.
4. Tube C and the balance into the centrifuge, three minutes at 3000 rpm; watch until the rotor stops.

The report reads each tube's boundary three minutes after the rotor started (as its timer ends; the play is over before
the logged speed falls to nought), and asks which is still cloudy (A). `chem_tool verify soap`: strict, person and free
each pass, 60 gestures, 203 s.

## 5. Found on the way: a shake carried into a centrifuge

At a person's pace the player carries tube C to the centrifuge by hand, and a hand's quick motion is a shake (Stage 560). The
hand let go in the bucket, and the screen asked the lab to end the shake: `shake` refused it, the tube being in a centrifuge
(Stage 468: out of a hand's reach), and the shake ran on. Spinning hid it (no power breaks a drop at 1500 g); as the rotor
stopped, the shake's power made drops again and the tube stood cloudy, its boundary at nought. Stage 581's `emulsion` did
the same, unseen (nothing there is read after its rotor stops).

- The lab ends a shake where its vessel leaves the bench (a centrifuge's bucket, the cabinet, the outbox, the trash), as it
  did where it is opened or poured (`set_stirring`, `lab_pouring.cpp`); the screen asks it to end only a shake on the bench
  (`ui_shake.cpp`). A case in `test_soap_emulsion.cpp` fails without it.
- The verifier's person and keys plays now name a step's open checks when they wait too long, as the strict play did
  (`verify.cpp`): "[open: tube C's water clear, under a thin cream, now 0.00 mL]" found this.

## 6. Records

- **Every golden record's digest moved, and no reading** (`make records`, on the Mac): the table's two new species are in
  every state the digest hashes. 87 of `bench/verify/` and both sessions (`demo`, `pressure`), every reading within its
  instrument's resolution of the record's, the most by nought (`make approvals`: nothing waits for the user).
- **`soap`'s own**: its golden record and readings, new; its time at a person's pace about 10 minutes (334 s on the screen,
  264 s reading; `data/times.json`).
- The schema and the pace records are as they were; the demo's notices hold.
- **`soap`'s smooth walk (SM1)**: 4 rows, approved by the user (2026-12-20, inbox question 27): a screw cap put on at once
  (step 3, and the last cap's landing in step 4), the centrifuge as it is loaded (step 9), tube C taken out of it (step 12),
  the kinds of `emulsion`'s 4 approved for Stage 581. `emulsion`'s stand as they were.

## Open

- Caps screwed on, and a centrifuge loaded and unloaded, smooth (SM1): a later stage of its own, for `soap` and `emulsion`
  both (the user, 2026-12-20).
- Milk's proteins keeping an emulsion (cream from milk), a soap's Krafft point, micelles that hold an oil (solubilisation).
