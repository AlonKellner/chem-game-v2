# Stage 1893: what the review after landing found in Year1's stages (F25 to F30, F32, F34 to F38)

Found by Watch's review after landing, 2027-01-02. F31 and F33 are Stage 1882's.

| finding | what was wrong | now |
|---|---|---|
| F32 | a set-down was paid for by the sound code that played it, so one heard of a thing that never moved paid for itself and AU2 could not fire | it is paid in `sound_spent`, by the lab's record: a thing in the hand, or elsewhere, the frame before. Once, as its way down ends |
| F36 | the card under the strip said "2 of these belong here, 1 does not." and not of which rectangle; with both lost, only the first was ever said | each lost goal is a line, a rectangle's with the words of its goal before it ("cups of salt water: 2 of these belong here, 1 does not."); what to do is said once |
| F25 | the titles' cases wanted "potassium permanganate solution" of a sourced row, where every other row has "permanganate solution" | either is right, in every row |
| F26 | the cases' check read the benches, and its kept result did not know | labelled `data/puzzles` and `data/benches` |
| F27 | a row "what this bench holds" was never compared with the bench; two were out of date | compared; the two brought up to date |
| F28 | the score's counts by name have the held rows' in them: by subtraction they tell what the held rows missed | not in this stage (the Judge, requests 2426 and 2428): a row of its own in the ledger, to come back |
| F34 | four ends were taken before their benches changed | they say so (`"of"`); an end with an element its bench has not fails |
| F35 | two held ends had near copies among the open ones | all ends of one vessel are on one side: the two are open now. None goes the other way: an open row has been seen |
| F30 | the sweep of placings passed over any vessel that did not go into the beaker or onto the stand | on the stand all go; into the 2 L beaker all but those with an outlet or no foot, the bell jar and the 2 L beaker itself. One more or fewer fails |
| F37 | a comment said a taken mouth offers no way on, and nothing checked it | a case of its own: another funnel in the flask's mouth, no chip; that one off, the chip |
| F38 | puzzle 74's note stood under the next heading | moved, and it names 74 |
| F29 | "Where a crystal starts" said unseeded water stays clear until the ice is gone | mended before this by Stage 1847, whose words tell both |

**Owed from Stage 1846's sign-off, and not done: nothing was wrong.** `data/reactions.json` names saltpetre's solid by its id, "potassium_nitrate", and it was thought a
player reads that. They read "KNO3(s)": the screen and the log write an equation from its species' formulas. Stage 1294 chose the id, for a second salt of that formula
may be added beside it, and then the formula names neither. Written as the formula here at first, it failed `test_salt_family.cpp` at the gate; it is as it was.

**What a player sees:** the card's words. What is heard changes in one place. Paid for by the lab's record, AU2 fired on a beaker carried
three times in a row: taken up again within 0.25 s, before it was down, it still knocked, for the sound took the end of its way down for its landing. Now a thing
in the hand, or on its way down again, strikes nothing. One that comes to stand is heard as before.

**What AU2 still cannot tell:** a false knock within about 3 s of a real one. What a set-down lost and was not heard falls away by e each 0.5 s, and it is 500 times what
is heard of it, so until then it pays for the second too.

## Tests

`test_sound_energy.cpp`: a set-down heard of a beaker that never moved, and heard again once it stands, is told by AU2 (`Ui::sound_false_set_down`, a test's fault);
a beaker carried three times in a row, and one taken out of another, are heard once and pay once for each way down they end. `test_lost_named_1893.cpp`: the card's words as they are drawn.
`names_cases.py --self-test`: each new rule on rows that break it.

## Main's tests changed

- `test_sorted_1825.cpp`: the card's words as they are drawn now, with the goal's name before them and "does not." on the next line. Asks more.
- `test_sound.cpp`, the placings: asks more (F30).
- `test_play_notes_1824.cpp`: a comment gone, a case gained.
- `names_cases.json`: one sourced row's first name is now the one all the others have; the longer is still right.

## Passes on base

- passes on base: play notes: a funnel with iron on its paper is offered no way onto a flask whose mouth another funnel has, and is once that one is off (Stage 1893): a guard (F37): the game did this already, a comment said so, and nothing checked it
- passes on base: sound: no placing is louder than 16 sone at its loudest (ISO 532-1), nor reaches the limiter at the volume the game starts with: every vessel of the palette, empty and full of water, on the bench, in a beaker, on a burner's stand (Stage 1810): what was wrong was the sweep, which passed over vessels unsaid (F30); the vessels it counts now are no louder on main
