# TDD 1917: the names in Supplies

The tiles showed ids, and cut: `methyl_red`, `silver_nitrate`, `barium_chlori.`, `phenolphthale.`.

`lab::tile_names` (`lab/names.hpp`) says what each tile is called:

1. a supply with a label: the label's first words (to a comma, a colon or a bracket that stands apart), by their everyday name where
   `data/names.json` has them as a substance's scientific name. The label is told anyway, so nothing kept secret is said;
2. a vessel with no label: what it holds, by `made_label`, unless the bench reads by instruments or keeps its contents;
3. anything else: its id in words, a volume as "250 mL", a lamp by its gas's name, an electrode by its metal.

Two supplies that would say the same each add the strength their label tells. The lab's bench has four such names: hydrochloric acid, caustic
soda, ammonia solution, table salt (one of the two dry, so only the dissolved one adds it) and none else.

"water" is the scientific name of ice and steam too, so a name that several substances share stays as it is written.

A name is measured by the face's own advances (TX1) and wrapped, a number kept beside its unit; 13 px, down
to 11 where two lines do not hold it, then three lines ("potassium hydrogen phthalate"), and smaller only for what fits no other way. The
signal parts and the glass tubing, named under their boxes until now (in the gap to the next row), are named in them alike. A stock's
count, drawn across the name, is at the tile's top. The pictures are as they were: their cache is keyed by what is in them, not by their
size on the tile.

Test: `test_supply_names_1917.cpp`: every tile of the lab's bench and of the author's cabinet (every kind, every species' jar), each row
come to by the wheel: no underscore, nothing cut, no line outside its tile or off its middle, no more than two lines (three for a name over 24 characters), no number parted from its unit, and on the lab's bench no
two the same; and that what may not be told is not.
