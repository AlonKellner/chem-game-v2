# The data's licence

**The game's own data is under the Creative Commons Attribution 4.0 International licence (CC BY 4.0):**
<https://creativecommons.org/licenses/by/4.0/>, its legal text at
<https://creativecommons.org/licenses/by/4.0/legalcode>. You may share and adapt it, commercially too, if you credit
"Chem Game (chem-game-v2)", link to the licence and say what you changed.

"The game's own" is what is in this folder but the values taken from others: the benches, the tutorials, the designs,
the fits, the estimates, and the arrangement of the rest.

**A value taken from a source stays under that source's terms,** and some sources have terms narrower than CC BY 4.0
(`restricted`) or say nothing (`unsaid`): look before you reuse one. `sources.json` has an entry for every number here: where
it comes from (`measured`, `calibrated`, `estimated` or `design`) and the terms its source is used under (`licence`, one
of its `licences`). [CREDITS.md](CREDITS.md) lists every source by those terms. Keep the credit of a value you use.

**`optics/cie_1931_2deg.csv` and `optics/d65.csv` are apart:** they are the International Commission on Illumination's data,
under CC BY-SA 4.0 (<https://creativecommons.org/licenses/by-sa/4.0/>). They stay under it.

**Five sets of values are not under CC BY 4.0, and are not ours to give.** The copies they were read from have terms that forbid
passing them on, or allow it for no commercial use (`forbids` in `sources.json`). Each is to be replaced by an open source; do not
reuse them:

- `optics/permanganate.csv` (McBeath, Wilkinson and Graham 2020: CC BY-NC-ND 4.0);
- `optics/triiodide.csv` and `optics/iodine_aq.csv` (Pursell and Pursell 2016, supporting information: CC BY-NC 4.0);
- `flame.json`, `field/c2_ch` (Kojima, Ikeda and Nakajima 2005, as a thesis reprints it);
- `liquids.json`, water's `solvent` rows (Lienhard, *A Heat Transfer Textbook*, Table A.3);
- `walls.json`, `air` (the same, Table A.6).

**`smell/` is apart** (`smell/table.json`). Where that folder is present it is under CC BY-NC 4.0, not CC BY 4.0, with a licence file and
credits of its own ([LICENSE.md](smell/LICENSE.md), [CREDITS.md](smell/CREDITS.md)): its words come in part from Leffingwell & Associates' labels, which are CC BY-NC 4.0. A commercial
copy leaves it out.

The code is under the MIT licence (`LICENSE` at the repository's root). This says what the sources' own pages say, as
`docs/DATA_SOURCES.md` ("The terms of the sources") records them; it is no legal advice.
