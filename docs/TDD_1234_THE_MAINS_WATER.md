# TDD 1234: the water tap says what its main holds

The inbox on Stage 1164 (request 1170, 2026-12-24): the tap's card said its water "does not run out", but the main is a cell of 90 L,
counted as all matter is. The card says 90 L now, a quarter of an hour wide open, and the readout says how many litres are left, or
that the main is empty. The main is not refilled: a refill would be matter from nowhere (GAME_SPEC §1.9).

Test: `test_water_tap.cpp`: what the readout reads is 90 L at the start, and less by what has run out. No record moves: no bench has a tap.
