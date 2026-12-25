# TDD 1455: GAME_SPEC §20's iodine and metals rows say what the model holds

Documentation of the model only: no behaviour, no limit and no record moves. Found by Critic (2026-12-25); the
findings ledger's Q-12.

Two declared simplifications (data/simplifications.json, written into GAME_SPEC §20 and shown on an experiment's trust
page) said the model lacked what it has had for many stages:

| Row | It said | Since | Now |
|---|---|---|---|
| `iodine_sublimes` (Stage 382) | "no liquid iodine and no iodine in water"; "crystals heated past 113.6 C stay crystals; crystals in water neither dissolve (0.33 g/L) nor give the water a colour" | Stage 572: `iodine_l` (melts at 113.6 C), `iodine_aq` (its absorption table, optics/media.json), their own rows `liquid_mist_without_nuclei`, `iodine_oil_one_temperature` | the clauses taken out; a pointer to the rows that hold them |
| `metals_precipitates_precipitate` (Stage 76) | "no complex (zincate and aluminate in a strong base, silver's and copper's with ammonia: step E's next stage)"; "zinc and aluminium hydroxides do not redissolve in excess base" | Stage 81: `zinc_tetrahydroxo`, `aluminium_tetrahydroxo`, `copper_ammine_1..4`, `silver_ammine`, `silver_diammine` | the clauses taken out; a pointer to the species |

Nothing new is claimed of the model: only what the data shows to stand is said. `tools/simplifications.py --write`
made §20 again; ctest `simplifications_drift` holds it.

## Confirmed by Critic's probes (a build of da959a7ec; review/critic/t10.py, t21.py, t22.py)

- Zinc: 0.01 mol ZnSO4 and 0.02 mol NaOH give 0.994 g Zn(OH)2 at pH 8.6; 0.06 mol more NaOH, all of it
  zinc_tetrahydroxo at pH 13.5.
- Aluminium: 0.01 mol AlCl3 and 0.03 mol NaOH give 0.780 g Al(OH)3 at pH 6.1; 0.04 mol more, all aluminium_tetrahydroxo
  at pH 13.3.
- Iodine: 2 g stirred in 1 kg of water at 25 C hold 0.337 g dissolved at 11 h, 0.345 g at 35 h (measured 0.33 to 0.34
  g/L), so the clause the row took out ("neither dissolve (0.33 g/L)") was false.
