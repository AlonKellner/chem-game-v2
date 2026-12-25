# TDD 1510: one home each for numbers that stood twice and equal; near pairs named to each other

QA, ledger Q-19 (a data audit, 2026-12-25); Chem's choices as the data's owner. No digest may move: a value read from
its new home is the same double. Stage 1293 (Torch) takes what moves the flames: ethanol's diffusivity in air
(flame.json 1.2e-5 against species.json's 1.29e-5, though its entry said "as species.json's"), the fuels' boiling points
and molar masses worked out at build from thermo and elements.json, and walls.json's air.

| What | Now |
|---|---|
| `flame.json` `model/mass` {Na, K, Li, Ca, Sr, Ba, Cu}: CIAAW's abridged atomic weights, equal to the digit to elements.json's | read from the elements' table (`flame.cpp`: `mass_ug_per_mol / 1e6`, which is the same double as the JSON's: both correctly rounded from the same decimal); the copy and its sources.json entry gone |
| `data/colour/munsell_real.csv`: no tool or test read it (`tools/colour_names.py` reads `munsell_all.csv`, which holds its rows) | taken out, with its sources.json path and its credits line; DATA_SOURCES says where it went. The entry left (`munsell_all.csv`, its key now) cites its work, Newhall, Nickerson and Judd 1943 (`newhall1943munsell`, read second-hand through RIT's data), where it was on the references' to-do list |
| The citation registry held the IUPAC 2021 atomic weights twice (`prohaska2022weights`, `prohaska2022atomic`) | one, `prohaska2022atomic`; the flame's line cites it |
| Water's angle of contact with glass in four homes (boiling.json 45, surface.json 36.1, walls.json dew 27, liquids.json none) | each entry names the other three and its own surface and condition: four surfaces, not a contradiction (Chem) |
| Air in four homes, each from its own source, 0.05 to 1.5 % apart (viscosity, thermal diffusivity, molar mass), and air's refractivity twice (Edlén, Ciddor) | each entry names the others and the difference as it stands: a fact, not a tolerance; no test holds them, since Stage 1293 ends the pairs (Chem withdrew a 2 % limit read from the 1.5 % seen) |

| The compendium's labels cite their works in `labels.json` `labels[].refs`, which nothing read; the credits took citations only from sources.json, so the two works (the Gold Book, the Red Book), named only in a comment of compendium.cpp, were credited nowhere (ledger Q-20) | `LabelRule::refs` read with each rule; `tools/references.py` counts the labels' refs as citations and refuses a rule with none; the credits list them (`data/CREDITS.md` gains both works); the comment's `[@id]`s gone (Year1's choice; Puzzle's view) |

Left, said: `species.json`'s molten lead, zinc and aluminium densities equal `liquids.json`'s fits at their melting
points, and the made liquid's molar volume is replaced by the fit (tables.cpp), but phases.cpp reads them first: their
removal waits for a run that proves no digest moves.
