# Stage 1046: citations, batch 1 (liquids, solutions, walls, instruments)

Stage 1040's registry, its first migration batch, as the inbox's design says (request 876).

## Count

- Batch 1 migrates the 108 entries of `liquids.json`, `solutions.json`, `walls.json` and `instruments.json`. 89 cite
  their works by id; 19 name no work and say so (`"refs": []`).
- The registry grows from 2 works to 155.
- `data/references_todo.json` goes from 763 to 655 entries.

## How

1. A sonnet subagent proposed one CSL-JSON item per work from each entry's free text and its DATA_SOURCES.md section. It
   was told never to invent a DOI; it gave the line it read each work from.
2. Every journal article, report, book and thesis without a DOI was looked up on Crossref's public API (a generic
   User-Agent, no personal details). A match was taken only when the first author, the year (within one) and the volume
   or first page agreed. For the works that had only the subagent's descriptive title, a second pass matched on author,
   year and title words, and each match was read by eye.

   75 works now carry a Crossref-checked DOI (`custom.checked`), with Crossref's title, journal, volume and pages.

   What Crossref corrected:
   - Okamoto and Lienhard 2019 is in *Desalination* 470, not in *J. Membr. Sci.*;
   - Krumgalz et al. 1996 is p. 663, not its erratum;
   - Katchalsky 1968, Harper 1913 and Sotiriadou 2024: their years, and their ids with them;
   - Marcus 2012 is a book (*Ions in Water and Biophysical Implications*).

   Ingham 1928's candidate was another paper, so it stays without a DOI, read second-hand through Linke.
3. Each work's access says how it was held:
   - open copy 25;
   - second-hand 56, each naming the work it was read through (Linke, NSRDS-NBS 36, ...);
   - a maker's sheet 15;
   - a database 10;
   - library 5;
   - an archive.org mirror 1;
   - unstated 43, where the entry never said how it was read. The subagent had written "library" for these, which
     claimed more than the text does.

## The rule, made exact

Stage 1040 asked every work other than a book, standard, thesis or chapter for a DOI or URL. Older articles have none,
and the repository gives no URL for the makers' pages. The rule now asks that each work be findable, by one of:
- a DOI or URL;
- a journal's name with its volume or pages;
- for a printed or online work other than an article, a publisher, authority or number;
- for a work held second-hand, the work it was read through (its access, "second-hand: via ...").

An article with none of these still fails. Two further changes:
- An id's year must be the work's year, so an id cannot drift from its record.
- `unstated` joins the access values.

The self-test fires on each.

## Left for later batches

- 24 works keep a descriptive title in brackets: they are cited only second-hand, or by a maker's page the repository
  names without a link.
- Undated makers' pages and tools carry the year they were read, with their `accessed` date.
- Two entries borrow a value without naming its work, so they stay `[]`:
  - soda-lime glass's Poisson ratio and heat capacity, borrowed from borosilicate's;
  - Visking's formation factor, which uses a sucrose diffusion value.

No number in data/ changes, no behaviour of the lab, no record moves.
