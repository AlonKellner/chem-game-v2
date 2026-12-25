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
