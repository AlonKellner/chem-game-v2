# TDD 658: the review page, every look drawn live by the bands' shader (Stage 658)

T-SMELL-5c (`docs/roadmap/SMELL.md` §8; the plan's step 3; R-SMELL-9, R-SMELL-6 partly). Everything is in
`tools/smell/`, outside every gate; the game reads nothing of it and no digest, record or session moves.

The plan's step 3 is one page on which the user looks over the smells' looks and says what to change: "which rows
to correct ... and the go for the game stages". Since the plan the user said two things a sheet of pictures cannot
show (2026-12-21): the look "should support any zoom scale, and have anti-aliasing or something to make sure it's
not pixelated" ("bands growing with the zoom, sharp at every level"), and its motion goes by the host's time. And
of the labelling page of Stage 603: "it forced me to choose when sometimes no option was good enough or I had no
preference ... I want more variety and information next time."

So the page draws every look **live, by a shader**, at the screen's own pixels: the first text of the shader the
game's overlay will use, held to the Python pictures the measures scored. Nothing on it must be answered.

## 1. What changed

| Part | Where | What |
|---|---|---|
| The bands as a shader | `tools/smell/viz/bands.glsl`, `smell/shader.py` (`source`, `waves`, `Drawn`, `glyph`) | `procedural.py`'s formula as one fragment shader: the glyph, a field of one look, a field of two plumes; drawn offline (a GL context with no window) and in the page (WebGL 2) from one text |
| An edge a pixel wide | `procedural.edge`, `thin`, `bands_at(raw=, unit=)`, `bands_field(raw=, unit=)`, `bands(sharp=)`, `glyph(sharp=)`, `SHARP`; the shader's `u_sharp`, `u_unit` | The edge by the field's own slope on the screen; what is too thin to draw at a zoom left out by its cycles a pixel |
| The measures on the look drawn so | `make smell-tell SHARP=1` (the run `<name>:sharp`) | D1 to D5, M, P, S with every picture's edge a pixel wide |
| The review page | `smell/review.py` (`data`, `html`, `write`, `selftest`, `read`, `said`, `backdrop`), `viz/review.html`; `tell.held_out`, `tell.alike_beside`; `make smell-review` | One self-contained file: eight parts, a verdict and a note a row, the choices, the answers saved to a file |
| The store's most | `cache.sizes`, `bound`, `said_of`, `MOST_GB`; `run.main`; `make smell-store` | What the store downloads and makes held to 12 GB after every command |
| Decided by the user | `docs/roadmap/SMELL.md` §9, 20 | A compound with no row: 0.3 of the spread, no relative under 0.45, no dice on its pleasantness and threshold |

## 2. The bands as a shader

`viz/bands.glsl` is `procedural.bands_at` (the glyph), `bands_field` (a swirl a cell, scale and teeth between
their doublings, one direction), `swing`, the tint (`tinted`), the face (`face_at`, `flash`, `with_face`) and
`faces_field`, term for term. The noise is the Python's: `shader.waves` writes each of its thirty waves into the
text as numbers (`procedural.waves_of`: its two wave numbers, its phase, its strength), so nothing is a texture and
nothing depends on a machine's hash.

**Held to the Python** (`test_the_shader_draws_the_python_s_pictures`; and on the lab's 43 looks at 128 pixels):

| Drawn | The shader against `procedural`, mean of 255 |
|---|---|
| The glyph as it stands; moved; under its tint at a pulse's top with its face; half way up a pulse | 0.000 (the worst look 0.001; no pixel over 8) |
| A field of one look (`bands_field`) | 0.33 at worst |
| In the browser (WebGL 2, Chrome, Metal): the page's own glyph against `procedural.glyph`'s bytes | 0.0015 |

A third mode draws **two plumes**: each has a place, a width and a strength; at every point the second's share of
the character is its strength to the power 1.5 over the two's (`mixture.py`'s overshadowing), the strength of the
two together their 3-norm, the pleasantness theirs by strength; the knobs and the two colours are mixed by that
share, and the opacity is the strength times a gain, at most 0.5. Where there is no smell the opacity is exactly 0
(`test_two_plumes_are_mixed_by_how_much_of_each_is_there`: a neutral room is untouched).

The page's own arithmetic is the Python's too, and the page checks it: a row's fourteen numbers to its knobs and two
colours (OKLab to sRGB with the chroma the screen shows found by halvings: 1.1e-5 at worst over the lab's rows), a
blend before the sigmoid (1.1e-5), the strength of a concentration over a threshold (5e-7).

## 3. An edge a pixel wide, and what is too thin left out

The research's pictures have a soft edge of a fixed width in the look's units (a sigmoid of ten times the field):
at a glyph's size a look of wide bands has edges fourteen pixels wide, and enlarged it blurs. The user's choice
(§9, 18) is the edge **a pixel wide at every zoom**: `procedural.edge`, the field less its level over 1.5 times its
own slope on the screen, smoothed (a shader's `dFdx`, `dFdy`; here `torch.gradient`).

**The slope alone does not see what is too thin.** Stage 654's strip faded to the pattern's mean where the field's
slope was large. Past two pixels a cycle that fails: the sampled field is another, slower wave (16 bands across a
glyph of 12 pixels drawn so is a pattern of its own, spread 0.2 and more, that shimmers when it moves), and its
slope between pixels is small. So what is too thin is left out **by what the formula knows**, its waves' cycles a
pixel (`thin`: nothing under a quarter of a cycle a pixel, all of it from a half):

- the teeth (their swing of the bands and the breakup across them) by the teeth's cycles a pixel;
- the bands themselves, to the pattern's mean (`cover`), by the bands' cycles a pixel;
- in a field, each of the two doublings by its own, weighted as it is mixed.

At a glyph's size (224 pixels, and from 100) no look of the table is touched: its finest teeth are a tenth of a
cycle a pixel. Zoomed out four times over the bench, the finest looks go smoothly to their mean colour.
`test_an_edge_is_a_pixel_wide_at_any_size_and_bands_too_thin_are_their_mean`: drawn twice as large a soft edge
covers four times the pixels and the pixel-wide one twice; bands of 1.3 cycles a pixel are their cover to 1e-6, in
the shader to a byte; teeth too thin leave the bands as if there were none; away from an edge the shader's mask is
the Python's.

**Does the look survive it?** `make smell-tell MODEL=table:lab_d8 SHARP=1 RECORD=1`, and the wide table's, by
SigLIP 2 (which took no part in the finding; the looks were found with the soft edge):

| | The lab's 43, soft | pixel-wide | The wide 562, soft | pixel-wide |
|---|---|---|---|---|
| D1 a sighting given to its own look | 0.814 | **0.878** | 0.562 | **0.647** |
| D4 recognised: red-blind, green-blind, no hue | 0.66, 0.69, 0.48 | 0.72, 0.76, 0.65 | 0.37, 0.38, 0.20 | 0.45, 0.46, 0.33 |
| S1 a picture's own words; by form alone; by colour alone | 0.860; 0.693; 0.711 | 0.812; 0.678; 0.673 | 0.826; 0.695; 0.732 | 0.801; 0.689; 0.713 |
| D2 pairs the same to the eye (of smells not alike) | 0 | 0 | 23 (20) | 18 (16) |
| D3 looking apart tracks smelling apart | 0.403 | 0.365 | 0.155 | 0.146 |
| M1 a mixture's walk in order; M2 its largest step at worst | 0.963; 0.224 | 0.943; 0.148 | 0.924; 0.305 | 0.949; 0.175 |
| P2 D1 at a pulse's top, the face over the look | 0.169 | 0.233 | 0.07 | 0.056 |

**It does, and they are told apart better so.** With the edge a pixel wide a sighting is given to its own look
more often in both tables (the lab's 0.81 to 0.88, the wide one's 0.56 to 0.65), most of all by an eye with no hue
(0.48 to 0.65 and 0.20 to 0.33: a hard edge is form, and form is what that eye has); fewer pairs are the same to
the eye, and a mixture's worst step is smaller. What a picture says of its words is a little less (0.86 to 0.81,
0.83 to 0.80: the looks were found soft, and the encoder that read them found them so), which is the lesser
measure by the user's order ("the most important thing is for the player to be able to distinguish different
smells"). The table is not found again for the hard edge: the looks as found are the looks.

## 4. The page

`make smell-review` writes `build/smell/review.html`: one file, its rows' numbers and the shader's text inside it,
nothing fetched. One program on one hidden canvas draws every look; a tile copies its picture out and is drawn only
while it is on the screen. The motion and the pulse go by the browser's clock (the host's time), the pattern's shift
carried and added to.

| Part | What it shows | What can be said |
|---|---|---|
| The lab's smells | The 43 rows by the user's groups: the glyph moving, its tint's pulse and face; its words, pleasantness, threshold, its nearest look to the eye (by colour, in just-noticeable differences), what its sources say | fine, the words are off, the look is off (none chosen at first; a click lets go again), a note |
| The wide table | The 562 looks, alike words beside each other, found by a word or a compound's name; one large with the compounds that share it | the same, for any |
| The same to the eye | The twelve farthest of the pairs the eye's stand-in cannot tell apart though their words differ | the same smell, or a draft is off; a note |
| Mixtures | Any two of the lab's smells: the look at a share, and the walk in nine | |
| With no row | The lab's rows as if they had none: its own look, the one given, its relative's; the alteration and the floor as sliders, for looking (decided: §6) | |
| Pleasantness and motion | A look under its tint and face, the scale; the pulse's period, length and strength, the face's size and the two speeds as sliders | as designed, or as the sliders are |
| Any zoom | A look over a picture of the game's bench from a quarter to sixteen times, its bands growing, its edge a pixel wide; the cursor's glyph beside it at the panel's size | the edge: a pixel wide, or soft |
| How strong | Two plumes, each so many times over its threshold, at three standard room smell levels (0.20, 0.33, 0.50: reached at 10, 100 and 1000 times a threshold), with the opacity and the gain each gives | which level |
| Answers | The choices, each of which can be left unmade, and notes | the go for the game stages |

**Nothing is forced**: no verdict is chosen at first and a chosen one can be let go; a choice left unmade is read as
no preference (`review.read`'s `not_chosen`), and every choice takes words in place of an option. The answers are
kept in the browser as they are made and saved to `smell_review.json`; `make smell-review FILE=<it>` says what they
hold (`RECORD=1`: `bench/smell/review.json`).

**The bench behind the looks** is a picture of the game's screen given at the command (`BACKDROP=`, `BOX=`: not
committed, read from where it is); with none, a wall and a bench.

**The page checks itself** (`make smell-review CHECK=1`: a headless Chrome, a minute and a half at most): its
program compiled, its arithmetic against the Python's (§2), its glyph against `procedural.glyph`'s bytes, every one
of its 778 tiles drawn and none blank, and a set of answers as the file it would save, read back by `review.read`.

## 5. The store's most

The store (`~/Library/Caches/chem-game-v2/smell`) reached 40 GB during Stage 654, 32 of them the first study's kept
renders of looks since dropped (removed then, by hand). The inbox asked for a bound. `cache.bound`: what the store
downloads and makes (`data`, `made`; the interpreter beside them is as large as it was installed) is held to 12 GB
(`SMELL_STORE_MOST_GB`) after every smell command (`run.main`; a walk of 20 ms). Past it, the files under `made/`
longest unused go first: a command makes them again. Never a download (`make smell-fetch` brings one back, at a
cost) and never `made/learned` (what a GPU found). Where those alone are past the most it says so and removes no
more: a warning, not a refusal. `make smell-store`: the sizes by part. Today: 8.8 GB in all, 7.7 of the 12.

## 6. Decided during the stage, and what the review is left with

The user, 2026-12-21, through the inbox, after the look given, its own and its relative's were explained: "I approved
of the smells logics, proceed with recommendations." So a compound with no row is settled as Stage 654 measured it
(`docs/roadmap/SMELL.md` §9, 20): its nearest relative's own look altered by 0.3 of the spread, no relative under a
likeness of 0.45, its pleasantness and threshold its five nearest relatives' with no dice. The page shows it and
asks nothing of it.

And after the page was first asked (the user, 2026-12-21, through the inbox; `docs/roadmap/SMELL.md` §9, 21 to 23):
the fragrance data is allowed in rows and in training; the next stage describes every compound from all the
permitted sources together and finds the looks again, from several random starts, a row's numbers their L1
centroid. So the page says of the wide table's 562 drafts and of the pairs the eye cannot tell apart that **there
is no need to correct them**: they are rewritten.

Left for the user's review on the page: the lab's 43 rows' words (settled by hand at Stage 637); the standard room
smell level; the pulse's and the drift's design values; the edge; the go for the game stages.

## 7. Verification

- `make smell-check`: 345 passed. New (`tests/test_review.py`): the shader draws the Python's pictures; an
  edge a pixel wide at any size and bands too thin their mean; two plumes mixed by how much of each is there;
  saved answers read and nothing forced; the page holds its data whatever a row says; the store held to its most.
- `make smell-review CHECK=1 BACKDROP=... BOX=260,118,1380,720`: ok (§4).
- `make smell-tell MODEL=table:lab_d8 SHARP=1 RECORD=1`, `MODEL=table:wide`: §3; `bench/smell/tell.json` gains the
  runs `table:lab_d8:sharp` and `table:wide:sharp` and no other run moves.
- `SKIP_GODOT=1 make gate`: ok (core, ctest, goldens). No digest, record or session of the game moves.

## 8. The review (the user, 2026-12-21; inbox request 101)

"The defaults are good, approved the review page." No answers file was saved: every default and recommendation is
taken. So: **the standard room smell level is 0.33**; the pulse (a period of 3 s, up for 1 s, a peak of 0.4, the
face 0.45 of a look's unit) and the drift (0.11 and 0.07 of a look's unit a second) as they are; **the edge a pixel wide**; and **the
go for the game stages** (the data and the reader, the smell at a point, cursor mode, the overlay). No row's words
or look was called wrong; the lab's 43 rows stand as they are, the wide table's drafts are the next stage's to
write again (§6).

Asked with it, for the next stage: a small test of **the edge's width as a number the finding learns**, a pixel
wide as today, reported against a pixel on the lab's 43 (recognition, words read, look-alike pairs), with the
widths it settles on and whether they stay drawable at every zoom. Taken only if the gain is clear ("worth
considering").

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The bands as a shader, held to the Python pictures | done |
| 2 | An edge a pixel wide; what is too thin left out; the measures on the look drawn so | done |
| 3 | The review page, checking itself in a headless browser; its answers read | done |
| 4 | The store held to its most | done |
| 5 | Documents, gate | done |
| 6 | **The user's review is the sign-off**: the page looked over; its defaults taken (inbox request 101) | done |
