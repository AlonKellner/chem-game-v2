"""Looks made by a procedure of a few knobs, fitted to the gradient study's masks (Stage 619).

The user, 2026-12-20, of the masks drawn under a cost on their boundary: "let's try to come up with procedures which
could reproduce some of these elements with very little parameters ... a generalized representation in a continuous
space, but if possible the smallest set of patterns ... if most of these could be recreated in an appealing manner
with just zigzags, swirls and waves which are all represented generically and are continuations of each other, that
would be really good." The elements they saw: swirls, directional grain, spikes and fuzz, zigzag, plumes and puffs
and waves, dots and drops and seeds, dirt and stains.

A procedure here is a function of knobs in 0 to 1 that gives a mask (the picture is the mask between two colours, as
the study's are). It is written in torch so it can be fitted by gradient and trained through (`learned`), and of
nothing a fragment shader has not: sines, a triangle wave, powers, a fixed sum of waves for noise.

"bands": one set of parallel bands, bent.
    scale      how many bands (one across the picture, so one region with its edge, to sixteen: grain)
    teeth      how often a band's line swings (wide teeth to fine ones), whatever the bands' width
    direction  which way they run
    curl       the plane turned about its middle, most at the middle: straight, bent, a swirl
    wiggle     how far a band's line swings, in its teeth's own width (none: straight bands; much: tall teeth)
    point      the swing's form: steps (straight edges, right angles), a sine (waves), a triangle (zigzag), narrow
               peaks (spikes, fuzz)
    breakup    a second set across the first: bands, dashes, dots and drops
    rough      a slow warp and blotches: a regular pattern, plumes and puffs, stains
    cover      how much of the picture the foreground takes

(Stage 639) **It moves**: the pattern's two coordinates are each shifted (`shift`: across the bands, they travel;
along them, the teeth slide), which costs a shader nothing and changes no knob. **Pleasantness is a slow tint**:
every few seconds the look pulses toward a light sky blue where pleasant and a dark brown where not, by the
magnitude (`pulse`, `tinted`); a face in the same colours for the cursor (`face_at`) and their scale for the overlay
(`scale`); at a pulse's top the face flashes over the look (`flash`, `with_face`). (An icon that stayed in the look, a
flower or a fly, was built first and dropped by the user.)

`fit`: each target mask's knobs, found by an encoder's eye (its picture's vector nearest the target's, colourless):
the nearest of a table of random knobs, then by gradient. `report`: what of a target survives its fit, by an encoder
that took no part in either.
"""

from __future__ import annotations

import numpy as np

KNOBS = {"bands": ["scale", "teeth", "direction", "curl", "wiggle", "point", "breakup", "rough", "cover"]}
SIZE = 224
FIT_BY = "clip_laion"  # whose eye a fit is found by; `dream.SCORED_BY` reads the result


def _grid(size: int):
    import torch

    at = (torch.arange(size, dtype=torch.float32) + 0.5) / size * 2.0 - 1.0
    y, x = torch.meshgrid(at, at, indexing="ij")
    return x, y


def waves_of(seed: int, least: float = 0.5, most: float = 2.5, waves: int = 10):
    """`_noise`'s waves: each one's cycles a unit, its direction and its phase (what a shader is given as numbers:
    `shader.py`)."""
    rng = np.random.default_rng(seed)
    f = np.exp(rng.uniform(np.log(least), np.log(most), waves))
    a = rng.uniform(0, 2 * np.pi, waves)
    phase = rng.uniform(0, 2 * np.pi, waves)
    return f, a, phase


NOISES = ((1, 0.5, 2.5), (2, 0.5, 2.5), (3, 1.0, 5.0))  # the three fields a look reads: across, along, in the bands


def _noise(x, y, seed: int, least: float = 0.5, most: float = 2.5, waves: int = 10):
    """A fixed smooth field of about unit spread: a sum of waves of `least` to `most` cycles a unit, each as strong
    as it is long (what a shader sums as well)."""
    import torch

    f, a, phase = waves_of(seed, least, most, waves)
    out = torch.zeros_like(x)
    for k in range(waves):
        out = out + float(1.0 / f[k]) * torch.sin(2 * np.pi * float(f[k]) * (x * float(np.cos(a[k])) + y * float(np.sin(a[k]))) + float(phase[k]))
    return out / float(np.sqrt((0.5 / f**2).sum()))


def swing(t, point):
    """A line's swing over `t` cycles, in -1 to 1, by `point` (0 to 1), one family from blocks to thorns: at 0 a
    square wave (steps: straight edges and right angles, which the user saw in the masks too), by a third a sine
    (waves), by two thirds a triangle (zigzag), at 1 a triangle's peaks raised to the sixth power (thorns with flat
    ground between)."""
    import torch

    sine = torch.sin(2 * np.pi * t)
    tri = 1.0 - 4.0 * (torch.remainder(t + 0.25, 1.0) - 0.5).abs()
    flat = 0.08 + 0.92 * (3.0 * point).clamp(0.0, 1.0)  # under 1: the sine squared off
    block = torch.sign(sine) * (sine.abs() + 1e-3) ** flat / (1.0 + 1e-3) ** flat
    a = (3.0 * point - 1.0).clamp(0.0, 1.0)
    power = 1.0 + 5.0 * (3.0 * point - 2.0).clamp(0.0, 1.0)
    thorn = torch.sign(tri) * (tri.abs() + 1e-6) ** power
    return (1.0 - a) * block + a * thorn


def thin(cycles):
    """How far a wave of so many cycles a pixel is too thin to draw, 0 to 1: nothing under a quarter (four pixels
    a cycle), all of it from a half (two pixels: past that a screen shows another wave, not this one)."""
    import torch

    return ((torch.as_tensor(cycles, dtype=torch.float32) - 0.25) / 0.25).clamp(0.0, 1.0)


SOFT_MOST = 2.0  # the softest edge a look can have, in the field's own units (the field swings 1 either side of its
# middle: at 2 a band shades from one colour to the other with no edge at all); the research's soft pictures: about 0.5


def soft_of(k):
    """An edge's softness (the field's units) of its number in 0 to 1: 0 a pixel wide, 0.4 about the research's
    soft pictures, 1 no edge at all. The power 1.5: fine steps near the pixel, and a slope there that is not
    nothing (a square's is: a finding that starts at the pixel would hardly be told which way to go)."""
    return SOFT_MOST * k * (k + 1e-12) ** 0.5  # (the little more: a root's slope at nothing is no number)


def edge(f, cover, gone=0.0, soft=None, after=None, plain=None):
    """A mask's edge **a pixel wide at any size** (Stage 658; the user, 2026-12-21: "it should support any zoom
    scale, and have anti-aliasing or something to make sure it's not pixelated"; "bands growing with the zoom,
    sharp at every level"). `f` (..., h, w): the field less its level at each pixel (0 at an edge: `bands_at`'s
    and `bands_field`'s with `raw`); the edge is the field over its own slope on the screen (a shader's
    derivatives). Where the field turns over within a pixel or two, and by `gone` (how far the bands themselves
    are too thin to draw: `thin` of their cycles a pixel), the pattern's mean, `cover`, in place of a shimmer.
    What `shader.py` draws, here for the measures and its test.

    The edge's own softness (Stage 659), two widths that each do something whatever the other is (the user,
    2026-12-21: "just a before knob and after knob, that means that each always has an effect, and one is not
    gated behind the other ... so we always have a training signal"): `soft`, set **before the morph**, in the
    field's own units, so after the curl, the roughness and the teeth have bent the bands an edge is wider where
    they are stretched and narrower where they are pressed ("the edge width is variable in a single image");
    `after`, laid on **after the morph**, as wide everywhere in the picture (in the same units on a band nothing
    has bent, whose field falls by `plain` a pixel at its edge). The pixel and the two add, plainly: each widens
    the edge by its own whatever the others are, from nothing on. Both grow with the bands as the zoom does, and
    the edge is never under the pixel. None: the pixel alone."""
    import torch

    gy, gx = torch.gradient(f, dim=(-2, -1))
    slope = torch.sqrt(gx * gx + gy * gy) + 1e-6
    wide = 1.5 * slope
    if soft is not None:
        wide = wide + soft
    if after is not None:
        wide = wide + after * slope / plain
    m = (0.5 + f / wide).clamp(0, 1)
    m = m * m * (3 - 2 * m)
    fine = torch.maximum(((slope - 0.8) / 1.2).clamp(0, 1), torch.as_tensor(gone, dtype=torch.float32))
    return (1 - fine) * m + fine * cover


def bands_at(knobs, x, y, crisp: float = 10.0, centre=None, shift=(0.0, 0.0), raw: bool = False, unit: float | None = None):
    """The bands' mask at the points `x`, `y` (the look's own units: a glyph is -1 to 1) of nine knobs, each a
    number or a tensor that goes with `x` (so a knob can be another value at every point). `centre`: where the
    curl turns about (the origin). `shift` (Stage 639): how far the pattern has moved across its bands and along
    them, in the look's units (numbers, or tensors that go with `x`): the bands travel through the swirl and the
    blotches, which stay where they are. `raw`: the field less its level (0 at an edge), for `edge`. `unit` (with
    `raw`: the pixels a unit of the look, the zoom): what is too thin to draw at it is left out, the teeth's swing
    and the breakup by `thin` of the teeth's cycles a pixel; and the result is the field and how far the bands
    themselves are gone, for `edge`."""
    import torch

    scale, teeth, direction, curl, wiggle, point, breakup, rough, cover = knobs
    if unit is not None:
        some = 1.0 - thin(0.75 * 2.0 ** (4.0 * torch.as_tensor(teeth, dtype=torch.float32)) / unit)
        wiggle, breakup = wiggle * some, breakup * some
    cx, cy = (0.0, 0.0) if centre is None else centre
    dx, dy = x - cx, y - cy
    turn = 2.5 * np.pi * curl * torch.exp(-(dx * dx + dy * dy) / 0.6)
    xr, yr = cx + dx * torch.cos(turn) - dy * torch.sin(turn), cy + dx * torch.sin(turn) + dy * torch.cos(turn)
    xr = xr + 0.3 * rough * _noise(x, y, 1)
    yr = yr + 0.3 * rough * _noise(x, y, 2)
    th = np.pi * torch.as_tensor(direction)
    u, v = xr * torch.cos(th) + yr * torch.sin(th) + shift[0], yr * torch.cos(th) - xr * torch.sin(th) + shift[1]
    f = 0.5 * 2.0 ** (4.0 * scale)  # half a band to 8 a unit: 1 to 16 across a glyph
    g = 0.75 * 2.0 ** (4.0 * teeth)  # 1.5 to 24 teeth across a glyph
    phi = f * (u + 1.2 * wiggle / g * swing(g * v, point))
    field = torch.cos(2 * np.pi * phi) + breakup * torch.cos(2 * np.pi * g * v) + 0.8 * rough * _noise(x, y, 3, 1.0, 5.0)
    level = (1.0 - 2.0 * cover) * (1.0 + 0.6 * breakup)
    if unit is not None:
        return field - level, thin(torch.as_tensor(f, dtype=torch.float32) / unit)
    return field - level if raw else torch.sigmoid(crisp * (field - level))


SHARP = False  # every picture drawn with its edge a pixel wide (`make smell-tell SHARP=1`: the measures on the look as the game draws it)


def bands(q, size: int = SIZE, crisp: float = 10.0, shift=None, sharp: bool | None = None):
    """The "bands" look's masks (n, size, size) in 0 to 1 of knobs `q` (n, 9) in 0 to 1; differentiable. `shift`
    (n, 2): each one's pattern moved so far (none: as it stands). `sharp` (Stage 658): its edge a pixel wide
    (`edge`), as the game draws it, in place of the research's soft one (none: as `SHARP` says)."""
    x, y = (g.to(q.device) for g in _grid(size))  # drawn where its knobs live (a GPU's too)
    moved = (0.0, 0.0) if shift is None else (shift[:, 0, None, None], shift[:, 1, None, None])
    if q.shape[1] > 9:  # (Stage 659) a tenth number: the edge's softness set before the morph; an eleventh: laid on after it
        f, gone = bands_at([q[:, k, None, None] for k in range(9)], x[None], y[None], shift=moved, raw=True, unit=size / 2.0)
        two = q.shape[1] > 10
        plain = 2.0 * np.pi * 0.5 * 2.0 ** (4.0 * q[:, 0, None, None]) / (size / 2.0)
        return edge(f, q[:, 8, None, None], gone, soft_of(q[:, 9, None, None]), soft_of(q[:, 10, None, None]) if two else None, plain if two else None)
    if SHARP if sharp is None else sharp:
        f, gone = bands_at([q[:, k, None, None] for k in range(9)], x[None], y[None], shift=moved, raw=True, unit=size / 2.0)
        return edge(f, q[:, 8, None, None], gone)
    return bands_at([q[:, k, None, None] for k in range(9)], x[None], y[None], crisp, shift=moved)


# ---- a whole screen of it (the overlay's question: the user, 2026-12-20, "Can the parameters change continuously
# through space? If not, how would you approach this problem?")


def bands_field(q, x, y, crisp: float = 10.0, cell: float = 2.0, direction: float = 0.15, shift=(0.0, 0.0), raw: bool = False, unit: float | None = None):
    """The bands over a plane where every knob is another value at every point (`q`: nine tensors that go with
    `x`), made so a change of a knob across the plane moves no band far away:
      scale, teeth  a frequency that changed with the place would shear the bands more the farther from the origin:
                    each is drawn at the two doublings about it and the two are mixed;
      direction     one for the whole plane (`direction`; the smell's is not taken): a turn that changed with the
                    place shears as well;
      curl          a swirl has a middle and a plane has none: the plane is cells `cell` wide, each turned about its
                    own middle by the curl there, by nothing at its edge, so cells meet;
      the others    (wiggle, point, breakup, rough, cover) as they are: they move no band.
    `shift`: as `bands_at`'s; the two doublings are of one shifted coordinate, so they stay in step. `raw` and
    `unit`: as `bands_at`'s, each doubling by its own cycles a pixel."""
    import torch

    scale, teeth, _, curl, wiggle, point, breakup, rough, cover = q
    cx, cy = (torch.floor(x / cell) + 0.5) * cell, (torch.floor(y / cell) + 0.5) * cell
    dx, dy = x - cx, y - cy
    r2 = (dx * dx + dy * dy) / (0.5 * cell) ** 2
    turn = 2.5 * np.pi * curl * torch.clamp(1.0 - r2, min=0.0) ** 2
    xr, yr = cx + dx * torch.cos(turn) - dy * torch.sin(turn), cy + dx * torch.sin(turn) + dy * torch.cos(turn)
    xr = xr + 0.3 * rough * _noise(x, y, 1)
    yr = yr + 0.3 * rough * _noise(x, y, 2)
    th = np.pi * direction
    u, v = xr * np.cos(th) + yr * np.sin(th) + shift[0], yr * np.cos(th) - xr * np.sin(th) + shift[1]
    es, et = 4.0 * scale, 4.0 * teeth
    ks, kt = torch.floor(es).clamp(0, 3), torch.floor(et).clamp(0, 3)
    ws, wt = (es - ks).clamp(0, 1), (et - kt).clamp(0, 1)
    g0, g1 = 0.75 * 2.0**kt, 1.5 * 2.0**kt
    if unit is not None:
        some = 1.0 - ((1.0 - wt) * thin(g0 / unit) + wt * thin(g1 / unit))
        wiggle, breakup = wiggle * some, breakup * some
    swung = 1.2 * wiggle * ((1.0 - wt) * swing(g0 * v, point) / g0 + wt * swing(g1 * v, point) / g1)
    across = (1.0 - wt) * torch.cos(2 * np.pi * g0 * v) + wt * torch.cos(2 * np.pi * g1 * v)
    f0 = 0.5 * 2.0**ks
    stripes = (1.0 - ws) * torch.cos(2 * np.pi * f0 * (u + swung)) + ws * torch.cos(2 * np.pi * 2.0 * f0 * (u + swung))
    field = stripes + breakup * across + 0.8 * rough * _noise(x, y, 3, 1.0, 5.0)
    level = (1.0 - 2.0 * cover) * (1.0 + 0.6 * breakup)
    if unit is not None:
        return field - level, (1.0 - ws) * thin(f0 / unit) + ws * thin(2.0 * f0 / unit)
    return field - level if raw else torch.sigmoid(crisp * (field - level))


def bands_stamps(q, x, y, crisp: float = 10.0, cell: float = 2.2, reach: float = 0.95):
    """The bands as a lattice of stamps: the plane is cells `cell` wide (every other row half a cell along), each
    a glyph of its own about its middle with the knobs found at its middle, shown within `reach` of it and fading
    to its edge. Every knob is itself (a stamp has a middle to curl about and a direction of its own); what changes
    from place to place changes from stamp to stamp. `q`: nine tensors that go with `x`. The mask and how much of
    it shows."""
    import torch

    row = torch.floor(y / cell)
    xs = x - 0.5 * cell * torch.remainder(row, 2.0)
    cx, cy = (torch.floor(xs / cell) + 0.5) * cell + 0.5 * cell * torch.remainder(row, 2.0), (row + 0.5) * cell
    # each knob at its cell's middle: the nearest point of the plane's own grid
    h, w = x.shape[-2:]
    x0, y0, step = float(x[..., 0, 0]), float(y[..., 0, 0]), float(x[..., 0, 1] - x[..., 0, 0])
    ix = ((cx - x0) / step).round().long().clamp(0, w - 1)
    iy = ((cy - y0) / step).round().long().clamp(0, h - 1)
    at = [k[..., iy, ix] if torch.is_tensor(k) and k.dim() >= 2 else k for k in q]
    m = bands_at(at, x - cx, y - cy, crisp)
    r = torch.sqrt((x - cx) ** 2 + (y - cy) ** 2)
    shown = torch.clamp((reach - r) / 0.18, 0.0, 1.0)
    return m, shown


# ---- it moves, and how pleasant it is (Stage 639)

SPEEDS = (0.11, 0.07)  # the look's units a second, across the bands and along them: a glyph's width in some 18 s and
# 29 s (design values: slow enough to read a form, two speeds that share no small period)


def moved(shift, dt: float, speeds=SPEEDS):
    """The pattern's shift a time `dt` (seconds) later. A shift is carried and added to (the first plan's rule for
    every phase: never a speed times the clock), so a speed that changes moves no band at once."""
    return (shift[0] + speeds[0] * dt, shift[1] + speeds[1] * dt)


# ---- pleasantness: a slow tint, a face and a scale (the user, 2026-12-20, in place of an icon in the look: "a slow
# blinking every couple of seconds opacity ... tint ... and an emoji with the same color is displayed in the cursor
# mode, and in screen mode it's a scale of the colors correlated to the emojis ... This way things look good, but
# occasionally we get a visual reminder of the pleasentness"; "any couple of colors ... perhaps we could do brown and
# blue or something like that, make sure the brightness is also a part of it")

FOUL, FAIR = (0.62, 0.32, 0.06), (0.60, 0.84, 1.00)  # the scale's two ends (sRGB): a burnt orange ("bright brown
# (dark orange)", the user), a light sky blue. Darker against lighter, and on the axis a red-blind and a green-blind
# eye keep: which way a pulse goes is read by every eye, one with no hue too (an orange and a blue of one
# lightness: for a half of the looks, chance; `tell.tint_reads`)
NEUTRAL = (0.62, 0.62, 0.60)  # the scale's middle, between the two in lightness: no tint at all
PERIOD = 3.0  # seconds from one pulse to the next
UP = 1.0  # seconds of it the tint is there: it rises and falls smoothly, and the look is its own the rest
PEAK = 0.4  # how much of the shift (an end's colour less the middle) at a pulse's top, at the most pleasantness


def pulse(t, period: float = PERIOD, up: float = UP):
    """How much of the tint is there at the time `t` (seconds; a number or a tensor), 0 to 1: a raised cosine `up`
    seconds long at the start of every `period`, nothing between. Smooth everywhere (SM1: no step)."""
    import torch

    s = (torch.as_tensor(t, dtype=torch.float32) % period) / up
    return torch.where(s < 1.0, 0.5 * (1.0 - torch.cos(2.0 * np.pi * s)), torch.zeros_like(s))  # exactly nothing between


def tint_strength(pleasantness, level=1.0, peak: float = PEAK):
    """The tint's strength: by the square root of the pleasantness' magnitude (a mild smell's pulse is still seen:
    in proportion, a quarter of the lab's would be under a just-noticeable difference), times the pulse's `level`.
    Exactly nothing at 0, and no step from it."""
    import torch

    p = torch.as_tensor(pleasantness, dtype=torch.float32)
    return peak * torch.sqrt(p.abs().clamp(0.0, 1.0)) * level


def tinted(picture, pleasantness, level=1.0, ends=(FOUL, FAIR), middle=NEUTRAL):
    """A picture (..., 3) in 0 to 1 under its pleasantness' tint at a pulse's `level` (0: as it is, 1: the top):
    **every colour shifted the same way**, by the pleasant end's colour less the scale's middle where
    `pleasantness` (a number or a tensor that goes with the picture's points) is above 0 (lighter, bluer) and the
    unpleasant end's less the middle where below (darker, more orange), kept in 0 to 1. A shift and not a mix
    toward the end's colour: a mix draws a look's two colours together, and at a pulse's top a lab smell was then
    recognised 0.58 of the time (0.81 between pulses); shifted as far to the eye, 0.70. One line of a shader."""
    import torch

    p = torch.as_tensor(pleasantness, dtype=torch.float32)
    k = tint_strength(p, level)[..., None]
    way = torch.where((p > 0)[..., None], torch.tensor(ends[1]), torch.tensor(ends[0])) - torch.tensor(middle)
    return (picture + way * k).clamp(0.0, 1.0)


def scale_colour(pleasantness, ends=(FOUL, FAIR), middle=NEUTRAL):
    """The scale's colour at a pleasantness in -1 to 1 (..., 3): the unpleasant end, the neutral middle, the
    pleasant end, mixed between; the face's colour and the overlay's legend."""
    import torch

    p = torch.as_tensor(pleasantness, dtype=torch.float32).clamp(-1.0, 1.0)
    to = torch.where((p > 0)[..., None], torch.tensor(ends[1]), torch.tensor(ends[0]))
    k = p.abs()[..., None]
    return torch.tensor(middle) * (1.0 - k) + to * k


def face_at(x, y, pleasantness, crisp: float = 60.0):
    """The cursor mode's face about the origin at the points `x`, `y` (its own units: the head's radius 1, `y`
    up): two parts in 0 to 1, its **head** and its **line** (the rim, the eyes, the mouth). One face for every
    pleasantness, each part moving with it and none appearing at once: the mouth bends up into a smile or down,
    and where unpleasant it also wavers and the eyes narrow (disgust). Drawn by the game, not a font's emoji: the
    same on every machine and in the scale's own colours."""
    import torch

    p = torch.as_tensor(pleasantness, dtype=torch.float32).clamp(-1.0, 1.0)
    foul = (-p).clamp(min=0.0)
    r = torch.sqrt(x * x + y * y)
    head = torch.sigmoid(crisp * (1.0 - r))
    rim = torch.sigmoid(crisp * (r - 0.90)) * head
    tall = 0.17 * (1.0 - 0.6 * foul)  # the eyes narrow
    eyes = sum(torch.sigmoid(crisp * (1.0 - torch.sqrt(((x - s * 0.36) / 0.12) ** 2 + ((y - 0.28) / tall) ** 2)) * 0.12) for s in (-1.0, 1.0))
    bend = -0.40 + 0.10 * p - 0.26 * p * (1.0 - (x / 0.5) ** 2) + 0.06 * foul * torch.sin(4.0 * np.pi * x / 0.5)  # the mouth's line
    mouth = torch.sigmoid(crisp * (0.055 - (y - bend).abs())) * torch.sigmoid(crisp * (0.5 - x.abs()))
    return head, torch.maximum(torch.maximum(rim, eyes.clamp(0, 1)), mouth)


INK = (0.12, 0.10, 0.09)  # the face's line


def face(pleasantness: float, size: int = 64, behind=(0.957, 0.945, 0.918)) -> np.ndarray:
    """The face of a pleasantness as a picture (size, size, 3) of bytes: its head in the scale's colour there."""
    import torch

    with torch.no_grad():
        x, y = _grid(size)
        head, line = face_at(1.1 * x, -1.1 * y, torch.tensor(float(pleasantness)))
        out = torch.tensor(behind) * (1.0 - head[..., None]) + scale_colour(torch.tensor(float(pleasantness))) * head[..., None]
        out = out * (1.0 - line[..., None]) + torch.tensor(INK) * line[..., None]
        return (out.clamp(0, 1).numpy() * 255.0 + 0.5).astype(np.uint8)


def scale(width: int = 360, height: int = 64, behind=(0.957, 0.945, 0.918)) -> np.ndarray:
    """The overlay's legend as a picture (height, width, 3) of bytes: the scale from the unpleasant end through the
    neutral middle to the pleasant end, a face at each of the three."""
    import torch

    with torch.no_grad():
        bar = scale_colour(torch.linspace(-1.0, 1.0, width - 2 * height))[None].expand(height // 3, -1, -1)
        out = torch.tensor(behind).expand(height, width, 3).clone()
        out[height // 3 : height // 3 + bar.shape[0], height : width - height] = bar
        out = (out.numpy() * 255.0 + 0.5).astype(np.uint8)
    for k, p in enumerate((-1.0, 0.0, 1.0)):
        at = (0, (width - height) // 2, width - height)[k]
        out[:, at : at + height] = face(p, height, behind)
    return out


FACE = 0.45  # the flashing face's radius over a look, in the look's units (a glyph is -1 to 1: under a quarter of its width)


def flash(level, pleasantness):
    """How much of the face is there over the look (0 to 1) at a pulse's `level`: the user, 2026-12-20, "In the
    peak of the tint flash, I want the icon to flash as well, coming from invisible to visible and back again,
    reaching full opacity for a moment". The level squared: nothing between pulses, there about the pulse's top,
    all of it at the top. None for a smell of no pleasantness, as it has no tint (all of it from a magnitude of
    0.15, and no step under that)."""
    import torch

    m = (torch.as_tensor(pleasantness, dtype=torch.float32).abs() / 0.15).clamp(0.0, 1.0)
    level = torch.as_tensor(level, dtype=torch.float32)
    return level * level * m * m * (3.0 - 2.0 * m)


def with_face(picture, x, y, pleasantness, level, radius: float = FACE):
    """A picture (..., 3) in 0 to 1 at the points `x`, `y` (the look's units, `y` down as a picture's rows) with
    its pleasantness' face over it about the origin, as much of it as `flash` says: its head in the scale's
    colour, its line dark."""
    import torch

    p = torch.as_tensor(pleasantness, dtype=torch.float32)
    head, line = face_at(x / radius, -y / radius, p)
    a = flash(level, p)
    out = picture * (1.0 - (a * head)[..., None]) + scale_colour(p) * (a * head)[..., None]
    return out * (1.0 - (a * line)[..., None]) + torch.tensor(INK) * (a * line)[..., None]


def faces_field(x, y, cell: float = 2.0):
    """The overlay's faces: one at the middle of each of `bands_field`'s cells (where its swirl turns about).
    The points `x`, `y` as each cell's own, about its middle, for `with_face`: the faces stay where they are while
    the bands move through, and each is of the pleasantness about its own middle."""
    import torch

    return x - (torch.floor(x / cell) + 0.5) * cell, y - (torch.floor(y / cell) + 0.5) * cell


def glyph(q, colours, pleasantness=None, shift=None, size: int = SIZE, level: float = 1.0, sharp: bool | None = None) -> np.ndarray:
    """The cursor's glyph of each smell as pictures (n, size, size, 3) of bytes: the bands of knobs `q` (n, 9)
    between its two colours (n, 2, 3: the background's, the foreground's; sRGB in 0 to 1), moved by `shift`
    (n, 2); under its pleasantness' tint at a pulse's `level`, its face flashing at its middle, where a
    `pleasantness` (n,) is given (none: as it is). `sharp`: as `bands`'."""
    import torch

    with torch.no_grad():
        q = torch.as_tensor(np.asarray(q, dtype=np.float32))
        c = torch.as_tensor(np.asarray(colours, dtype=np.float32))
        m = bands(q, size, shift=None if shift is None else torch.as_tensor(np.asarray(shift, dtype=np.float32)), sharp=sharp)[..., None]
        out = c[:, 0, None, None, :] * (1.0 - m) + c[:, 1, None, None, :] * m
        if pleasantness is not None:
            p = torch.as_tensor(np.asarray(pleasantness, dtype=np.float32))[:, None, None]
            x, y = _grid(size)
            out = with_face(tinted(out, p, level), x[None], y[None], p, level)
        return (out.clamp(0, 1).numpy() * 255.0 + 0.5).astype(np.uint8)


MOST = 0.5  # the overlay's most opacity (the user, 2026-12-20: "the full screen layer case should have a maximum opacity
# of 0.5, and change between 0.0 and 0.5 with the smell intensity")


def screen(path: str, smells: dict, width: int = 1280, height: int = 720, glyph: int = 170, most: float = MOST) -> str:
    """One made-up screen three ways, for a person to compare: two plumes (the first two of `smells`: a name to
    its knobs and two colours) that meet in the middle, a third rising between them, each place's knobs and
    colours the plumes' own mixed by how much of each is there. (1) the knobs as they are at every point: what
    shears. (2) `bands_field`. (3) `bands_stamps`. Over a pale wall and a dark bench, the layer (the look's two colours,
    the mask between them) see-through by how much smell is there: from nothing to `most`."""
    from pathlib import Path

    import torch
    from PIL import Image, ImageDraw

    unit = glyph / 2.0
    xs = (torch.arange(width, dtype=torch.float32) + 0.5 - width / 2) / unit
    ys = (torch.arange(height, dtype=torch.float32) + 0.5 - height / 2) / unit
    y, x = torch.meshgrid(ys, xs, indexing="ij")
    names = list(smells)
    spots = [(-0.30, 0.05, 0.20), (0.30, 0.0, 0.22), (0.0, 0.28, 0.13)][: len(names)]  # where, how wide (of the screen's width)
    amount = []
    for cx, cy, wide in spots:
        d2 = ((x * unit / width - cx) ** 2 + (y * unit / width - cy) ** 2) / wide**2
        amount.append(torch.exp(-d2))
    total = sum(amount)
    share = [a / total.clamp_min(1e-6) for a in amount]
    q = [sum(s_ * float(smells[n]["q"][k]) for s_, n in zip(share, names)) for k in range(9)]
    colours = [sum(s_[..., None] * torch.tensor(smells[n]["colours"][c], dtype=torch.float32) for s_, n in zip(share, names)) for c in (0, 1)]
    there = most * (1.0 - torch.exp(-2.5 * total))  # how much smell: the layer's opacity, 0 to `most`
    wall = torch.tensor([0.86, 0.84, 0.79]).expand(height, width, 3).clone()
    wall[int(height * 0.72) :] = torch.tensor([0.20, 0.19, 0.18])

    def over(m, shown=1.0):
        alpha_fg, alpha_bg = there * shown * m, there * shown * (1.0 - m)
        out = wall * (1.0 - alpha_fg - alpha_bg)[..., None] + colours[1] * alpha_fg[..., None] + colours[0] * alpha_bg[..., None]
        return (out.clamp(0, 1).numpy() * 255.0 + 0.5).astype(np.uint8)

    with torch.no_grad():
        naive = over(bands_at(q, x, y))
        field = over(bands_field(q, x, y))
        stamps = over(*bands_stamps(q, x, y))
    sheet = Image.new("RGB", (width, 3 * (height + 26) + 4), (244, 241, 234))
    draw = ImageDraw.Draw(sheet)
    said = ["1. every knob as it is at every point (what goes wrong: bands sheared and bunched away from the middle, one swirl for the whole screen)",
            "2. a field made for it: scale and teeth mixed from doublings, one direction, a swirl a cell",
            "3. a lattice of stamps: each a glyph of its own, with the knobs at its middle; colour and strength by the point"]  # fmt: skip
    for k, (pic, line) in enumerate(zip((naive, field, stamps), said)):
        top = k * (height + 26)
        draw.text((6, top + 6), line + "   [" + ", ".join(names) + "]", fill=(31, 29, 26))
        sheet.paste(Image.fromarray(pic), (0, top + 24))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    sheet.save(path)
    return path


LOOKS = {"bands": bands}
MIDDLE = {"scale": 0.55, "teeth": 0.5, "direction": 0.0, "curl": 0.0, "wiggle": 0.5, "point": 0.33, "breakup": 0.0, "rough": 0.0, "cover": 0.5}


def masks(look: str, q: np.ndarray, size: int = SIZE, batch: int = 64) -> np.ndarray:
    import torch

    with torch.no_grad():
        return np.concatenate([LOOKS[look](torch.tensor(q[at : at + batch], dtype=torch.float32), size).numpy() for at in range(0, len(q), batch)])


def grey(mask: np.ndarray) -> np.ndarray:
    """Masks (n, h, w) as colourless pictures of bytes."""
    return np.repeat((np.clip(mask, 0, 1) * 255.0 + 0.5).astype(np.uint8)[..., None], 3, axis=-1)


def coloured(mask: np.ndarray, colours: np.ndarray) -> np.ndarray:
    """Masks (n, h, w) between each one's two colours (n, 2, 3), as pictures of bytes."""
    m = np.clip(mask, 0, 1)[..., None]
    return np.clip((colours[:, 0, None, None, :] * (1.0 - m) + colours[:, 1, None, None, :] * m) * 255.0 + 0.5, 0, 255).astype(np.uint8)


def fit(targets: np.ndarray, look: str = "bands", critic=None, images=None, n: int = 2048, steps: int = 60, seed: int = 0,
        said=None) -> dict:  # fmt: skip
    """Each target mask's (m, h, w) knobs for the look. `images`: pictures of bytes to unit vectors (an encoder's);
    `critic`: the same eye on tensors (n, 3, h, w), for the gradient (none: the table's nearest stands). A target is
    tried as it is and with its two sides changed over (a mask's foreground is nobody's to say), the nearer kept.
    `q` (m, K); `inverted` (m,); `near` (m,): the fit's nearness to its target, 1 the same vector."""
    import torch

    rng = np.random.default_rng(seed)
    k = len(KNOBS[look])
    table = rng.uniform(0, 1, (n, k)).astype(np.float32)
    seen = images(grey(masks(look, table)))
    want = np.stack([images(grey(targets)), images(grey(1.0 - targets))])  # (2, m, d)
    sim = want @ seen.T  # (2, m, n)
    best = sim.max(axis=2)
    inverted = best[1] > best[0]
    pick = sim[inverted.astype(int), np.arange(len(targets))].argmax(axis=1)
    q, near = table[pick], best.max(axis=0)
    if said:
        said(f"{look}: the table's nearest of {n}: {near.mean():.3f}")
    if critic is not None and steps:
        goal = torch.tensor(want[inverted.astype(int), np.arange(len(targets))])
        raw = torch.tensor(np.log(np.clip(q, 0.02, 0.98) / (1.0 - np.clip(q, 0.02, 0.98)))).requires_grad_(True)
        opt = torch.optim.Adam([raw], lr=0.05)
        kept_q, kept_near = q.copy(), near.copy()
        for step in range(steps):
            m = LOOKS[look](torch.sigmoid(raw), SIZE)
            z = critic(m[:, None].expand(-1, 3, -1, -1)).cpu()
            now = (z * goal).sum(dim=1)
            at = now.detach().numpy()
            better = at > kept_near  # the best seen stands: a step that loses is not kept
            kept_q[better], kept_near[better] = torch.sigmoid(raw).detach().numpy()[better], at[better]
            opt.zero_grad()
            (1.0 - now).sum().backward()
            opt.step()
            if said and (step % 20 == 19 or step == steps - 1):
                said(f"{look}: step {step + 1} of {steps}: {float(at.mean()):.3f}")
        q, near = kept_q, kept_near
    return {"q": q, "inverted": inverted, "near": near}


def speak(critics: list, texts: list, which: list[int], look: str = "bands", table: int = 512, steps: int = 80, n_views: int = 4,
          seed: int = 0, said=None, pictures: int = 64) -> dict:  # fmt: skip
    """Each smell's knobs and two colours, found for its words and not for a target: what the gradient study does
    to a free mask (`dream.dream`: the same contrast through the same views, mirrored), done to the look's knobs.
    A table of random settings first (each smell takes the one whose picture, colourless both ways, says its words
    best among the table's), then by gradient with its colours. `q` (m, K), `colours` (m, 2, 3), `mask`,
    `pictures`."""
    import torch

    from . import dream

    rng = np.random.default_rng(seed)
    k = len(KNOBS[look])
    start = rng.uniform(0.05, 0.95, (table, k)).astype(np.float32)
    with torch.no_grad():
        score = 0.0
        for c, t in zip(critics, texts):
            z = []
            for at in range(0, table, pictures):
                m = LOOKS[look](torch.tensor(start[at : at + pictures]), SIZE)[:, None].expand(-1, 3, -1, -1)
                z.append((0.5 * (c(m) + c(1.0 - m))).cpu())
            z = torch.cat(z)
            z = torch.nn.functional.normalize(z - z.mean(dim=0, keepdim=True), dim=-1)
            score = score + z @ t[which].T.cpu()  # (table, smells)
    q0 = start[score.argmax(dim=0).numpy()]
    raw = torch.tensor(np.log(q0 / (1.0 - q0))).requires_grad_(True)
    colours = (0.5 * torch.randn(len(which), 2, 3, generator=torch.Generator().manual_seed(seed))).requires_grad_(True)
    opt = torch.optim.Adam([{"params": [raw], "lr": 0.03}, {"params": [colours], "lr": 0.05}])
    own = torch.tensor(np.repeat(which, n_views))

    def picture():
        m = LOOKS[look](torch.sigmoid(raw), SIZE)[:, None]
        c = torch.sigmoid(colours)
        return c[:, 0, :, None, None] * (1.0 - m) + c[:, 1, :, None, None] * m, m[:, 0]

    for step in range(steps):
        seen = dream.views(picture()[0], n_views, rng, flip=True)
        luma = (torch.sigmoid(colours) * torch.tensor([0.2126, 0.7152, 0.0722])).sum(dim=2)  # (m, 2)
        loss = len(critics) * 2.0 * torch.relu(0.2 - (luma[:, 0] - luma[:, 1]).abs()).mean()  # two colours as light as each other: a pattern lost
        for c, t in zip(critics, texts):
            loss = loss + dream.loss_of(c(seen), own.to(c.enc.device), t).cpu()
        opt.zero_grad()
        loss.backward()
        opt.step()
        if said and (step % 20 == 19 or step == steps - 1):
            said(f"{look}: step {step + 1} of {steps}: loss {float(loss) / len(critics):.3f}")
    with torch.no_grad():
        img, m = picture()
        return {"q": torch.sigmoid(raw).numpy(), "colours": torch.sigmoid(colours).numpy().astype(np.float32), "mask": m.numpy().astype(np.float32),
                "pictures": np.clip(img.permute(0, 2, 3, 1).numpy() * 255.0 + 0.5, 0, 255).astype(np.uint8)}  # fmt: skip


def spoken(got: dict, look: str, enc, study: str = "experience") -> dict:
    """What `speak`'s pictures say, by `enc` (an encoder that took no part), as `dream.apart` says of a free mask:
    `both` (the picture's own words among every smell's), `shape_alone` (colourless, both ways), `colour_alone`
    (its colours on another smell's mask); the elements it shows against its words'; each knob's spread over the
    smells (a knob no smell moves is not needed)."""
    from . import dream

    ps = dream.prompts(study)
    n = len(got["q"])
    made = {(i, 0): {"picture": got["pictures"][i], "mask": got["mask"][i], "colours": got["colours"][i]} for i in range(n)}
    t = dream.texts_of(enc, [p["words"] for p in ps])
    out = {"scored_by": getattr(enc, "name", ""), "look": look, "knobs": KNOBS[look], "smells": n}
    out["both"] = round(float(dream.words_of(enc.images(got["pictures"]), t).mean()), 4)
    z = enc.images(np.concatenate([grey(got["mask"]), grey(1.0 - got["mask"])])).reshape(2, n, -1).mean(axis=0)
    out["shape_alone"] = round(float(dream.words_of(z / np.linalg.norm(z, axis=1, keepdims=True), t).mean()), 4)
    dealt = coloured(np.roll(got["mask"], n // 2, axis=0), got["colours"])
    out["colour_alone"] = round(float(dream.words_of(enc.images(dealt), t).mean()), 4)
    if hasattr(enc, "texts"):
        el = dream.elements(made, enc=enc, study=study)
        out["elements"] = {k: el[k] for k in ("share", "agree", "together", "smells")}
    shape = [dream.masked(got["mask"][i], got["colours"][i]) for i in range(n)]
    out["mask"] = {k: round(float(np.mean([s[k] for s in shape])), 3) for k in ("cover", "crisp", "edge", "repeat")}
    out["q"] = {ps[i]["key"]: [round(float(v), 3) for v in got["q"][i]] for i in range(n)}
    out["knob_spread"] = {name: round(float(s), 3) for name, s in zip(KNOBS[look], got["q"].std(axis=0))}
    return out


def spoken_sheet(got: dict, look: str, path: str, per_row: int = 7, size: int = 200, study: str = "experience") -> str:
    """`speak`'s pictures, each with its smell, its words and its knobs."""
    import textwrap
    from pathlib import Path

    from PIL import Image, ImageDraw

    from . import dream

    ps = dream.prompts(study)
    n = len(got["q"])
    rows = (n + per_row - 1) // per_row
    cell_h = size + 70
    img = Image.new("RGB", (per_row * (size + 8) + 8, rows * cell_h + 8), (244, 241, 234))
    dr = ImageDraw.Draw(img)
    short = [k[:3] for k in KNOBS[look]]
    for i in range(n):
        x, y = 8 + (i % per_row) * (size + 8), 8 + (i // per_row) * cell_h
        img.paste(Image.fromarray(got["pictures"][i]).resize((size, size), Image.LANCZOS), (x, y))
        dr.text((x, y + size + 3), ps[i]["key"].upper(), fill=(31, 29, 26))
        for j, line in enumerate(textwrap.wrap(ps[i]["words"], 36)[:2]):
            dr.text((x, y + size + 15 + 12 * j), line, fill=(90, 86, 80))
        q = got["q"][i]
        dr.text((x, y + size + 41), " ".join(f"{s} {v:.1f}" for s, v in zip(short[:5], q[:5])), fill=(120, 116, 110))
        dr.text((x, y + size + 53), " ".join(f"{s} {v:.1f}" for s, v in zip(short[5:], q[5:])), fill=(120, 116, 110))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    img.save(path)
    return path


def report(made: dict, fits: dict, look: str, enc, study: str = "experience") -> dict:
    """What of the targets survives their fits, by `enc` (an encoder that took no part). `made`: the study's masks
    (`dream.run`'s, of one mode). `words`: how well a picture says its own smell's words among every smell's, the
    targets' and the fits' (in the targets' own colours); `shape`: the same colourless; `elements`: how often a fit
    shows its target's element (a seventh by chance) and the two tables' correlation."""
    from . import dream

    ps = dream.prompts(study)
    n = len(fits["q"])
    t = dream.texts_of(enc, [p["words"] for p in ps])
    target = np.stack([made[(i, 0)]["mask"] for i in range(n)])
    colours = np.stack([made[(i, 0)]["colours"] for i in range(n)])
    fitted = masks(look, fits["q"])
    fitted = np.where(fits["inverted"][:, None, None], 1.0 - fitted, fitted)  # as its target has its sides
    out = {"scored_by": enc.name if hasattr(enc, "name") else "", "look": look, "knobs": KNOBS[look], "smells": n,
           "near": round(float(fits["near"].mean()), 4)}  # fmt: skip

    def both_ways(m):
        z = enc.images(np.concatenate([grey(m), grey(1.0 - m)])).reshape(2, len(m), -1).mean(axis=0)
        return z / np.linalg.norm(z, axis=1, keepdims=True)

    zt, zf = both_ways(target), both_ways(fitted)
    out["words"] = {"target": round(float(dream.words_of(enc.images(coloured(target, colours)), t).mean()), 4),
                    "fit": round(float(dream.words_of(enc.images(coloured(fitted, colours)), t).mean()), 4)}  # fmt: skip
    out["shape"] = {"target": round(float(dream.words_of(zt, t).mean()), 4), "fit": round(float(dream.words_of(zf, t).mean()), 4)}
    if hasattr(enc, "texts"):
        names = list(dream.ELEMENTS)
        e = np.stack([enc.texts(dream.ELEMENTS[k]).mean(axis=0) for k in names])
        e = e / np.linalg.norm(e, axis=1, keepdims=True)
        a, b = zt @ e.T, zf @ e.T
        a, b = a - a.mean(axis=0), b - b.mean(axis=0)
        out["elements"] = {"agree": round(float((a.argmax(axis=1) == b.argmax(axis=1)).mean()), 3),
                           "together": round(float(np.corrcoef(a.ravel(), b.ravel())[0, 1]), 3),
                           "smells": {ps[i]["key"]: {"target": names[int(a[i].argmax())], "fit": names[int(b[i].argmax())]} for i in range(n)}}  # fmt: skip
    out["q"] = {ps[i]["key"]: [round(float(v), 3) for v in fits["q"][i]] for i in range(n)}
    spread = fits["q"].std(axis=0)
    out["knob_spread"] = {name: round(float(s), 3) for name, s in zip(KNOBS[look], spread)}
    return out


def sheet(made: dict, fits: dict, look: str, path: str, per_row: int = 7, size: int = 200, study: str = "experience") -> str:
    """Each target above its fit (in the target's colours), the fit's knobs under it."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    from . import dream

    ps = dream.prompts(study)
    n = len(fits["q"])
    target = np.stack([made[(i, 0)]["mask"] for i in range(n)])
    colours = np.stack([made[(i, 0)]["colours"] for i in range(n)])
    fitted = masks(look, fits["q"])
    fitted = np.where(fits["inverted"][:, None, None], 1.0 - fitted, fitted)
    top, low = coloured(target, colours), coloured(fitted, colours)
    rows = (n + per_row - 1) // per_row
    cell_h = 2 * size + 62
    img = Image.new("RGB", (per_row * (size + 8) + 8, rows * cell_h + 8), (244, 241, 234))
    dr = ImageDraw.Draw(img)
    short = [k[:3] for k in KNOBS[look]]
    for i in range(n):
        x, y = 8 + (i % per_row) * (size + 8), 8 + (i // per_row) * cell_h
        img.paste(Image.fromarray(top[i]).resize((size, size), Image.LANCZOS), (x, y))
        img.paste(Image.fromarray(low[i]).resize((size, size), Image.LANCZOS), (x, y + size + 4))
        dr.text((x, y + 2 * size + 8), f"{ps[i]['key'].upper()}  (near {fits['near'][i]:.2f})", fill=(31, 29, 26))
        q = fits["q"][i]
        dr.text((x, y + 2 * size + 22), " ".join(f"{s} {v:.1f}" for s, v in zip(short[:5], q[:5])), fill=(90, 86, 80))
        dr.text((x, y + 2 * size + 34), " ".join(f"{s} {v:.1f}" for s, v in zip(short[5:], q[5:])), fill=(90, 86, 80))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    img.save(path)
    return path


def knobs_sheet(look: str, path: str, steps: int = 7, size: int = 150) -> str:
    """Each knob turned from 0 to 1, the others at a middle setting: what a knob does, for a person to see."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    names = KNOBS[look]
    middle = MIDDLE
    img = Image.new("RGB", (steps * (size + 6) + 96, len(names) * (size + 6) + 6), (244, 241, 234))
    dr = ImageDraw.Draw(img)
    for r, name in enumerate(names):
        q = np.tile(np.array([middle[k] for k in names], dtype=np.float32), (steps, 1))
        q[:, r] = np.linspace(0, 1, steps)
        m = masks(look, q, size * 2)
        dr.text((6, 6 + r * (size + 6) + size // 2), name, fill=(31, 29, 26))
        for c in range(steps):
            tile = Image.fromarray(coloured(m[c : c + 1], np.array([[[0.93, 0.90, 0.84], [0.16, 0.30, 0.42]]], dtype=np.float32))[0])
            img.paste(tile.resize((size, size), Image.LANCZOS), (90 + c * (size + 6), 6 + r * (size + 6)))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    img.save(path)
    return path
