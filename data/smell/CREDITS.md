# Where the table of smells comes from

Each compound's words (at most six for a row made by the rule) are composed by this project: the words said most by all
the sources together, each source by how well the others bear it out. No source's own list, text or dataset is here. A
row says which sources its words are from (`of`; none said: PubChem's alone).

**GoodScents and Dravnieks state no terms, so the licence of this folder covers only what can be licensed.**

**Words**

- **Leffingwell & Associates' odour labels** (`gs_lf`): CC BY-NC 4.0. Read through "The Leffingwell Odor Dataset",
  <https://zenodo.org/record/4085098>, in the OpenPOM project's set, which
  merges it with the next.
- **The Good Scents Company's odour descriptions** (`gs_lf`), <http://www.thegoodscentscompany.com>, as that merged set
  holds them. They are read from a copy that says
  they **state no terms** for reuse. In the merged set a label cannot be told to one of the two.
- **PubChem's odour annotations from the Hazardous Substances Data Bank** (`pubchem`): the U.S. National Library of
  Medicine, <https://pubchem.ncbi.nlm.nih.gov>. A work of the United States government, quoting handbooks.
- **A. Dravnieks, *Atlas of Odor Character Profiles*** (`dravnieks`), ASTM DS 61, 1985, as academics digitised it (read
  through the Pyrfume project's copy). That copy **states no terms** for reuse.
- **A. Keller and L. B. Vosshall** (`keller`), "Olfactory perception of chemically diverse molecules", *BMC
  Neuroscience* 17:55, 2016. The data are in the public domain (CC0).
- **L. Friedman and J. G. Miller**, "Odor incongruity and chirality", *Science* 172:1044, 1971, and Leffingwell &
  Associates' pages on chirality, for the two carvones and the two limonenes: cited, not quoted.

The words of the rows settled by hand (`by`: `hand`) are the author's, from the sources each names in
`tools/smell/lab_smells.json`.

**Odour thresholds** (single measured values)

- M. H. Abraham and others, "An algorithm for 353 odor detection thresholds in humans", *Chemical Senses* 37:207, 2012
  (`abraham_2012`).
- Y. Nagata, "Measurement of odor threshold by triangle odor bag method", Ministry of the Environment, Japan, 2003
  (`nagata_2003`).
- The OECD's screening information data set of 1996, for benzaldehyde alone, as the German committee on indoor guide
  values gives it, *Bundesgesundheitsblatt* 53:636, 2010 (`oecd_1996`).
- The Hazardous Substances Data Bank's statements, moved to Abraham's scale (`hsdb`).
- Where none was found, an estimate from the structure by this project's own fit (`structure`): marked as one.

**Pleasantness**: Keller and Vosshall's raters (`keller_2016`), the author's (`author`), or an estimate from the words
(`words`).

**The looks** are this project's: numbers found by gradient against an open encoder (LAION's CLIP) and scored by
another (Google's SigLIP 2). Neither is here.
