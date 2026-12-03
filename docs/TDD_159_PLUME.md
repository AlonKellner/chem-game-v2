# TDD 159: An electrode's plume of bubbles (Stage 159)

## The request

TDD 151's and TDD 155's Open: an electrode's gas bubbled through the whole liquid, not as a plume at the rod. The user,
2026-12-03: "Electrochemistry follow-ups", the plume its own renderer stage; at the stage's end, "Land it, glints Open".

## Phases

| Phase | Work | State |
|-------|------|-------|
| 159.1 | The lab: a vessel's plume about the rod that makes the most gas (its extinction by the bubbles' own physics over the column's section, its radius 0.8 cm, its foot the rod's) | done |
| 159.2 | The pass: a body's ninth vec (`BODY_VECS` 9) holds the plume; `bubbles_at` takes the ray's x and its chord through the liquid and adds the plume's chord through the column in closed form, at every read of the bubbles (a layer's haze, a chord's, a scattering's, their colour), the CPU's truth and the GPU's alike | done |
| 159.3 | Tests: the lab's plume about the cathode; a pixel through it changes, one away from it not at all; O4 on the GPU at its known counts (TDD 136) | done |
| 159.4 | Docs, the commit gate and the pre-land, the user's sign-off | docs done; awaiting the user |

## What it does and what it does not

- The hydrogen a cathode makes rises in a column 0.8 cm in radius about its rod (design: the width a stream of bubbles
  spreads to), from the rod's foot to the surface: its bubbles' extinction is the same physics as a floor's (Fritz's
  departure, their rise), over the column's section. Any other rod's gas still bubbles through the liquid.
- **It does not show yet.** A bubble haze is its extinction times 1 − g, the share its scattering turns back: bubbles
  scatter nearly all forward, so at 0.1 A the plume moves a pixel by some 3×10⁻⁵ of its lightness. What shows a real
  plume is its glints, each bubble's surface turning the room's light back, which the pass does not draw.

## Open

- **Glints**: a bubble's surface reflects the room as a small mirror (Fresnel at water and gas, some 2 % at normal
  incidence, more at grazing): a plume of them sparkles. A renderer stage of its own (a term in the per-pixel source at
  the bubbles' reads, the GPU's cost and O4 against the truth).
- One plume a vessel (the rod making the most gas); two rods both making gas (water split) would want two.
