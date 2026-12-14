# TDD 470: a species is its id (Stage 470)

T-FND-1 of the packs' foundations (`docs/roadmap/PACKS.md` §9), which is T-ORG-1 of the upper years
(`docs/roadmap/UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §2): the first stage of the general laws and the packs after their
documents (Stage 466). The user asked for it on 2026-12-14 ("Start T-FND-1, species by id"). GAME_SPEC §4.1.

**The lab is as it was:** the tables the build generates from `data/` are the same bytes as before the stage
(§4), so every digest, record and session stays.

## 1. What was in the way

A species was keyed by its formula and phase, `C2H6O(l)`, in `chem_datagen` alone: a second species with that key
was refused as listed twice, and every data file that names a species (144 equations with 722 terms in
`data/reactions.json`, a rate law's `in`, `driver` and orders, `written`, a half-reaction's terms, an electrode's
metal and its paths in `data/electrodes.json`, a species' `basis`) named it by that key. So ethanol could not stand
beside dimethyl ether, nor calcite beside aragonite, nor two enantiomers. An ion was named by its formula and charge
(`CH3COO-1`), so two isomeric ions were one particle.

The kernel and the lab were never in the way: the core's table is unique by id (`SpeciesTable::make`), and run-time
code names species by `builtin::` ids and indices.

## 2. What the stage does

| Rule | Where | Held by |
|---|---|---|
| **One way to name a species:** its id, or its formula and phase while one species alone has them. A formula two species share is refused with their ids | `chemdata::Names` (`chem/formula.hpp`); every lookup in `chem_datagen` goes through `species_named` | `test_formula.cpp`; ctests `datagen_refuses_unknown_species`, `datagen_refuses_ambiguous_species` |
| **Two species may share a formula and a phase** where a `smiles` each (of different constitutions) or a `form` tells them apart | `chem_datagen`, after every species is read | `datagen_refuses_same_structure`, `datagen_refuses_isomer_untold`, `datagen_takes_isomers` |
| **A structure is a subset of SMILES,** read at build and held to its formula's atoms and charge | `chem/smiles.hpp`: `parse_smiles`, `atom_counts`, `same_constitution` | `test_smiles.cpp` (38 structures against their formulas, 29 malformed ones, 20 pairs); `datagen_refuses_smiles_not_its_formula`, `datagen_refuses_smiles_malformed` |
| **A dissolved species that names no ions is a particle of its own, named by its id,** an ion with its charge too; `ions` and `basis` may name it by id | `chem_datagen` (the core's table already named it so, with its charge) | `datagen_takes_isomers` (two isomeric anions, one in a salt), `datagen_refuses_ion_not_a_particle` |

Ten species have their structure now: ethanol, acetone, cyclohexane and dodecane with their vapours, acetic acid and
the acetate ion. Nothing reads a structure in play.

## 3. Decisions

- **The equations stay as they are written** (the user's decision at the sign-off). The roadmap said "species are named by id in reactions". An id is now
  taken everywhere and is the only name an isomer has, but `CuO(s) + 2 H+1(aq) -> Cu+2(aq) + H2O(l)` stays: it reads
  as chemistry, a reader checks its balance by eye, and rewriting 722 terms would have met every open branch that adds
  a reaction. A pack that adds an isomer of another pack's species cannot break that pack's equations once names are
  looked up pack by pack (T-PACK-1).
- **Constitution is compared without bond orders.** The atoms' labels are element, isotope, charge and hydrogens. So
  benzene written aromatic or with its double bonds, and acetate's two resonance forms, are one structure with no
  aromaticity model. What that cannot tell apart are stereoisomers and valence isomers, which a `form` tells.
- **Stereo marks tell nothing apart.** `@`, `@@`, `/` and `\` are read and kept. Comparing them rightly needs the
  parity of each centre under a renumbering; until a stage needs it (T-Y1-7's cobalt isomers, T-ORG-3's sugars), two
  stereoisomers each carry a `form`.
- **`form` rather than a structure for everything.** A solid's forms and coordination isomers have no useful SMILES.
- **Groups and roles are not here.** The plan's row said "descriptors (`smiles`, groups, roles)". A group scheme
  belongs to the estimator that reads it (Joback's, UNIFAC's: T-GEN-1, T-GEN-2), over the graph this stage gives;
  roles belong to T-FND-4, which reads them. Neither would have had a reader here.
- **A wall's material is named by nothing,** as before: it never reacts, and glass may share SiO2(s) with quartz.

## 4. The proof that nothing moved

`chem_datagen` built from the stage's base with the build's own flags, and the stage's, each run on the stage's
`data/`: the generated tables (`builtin_tables.cpp`, `builtin_optics.cpp`, `builtin_flow.cpp`, `builtin_ids.hpp`,
1.4 MB) are the same bytes, with the ten structures in `data/species.json` and without them. (Built with other
floating-point flags the base's own optics tables differ in their last digit: the comparison needs the build's.)

## 5. Phases

| Phase | What | Status |
|---|---|---|
| 470.1 | GAME_SPEC §4.1: a species is its id; the notes of `data/species.json` and `data/reactions.json` | Done |
| 470.2 | `chemdata::Names`; every lookup of `chem_datagen` through it; ions and a basis by id | Done |
| 470.3 | `chem/smiles.hpp`: the parser, the atoms' counts, one constitution or two | Done |
| 470.4 | Uniqueness by structure or form; ten species' structures | Done |
| 470.5 | Tests: `test_smiles.cpp`, `test_formula.cpp`, six refusals and `datagen_takes_isomers` | Done |
| 470.6 | The generated tables byte for byte; the commit gate; the parser's and the names' tests under ASan and UBSan on the runners (Linux: every shard passed) | Done |
| 470.7 | The user's sign-off (2026-12-14: "Signed off, keep the equations as written, land it") | Done |

## Open

- **Stereoisomers by their marks.** Today a `form` each. A stage that needs enantiomers or cis and trans told apart
  from their SMILES compares the marks' parity.
- **Tautomers and valence isomers** of one constitution with the same hydrogens on each atom are one structure here.
  None is in the table; a `form` tells them apart if one comes.
- **The aromatic rule is the simple one:** an aromatic atom written without brackets takes its lowest valence less
  its bonds less one. Where that is wrong (a charged or hypervalent ring atom) the formula check refuses the species,
  and the atom is written in brackets.
- **Polymers** (`*`, a repeat unit) are refused: latex and the foam are walls with a formula alone. T-ORG-7's.
- **The indicators', EDTA's and eriochrome black's ions have no structure yet:** which proton each form has lost is
  a datum to be read at its source, at the stage that reads structures.
- **Names are one table's.** Looking a formula up pack by pack, and `pack:id`, are T-PACK-1's.
