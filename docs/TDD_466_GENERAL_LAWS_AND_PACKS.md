# TDD 466: the general laws and the packs written down (Stage 466)

T-PACK-0 of three new tracks: T-GEN, the general laws (`docs/roadmap/GENERAL_LAWS.md`); T-PACK, the engine and its
packs (`docs/roadmap/PACKS.md`); and T-FND, the foundations both stand on (`PACKS.md` §9). The user asked for them on
2026-12-14 and approved the plan the same day. This stage writes the tracks into the roadmap set. It is docs only: no
code, data, digest, record or session moves.

## 1. The ask and the decisions

The user asked for "a realistic sandbox with open extensibility":
- **general mechanisms**, so any combination of materials is simulated reasonably by general rules of chemistry where
  no data exists, with fitted data and sources still the source of truth;
- **a modding attitude:** a core engine of laws that do not change, and everything else (materials, reactions and
  their data, effects, interactions, vessels, instruments) data and code "treated as if they are community added
  features".

Their decisions, in the order they were made (their words are in `PACKS.md` §1):

| # | Decision |
|---|---|
| 1 | Code a player downloads runs as sandboxed wasm. The community may also send pull requests that are bundled as native code; an automation accepts one that keeps a predefined structure and standard. Anything else has the normal review |
| 2 | Base data may be overridden, as declared patches |
| 3 | Rendering by general primitives first; per-pixel source from outside later |
| 4 | Four layers, not three: official content is bundled and on; community content is bundled and off; data is always one of these units, ours too |
| 5 | Each unit has a knob and a preset of its own, beside the knobs it declares. Vessels and instruments are usually units too |
| 6 | The engine has knobs of its own (asked as a question; `PACKS.md` §5 is the answer) |

**The word is still the user's to confirm.** They asked whether "mod" is the right word. The documents use "pack" for
the unit and "plugin" for a pack's code (`PACKS.md` §1: the game already has level packs and `chem-pack/1`, and "mod"
says a change made from outside, which malachite is not).

## 2. How the plan was made

- **Three surveys of the code (read-only).** One of the kernel's tables, reactions and extension points; one of the
  lab's kinds, commands, state, glassware and knobs; one of the renderer and of the data's sources. What they found
  is `GENERAL_LAWS.md` §2 and `PACKS.md` §2.
- **The roadmap set read against the ask.** Much of it was already asked for under other labels: T-ORG-1 (species by
  id), T-ED-6 and `EDITOR.md` §2.6 and §2.8 (a pack's species and reactions), T-LIC-1 (each value's licence), T-REN-1
  (the scene from one description), and the interfaces of T-CORE-5 and T-CORE-7. Those rows now point here. Open
  questions 9 and 26 are answered, and `EDITOR.md` §2.5's "a pack never overrides a built-in number" is rewritten
  as the declared patch.
- **Three rounds with the user** on the plan: the four layers and the word; the knob for every unit; the engine's own
  knobs.
- **The seven sessions at work were asked,** each with the parts that touch it, and all answered. Their answers
  changed the order and several stages' scope (`PACKS.md` §10, `GENERAL_LAWS.md` §7). The largest:
  - the move of `data/` into packs is one move at a quiet time, the records' files left where they are (the train's
    session);
  - a registered process declares to the guide what drives it and what it reads (Stage 441's session);
  - body kinds stay constants made at build, and a primitive is kept only where its merge costs nothing, timed
    fitted and zoomed in (the frame's and the zoom's sessions);
  - a pack's knob is a fourth kind, `source`: off is a fallback down the chain, not an ideal limit (the pace's
    session);
  - candidate solids are screened by a cheap bound, with a margin of the estimate's own uncertainty, and the general
    laws land a family at a time (the pace's session);
  - the excess-Gibbs interface returns its slopes and volumes from the one model the density comes from (T-SEP's
    session).
- **The labels.** The plan's F1 to F7, G1 to G12 and P1 to P14 are T-FND-1 to 7, T-GEN-1 to 12 and T-PACK-1 to 14 in
  the roadmap set; T-PACK-0 is this stage.

## 3. Phases

| Phase | What | Status |
|---|---|---|
| 466.1 | `docs/roadmap/GENERAL_LAWS.md`: the ask, what the game holds, the resolution chain, the estimators, the reaction families, anchors, the bake, how "reasonable" is measured, the stages, what every stage keeps | Done |
| 466.2 | `docs/roadmap/PACKS.md`: the ask and the decisions, four layers, a pack, knobs by layer, the plugin interface, the rendering primitives, the standard and the automation, the stages (T-FND, T-PACK), what the sessions said | Done |
| 466.3 | `REQUIREMENTS.md`: source U8, R-GEN-1 to R-GEN-4, R-PACK-1 to R-PACK-7 | Done |
| 466.4 | `ROADMAP.md`: T-FND-1 to 7, T-GEN-1 to 12, T-PACK-0 to 14; T-ORG-1 and T-ED-6 pointing to them. `README.md`: its rows, questions 9 and 26 answered | Done |
| 466.5 | `REDESIGN.md` §3's additions; `EDITOR.md` §2.5 rewritten, §2.6, §2.8 and §4; `COMMUNITY.md` §5; `UPPER_YEARS_ORGANIC_BIO_POLYMER.md` §7's question 3 | Done |
| 466.6 | The commit gate (engine-free: the stage holds documents alone) | Done |
| 466.7 | The user's sign-off, with the word | — |

## Open

- **The word:** "pack" and "plugin", to be confirmed at the sign-off. Another word is a rename of two documents and
  of the labels' prefix; no code holds it yet beyond Stage 245's level packs.
- **Every estimator named is a candidate.** Each is read at its source and scored on the hold-out at its stage, with
  its `DATA_SOURCES.md` rows and its gate at the paper's own worked values (`GENERAL_LAWS.md` §3.2).
- **The sizes are estimates,** and the cut of the game into official packs is T-PACK-10's to draw from the data's own
  dependency graph.
- **Decisions that wait for their stages** are listed in `GENERAL_LAWS.md` §8 and `PACKS.md` §12: among them each
  official experiment a generated reaction would move, the wasm runtime, when `data/` moves, and a community pack's
  place against "no stage is complete without the user's sign-off".
- **No stage after this one is started by it.** Each is claimed, scoped and signed off on its own.
