# TDD 966: the black card in the alkaline earths' supplies

Stage 945's black card (a card stood behind test tubes so a faint precipitate shows) is offered in the free lab and author
mode only: an experiment's cabinet holds its own bench's supplies. The inbox (request 628, on the user's behalf) said yes to
offering it in `alkaline_earths`, the experiment it was asked for (calcium's faint hydroxide, strontium's near-clear sulfate).

| Phase | What | State |
|---|---|---|
| 1 | `data/benches/alkaline_earths.json`: a supply `{"id": "black_card", "kind": "black_card"}`; the hydroxide card: "A faint cloud shows best against black: take the black card from the supplies, stand the tube on it and look again." | done |
| 2 | Tests: `test_first_year_alkaline_earths.cpp` (3 cases) pass; the strict pupil needs no card (the report's answers stand on the tubes) | done |
| 3 | Records: `bench/verify/alkaline_earths.jsonl` made again on the runners (run 51329975678); its time (data/times.json: 66.5 s on the screen and 133.5 s reading, now 71.5 s and 144.5 s, about 4 minutes: the longer card) | done |
| 4 | SM1: the walk (run 51331363836) finds 4 rows, all Stage 828's precipitates appearing at once (sodium carbonate and hydroxide steps: add_sr_co3, add_sr_oh, ca_co3, mg_co3), none of the card; Chem's Stage 837 makes them smooth (q442); none recorded | Chem's |
| 5 | Sign-off | |
