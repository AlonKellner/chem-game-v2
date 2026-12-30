# Stage 1722 (B), round 2: the goal list with #n labels (C), Storage on the bottom edge (D): design only, nothing built

- `goals_table.py` -> `goals_table.md`: all 124 goals of the puzzles: today's name | the LABEL (<= 40 chars, Judge's rules, request 1914) | the full terms (the hover card).
  Secret benches (`limits.secret`, 32 goals) keep today's words, starred: an amount or a substance would give the idea away. `--check` holds
  each term's number to the sentence and each label's amount to its term (not under it, not more than 5 % over it).
- `make_png.py` -> `png/*.png` (full size), over a REAL screenshot of the game (`shots/base_1709.png`: the new HUD, no old top bar).
  It measures the list against the fixed things and prints the numbers (`measure.txt` in this folder's last run).

| picture | shows |
|---|---|
| `1_every_kind_of_target` | carry_safely: the list, a vessel label, a place on the grid (marks B, C), a gear icon, a health bar, the Storage tab, a row with no target |
| `2_ten_goals_1920x1080`, `_1280x720` | ten goals: one panel 326 x 244 px, 24 px rows (the game draws 1920 x 1080 and the host scales it) |
| `3a_storage_shut`, `3b_storage_open` | a tab on the bottom edge; a drawer rising over the bench, the right 360 px free |
| `4_hover_terms_card` | hover on a row: its label and vessel edge in orange, the full terms and the current amounts in a card |
| `5a/5b_double_click_*` | before / after: the view eased to the target, label focused; a single click only selects |
| `6_all_four_at_once` | the list (ten goals) with the pour bars' stack, the bar card, S3's vessel card and the compound preview (the last two ASSUMED sizes) |
