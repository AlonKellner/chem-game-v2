# Stage 1726: per cents by the meter, no review bought for a record, the audit's request whole

Tools only; no game code. Owner: Watch, by the Judge's orders of 2026-12-29 (request 1921 and its messages). It builds audit 2026-12-29,
decision 4, and the ranking of its decision 1.

## 1. What 1 % of the week costs (`tools/meter.py`)

One number, $54 at list price for 1 %, stood in the audit's scorecard and the planner. The audit of 12-29 found that a per cent bought 22 %
fewer list dollars since the work moved to Sonnet with reviews, and could not say why. Fitted to the monitor's 103 whole-per-cent readings of
12-23 to 12-29 and every answer kept in the sessions' records (sessions, their agents, reviews, audits, compactions):

| family | list dollars in 1 % | 95 % interval |
|---|---|---|
| Opus | 60 | 59 to 62 |
| Sonnet (Haiku with it) | 38 | 34 to 44 |
| Fable | 24 | 21 to 27 |

- One price for all misses the readings by 1.8 % (rms); the three by 0.30 %, what rounding to whole per cents alone gives (0.29 %).
- Hours left out, 12 at a time, are missed by 0.47 % rms. The intervals are a jackknife over the same ten blocks.
- **Not settled: the weight of each kind of token.** If cache reads weigh a quarter of their list price, the fit is as good and Sonnet's dollar weighs
  1.1 of Opus's, not 1.6. So the sum holds for the mix of work it was fitted on, and says nothing certain of Sonnet against Opus a landing.
  The tool says so wherever it prints the weights.

`PRICES` stay list prices: they give back the runs' costs. The scorecard's per cents are now each model's dollars by its own weight, a stage's reviews
by the reviewer's. The daily audit fits the weights anew once a week and keeps the fit only where it has 60 readings, 6 blocks, misses hours
left out by at most 1 %, and no interval's ends are more than 3 times apart; else the ones before stay, and it says why. `meter.py --rate` gives the last
24 h's use an hour by the meter's readings and by the weights, side by side.

The auditor's prompt is `audit_v4.md`: `audit_v3.md` but for the sentence on what a week's use is in dollars.

## 2. The passes' record (`tools/ask_gate.py`, `tools/review_gate.py`)

Stage 1710 grew ten passes a little and left `tools/pass_budget.json` as it was, within the 2 % allowed; 1709 and 1713 then wrote its growth
as their own, and were blocked in a paid review for it.

- `budget_owed`: a branch that changes what the passes are made of must hold the record to the instruction (`pass_compile.py --recorded`, 7 s). Where the
  tools here are not the record's, nothing is said.
- `make review` asks both this and Stage 1695's `budget_alone` before it spends anything; `make ask` asks both too (INCOMPLETE= goes past).
- This stage writes the record as main's shader stands, so the next shader stage finds no other's growth in it.

## 3. The audit's request

12-29's request had 33,000 characters and reached the Judge cut off before its second decision. The whole is now kept at `reviews/audit_DAY.md`, and the
request has the summary, every decision (its verdict, gain, whether it is the user's, the start of how, its line in the file) and the line where each
part begins: 5,000 characters at most. 12-29's, made again: 4,864.

## 4. The planner (`inbox/sessions_plan.py`, the Judge's file, no part of the repository)

Changed there by hand, the file before kept beside it: it ranks the sessions by per cent of the week a non-fix landing, reviews with it; a session with
few landings is drawn toward the fleet's figure by two landings' weight, so that one cheap landing or none does not decide; and the hours to 100 %
are given twice, by its own fit and by the meter's last 24 h.

## Tests

`meter_self_test`: weights put in by hand are found again within 10 % and inside their intervals from nine days of made-up hours, a reset among them;
a family that did no work leaves no fit to keep; an answer copied counts once. `ask_gate_self_test`, `review_gate_self_test`: each refusal, and that nothing is
spent. `pass_compile`'s self-test: the record to the instruction. `review_audit_self_test`: every decision's line is where the request says; nine long decisions
fit; a Sonnet stage reviewed by Opus takes each one's weight.
