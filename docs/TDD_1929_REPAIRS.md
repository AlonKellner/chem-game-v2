# Stage 1929: repairs of what the review after landing found (F75 to F78, F81, F82)

Each was played on main's bench first, by command.

| finding | what was wrong | now |
|---|---|---|
| F75 "Blue, yellow, blue" | "yellow" asked only for no blue: the blue cup emptied into the soda and poured back met all three goals with no acid used | yellow also asks for 4.5 µmol of the dye's yellow form in the cup |
| F76 "Two piles, one acid" | the card said "spoilt" with pile 1 wet; its damp chalk tipped over won with 1.10 g and no salt | no card |
| F77 "Fill the balloon, keep it full" | the card came with the chalk gone, and hot air won: the dry flask at 179 °C gives 124 mL, and taken off hot the balloon keeps it | no card; the balloon must hold 20 mg of carbon dioxide too |
| F78 "A little tells all" | a hint and the explanation said a cup boiled away "no longer counts"; since Stage 1837 it counts as wrong | they say so |
| F81 "The top layer first", "No room for water" | the card came at the goal's own limit for a whole cup (1 and 0.5 mmol of chloride), where part of the water could still be poured off and won | at 1.4 and 0.7 mmol |
| F82 `test_atom_sources_1845.cpp` | it said a person had read the table | its author, a model, had |

F79 and F80 were mended by Stage 1847.

**The balloon's 20 mg.** Air alone brings 0.1 mg. A fizz that only just fills 100 mL (0.45 g of chalk) puts 46 mg in the balloon, the whole chalk 178 mg. The goal's label says
"100 mL of gas, not only air". A balloon taken off the hot flask stays full because the gas in it is at the room's temperature already, so the hint "Hot air shrinks again"
was half the truth: it now tells that way too. The chalk in before the balloon is still a way to win: the liquid poured off and the flask heated, 80 mg and 125 mL.

**Not changed:** the spoils of the other eight puzzles of Stage 1840; they were not played again for this stage.

## Tests

`test_repairs_1929.cpp`: each way above, played to its end. `test_mistakehints_1840.cpp`: the two cards' lines are out; the cases on Storage, on a saved bench and on a goal
that names its own thing used "Two piles, one acid", and use "What a balloon weighs" and "Acid for the chalk" now, asking the same.

passes on base: atom sources: every reaction of the tables is read, its atoms each told once, as its table says (Stage 1845): its name alone changed (F82: no person had read the table); it checks what it did.

passes on base: mistake hints: the mistake each puzzle's own explanation tells first, or the one that loses it, played on its bench, is said (Stage 1840): two lines taken out, of the two cards this stage takes back; main still has those cards, and the lines that stay hold on both.

passes on base: mistake hints: what is put in Storage is not lost, what is thrown away is; and a saved bench keeps its mistakes as they were declared (Stage 1840): it asks the same on another puzzle's bench, which main has too.

passes on base: mistake hints: only a spoil's term names its own thing, and that thing is on the bench (Stage 1840): the same, on another puzzle's bench.
