# Stage 1654: the texts tell the player to let the dish cool (Watch, 2026-12-27)

**Why:** since Stage 890 a dish boiled truly dry stands near 130 C and 2 mL of cold water from the next cup breaks it. The walks of
`test_puzzles_1334.cpp` and `test_puzzles_1528.cpp` were changed to wait until the dish is under 60 C; the puzzles' texts were not:
27's last hint ("one cup at a time, and boil it dry"), its explanation, 41's hint and explanation, and 40's first hint. Whether a hot
dish should crack so readily is the kernel's (Stage 714's strain), not this stage's.

**What:** 27's (`hold_salt`) last hint and explanation say to let the dish cool before the next cup, and why (a dish boiled dry is far over 100 C, and cold water on it breaks it); 41's (`four_clear_cups`) last hint and explanation say to let it cool between cups; 40's (`salt_from_two`) first hint says to cool it after the acid, and its third hint and explanation to cool it before all of both go in. The other puzzles that say
"dry" use one boil (28, 57, 64, 71) or no dish (27a's tubes). `test_puzzle_dish_texts.cpp` holds the three.

**Not done, told:** a test that follows the text at a person's pace with no wait the text does not mention (Watch's suggestion) needs
the walks to be rewritten as person-paced plays of the hints: the walks of 1334 and 1528 are commands, and the wait they hold is now
named by the text; that stays an owed line (agents-play track).

**Records:** none.
