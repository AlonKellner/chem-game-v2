# TDD 1201: the player by name can hold a button down (Stage 1201)

The first two puzzles are mostly held pours, and are to be played by name and by hand (the inbox, 2026-12-24). The player by hand
presses, waits and lets go. The player by name had only `click`, which lets go after four frames, so a pour by hand (the button kept
down over the other vessel) was out of its reach, whatever a puzzle taught.

`hold NAME SECONDS` (up to 60) presses the left button there and keeps it down so long. The commands told as a play opens say
what the line does and not what it is for: that a held button pours is the game's to teach.

Test: `test_text_player.cpp`: a second's hold pours, three pour more, a click less; a hold with no time, or too long, costs nothing.
