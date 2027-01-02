# Stage 1983: a tip says the solid's name

**Why.** Found in the play by hand of puzzle 64a (Stage 1959): with the jar of blue crystals over the crucible the menu offered "tip in the copper_sulfate_pentahydrate", while the jar, its card and the goal all said "blue
crystals". The button drew the id a solid has in `data/species.json`.

**What changes.** `chip_words` asks `said_name`, which asks `cards::content_of`, the function behind a vessel's title and a name's card: one table, `data/names.json`. What is spoken is what is drawn. What a lesson, a script
or a key calls the button ("panel:tip:copper_sulfate_pentahydrate") stays. The widest chip may be 440 px (it was 300): "tip 1.25 g of the magnesium carbonate trihydrate" stands in it whole; before, a label over some 32
letters ran out of its button.

| Was | Is |
|---|---|
| tip in the copper_sulfate_pentahydrate | tip in the blue crystals |
| tip in the calcium_carbonate | tip in the chalk |
| tip in the iron_iii_hydroxide | tip in the rust |
| tip in the potassium_nitrate | tip in the saltpetre |
| tip in the magnesium_carbonate | tip in the magnesium carbonate trihydrate |

**Did a mystery puzzle give its powder away here?** (The Judge's question.) No. On a bench that keeps a secret, and on one read by instruments, the pair's own rule (`lab::actions`) offers "the solid" alone, wherever the screen
asks it; `chip_words` tested only for instruments, but both its branches then wrote the same words. Twenty benches keep a secret; the 32 vessels on them that hold a solid a hand can tip all say "tip in the solid". That
includes the chalk whose jar is labelled "chalk": less than its card says, never more.

## Tests

`test_tip_says_name_1983.cpp`: every solid that any puzzle or experiment sets out (40 kinds), each in a jar carried over a flask by the mouse at a person's pace: the button's words, with an amount typed too, no underscore in
them, and the words whole in it. Three of the forty, the hydroxides of calcium, copper and magnesium, say "the solid": as they stand they take up the air's carbon dioxide, so a trace of carbonate is in them, and a mix is
tipped as a mix (Stage 1511).

passes on base: tip says name: where a bench keeps a secret the chip says "the solid" and no name, of every vessel with a solid in it (Stage 1983): a guard; the secret was kept before, and nothing held it.

## Not covered

A hydroxide pure but for that trace is named on its card and "the solid" on its button.
