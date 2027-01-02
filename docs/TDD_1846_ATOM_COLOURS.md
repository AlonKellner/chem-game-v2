# TDD 1846: an equation's letters coloured by the molecule their atoms came from

Stage B of atomcolours (the user's note 42; the Judge's answer to request 2250, due 2027-01-07). Stage 1845 found which atom
is which; this one draws it.

| phase | what |
|---|---|
| the tints | `atoms::tint` gives an equation's laid-out runs their colours; the runs, their widths and their wrapping stay as they were |
| the turn | 3 s the left's colours, 1 s fade, 3 s the right's, 1 s fade (`second_at`); AT2 |
| the places | a sign's open panel, always; the log's row and a substance's page's row, while the pointer is on it |
| half a letter | a Text command's style 10 n + k: the host draws the k-th of n equal upright strips of the glyph |

**Decided by the answer**: a letter of two sources half and half; the cycle by itself in the open panel; in the lists only the row under the
pointer; nothing where anything is hidden; not the goals' green and red; the fade under SM1.

**Decided here.**
- A letter's strips are equal, whatever its shares: they say from which molecules, not how much.
- A count has its letter's colour where the letter has one source, else the line's own ink. In its own side's colouring the whole formula,
  its charge too, has the molecule's colour. Coefficients and phases are never coloured.
- Five colours on the left and three on the right: the tables' longest equations have five terms and three. The left's first two
  and the right's first two are the furthest apart (most equations have two a side).
- The design's reduced-motion clause has nothing to stand on: the game has no such setting. Left out.

**The colours** were chosen by search over OKLab, as an eye with all its cones and one without each sees them (Machado, Oliveira and
Fernandes 2009), and are held by a test.

**A canvas item has no clip for one command**, so a strip is the glyph's own picture drawn in part, placed by the text server's own
rule. Where the window is stretched by a fraction, its size is rounded to a whole pixel, so a split letter may be up to half a pixel
off its neighbours' size.

Tests: `test_atom_tints_1846.cpp`, six cases.
