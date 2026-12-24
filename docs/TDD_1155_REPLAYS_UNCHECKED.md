# TDD 1155: a walk's replays unchecked

The inbox (q1075, 2026-12-24, option A): profile one long walk frame by frame, to see whether drawing or steps
dominate, then cut the bigger share.

## Where extraction's walk goes

`chem_tool smooth extraction` (the SM1 walk, the longest on the runners: 26.1 min) under the system's sampler, 120 s
from 30 s in: 67 % in `SmoothWalk::refine`, following a change down by playing its frame again in halves. Of all the
samples, 44 % were steps played again there (`SmoothScreen::place` -> `piece` -> a click that pours -> `cmd_pour`'s
steps), 44 % the pictures read (`SmoothPicture::read`, the optics' frames on their threads). A screen is played again
from a `Base`, made only where no hand is at work, so each half asked replays the pour from before it.

A quarter of each replayed step was its checks (`check_all` 7.8 % of the samples, the wall profiles' WP1 and WP3
2.5 %): a lab copied for a `Base` checks (a copy does), so the first command after the screen is put back, the pour,
ran every step checked. Each of those steps was checked as the playing screen first played it, and a lab's state is
the same checked or not (GAME_SPEC §18 D1; `chem_tool bench`'s digests).

## The change

- `Lab::set_unchecked(bool)`: no check, whatever `set_checking` asks. Not state: a copy, a save and a lab loaded from
  one check again; a refused command's rollback (it takes up a copy) and a pair's shadow keep it.
- `SmoothScreen::place` gives the screen it plays again its lab unchecked.

The walk still says where a screen played again stands at another time than the first ("played again, ..."): that is
the screen's own reading, not a check.

## Measured (this Mac, the build before and after side by side)

| | before | after |
|---|---|---|
| extraction's walk | 2,179 s | 1,906 s (-12.5 %) |
| `check_all`, of the samples | 7.8 % | 0.1 % |
| the steps played again, of the samples | 43.5 % | 35.8 % |

The two walks' results the same, field for field, but their seconds.

## Tests

`test_checked.cpp`: a lab unchecked checks nothing whatever `set_checking` asks (its "check" cost 0), steps to the same
digest and save as one checked, and a copy of it checks again. The checked and smooth tests pass on Linux (42 cases).

## Left

The pictures read (44 %) are the optics' own frames, the screen's lane. The pour played again from before it each time
(no `Base` while a hand works) could be kept from once a half: a screen kept where it stood, a larger change to the
walk, asked of Screen first.
