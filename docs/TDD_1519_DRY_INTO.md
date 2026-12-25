# Stage 1519 (tooling): what every salt a bench can make dries into

Critic, 2026-12-25; the review ledger's C-25. Asked for by Chem (the Simulation group's lead) as the data gate behind
C-14: "every pair a bench can bring together has a solid or a declared melt to dry into, the missing ones printed. As a
list first and not a failure, since it will name many tonight."

## 1. Why

C-14's second proof: 0.0078 mol of cobalt nitrate in 10 g of water over a burner is 0.79 g of liquid water at 491 °C.
Cobalt nitrate has no crystal in `data/species.json`, so its ions have nowhere to go. No rule for the activity model
past its range can close that: a solution's water activity reaches nought only at infinite strength, so a liquid
phase that holds ions with no solid cannot leave, whatever the heat. The fault is the data's coverage, and it is not
one salt's.

## 2. What it does

`tools/dry_into.py`:

- **The pairs**: for each bench (`data/benches/*.json`), every cation with every anion that its vessels hold
  dissolved or as a crystal (a crystal brings the ions it is made of), and hydroxide, which water always brings. A
  player can pour any vessel into any other. A speciated ion (CuOH⁺, HSO₄⁻, a complex: its `basis`) counts as its basis
  ions.
- **The solids of a pair**: a solid whose formula is the pair's smallest neutral one, once or twice, with any water
  of its own (a hydrate), or, for a hydroxide, less the water two hydroxides give up (silver oxide for Ag⁺ and OH⁻).
- **A declared line** (`data/dry_into.json`): where a pair with no solid goes instead, with its reason. One so far:
  ammonium hydroxide is ammonia in water, and leaves as the gas.
- **Acids apart**: the hydrogen ion with each anion. What an acid boiled down leaves (its gas: Stage 1364) is its own
  question.

It prints the pairs with neither, the commonest first, and exits 0. `--strict` exits 1 where one is left.

## 3. What it found (main 50db5b5a1)

190 pairs; 57 have a solid, 1 a declared line, 132 have nowhere to go. The commonest:

| pair | benches |
|---|---|
| Na⁺, OH⁻ | 39 |
| K⁺, OH⁻ | 21 |
| Cu²⁺, Cl⁻ | 8 |
| Fe³⁺ with NO₃⁻; Fe³⁺ with SCN⁻; K⁺ with SCN⁻ | 6 each |
| Ba²⁺, OH⁻; Cu²⁺, NO₃⁻; Na⁺, SCN⁻ | 5 each |
| Co²⁺, CrO₄²⁻; Cu²⁺, CrO₄²⁻; Fe³⁺, Cl⁻ | 4 each |

Many of the rest are an indicator's dye with every cation of its bench: traces, which the list does not tell from a
bottle's worth.

## 4. What it does not see

- Ions a reaction makes on the bench (a metal dissolved by an acid).
- How much of a pair there is.
- Whether a solid that exists is the right one to dry into (a hydrate that should lose its water first).

## 5. Tests

- ctest `dry_into`: the list, failing nothing.
- ctest `dry_into_self_test`: with one pair's only solid taken out of the data the pair is found missing and listed; a
  declared pair is not listed; the formula reader on a hydrate and a bracketed salt; two hydroxides less a water are
  an oxide; table salt is not silver oxide or ice.

## 6. Next

The solids themselves are data stages, the commonest first (sodium hydroxide's is T-CORE-5's). When each pair has a
solid or a declared line, ctest `dry_into` takes `--strict`.

## 7. Records

None: no behaviour changes.
