# TDD 520: spectra whose terms are open (Stage 520)

TDD 510's Open 510.a; R-LIC-1. GAME_SPEC §8 (iodine), §12.5, §12.6.
**In short:** the lamps' lines, the flames' lines and iodine vapour's spectrum were under terms that keep the game from
passing them on. Each is replaced by what an open source gives. Neon's tube turns orange-red, as a neon tube is.

## 1. Why

Stage 510 recorded the terms of every source and found three restricted: two extracts of NIST's Atomic Spectra Database
(all rights reserved) and a spectrum under CC BY-NC-SA 2.5. A release of the game under any open licence could not carry
them.

## 2. What replaces them

| Was | Now | What is gained | What is lost |
|---|---|---|---|
| The flames' lines | the National Bureau of Standards' printed tables (NSRDS-NBS 4 and 22, Technical Note 474, Monograph 53, Corliss 1970) | — | four of barium's lines are within 50 % |
| Helium's lines | Martin 1960 | one consistent scale | — |
| Neon's lines | Crosswhite 1975, against a tungsten lamp | its colour: TDD 85's Open | 124 faint lines, most in the green |
| Mercury's lines | Monograph 145, seen in a copper arc | — | nine faint lines, an eighth of its light |
| Hydrogen's lines | wavelengths from NSRDS-NBS 4, light calculated at 30,000 K | — | an observed intensity |
| Iodine vapour's spectrum | three bands fitted to Tellinghuisen 2011 | its red end, which was noise | the fine bands; 6 % of its light taken; ±12 % either way |

Colours, CIE 1931 x, y, of each tube's lines:

| | Before | Now |
|---|---|---|
| Hydrogen | 0.300, 0.149 | 0.307, 0.155 |
| Helium | 0.405, 0.304 | 0.487, 0.373 |
| Mercury | 0.234, 0.226 | 0.224, 0.271 |
| Neon | 0.346, 0.314 | 0.648, 0.351 |

Each flame's colour is within 0.001. Iodine's vapour moves by 1.6 to 2.7 CIELAB units where it is violet, 6 where it is
darkest.

## 3. Decided here

- **No restricted terms are left,** so `data/sources.json` no longer lists either kind. The checker still refuses one
  that does not say why it is kept.
- **A lamp's light is calibrated again** by Stage 85's rule (each tube's brightest channel as hydrogen's), and a test now
  holds the rule.
- **Iodine's bands are the game's own form,** nine numbers in `media.json`, not a table. Tellinghuisen's own numbers are
  not held.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 520.1 | The sources found, read on their pages' images, their terms recorded | Done |
| 520.2 | The data, its entries and its tests | Done |
| 520.3 | Which records move: none. The sessions and the experiments' golden records are the same, digest for digest | Done |
| 520.4 | The branch's gate (on the runners) | Done |
| 520.5 | The user's look and sign-off | Done (2026-12-15) |

## Open

- **520.a Mercury's lines from a lamp, hydrogen's from a tube.** Reader, Sansonetti and Bridges 1996 have mercury's
  irradiances; neither the paper nor its terms were read.
- **520.b Iodine's fine bands.** They could be calculated from the molecule's published constants, which are facts; nobody
  sees them in the colour, and an instrument at a nanometre would.
- **520.c The terms are what was read, no legal advice:** see `docs/DATA_SOURCES.md`, "The terms of the sources".
