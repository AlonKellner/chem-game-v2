# Stage 894: glass that cracks is heard

T-SOUND-1, R-SOUND-1; GAME_SPEC §13.22, after Stage 714 (GAME_SPEC §6 "Glass that cracks"). The inbox, question 448:
"Glass cracking (714) after it lands."

## What it does

As the lab says a vessel cracked (its event), the screen's sound:

- **strikes its wall where it cracked**: its modes (Stage 832's table) between its foot's swing and its brim's, by how
  far up its wall the crack is; its blow a burst's (Stage 745, `burst_pa_s`, a whole wall let go) as the root of its
  crack's share of its wall's round there (a crack's energy as its length, 2 cm, `shock::crack().length`): a 250 mL
  beaker's 0.30 of a burst's, a 1000 mL beaker's 0.25;
- **clicks**: the crack's own noise, `crack_click_pa` 0.05 Pa dying in `crack_click_s` 0.5 ms;
- **ticks as its crack grows**: `crack_ticks` 4 over its growth's 0.3 s, each a click and a blow `crack_tick` 0.3 of
  its own. They go by the screen's clock, not the lab's: the lab runs ahead of the screen (its crack is grown whole by
  the first frame the screen draws after a pour), so ticks by its growth would all fall in one frame.

Glass that holds is not heard at all (the same pour into a beaker at 50 C: silence; an all-at-once pour has no stream).

## Heard

`~/Library/Caches/chem-game-v2/evidence/sound/glass/crack.wav` (`make_crack.py`, through `chem_tool sound`): 0.5 s a 250
mL beaker cracked 1 cm up as cold water is poured into it (wet: its ring short), 3 s a 250 mL beaker cracked across
its dry floor (its floor's drum), 5.5 s a 1000 mL beaker cracked 2 cm up, dry. Through the Ui (`test_sound.cpp`): the
crack -35.8 dBFS on its frame, its four ticks about -46 dBFS each, 75 ms apart.

## Calibration

By ear, against nothing recorded: no recording of glass cracking by heat was found on Freesound (one web search of its
site, 2026-12-23: breaks and impacts only, such as o_ciz's "Glass shards_1(crack)", freesound.org 475443, and an
ice-ball's "thermal-shock" gurgle, 860568; none analysed). The blow's share is physics (energy as length); the click's level and
the ticks' count and share are chosen. They are data (`sound.json` "strike" "crack").

## Left over

- A crack grown in the picture across the screen's 0.3 s (Stage 714's picture draws it grown whole: told to Mishap).

## Phases

| Phase | State |
| --- | --- |
| The crack's blow, where it cracked | done |
| The click and the ticks on the screen's clock | done |
| Sample | done |
| Sign-off | open |
