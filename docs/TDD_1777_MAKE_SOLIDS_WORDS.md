# Stage 1777: make_solids says the solid stays in the flask

Playtest's two players of two stopped on make_solids (`play/kept/1230/d30p50`, `play/kept/1231/d31solids`): the pair mixed in a flask, the flask poured into a funnel, and no solid on the paper. The solid stays in the flask; the third hint said only "filter each into its own funnel".

## Change
`data/puzzles.json` (puzzle 55a): the last hint says to pour each pair together (in its cup or in a flask), tip it through a funnel, and tip the solid left behind in that cup or flask into the funnel after the liquid; the explanation says the same (the review's major: the cup, not only a flask, is where a player mixed, as hint 1 says). The wording is that of `filter_hot` and `wrong_kept` ("tip the sand left in the cup onto the paper"). No bench, goal or kernel changes; no digest moves.

## Tests
`test_make_solids_words.cpp`: the last hint names "solid left behind" and "into the funnel after the liquid"; the explanation says it.

## Fail-first
fails on base: puzzle texts: make_solids says to tip the solid left in the flask into the funnel after the liquid (Stage 1777): main's hint says only to filter each into a funnel.

## Not covered
Playtest's second finding, two different panels when a beaker is dropped on a flask, is not met here; it is for its own stage once its recording (`d31solids` line 5992 on) is read.
