# TDD Stage 1818: a tube's change is traced only where its tube is crossed

GAME_SPEC §12.3 (the Stage 248 clause); O12. Repairs `lab_tests.rekey.2`, red on main and named until 2027-01-05.

## The fault

A kept beam holds the rows of the screen its rays crossed in the bodies it looks through, as one range. A change of what lies in a
body traces the beam again only if the rows that changed meet that range. Through Le Chatelier's bath a ray crosses the water
from its surface to its floor: one range with the tube's own crossing took in every row, so a change in any tube traced again
every pixel that looks through the bath beside it. `rekey.2` allows 8 % of the readings at such a change; main was at 9.08 %.

## What changed

Two ranges in place of one: the rows crossed in wide vessels (4 cm across and more) and in narrow ones. Each is held against the
changes of its own kind. Which a vessel is comes from its own shape, so any width would hold; at 4 cm the lab's tubes are narrow
and what they stand in is wide. No limit and no test's figure moved.

| Where | What |
|---|---|
| `optics_pixel.glsl` | `Traced.span` a vec4; `span_row`, `span_group`, `span_side`, `span_union`, `span_apart`; a path's `zone` and `zone_b` |
| the record's vec 22, a corner's vec 3 | each range packed in one float (`span_pack`) |
| `optics_scene.cpp` | `side_of`, `packed_rows`: shape vec 8 (the rows that changed, and which range), vec 9 (those behind) |

## Two holes, found on the way

1. In a complex a chord can end at another member's wall (the bath's water at a tube's glass) or leave by an open mouth, where no
   surface is met. The crossing was counted only for the member whose surface was hit. `span_group` counts it for each member the
   chord lay in. Found by reading; no case failed by it.
2. What is no vessel, a print or a dew on a tube's glass, has no width of its own, and the number read for one means something else
   there. It was called wide, while the rays that cross it are kept under the narrow tube: its change was never held against them.
   O12 in "through Le Chatelier's tubes in their bath, played on" failed by it at frame 645, pixel (1268, 604), where main passes.
   Such a body is in both ranges now: that can only trace more.

## Tests

- New: "kept: Le Chatelier's tubes in their bath seen close, a tube's contents changing": beams whose rays cross the bath and a tube
  are the beams traced afresh. Self-test: the rows crossed in the tubes said none, O12 fires.
- "kept: while a bottle pours into a flask": its copy of a scene where every row changed writes the two packed ranges. What it asks
  is as it was.
- `kept.1`'s "corners shared and each pixel's own" fails on main and here with the same figures (32 of 1,564,800 samples apart,
  2,545 with other histories): not this stage's.

## Measured

On GitHub's Linux runner, `rekey: *` and `kept: *` by name (`run/stage-1818/419a6a023`): 28 of 29 cases pass, the other is `kept.1`.

| | main | this stage |
|---|---|---|
| `rekey.2`: beams traced again, of the readings at a tube's or the bath's change (8 % allowed) | 9.08 % | 5.33 % (12,331 of 231,174) |
| traced again for rows they do not pass | 0 | 0 |
| Le Chatelier's tubes played on: O12, of 82 checks | 82 | 82 |
| a bottle poured and a flask stirred: beams traced again | 32,003 | 32,054 |
| the flask's shoulder: rays followed with corners shared | 8,538,712 | 8,589,369 |

The last two are dearer by 0.2 % and 0.6 %.

### The budgets raised

The second range is carried wherever the first was, so the per-pixel source grew. Nothing was found to take away for it.

| `tools/shader_budget.json` | before | now |
|---|---|---|
| lines of code | 11,115 | 11,178 |
| functions | 505 | 517 |
| per-thread globals (`span_body`) | 77 | 78 |
| `corner_step` written out | 55,869 | 56,011 |
| `relay_step` written out | 71,840 | 71,978 |
| `step_pixel` written out | 422,815 | 423,457 |

`tools/pass_budget.json`, instructions: FINISH 7,990 to 8,164 (2.2 %, past its 2 % allowance); every other pass by less than 0.9 %, within its own.

### On the GPU

`make pass-times PLAY=data/plays/tubes.json SECONDS=2`, this Mac (M3 Pro), the governor off, each version its own whole build (main at
`55bd135a0`), three runs each turn about. `BASE=` cannot make this comparison: it puts main's shader alone into this stage's build, where
the host calls functions main's does not have. Milliseconds, the three runs' lowest to highest:

| mark | all passes, main | all passes, here | mean frame, main | mean frame, here |
|---|---|---|---|---|
| settled | 4.83 to 5.24 | 4.73 to 5.21 | 15.07 to 17.62 | 14.99 to 15.84 |
| close | 40.42 to 41.73 | 41.19 to 41.51 | 50.51 to 54.33 | 51.39 to 51.66 |
| whole | 5.63 to 6.42 | 6.21 to 6.35 | 22.46 to 24.50 | 22.73 to 22.99 |
| carried | 9.13 to 10.76 | 9.76 to 10.09 | 19.10 to 22.53 | 19.67 to 20.35 |
| set down | 4.48 to 6.37 | 4.20 to 4.56 | 18.48 to 20.53 | 18.03 to 18.26 |

Neither slower nor faster: at every mark the two ranges overlap. The fewer beams traced at a
change are not seen in the frame time: the close view's worst frame is 130.5 to 141.1 ms on main and 135.7 to 139.4 here, and its jobs are
some 2 % more here (124,739 to 124,939 a frame, main 122,238 to 122,254). Why more is not known.

### On main without the stage

The fault itself is shown by `rekey.2`, red on main. The new case fails there by its self-test alone (`fired > 100`): main keeps no range
of the tubes' own to corrupt. Its pictures are right on main too: it guards the second range, and is no proof of a wrong picture before it.

passes on base: kept: while a bottle pours into a flask and a flask is stirred, frame after frame, a beam kept through a change of what lies in a vessel is the beam traced afresh (O12), and the rays that pass the change by are not followed again (Stage 33): its picture is right on main and here; it was changed only to write a span's two packed ranges where its self-test says every row changed.

passes on base: listed: what the pixels the lean pass leaves cost, Le Chatelier's bath seen close, printed where LAB_LISTED_STUDY is set (Stage 221): a study that prints and judges nothing unless LAB_LISTED_STUDY is set; it was changed only to read the packed rows.
