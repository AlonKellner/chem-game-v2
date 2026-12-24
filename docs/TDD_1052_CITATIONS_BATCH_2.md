# Stage 1052: citations, batch 2 (glassware and reactions)

Stage 1040's registry, its second migration batch (the inbox's request 876).

## Count

- Of the 92 entries in `glassware.json` and `reactions.json`, 90 are migrated: 57 cite works by id, 33 name no work.
- The registry grows from 156 works to 230 (74 new; NIST-JANAF and ISO 3585 are reused).
- `data/references_todo.json` goes from 655 to 565 entries.

## How

As in batch 1 (docs/TDD_1046_CITATIONS_BATCH_1.md). This time the subagent ran the Crossref lookups and the check
itself. I read its doubtful matches against the repository's own text:
- Thompson and Ting 2004 (J. Chem. Educ. 81, 1341) is a water-jacketed cuvette paper. Bae et al. tabulate it, and the
  journal, volume and page agree.
- Wu et al. 2022 (Corros. Sci. 195) is on Mg-Er alloys, with pure magnesium as their baseline.
- Nicol and Akilan 2018 (Hydrometallurgy 178, 7) is on chrysocolla. Its Table 4 is what the entry reads.

All three were kept.

What Crossref says against the repository's text:
- R. Soc. Open Sci. 9, 220494 (2022) is by Yu et al., while the entries call it "Bae et al. 2022". The registry uses
  Crossref's authors (`yu2022crystalviolet`). The free text belongs to its stages and is told to their owners.
- Four works carry Crossref's year, one off the text's: Trittschack 2013, Aguilar-Pozo 2025, Cheng 2018 and Dai 2011.

## Held back

Two entries stay on the todo list for a later batch:
- magnesium's nitridation, which cites "Yuan et al. 2013";
- the pentahydrate's secondary nucleation, which cites "Tanimoto et al. 1962".

The repository names neither work fully, and Crossref has no clear match for them. The subagent had passed them with a
placeholder publisher, "[not named in the repository]". That would make the findable rule a form to fill in, not a fact,
so both were taken out.

## The tool

`references.py cite` also takes an entry whose `data` array has one pattern per line (9 entries are written so). The
self-test checks it.

No number in data/ changes, no behaviour of the lab, no record moves.
