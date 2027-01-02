# TDD 1845: which atom came from which molecule

Stage A of atomcolours (the user's note 42; the Judge's answer to request 2250, due 2027-01-07). The coloured letters
themselves are stage B; nothing on the screen changes here.

**The rule** (`lab/atom_sources.hpp`; GAME_SPEC §13.24 "Atoms and where they came from"), no table by hand:

1. Groups that stay whole pass first, shared among the terms that have them.
2. A molecule keeps its own atoms: the pair across the arrow that shares the most, then the next, only through an element other
   than hydrogen and oxygen. A pair that passed a group counts as sharing it.
3. What is left goes by element, in proportion.

**Over `data/reactions.json`'s 207 equations** (`native/tests/data/atom_sources.txt`, every line read):

| | equations |
|---|---|
| one in, one out: nothing to tell | 19 |
| every letter of one source | 132 |
| a letter of two sources or more | 56 |
| not read | 0 |

The prototype's three unread ones are read: a term named by its species' id (potassium nitrate), and the charges of Al(OH)4-1 and
Cu(OH)4-2. Its 45 letters of two sources are not these 56: it let a dye's hydrogens, EDTA's and a phosphate's mix with
the one that moves, which step 2 ends; and it counted no group shared by two terms (the ammonias of Cu(NH3)2+2).

Found by reading the table: a phosphate's own hydrogen was given a third from the hydroxide, since its PO4 had already passed and
nothing else tied the two. Step 2's last sentence is the mend; the phosphate is a case of its own.

**What it does not know.** It reads formulas, not structures or mechanisms. A burning alcohol's oxygen stays with its carbon,
so a share of the carbon dioxide's oxygen is the alcohol's and all the water's is the air's: what the bond would do,
not a measurement. Hydrogens that trade places in water all the time are told as if each stayed.

**Nothing is told** of one term on each side, of an equation whose atoms do not balance (one in shares, a small term left out),
and of one whose products are hidden ("-> ?").

AT1 (§18): every atom is told once, the same from both sides; held for all 207, with its self-test.
