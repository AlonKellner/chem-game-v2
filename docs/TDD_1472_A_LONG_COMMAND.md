# Stage 1472: a command too long for Windows

Tooling only: no behaviour, record or limit moves; the renderer's key is the same.

## 1. What was seen

`platforms` on main's 55111d6dc (run 51852117882, 2026-12-25 21:41): both Windows jobs failed at their build, at
`renderer_key.hpp`, with nothing printed but `FAILED: [code=255]`. The run before it, on c037ecb74 (15:41), had passed.

## 2. Why

The renderer's key (Stage 86) is made from 79 files. Their names and their paths were two lists in the command itself.
Ninja runs a custom command on Windows through cmd.exe, which takes 8191 characters. Stage 1307's methyl orange brought two
spectra (`data/optics/methyl_orange_acid.csv`, `_base.csv`), four more words of about 220 characters together.
Counted from the file lists, the command was about 8240 before and 8470 after (the count's own error is about 100: the
first passed). On the Mac and Linux no such limit is near, so no gate saw it. 1307 did nothing wrong: any file added
would have done it.

## 3. The mend

- `native/CMakeLists.txt` writes both lists to `generated/renderer_files.cmake` as it configures (`file(GENERATE)`:
  written only when they change), and `renderer_key.cmake` reads them (`LISTS`). The key depends on that file too.
  The way by `NAMES` and `FILES` stays for the script's own test (`renderer_key_moves`).
- `tools/command_length.py` (ctest `custom_command_length`): every custom command in the build's `build.ninja` is held to
  4000 characters, on any machine, so the next one is seen at the branch's gate and not on Windows hours after its land.
  It finds the old command (12319 characters on this Mac). The next longest is 658.

## 4. Tests

- The key made by main's script and by this one from the same 79 files: the same header, byte for byte.
- `command_length.py`'s self-test: 4000 passes, 4001 fails and is named, a file with no custom command fails.
- `smoke` on this branch with `os: windows`, both jobs: the evidence that matters; its run is in the ask.

## 5. Left out

The exact length on the runner was not read: ninja's failure did not print the command.
