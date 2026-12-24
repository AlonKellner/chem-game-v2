# TDD 939: lead chloride in strong acid, parked

Roadmap T-Y1-6b. Documents only.

| Phase | What | State |
|---|---|---|
| 1 | A search for published Pitzer pairs of H⁺ with PbCl3⁻ and PbCl4²⁻ | done: none that could be read |
| 2 | Parked, with what to try first (inbox question 602) | done |

## 1. What is wrong, and stays so

Stage 827's lead chloride dissolves too much in hydrochloric acid past 0.5 N: 2.5 times at 2 N, over 12 at 5 N (von Ende 1901). Sodium's
pairs stand in for hydrogen's. It is named (`lead_and_tartrate_species`) and its test prints it, not held.

## 2. What was found

- The set the lab uses does not cover it, by its own words: "extremely acidic solutions were beyond the scope of treatment by Hagemann, and
  solubilities in these solutions are therefore not covered by the model" (Moog 2022, p. 4).
- GRS-653 and the Sandia reports of Xiong's on lead in chloride hold no such pair.
- Seen as an abstract or a citation alone, never read, so nothing here says they hold it:

| Paper | What its title, abstract or a citation says of it |
|---|---|
| Felmy et al. 2000, *Geochim. Cosmochim. Acta* 64, 3615 | the title names H⁺, the model has all four complexes; whether it pairs them with H⁺ is not known. **First** |
| Millero and Byrne 1984, *Geochim. Cosmochim. Acta* 48, 1145 | lead's complexes by Pitzer's equations; perhaps only to 1 mol/L, and without PbCl4²⁻ |
| Woosley and Millero 2013, *Marine Chem.* 149, 1 | a refit for PbCl⁺, PbCl2 and PbCl3⁻, said to take in HCl |
| Holdich and Lawson 1987, *Hydrometallurgy* 19, 199 | acid chloride solutions, mainly 5 to 10 M; said to fit HCl less well |
| Kendall and Sloan 1925, *J. Am. Chem. Soc.* 47, 2306 | said to have measured the solubility in HCl: a check not yet seen, to be kept as one |

## 3. When one is had

The pair goes in as its authors give it, with the constants it was made with. von Ende's solubilities stay a check: nothing is fitted to
them (inbox request 425).
