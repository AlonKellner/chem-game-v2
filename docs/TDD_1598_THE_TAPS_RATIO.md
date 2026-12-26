# Stage 1598: the tap's ARM pace ratio, and one missing is told

Watch, 2026-12-26 (Mishap's finding; the inbox asked for it). Tooling: no game code, no pace record, no limit moves.

A branch's pace is counted in its gate on an ARM runner (Stage 1118), each count over that experiment's ratio of ARM's to the Mac's
(`tools/ci/pace_arm.json`). Stage 1412 landed the tap as a short experiment on 12-25; a ratio needs counts of main on both machines, so
it had none. The gate held 86 of 87, and every behaviour stage's ask had to count the tap on the Mac, where nothing of ours may be
heavy while a person plays.

**The table made again**: `pace_arm.py ratios --write` (Stage 1317's rule, the median of five tips), on e7c4e286b, 54797ec82, 60eff822f,
9315c741e, 8bd176c49. The tap: 0.9141, 0.9119, 0.9228, 0.9256; on six tips each is within 0.5 % of those. How far ARM's count over its
ratio is from the Mac's own:

| tips | table | figures | median | 95 in 100 within | most |
|---|---|---|---|---|---|
| the five | before | 1720 | 0.58 % | 1.56 % | 6.4 % |
| the five | this one | 1740 | 0.09 % | 0.64 % | 7.0 % |
| dfd4560f8, not used for it (one tip alone was left) | before | 344 | 0.65 % | 1.93 % | 6.0 % |
| the same | this one | 348 | 0.19 % | 1.11 % | 6.6 % |

The ratios there were moved by -2.4 to +0.7 %. Most fell, which holds ARM's count closer; all bring it nearer what the Mac says.

**One missing is told**: `make errors` has a kind `no_ratio`, a row for main's short experiments with no ratio of every count, so it is
seen within minutes of the land that brings one and mended once three tips have counted it. Its self-test fires on the tap's own case.
Until then the gap stays: a new experiment's stage, and those just after it, still count it on the Mac.
