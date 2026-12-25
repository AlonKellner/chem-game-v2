# Stage 1418: saltpetre's grain join held to the user's 15 %

Stage 1294 reported, with no limit, how far its series join of surface step and transport (s t / (s + t)) stands from
the exact join of a surface order 1.32 on a 0.2 mm grain at 1 % supersaturation and 30 C: 11 % at rest, 6 % stirred
at 0.3 W/kg. A limit chosen after the numbers is the user's word (the inbox, q1428, option b). The user approved 15 %
(the inbox, 2026-12-25).

## What changes

- `test_saltpetre.cpp`, "saltpetre's growth on a grain of 0.2 mm ...": `|series / exact - 1| <= 0.15`, still and stirred
  (it read 0.11 and 0.06). No code, no data, no record moves.
- `docs/TDD_1294_SALTPETRE_GROWS.md`: its row and paragraph name the limit.
