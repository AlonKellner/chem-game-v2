# Stage 1332: the eye's glare

Stage 1275 built a reference of the eye's glare (CIE 135/1999's total glare equation as Gaussians on a pyramid,
`lab::optics_glare_veil`), held within a tenth of the equation, and left it undrawn (`data/simplifications.json`
`display_glare`). This stage draws it on the GPU: one rule for any light past the display's white (a flame, a lamp, a
glint), none where nothing is past it.

## 1. Limits (written before any of the pass's numbers were read)

- **The pass against the reference**: the veil the pass draws (its own text, compiled as C++, `lab::optics_glare_drawn`)
  within a tenth of the reference's at 0.1 to 2 degrees from a light past the display's white: a 3 x 3 light of 300
  display whites at the zoomed view's pixel (0.04 degrees) and at the bench's first view's (0.195, from a pixel out);
  and beside a salt's flame at 1 % of the room's lights, at 0.1, 0.3 and 0.6 degrees (`test_glare_drawn.cpp`).
- **On the GPU**: the veil the GPU draws, read back, within a tenth of the reference's made from the GPU's own light
  past the white, at the same angles beside the flame (`tools/glare_check.py`, a play on this Mac's GPU).
- **Nothing past white, nothing changed**: the lit bench (its walls, its glass, the plain flame) shown to the byte as
  before: on the CPU (`test_glare_drawn.cpp`) and on the GPU (the play's lit mark: the picture with the glare and
  without it the same bytes).
- **Smooth (SM1)**: the lights dragged at a person's pace (2 px a frame) over a lit sodium flame, frame by frame: the
  veil 0.3 degrees beside it moves by less than a quarter (in its logarithm) a frame.
- **Cost**: the frame's milliseconds with and without the glare on this Mac's GPU, at 1x and at the bench's heaviest
  experiment; past about 1 ms at 120 Hz, said before it lands.
