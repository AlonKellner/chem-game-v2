# TDD 1216: the Windows build compiles again

Since Stage 1166 (main, 2026-12-24 14:12) `native/game/src/palette.cpp` compared a JSON value with a `std::string_view` by `==`.
Windows' standard library finds that ambiguous, and the game did not compile there. Main's platforms run, every six hours, found it
at 15:42 (run 51617188219, smoke / windows-godot).

The JSON's string is now taken first and compared as a string. A palette's list whose entry is no string is refused by the same
exception as before. No behaviour and no record moves. Held by the same run: `smoke.yml` on Windows.
