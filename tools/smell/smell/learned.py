"""A look that is learned: a mask between two colours, drawn by a small network from a code of a few numbers
(Stage 619).

What `dream.py` found: asked for the picture that says a smell's words, an encoder draws the smell's source (a
lemon's slices, a rose, coffee beans), as a crisp mask between two colours where it is given no more. None of the
eight looks can draw that: their shapes are textures. This look can: its parameters are a colour (three), a second
colour where it is given one (three), and a **code** (two numbers by default), and a small network draws the mask
from the code. It is the user's black box (parameters in, a picture out; 2026-12-20: "a mask and two colors,
background and foreground, and the mask interpolates between them ... will focus on patterns which are reasonably
possible for us"), with the box itself learned: the network that draws and the mapping from a smell to the
parameters are trained together, end to end, so that a smell's picture is the one its prompt picks among a batch's
and the prompt the one the picture picks (M4's contrast), through the encoders themselves (no surrogate: the look
is differentiable).

The mask is few numbers on purpose (a `grid` by `grid` square, 8 by 8, enlarged smoothly and cut at its middle): a
form that is large and simple, which a shader can draw from 64 numbers. What the game would hold of it: the
network's weights (some 100 thousand numbers), asked once when the smell under the cursor changes, or the code's
square drawn once into an atlas of grids.

`fit` trains on some smells; `score` asks the others, from the structure alone, by encoders that took no part.
"""

from __future__ import annotations

import json
from pathlib import Path

import numpy as np

from . import cache, e0, looks, mappings, render, space

SIDE, CODE, GRID = 64, 2, 8
FIXED = {"direction": 0.15, "cover": 0.5}  # (Stage 639) the two knobs a smell does not decide (Stage 619: two findings of
# one smell agree at 0.00 and -0.08): the direction is the overlay's one (`procedural.bands_field`), the cover a half
STEPS, BATCH = 3000, 96
TRAINED_ON = ("clip_laion",)
SCORED_BY = ("siglip2", "clip_h14")


def colour_torch(c):
    """The three colour parameters (n, 3) in 0 to 1 as sRGB (n, 3): `looks.colour_lab` and OKLab to sRGB, with a
    gradient (the chroma the screen shows at a lightness and hue is found by halvings and held still)."""
    import torch

    lightness = 0.30 + 0.65 * c[:, 0]
    d = c[:, 1:3] * 2.0 - 1.0
    share = d.abs().amax(dim=1)
    unit = d / d.norm(dim=1, keepdim=True).clamp_min(1e-6)

    def linear(lab):
        l_ = (lab[:, 0] + 0.3963377774 * lab[:, 1] + 0.2158037573 * lab[:, 2]) ** 3
        m_ = (lab[:, 0] - 0.1055613458 * lab[:, 1] - 0.0638541728 * lab[:, 2]) ** 3
        s_ = (lab[:, 0] - 0.0894841775 * lab[:, 1] - 1.2914855480 * lab[:, 2]) ** 3
        return torch.stack([4.0767416621 * l_ - 3.3077115913 * m_ + 0.2309699292 * s_,
                            -1.2684380046 * l_ + 2.6097574011 * m_ - 0.3413193965 * s_,
                            -0.0041960863 * l_ - 0.7034186147 * m_ + 1.7076147010 * s_], dim=1)  # fmt: skip

    with torch.no_grad():
        lo, hi = torch.zeros_like(lightness), torch.full_like(lightness, 0.4)
        for _ in range(9):
            mid = 0.5 * (lo + hi)
            lin = linear(torch.cat([lightness[:, None], unit * mid[:, None]], dim=1))
            ok = ((lin >= -0.0005) & (lin <= 1.0005)).all(dim=1)
            lo, hi = torch.where(ok, mid, lo), torch.where(ok, hi, mid)
    lin = linear(torch.cat([lightness[:, None], unit * (lo * share)[:, None]], dim=1)).clamp(1e-6, 1.0)
    return torch.where(lin <= 0.0031308, 12.92 * lin, 1.055 * lin ** (1.0 / 2.4) - 0.055)


def _module():
    import torch

    class Print(torch.nn.Module):
        """Parameters (n, P) in 0 to 1 to pictures (n, 3, side, side): P = 3 (the foreground's colour) + 3 (the
        background's, where `two`) + `code`. The code goes in as itself and as waves of it (so a small step of the
        code can be another mask), through two layers to a `grid` by `grid` square of numbers, which is enlarged
        smoothly to the picture and cut at its middle (a sigmoid): a mask of `grid` squared numbers can only be
        large and simple (the user, 2026-12-20: "some regularization which prefers simpler forms"; 8 is
        `dream.CUT`'s four cycles across the picture)."""

        def __init__(self, code: int = CODE, two: bool = False, grid: int = GRID, waves: int = 4, side: int = SIDE):
            super().__init__()
            self.code, self.two, self.waves, self.side, self.grid = code, two, waves, side, grid
            self.P = 3 + (3 if two else 0) + code
            self.start = torch.nn.Sequential(torch.nn.Linear(code * (1 + 2 * waves), 256), torch.nn.SiLU(), torch.nn.Linear(256, 256), torch.nn.SiLU(),
                                             torch.nn.Linear(256, grid * grid))  # fmt: skip
            self.bg = torch.nn.Parameter(torch.tensor(render.GREY, dtype=torch.float32), requires_grad=False)

        def numbers(self, code):
            """The mask's own numbers (n, grid, grid), before they are enlarged and cut."""
            c = code * 2.0 - 1.0
            w = torch.cat([c] + [f(np.pi * (2**k) * c) for k in range(self.waves) for f in (torch.sin, torch.cos)], dim=1)
            return self.start(w).reshape(len(code), self.grid, self.grid)

        def mask(self, code):
            x = self.numbers(code)[:, None]
            return torch.sigmoid(torch.nn.functional.interpolate(x, size=(self.side, self.side), mode="bicubic", align_corners=False))

        def forward(self, params):
            fg = colour_torch(params[:, 0:3])
            bg = colour_torch(params[:, 3:6]) if self.two else self.bg.expand(len(params), 3)
            m = self.mask(params[:, self.P - self.code :])
            return bg[:, :, None, None] * (1.0 - m) + fg[:, :, None, None] * m

    return Print


def _bands():
    import torch

    from . import procedural

    class Bands(torch.nn.Module):
        """`procedural.bands` as a look: P = 3 (the foreground's colour) + 3 (the background's) + its nine knobs.
        Nothing of it is learned: only the mapping to its parameters is. `floor`: what the two colours' lightness
        coming nearer than a quarter of the parameter's range costs (a pattern of two colours as light as each
        other is lost to an eye that tells no hue)."""

        two, floor = True, 2.0

        def __init__(self, side: int | None = None, fixed: dict | None = None, edge: str | None = None):
            """`fixed` (Stage 639): knobs a smell does not decide, each held at a value (a name to it); the
            parameters are then the two colours and the other knobs, in their order. `edge` (Stage 659, tried):
            none, the research's soft pictures; "sharp", the finding sees the edge a pixel wide, as the game draws
            it; "learned", the edge's softness (set before the morph) a number of each row's own, its last
            (`procedural.soft_of`); "two", that and the softness laid on after the morph (`procedural.edge`). Any
            is drawn at the encoder's own size, where a pixel is the pixel it is scored at (`side`: the finding's
            pictures' side, to tell the edge's part from the size's; none: 112, and 224 with an edge)."""
            super().__init__()
            self.side, self.fixed, self.edge = side or (224 if edge else 112), dict(fixed or {}), edge
            names = procedural.KNOBS["bands"]
            assert set(self.fixed) <= set(names) and edge in (None, "sharp", "learned", "two")
            self.free = [k for k, name in enumerate(names) if name not in self.fixed]
            self.own = {"learned": 1, "two": 2}.get(edge, 0)  # the edge's own numbers, a row's last: its softness set before the morph, and laid on after it
            self.code = len(self.free) + self.own
            self.P = 6 + self.code

        def knobs(self, code):
            """The look's nine knobs (n, 9) of the free ones (n, code); with a learned edge its softness after them."""
            if not self.fixed and not self.own:
                return code
            names = procedural.KNOBS["bands"]
            at = {k: j for j, k in enumerate(self.free)}
            nine = [code[:, at[k]] if k in at else torch.full_like(code[:, 0], float(self.fixed[names[k]])) for k in range(len(names))]
            return torch.stack(nine + [code[:, len(self.free) + j] for j in range(self.own)], dim=1)

        def mask(self, code, size: int | None = None):
            return procedural.bands(self.knobs(code), size or self.side, sharp=True if self.edge == "sharp" else None)[:, None]

        def at(self, params, size: int):
            fg, bg = colour_torch(params[:, 0:3]), colour_torch(params[:, 3:6])
            m = self.mask(params[:, 6:], size)
            return bg[:, :, None, None] * (1.0 - m) + fg[:, :, None, None] * m

        def forward(self, params):
            return self.at(params, self.side)

    return Bands


def look(code: int = CODE, two: bool = False, kind: str = "print", **more):
    """The look trained through: "print", a mask learned with the mapping; "bands", `procedural.bands`, fixed."""
    return _bands()(side=more.get("side"), fixed=more.get("fixed"), edge=more.get("edge")) if kind == "bands" else _module()(code, two, **more)


def views(img, rng: np.random.Generator, size: int, noise: float = 0.02):
    """One look at each picture, at the encoder's size: a random part of it (0.75 to 1 of its side), turned up to
    10 degrees, **mirrored half the time**, a little noise. Where the look leaves the picture, its edge goes on.
    Mirrored: what `dream.py`'s pictures showed is that an encoder reads lettering ("COFFEE" written into coffee's
    picture); a thing drawn says the same mirrored and a word does not, so a mask is paid for the thing."""
    import torch

    n = len(img)
    scale = rng.uniform(0.75, 1.0, n)
    angle = np.radians(rng.uniform(-10, 10, n))
    shift = rng.uniform(-1, 1, (n, 2)) * (1.0 - scale)[:, None]
    flip = np.where(rng.random(n) < 0.5, -1.0, 1.0)
    theta = np.zeros((n, 2, 3), dtype=np.float32)
    theta[:, 0, 0], theta[:, 0, 1], theta[:, 0, 2] = flip * scale * np.cos(angle), -scale * np.sin(angle), shift[:, 0]
    theta[:, 1, 0], theta[:, 1, 1], theta[:, 1, 2] = scale * np.sin(angle), scale * np.cos(angle), shift[:, 1]
    grid = torch.nn.functional.affine_grid(torch.tensor(theta, device=img.device), [n, 3, size, size], align_corners=False)
    out = torch.nn.functional.grid_sample(img, grid, mode="bilinear", padding_mode="border", align_corners=False)
    return (out + noise * torch.randn(out.shape, device=img.device)).clamp(0, 1)


class Learned:
    """A trained look with its mapping: `params` of smells, `pictures` of parameters."""

    def __init__(self, reduce, net, drawn, config: dict):
        self.reduce, self.net, self.look, self.config = reduce, net, drawn, config

    def _in(self, x, irritant):
        import torch

        g = np.nan_to_num(np.asarray(irritant, dtype=np.float32), nan=0.0)[:, None]
        return torch.tensor(np.column_stack([x, g]).astype(np.float32))

    def params(self, q: np.ndarray, irritant: np.ndarray) -> np.ndarray:
        import torch

        with torch.no_grad():
            return torch.sigmoid(self.net.cpu()(self._in(self.reduce(q), irritant))).numpy().astype(np.float32)

    def params_at(self, x: np.ndarray, irritant: np.ndarray) -> np.ndarray:
        """The parameters of points already in the reducer's own space (`x`: (n, K); what `relatives` gives)."""
        import torch

        with torch.no_grad():
            return torch.sigmoid(self.net.cpu()(self._in(np.asarray(x, dtype=np.float32), irritant))).numpy().astype(np.float32)

    def pictures(self, params: np.ndarray, size: int = 224, batch: int = 256) -> np.ndarray:
        """Parameters (n, P) as pictures (n, size, size, 3) of bytes: the mask at its own side, then enlarged."""
        import torch

        out = []
        self.look.cpu()
        with torch.no_grad():
            for i in range(0, len(params), batch):
                p = torch.tensor(np.asarray(params[i : i + batch], dtype=np.float32))
                if hasattr(self.look, "at"):  # a procedure draws at any size
                    img = self.look.at(p, size)
                else:
                    img = torch.nn.functional.interpolate(self.look(p), size=(size, size), mode="bilinear", align_corners=False)
                out.append((img.permute(0, 2, 3, 1).numpy() * 255.0 + 0.5).clip(0, 255).astype(np.uint8))
        return np.concatenate(out)


def _contrast(seen, want, temperature: float = 0.07):
    import torch

    v = torch.nn.functional.normalize(seen - seen.mean(dim=0, keepdim=True), dim=1)
    logits = v @ want.T / temperature
    target = torch.arange(len(v), device=v.device)
    return 0.5 * (torch.nn.functional.cross_entropy(logits, target) + torch.nn.functional.cross_entropy(logits.T, target))


def _where(drawn, critics: list):
    """Where a look's pictures are drawn in training: a procedure's (nothing of it learned) where the first critic
    lives, so the picture and its views are the GPU's work too (a step 0.73 s to 0.52 s); a learned look's on the
    processor, with its weights."""
    enc = getattr(critics[0], "enc", None) if critics else None
    return enc.device if hasattr(drawn, "at") and enc is not None else "cpu"


def _range(drawn, critic, qs, rng: np.random.Generator, n: int = 256) -> tuple[float, float, float]:
    """The tell term's scales: how far apart two settings of the look dealt at random are by the critic's eye
    (1 less the cosine of their pictures' vectors, the mean over `n` settings' pairs) colourless, how far apart two
    of the smells are (the same of their points, over `n` of them), and the first again of whole pictures."""
    import torch

    with torch.no_grad():
        where = _where(drawn, [critic])
        code = torch.tensor(rng.uniform(0.05, 0.95, (n, drawn.code)).astype(np.float32))
        z = torch.cat([critic(views(drawn.mask(code[at : at + 64].to(where)).expand(-1, 3, -1, -1), rng, critic.size)).cpu() for at in range(0, n, 64)])
        whole = torch.cat([code.new_tensor(rng.uniform(0.05, 0.95, (n, 6)).astype(np.float32)), code], dim=1)
        zw = torch.cat([critic(views(drawn(whole[at : at + 64].to(where)), rng, critic.size)).cpu() for at in range(0, n, 64)])
        off = ~torch.eye(n, dtype=torch.bool)
        some = qs[torch.tensor(rng.choice(len(qs), min(n, len(qs)), replace=False))]
        off_q = ~torch.eye(len(some), dtype=torch.bool)
        return float((1.0 - z @ z.T)[off].mean()), float((1.0 - some @ some.T)[off_q].mean()), float((1.0 - zw @ zw.T)[off].mean())


def _net(P: int, linear: bool = False):
    """The mapping, a smell's reduced point and its irritancy to the look's parameters (before their sigmoid): one
    hidden layer of 128, or with `linear` no hidden layer (each parameter a weighted sum of the point's parts)."""
    import torch

    if linear:
        return torch.nn.Sequential(torch.nn.Linear(mappings.K + 1, P))
    return torch.nn.Sequential(torch.nn.Linear(mappings.K + 1, 128), torch.nn.SiLU(), torch.nn.Linear(128, P))


def found(drawn, critics: list, ts: list, which: np.ndarray, rng: np.random.Generator, table: int = 512, steps: int = 80, chunk: int = 96,
          said=None) -> np.ndarray:  # fmt: skip
    """The look's parameters (m, P) found for each of the smells `which` by its own words and no mapping (what
    `procedural.speak` does, in the look's own parameters): the knobs start at the one of a table of random
    settings whose colourless picture says the smell's words best, then knobs and colours go by gradient through
    the mapping's own contrast, a chunk of smells at a time. A picture and its two sides changed over are one
    picture to the eye; here the lighter colour is always the foreground's, so one smell has one answer."""
    import torch

    assert hasattr(drawn, "at") and not getattr(drawn, "fixed", None), "a look of a procedure's, every knob free"
    P, code = drawn.P, drawn.code
    where = _where(drawn, critics)
    start = rng.uniform(0.05, 0.95, (table, code)).astype(np.float32)
    with torch.no_grad():
        score = 0.0
        for c, t in zip(critics, ts):
            z = []
            for at in range(0, table, 64):
                m = drawn.mask(torch.tensor(start[at : at + 64]), c.size).expand(-1, 3, -1, -1)
                z.append((0.5 * (c(m) + c(1.0 - m))).cpu())
            z = torch.cat(z)
            z = torch.nn.functional.normalize(z - z.mean(dim=0, keepdim=True), dim=1)
            score = score + z @ t[which].T  # (table, m)
    knobs = start[score.argmax(dim=0).numpy()]
    out = []
    for at in range(0, len(which), chunk):
        sel = which[at : at + chunk]
        first = np.column_stack([np.tile([0.75, 0.5, 0.5, 0.35, 0.5, 0.5], (len(sel), 1)) + rng.normal(0, 0.05, (len(sel), 6)), knobs[at : at + chunk]])
        first = np.clip(first, 0.03, 0.97).astype(np.float32)
        raw = torch.tensor(np.log(first / (1.0 - first))).requires_grad_(True)
        opt = torch.optim.Adam([raw], lr=0.05)
        for step in range(steps):
            params = torch.sigmoid(raw)
            img = drawn(params.to(where))
            loss = len(critics) * getattr(drawn, "floor", 0.0) * torch.relu(0.25 - (params[:, 0] - params[:, 3]).abs()).mean()
            for c, t in zip(critics, ts):
                z = c(torch.cat([views(img, rng, c.size), views(img, rng, c.size)]))
                want = torch.cat([t[sel], t[sel]]).to(z.device)
                loss = loss + _contrast(z, want).cpu()
            opt.zero_grad()
            loss.backward()
            opt.step()
            if said and (step % 20 == 19 or step == steps - 1):
                said(f"found for {at} to {at + len(sel) - 1} of {len(which)}: step {step + 1} of {steps}: loss {float(loss.detach()) / len(critics):.3f}")
        out.append(torch.sigmoid(raw).detach().numpy())
    out = np.concatenate(out)
    over = out[:, 0] < out[:, 3]  # the darker colour as the foreground: the same picture with its sides changed over
    out[over] = np.column_stack([out[over, 3:6], out[over, 0:3], out[over, 6 : P - 1], 1.0 - out[over, P - 1 :]])
    return out


class Found:
    """A table of looks found row by row, no mapping (Stage 639): `ids` and their `rows` (n, P). What `tell` asks
    of a mapping it asks of this: a row's look is its own, and a mixture's is its parts' parameters blended
    (before their sigmoid), which is what the game does with a table."""

    def __init__(self, ids: list[str], rows: np.ndarray, drawn=None, config: dict | None = None):
        self.ids, self.rows, self.config = list(ids), np.asarray(rows, dtype=np.float32), dict(config or {})
        self.look = drawn or look(kind="bands", fixed=self.config.get("fixed"), edge=self.config.get("edge"))

    def of(self, ids: list[str]) -> np.ndarray:
        at = {i: k for k, i in enumerate(self.ids)}
        return self.rows[[at[i] for i in ids]]

    def blended(self, a: str, b: str, w: np.ndarray) -> np.ndarray:
        """The parameters along the way from row `a` to row `b` (`w`: 0 the first, 1 the second)."""
        pa, pb = (np.clip(self.of([i])[0], 1e-4, 1 - 1e-4) for i in (a, b))
        la, lb = np.log(pa / (1 - pa)), np.log(pb / (1 - pb))
        z = (1.0 - w[:, None]) * la + w[:, None] * lb
        return (1.0 / (1.0 + np.exp(-z))).astype(np.float32)

    def pictures(self, params: np.ndarray, size: int = 224, batch: int = 256) -> np.ndarray:
        return Learned.pictures(self, params, size, batch)


NOTHING = {"curl": 0.0, "wiggle": 0.0, "breakup": 0.0, "rough": 0.0, "soft before": 0.0, "soft after": 0.0}  # (Stage 659) the numbers of
# a look's form that have a nothing, and where it is. The others of the form (the scale, the teeth and their shape, the
# cover) have a least and a most and no nothing; and the colours pay nothing (the user, 2026-12-21: "Don't apply the
# normalization on colors, only on shape knobs")


def numbers_of(drawn) -> list[str]:
    """The names of a row's numbers, in their order: the two colours, the look's free knobs, the edge's own."""
    from . import procedural

    return PARTS + [procedural.KNOBS["bands"][k] for k in drawn.free] + ["soft before", "soft after"][: getattr(drawn, "own", 0)]


def found_together(drawn, critics: list, ts: list, qs, rng: np.random.Generator, steps: int = 240, tell: float = 2.0, table: int = 512,
                   frozen: tuple | None = None, most: int = 96, said=None, scales: tuple | None = None, first: np.ndarray | None = None,
                   rate: float = 0.05, pin: dict | None = None, l1: float = 0.0) -> np.ndarray:  # fmt: skip
    """The look's parameters (n, P) of `n` smells found **together and with no mapping** (the user, 2026-12-20:
    "shouldn't we just optimize against the judge gradient directly for each compound individually? ... not
    relying on the weak mapping capabilities"): every smell's fifteen numbers are free, and go by gradient through
    the critics so that each picture picks its own words among the others' (`ts`: a critic's prompt vectors (n, d)
    each, centred, unit; the mapping's own contrast) and, with `tell`, so that looks lie as far apart as their
    smells do, colourless and whole (`qs`: the smells' points (n, d), centred, unit; `fit`'s term). Together,
    because a smell found alone is a third its dice in its knobs (Stage 619: two findings of one smell agree at
    0.30): the second term is what keeps alike smells alike and puts different ones apart.

    They start as `found`'s do (each at the one of a table of random settings whose colourless picture says its
    words best). `frozen` (their parameters (m, P), their prompt vectors a critic, their points): rows that are
    already in the table. They are drawn at every step and take part in both terms, and are not changed: **a
    compound added later is found against the table as it stands, and no row of it moves.** Up to `most`
    pictures a step: every row being found and as many of the frozen ones as fit, dealt anew each step; where
    they do not all fit (Stage 654), half of them are dealt from the frozen rows whose smells are nearest the rows
    being found (each one's eight nearest): those are the looks a new one must lie beside, and dealt evenly from
    hundreds they would come up once in many steps. `scales`: the term's three (`_range`'s), for a table found a
    part at a time, so every part is held to the same ones. `first` (Stage 659): the rows they start from in
    place of the random settings (several starts' middle, to be polished), at the step `rate`. `pin` (Stage 659's
    ablation): numbers every row has the same, a column of the row to its value: the finding does without them,
    and the rows keep their shape. `l1` (the user, 2026-12-21: "L1 normalization on the parameter space, such
    that parameters are encouraged to be zeroed out if they have no important role to play"): what a row pays for
    each number of its form that has a nothing, by how far it is from it (`NOTHING`: a swirl, a swing, a breakup, a
    roughness or a softness of none; the colours pay nothing); a number a smell's words do not ask for then comes to rest at
    nothing, not wherever its start left it."""
    import torch

    assert hasattr(drawn, "at"), "a look of a procedure's"
    P, code, n = drawn.P, drawn.code, len(qs)
    assert n <= most, "so many rows are found a part at a time, the rest frozen"
    where = _where(drawn, critics)
    qs = torch.as_tensor(np.asarray(qs, dtype=np.float32))
    ts = [torch.as_tensor(np.asarray(t, dtype=np.float32)) for t in ts]
    start = rng.uniform(0.05, 0.95, (table, code)).astype(np.float32)
    if getattr(drawn, "own", 0):
        start[:, len(drawn.free) :] = 0.03  # every row starts with its edge a pixel wide, as the game draws it today
    with torch.no_grad():
        score = 0.0
        for c, t in zip(critics, ts):
            z = []
            for at in range(0, table, 64):
                m = drawn.mask(torch.tensor(start[at : at + 64]).to(where), c.size).expand(-1, 3, -1, -1)
                z.append((0.5 * (c(m) + c(1.0 - m))).cpu())
            z = torch.cat(z)
            z = torch.nn.functional.normalize(z - z.mean(dim=0, keepdim=True), dim=1)
            score = score + z @ t.T  # (a look with a knob held: `mask` takes the free ones)
    given = first
    first = np.column_stack([np.tile([0.75, 0.5, 0.5, 0.35, 0.5, 0.5], (n, 1)) + rng.normal(0, 0.05, (n, 6)), start[score.argmax(dim=0).numpy()]])
    first = first if given is None else np.asarray(given, dtype=np.float32)
    first = np.clip(first, 0.03, 0.97).astype(np.float32)
    raw = torch.tensor(np.log(first / (1.0 - first))).requires_grad_(True)
    held = None
    if frozen is not None and len(frozen[0]):
        held = (torch.tensor(np.asarray(frozen[0], dtype=np.float32)), [torch.as_tensor(np.asarray(t, dtype=np.float32)) for t in frozen[1]],
                torch.as_tensor(np.asarray(frozen[2], dtype=np.float32)))  # fmt: skip
    wide = (scales or _range(drawn, critics[0], torch.cat([qs, held[2]]) if held else qs, rng)) if tell else None
    beside = None
    if held and len(held[0]) > most - n:
        beside = np.unique(torch.topk(qs @ held[2].T, min(8, len(held[0])), dim=1).indices.numpy())
    if said and tell:
        said(f"the tell term's scales: two random looks {wide[0]:.3f} apart colourless and {wide[2]:.3f} whole, two smells {wide[1]:.3f} apart")
    opt = torch.optim.Adam([raw], lr=rate)
    sched = torch.optim.lr_scheduler.CosineAnnealingLR(opt, max(steps, 1), eta_min=0.1 * rate)
    nothing, paid = torch.zeros(P), torch.zeros(P)
    if l1:
        for col, name in enumerate(numbers_of(drawn)):
            if name in NOTHING:
                nothing[col], paid[col] = NOTHING[name], 1.0
    pinned = torch.zeros(P, dtype=torch.bool)
    pins = torch.zeros(P)
    for col, value in (pin or {}).items():
        pinned[col], pins[col] = True, float(value)
    for step in range(steps):
        params = torch.sigmoid(raw)
        if pin:
            params = torch.where(pinned[None], pins[None], params)
        every, points, wants = params, qs, ts
        if held:
            if beside is None:
                some = torch.tensor(rng.choice(len(held[0]), min(len(held[0]), most - n), replace=False))
            else:
                near = rng.choice(beside, min(len(beside), (most - n) // 2), replace=False)
                rest = np.setdiff1d(np.arange(len(held[0])), near)
                some = torch.tensor(np.concatenate([near, rng.choice(rest, most - n - len(near), replace=False)]))
            every = torch.cat([params, held[0][some]])
            points = torch.cat([qs, held[2][some]])
            wants = [torch.cat([t, h[some]]) for t, h in zip(ts, held[1])]
        img = drawn(every.to(where))
        loss = len(critics) * getattr(drawn, "floor", 0.0) * torch.relu(0.25 - (params[:, 0] - params[:, 3]).abs()).mean()
        if l1:
            loss = loss + len(critics) * l1 * ((params - nothing[None]).abs() * paid[None]).sum(dim=1).mean()
        off = ~torch.eye(len(every), dtype=torch.bool)
        mine = torch.zeros(len(every), len(every), dtype=torch.bool)
        mine[:n] = True  # the pairs a row being found is of: two frozen rows' distance is nobody's to change
        mine = (mine | mine.T) & off
        apart = None if not tell else (1.0 - points @ points.T) / wide[1]
        for k, (c, t) in enumerate(zip(critics, wants)):
            z = c(torch.cat([views(img, rng, c.size), views(img, rng, c.size)]))
            loss = loss + _contrast(z, torch.cat([t, t]).to(z.device)).cpu()
            if tell and k == 0:
                za = z[: len(every)]
                loss = loss + len(critics) * tell * ((((1.0 - za @ za.T).cpu() / wide[2] - apart)[mine]) ** 2).mean()
                grey = drawn.mask(every[:, 6:].to(where)).expand(-1, 3, -1, -1)
                zm = c(views(grey, rng, c.size))
                loss = loss + len(critics) * tell * ((((1.0 - zm @ zm.T).cpu() / wide[0] - apart)[mine]) ** 2).mean()
        opt.zero_grad()
        loss.backward()
        opt.step()
        sched.step()
        if said and (step % 40 == 39 or step == steps - 1):
            said(f"found together, {n} rows{f' against {len(held[0])} frozen' if held else ''}: step {step + 1} of {steps}: loss {float(loss.detach()) / len(critics):.3f}")
    out = torch.sigmoid(raw).detach().numpy()
    from . import procedural

    for col, value in (pin or {}).items():
        out[:, col] = float(value)
    cover = procedural.KNOBS["bands"].index("cover")
    if pin:
        pass  # pinned numbers stay where they are pinned: the two colours are not changed over
    elif cover in drawn.free or abs(float(drawn.fixed.get("cover", 0.5)) - 0.5) < 1e-9:
        over = out[:, 0] < out[:, 3]  # the darker colour as the foreground: the same picture with its sides changed over
        fg, bg = out[over, 0:3].copy(), out[over, 3:6].copy()
        out[over, 0:3], out[over, 3:6] = bg, fg
        if cover in drawn.free:
            at = 6 + drawn.free.index(cover)
            out[over, at] = 1.0 - out[over, at]
    return out.astype(np.float32)


def found_by_parts(drawn, critics: list, ts: list, qs, rows: np.ndarray, done: np.ndarray, order: np.ndarray, rng: np.random.Generator,
                   part: int = 64, steps: int = 240, tell: float = 8.0, most: int = 96, scales: tuple | None = None, table: int = 512,
                   until=None, kept=None, said=None, l1: float = 0.0, polish: float = 0.0) -> tuple[np.ndarray, np.ndarray]:  # fmt: skip
    """A table too wide for one finding (Stage 654: `found_together` draws at most `most` pictures a step), found
    **a part at a time, each part against every row found before it** (frozen: no row found moves, as a compound
    added later moves none). `rows` (n, P) and `done` (n,): the rows found already (the lab's own first); `order`:
    the rows' turn (those done are passed over), so a finding stopped and taken up again goes on as it would
    have. `part`: how many rows a part finds. `until()`: true when the time is up, asked between parts;
    `kept(rows, done)`: called after each part, so a stopped finding loses a part at most. The rows and which of
    them are done. `l1`: `found_together`'s. `polish` (Stage 659: several starts' middle, polished): every row is
    in `rows` already; a part's rows start from their own numbers at the step `polish`, against **every other
    row** as it then stands, and `done` says which have had their turn."""
    rows, done = np.array(rows, dtype=np.float32), np.array(done, dtype=bool)
    todo = [int(k) for k in order if not done[k]]
    for at in range(0, len(todo), part):
        if until is not None and until():
            break
        new, old = np.array(todo[at : at + part]), np.flatnonzero(done)
        if polish:
            old = np.setdiff1d(np.arange(len(rows)), new)
        frozen = (rows[old], [t[old] for t in ts], qs[old]) if len(old) else None
        if said:
            said(f"part {at // part + 1} of {-(-len(todo) // part)}: {len(new)} rows against {len(old)} found")
        rows[new] = found_together(drawn, critics, [t[new] for t in ts], qs[new], rng, steps, tell, table, frozen, most, said, scales,
                                   first=rows[new] if polish else None, rate=polish or 0.05, l1=l1)
        done[new] = True
        if kept is not None:
            kept(rows, done)
    return rows, done


def middle_of(rows: np.ndarray, how: str = "medoid") -> tuple[np.ndarray, np.ndarray]:
    """One table of several starts' (Stage 659; the user's design, 2026-12-21: "several findings from different
    random starts and their L1 centroid", so that a start gone astray is ignored). `rows`: (starts, n, P), every
    start's rows in one order. `medoid` (chosen: inbox question 107): of a row's findings, **the one with the least
    summed L1 distance to the others**, row by row: the L1 centre held to what a finding made. `median`: the point
    of least summed L1 distance anywhere, number by number: a look no start found (measured: it loses the
    recognition, TDD 659 section 4). Also which start each row is of (-1: none)."""
    rows = np.asarray(rows, dtype=np.float32)
    assert rows.ndim == 3 and len(rows) >= 1
    if how == "median":
        return np.median(rows, axis=0).astype(np.float32), np.full(rows.shape[1], -1)
    assert how == "medoid", how
    far = np.abs(rows[:, None] - rows[None, :]).sum(axis=3)  # (starts, starts, n)
    which = far.sum(axis=1).argmin(axis=0)
    return rows[which, np.arange(rows.shape[1])], which


def agree(a: np.ndarray, b: np.ndarray) -> dict:
    """How far two tables of the same rows agree: each number's correlation over the rows (before its sigmoid),
    by part; and how often a row is nearer its own row of the other table than another's (L1)."""
    logit = lambda p: np.log(np.clip(p, 1e-4, 1 - 1e-4) / (1 - np.clip(p, 1e-4, 1 - 1e-4)))  # noqa: E731
    za, zb = logit(np.asarray(a, dtype=np.float64)), logit(np.asarray(b, dtype=np.float64))
    with np.errstate(invalid="ignore", divide="ignore"):
        r = np.array([np.corrcoef(za[:, k], zb[:, k])[0, 1] for k in range(za.shape[1])])
    far = np.abs(za[:, None, :] - zb[None, :, :]).sum(axis=2)
    own = np.diag(far)
    out = {"colours": float(np.nanmean(r[:6])), "knobs": float(np.nanmean(r[6:14])), "each": [round(float(v), 3) for v in r],
           "nearer": float(np.mean([(own[i] < np.delete(far[i], i)).mean() for i in range(len(own))]))}  # fmt: skip
    if za.shape[1] > 14:
        out["softnesses"] = float(np.nanmean(r[14:]))
    return out


def found_keep(model: Found, name: str) -> str:
    """A found table in the cache (numbers and names alone)."""
    path = cache.made("learned", f"table_{name}.npz")
    np.savez(path, ids=np.array(model.ids), rows=model.rows, config=np.array(json.dumps(model.config)))
    return str(path)


def found_table(name: str) -> Found | None:
    path = cache.made("learned", f"table_{name}.npz")
    if not path.exists():
        return None
    z = np.load(path, allow_pickle=False)
    return Found(z["ids"].tolist(), z["rows"], config=json.loads(str(z["config"])))


def fit(q: np.ndarray, irritant: np.ndarray, texts: list[np.ndarray], critics: list, code: int = CODE, two: bool = False,
        steps: int = STEPS, batch: int = BATCH, seed: int = 0, shuffle: bool = False, said=None, kinds: list | None = None,
        linear: bool = False, warm: int = 0, names: list[str] | None = None, store=None, part=None, until: float | None = None,
        tell: float = 0.0, **more) -> Learned:  # fmt: skip
    """The look and the mapping trained together on smells (`q`: their points; `texts`: an array of their prompts'
    vectors a critic, centred on their mean; `critics`: pictures (n, 3, size, size) to unit vectors, each with a
    `size`). `shuffle`: the prompts dealt to other smells, the zero. A quarter of a batch are half-and-half
    mixtures, as M4's. `kinds` (a critic's `dream.kinds_of` each): the term against depiction, every picture to be
    abstract by every critic. The look and the mapping are small and stay on the processor; a critic takes its
    pictures where it lives. `linear`: the mapping with no hidden layer (`_net`). `warm`: so many of the smells,
    spread over the space, are first given parameters found for their words alone (`found`) and the mapping is
    taught those before the training (as a ridge of them says every smell's, not the found ones by heart): from
    where it starts, every knob at its middle, the colours pay at once and the knobs' ground is bumpy, so a mapping
    may never leave the middle. `store` (a path) with `names` (each
    smell's own, its structure's spelling): the found parameters are kept there by name and taken from there, so
    another mapping, or another space's, is taught the same ones without the encoders (with `steps` 0, taught and
    nothing more). `until` (a moment of `time.monotonic`): a run that may hold the GPU so long and no longer stops
    there with what it has, the found parameters in `store` chunk by chunk and the training in `part` (a path: the
    mapping, the look, the optimiser and the dice at a step), and the model it returns says so (`unfinished`); the
    next run with the same `part` goes on from there (not to the bit what one unbroken run gives: the pictures'
    views are dealt by the dice of the process too).

    `tell` (Stage 639; the user, 2026-12-20: "The most important thing is for the player to be able to distinguish
    different smells"): the weight of a term so that **looks spread as smells do**. The contrast alone is met by
    the two colours (Stage 619: the knobs' spread 0.06 to 0.19 of their range), so a smell's shape says nearly
    nothing and an eye that tells no hue is told nothing; and the colours themselves keep to a part of their range
    (0.07 to 0.18: the lab's smells' nearest colours are under two just-noticeable differences apart,
    `tell.same_to_the_eye`). The term asks, of every two smells of a batch, that their pictures be as far apart
    as the smells are, **twice: colourless** (the mask alone, by the first critic's eye, through the same views)
    **and whole** (the views the contrast already looks at): the distance between two smells' points (1 less
    their cosine) over the mean such distance, times the mean distance between two settings of the look dealt at
    random (the look's own range, by the same eye; measured once). Its square miss, in that range's units. Alike
    smells are asked to look alike (the user: "Alike may look alike"): nothing is pushed apart that is not
    apart."""
    import time

    from . import dream

    import torch

    def late() -> bool:
        return until is not None and time.monotonic() > until

    torch.manual_seed(seed)
    rng = np.random.default_rng(seed)
    reduce = mappings.Reduce().fit(q)
    drawn = look(code, two, **more)
    net = _net(drawn.P, linear)
    model = Learned(reduce, net, drawn, {"code": code, "two": two, "steps": steps, "batch": batch, "seed": seed, "shuffle": shuffle} | more
                    | ({"linear": True} if linear else {}) | ({"warm": warm} if warm else {}) | ({"tell": tell} if tell else {}))  # fmt: skip
    model.unfinished = None
    xs = model._in(reduce(q), irritant)
    deal = rng.permutation(len(q)) if shuffle else np.arange(len(q))
    ts = [torch.tensor(mappings._unit(t[deal]).astype(np.float32)) for t in texts]
    n = len(xs)
    qs = torch.tensor(mappings._unit(np.asarray(q, dtype=np.float32) - np.asarray(q, dtype=np.float32).mean(axis=0)))
    wide = None  # the tell term's two scales: the look's own range by the critic's eye, the smells' mean distance
    if warm:
        have = {}
        if store is not None and names is not None and store.exists():
            z = np.load(store, allow_pickle=False)
            have = dict(zip(z["names"].tolist(), z["params"]))
        known = [i for i in range(n) if names is not None and names[i] in have]
        which = np.array(known[:warm]) if len(known) >= warm else spread(xs.numpy()[:, :8], warm, seed)
        key = (lambda i: names[i]) if names is not None else str
        missing = np.array([i for i in which if key(i) not in have], dtype=int)
        for at in range(0, len(missing), 96):  # a chunk of smells at a time, each chunk kept as it is found
            if late():
                model.unfinished = f"the found parameters of {at} of {len(missing)} smells"
                return model
            some = missing[at : at + 96]
            for i, got in zip(some, found(drawn, critics, ts, some, rng, said=said)):
                have[key(i)] = got
            if store is not None and names is not None:
                np.savez(store, names=np.array(list(have)), params=np.stack(list(have.values())).astype(np.float32))
        goal = torch.tensor(np.stack([have[key(i)] for i in which]).astype(np.float32))
        model.found = (which, goal.numpy())
        # Taught the found parameters themselves, a mapping of 6,000 weights learns 384 smells by heart (off by 0.02
        # of a parameter's range on them, worse than their mean on others: `told`), for a finding is half the
        # start's and not the smell's. So a ridge is fitted to them (its strength by leave-one-out: what of them a
        # point tells and no more) and the mapping is taught the ridge's answers over every training smell.
        from sklearn.linear_model import RidgeCV

        g = goal.numpy().clip(0.02, 0.98)
        ridge = RidgeCV(alphas=np.logspace(-2, 5, 22)).fit(xs[which].numpy(), np.log(g / (1.0 - g)))
        smooth = torch.sigmoid(torch.tensor(ridge.predict(xs.numpy()).astype(np.float32)))
        first = torch.optim.Adam(net.parameters(), lr=3e-3)
        for step in range(800):
            miss = ((torch.sigmoid(net(xs)) - smooth) ** 2).mean()
            first.zero_grad()
            miss.backward()
            first.step()
        if said:
            away = float(((smooth[which] - goal) ** 2).mean()) ** 0.5
            said(f"taught {warm} smells' found parameters, as a ridge of them says every smell's: off the ridge by {float(miss.detach()) ** 0.5:.3f} of a "
                 f"parameter's range, the ridge off the found by {away:.3f}")  # fmt: skip
    where = _where(drawn, critics)
    opt = torch.optim.AdamW(list(net.parameters()) + [w for w in drawn.parameters() if w.requires_grad], lr=1e-3, weight_decay=1e-4)
    sched = torch.optim.lr_scheduler.CosineAnnealingLR(opt, max(steps, 1), eta_min=1e-4)
    begin = 0
    if part is not None and Path(part).exists():  # a run stopped at its time: on from its step
        was = torch.load(part, weights_only=True)
        net.load_state_dict(was["net"])
        drawn.load_state_dict(was["look"])
        opt.load_state_dict(was["opt"])
        sched.load_state_dict(was["sched"])
        rng.bit_generator.state = json.loads(was["dice"])
        begin = int(was["step"])
        if said:
            said(f"on from step {begin} of {steps}")
    for step in range(begin, steps):
        if late() and part is not None:
            torch.save({"net": net.state_dict(), "look": drawn.state_dict(), "opt": opt.state_dict(), "sched": sched.state_dict(),
                        "dice": json.dumps(rng.bit_generator.state), "step": step}, part)  # fmt: skip
            model.unfinished = f"step {step} of {steps}"
            return model
        if tell and wide is None:
            wide = _range(drawn, critics[0], qs, rng)
            if said:
                said(f"the tell term's scales: two random looks {wide[0]:.3f} apart by the critic's eye colourless and {wide[2]:.3f} whole, two smells {wide[1]:.3f} apart")
        i, j = torch.tensor(rng.integers(0, n, batch)), torch.tensor(rng.integers(0, n, batch))
        mix = torch.tensor((rng.random(batch) < 0.25).astype(np.float32))[:, None] * 0.5
        params = torch.sigmoid(net((1 - mix) * xs[i] + mix * xs[j]))
        img = drawn(params.to(where))
        loss = 0.0
        if tell:
            c = critics[0]
            grey = drawn.mask(params[:, 6:].to(where)).expand(-1, 3, -1, -1)
            zm = c(views(grey, rng, c.size))
            seen = 1.0 - zm @ zm.T
            point = torch.nn.functional.normalize((1 - mix) * qs[i] + mix * qs[j], dim=1)
            apart = (1.0 - point @ point.T) / wide[1]
            off = ~torch.eye(batch, dtype=torch.bool)
            miss = (((seen.cpu() / wide[0] - apart)[off]) ** 2).mean()
            loss = loss + len(critics) * tell * miss
        if getattr(drawn, "floor", 0.0):
            loss = loss + len(critics) * drawn.floor * torch.relu(0.25 - (params[:, 0] - params[:, 3]).abs()).mean()
        for k, (c, t) in enumerate(zip(critics, ts)):
            want = torch.nn.functional.normalize((1 - mix) * t[i] + mix * t[j], dim=1)
            z = c(views(img, rng, c.size))
            loss = loss + _contrast(z, want.to(z.device)).cpu()
            if tell and k == 0:  # the whole picture as far from another as its smell is
                loss = loss + len(critics) * tell * ((((1.0 - z @ z.T).cpu() / wide[2] - apart)[off]) ** 2).mean()
            if kinds is not None:
                loss = loss - torch.log(dream.abstract_of(z, kinds[k]).clamp_min(1e-6)).mean().cpu()
        opt.zero_grad()
        loss.backward()
        opt.step()
        sched.step()
        if said and (step % 100 == 99 or step == steps - 1):
            said(f"step {step + 1} of {steps}: loss {float(loss.detach()) / len(critics):.3f}")
    if part is not None and Path(part).exists():
        Path(part).unlink()
    return model


PARTS = ["front lightness", "front colour a", "front colour b", "back lightness", "back colour a", "back colour b"]


def _circled(y: np.ndarray, at: int) -> np.ndarray:
    """A column that goes round (the bands' direction: 0 is 1) as two that do not, its sine and cosine in 0 to 1."""
    turn = 2 * np.pi * y[:, at]
    return np.column_stack([y[:, :at], 0.5 + 0.5 * np.sin(turn), 0.5 + 0.5 * np.cos(turn), y[:, at + 1 :]]).astype(np.float32)


def told(s: space.Space, have: dict, names: list[str] | None = None, again: dict | None = None, seed: int = 0,
         prompts: np.ndarray | None = None) -> dict:  # fmt: skip
    """How much of each parameter found for a smell's words alone (`have`: a smell's structure to its 15 found
    parameters, `found`'s store) the smell's point tells. The found smells' folds in turn: the reducer fitted on
    every smell of the other folds, a mapping taught the other folds' found parameters, the fold's asked. A
    parameter's share is 1 less the squared miss over the squared miss of the others' mean (R squared: 0 is
    nothing told, 1 all), over every fold's smells. Three mappings: a ridge (its strength by leave-one-out), and
    the two of `fit` (no hidden layer, one of 128) taught the found parameters themselves in 800 steps (the one of
    128 learns them by heart: why `fit` teaches a ridge's answers); each from the smell's own point and from its
    structure alone ("read": the student's point). Two more ridges for scale: `ridge_whole` from the point's every
    number, not its 32 components; `ridge_prompt` from the vector of the smell's own prompt (`prompts`, by the
    encoder the parameters were found against): what a ridge of so few smells tells of the words themselves. The direction goes round, so it is asked as its
    sine and cosine and its share is their mean. `again`: the same smells' parameters found a second time with
    other dice; a parameter's **ceiling** is how the two findings go together (their correlation: what of a
    finding is the smell's and not the start's), which no mapping can pass."""
    import torch
    from sklearn.linear_model import RidgeCV

    from . import procedural

    knobs = procedural.KNOBS["bands"]
    names = names or PARTS + knobs
    turns = names.index("direction") if "direction" in names else None
    idx = np.array([i for i, smi in enumerate(s.smiles) if smi in have])
    y = np.stack([have[s.smiles[i]] for i in idx]).astype(np.float32)
    yc = _circled(y, turns) if turns is not None else y
    g = np.nan_to_num(np.asarray(s.irritant, dtype=np.float32), nan=0.0)[:, None]
    ways = ("ridge", "linear", "network")
    miss = {(w, r): np.zeros(yc.shape[1]) for w in ways for r in ("", "_read")}
    more = {"ridge_whole": np.zeros(yc.shape[1])} | ({"ridge_prompt": np.zeros(yc.shape[1])} if prompts is not None else {})
    whole = np.zeros(yc.shape[1])
    for f in np.unique(s.fold[idx]):
        tr, te = s.fold[idx] != f, s.fold[idx] == f
        reduce = mappings.Reduce().fit(s.q[s.fold != f])
        x = np.column_stack([reduce(s.q[idx]), g[idx]])
        xr = np.column_stack([reduce(np.nan_to_num(s.q_read[idx][te])), g[idx][te]])
        whole += ((yc[te] - yc[tr].mean(axis=0)) ** 2).sum(axis=0)
        ridge = RidgeCV(alphas=np.logspace(-1, 4, 16)).fit(x[tr], yc[tr])
        miss["ridge", ""] += ((ridge.predict(x[te]) - yc[te]) ** 2).sum(axis=0)
        miss["ridge", "_read"] += ((ridge.predict(xr) - yc[te]) ** 2).sum(axis=0)
        out_of = s.fold != f
        for name, v in (("ridge_whole", (s.q - s.q[out_of].mean(axis=0)) / (s.q[out_of].std() + 1e-9)),
                        ("ridge_prompt", None if prompts is None else 5.0 * mappings._unit(prompts - prompts[out_of].mean(axis=0)))):  # fmt: skip
            if v is not None:
                v = v[idx]
                more[name] += ((RidgeCV(alphas=np.logspace(-2, 5, 22)).fit(v[tr], yc[tr]).predict(v[te]) - yc[te]) ** 2).sum(axis=0)
        for way in ("linear", "network"):
            torch.manual_seed(seed)
            net = _net(yc.shape[1], way == "linear")
            opt = torch.optim.Adam(net.parameters(), lr=3e-3)
            xt, yt = torch.tensor(x[tr]), torch.tensor(yc[tr])
            for _ in range(800):  # as `fit` teaches a warm start
                loss = ((torch.sigmoid(net(xt)) - yt) ** 2).mean()
                opt.zero_grad()
                loss.backward()
                opt.step()
            with torch.no_grad():
                miss[way, ""] += ((torch.sigmoid(net(torch.tensor(x[te]))).numpy() - yc[te]) ** 2).sum(axis=0)
                miss[way, "_read"] += ((torch.sigmoid(net(torch.tensor(xr.astype(np.float32)))).numpy() - yc[te]) ** 2).sum(axis=0)

    def shares(v: np.ndarray) -> dict:
        v = v.tolist()
        if turns is not None:
            v = v[:turns] + [0.5 * (v[turns] + v[turns + 1])] + v[turns + 2 :]
        out = {n: round(float(a), 3) for n, a in zip(names, v)}
        out["the colours"] = round(float(np.mean(v[:6])), 3)
        out["the knobs"] = round(float(np.mean(v[6:])), 3)
        return out

    out = {"smells": int(len(idx)), "folds": int(len(np.unique(s.fold[idx])))}
    out |= {w + r: shares(1.0 - miss[w, r] / whole) for w in ways for r in ("", "_read")}
    out |= {name: shares(1.0 - v / whole) for name, v in more.items()}
    out["spread"] = {n: round(float(a), 3) for n, a in zip(names, y.std(axis=0))}
    if again:
        both = [smi for smi in again if smi in have]
        a, b = np.stack([have[k] for k in both]), np.stack([again[k] for k in both])
        if turns is not None:
            a, b = _circled(a, turns), _circled(b, turns)
        out["ceiling"] = shares(np.array([np.corrcoef(a[:, j], b[:, j])[0, 1] for j in range(a.shape[1])]))
        out["ceiling"]["smells"] = len(both)
    return out


def found_store(kind: str = "bands", on: tuple = TRAINED_ON, again: bool = False):
    """Where the parameters found for smells' words are kept, by the smell's structure (`again`: the second finding)."""
    return cache.made("learned", f"found_{kind}_{'-'.join(on)}{space.asked_tag()}{'_again' if again else ''}.npz")


def found_kept(path) -> dict:
    if not Path(path).exists():
        return {}
    z = np.load(path, allow_pickle=False)
    return dict(zip(z["names"].tolist(), z["params"]))


def found_again(device: str, s: space.Space, have: dict, n: int = 96, on: tuple = TRAINED_ON, seed: int = 1, fold: int = 0, said=None) -> dict:
    """`n` of the smells with found parameters, found a second time with other dice (for `told`'s ceiling); the
    prompts centred as the first finding's were (on the smells outside `fold`)."""
    import torch

    from . import dream, rank
    from .encoders import Encoder

    at = {smi: i for i, smi in enumerate(s.smiles)}
    rng = np.random.default_rng(seed)
    which = np.array(sorted(rng.choice([at[k] for k in have if k in at], min(n, len(have)), replace=False)))
    critics, ts = [], []
    for enc_name in on:
        critics.append(dream.Critic(Encoder(enc_name, device)))
        t = space.prompts_of(rank._Kept(enc_name), s.asked)
        ts.append(torch.tensor(mappings._unit(t - t[s.fold != fold].mean(axis=0)).astype(np.float32)))
    torch.manual_seed(seed)
    got = found(look(kind="bands"), critics, ts, which, rng, said=said)
    return {s.smiles[i]: p for i, p in zip(which, got)}


def keep(model: Learned, name: str) -> str:
    """The trained look and mapping in the cache (safetensors: numbers alone)."""
    import json

    from safetensors.torch import save_file

    path = cache.made("learned", f"{name}.safetensors")
    state = {f"net.{k}": v.cpu() for k, v in model.net.state_dict().items()} | {f"look.{k}": v.cpu() for k, v in model.look.state_dict().items()}
    state |= {"reduce.mean": _t(model.reduce.mean), "reduce.axes": _t(model.reduce.axes), "reduce.scale": _t(model.reduce.scale)}
    save_file(state, str(path), metadata={"config": json.dumps(model.config)})
    return str(path)


def _t(a):
    import torch

    return torch.tensor(np.ascontiguousarray(a, dtype=np.float32))


def kept(name: str) -> Learned | None:
    import json

    import torch
    from safetensors import safe_open

    path = cache.made("learned", f"{name}.safetensors")
    if not path.exists():
        return None
    with safe_open(str(path), framework="pt") as f:
        config = json.loads(f.metadata()["config"])
        state = {k: f.get_tensor(k) for k in f.keys()}
    more = {k: v for k, v in config.items() if k not in ("code", "two", "steps", "batch", "seed", "shuffle", "linear", "warm", "tell")}
    drawn = look(config["code"], config["two"], **more)
    drawn.load_state_dict({k[5:]: v for k, v in state.items() if k.startswith("look.")})
    net = _net(drawn.P, config.get("linear", False))
    net.load_state_dict({k[4:]: v for k, v in state.items() if k.startswith("net.")})
    reduce = mappings.Reduce()
    reduce.mean, reduce.axes, reduce.scale = (state[f"reduce.{k}"].numpy().astype(np.float64) for k in ("mean", "axes", "scale"))
    return Learned(reduce, net, drawn, config)


def table(model: Learned, n: int = 512, seed: int = 0) -> np.ndarray:
    """The look's own spread of parameters (a Sobol sequence), what its pictures' vectors are centred on."""
    from scipy.stats import qmc

    return qmc.Sobol(model.look.P, scramble=True, seed=seed).random(n).astype(np.float32)


def score(model: Learned, s: space.Space, held: np.ndarray, train: np.ndarray, enc, seed: int = 0) -> dict:
    """The held-out smells' pictures, from the structure alone and from the rows, by a scoring encoder (loaded):
    `rank.core`'s measures, and the words by the shape alone (every picture one plain colour, the four of E0) and by
    the colour alone (the code at its middle)."""
    from . import rank

    t_all = space.prompts_of(rank._Kept(enc.name), s.asked)
    centre = t_all[train].mean(axis=0)
    t = t_all[held] - centre
    label_t = space.prompts(rank._Kept(enc.name), s.label_names) - centre
    middle = enc.images(model.pictures(table(model))).mean(axis=0)

    def see(p):
        return enc.images(model.pictures(p)) - middle

    P, code = model.look.P, model.look.code
    out = {}
    for name, q in (("", s.q[held]), ("_read", s.q_read[held])):
        p = model.params(q, s.irritant[held])
        got = rank.core(s, held, see(p), t, label_t, seed)
        each = []
        for colour in rank.PLAIN:
            plain = p.copy()
            plain[:, 0:3] = colour
            if model.look.two:
                plain[:, 3:6] = (0.5, 0.5, 0.5)
            each.append(rank._words(see(plain), t))
        got["words_shape"] = float(np.mean(each))
        still = p.copy()
        still[:, P - code :] = 0.5
        got["words_colour"] = float(rank._words(see(still), t))
        # is it lettering? A word is lost mirrored, and lost before a thing is when the picture is blurred
        pics = model.pictures(p)
        got["words_mirrored"] = float(rank._words(enc.images(pics[:, :, ::-1].copy()) - middle, t))
        got["words_blurred"] = float(rank._words(enc.images(blurred(pics, 6.0)) - middle, t))
        eig = np.clip(np.linalg.eigvalsh(np.cov(p.T)), 0.0, None)
        got["dims"] = float(eig.sum() ** 2 / max((eig**2).sum(), 1e-12) / p.shape[1])
        out.update({k + name: round(float(v), 4) for k, v in got.items()})
    return out


def blurred(pics: np.ndarray, sigma: float) -> np.ndarray:
    """Pictures (n, h, w, 3) of bytes, each blurred by a Gaussian of `sigma` pixels (at 224: 6 pixels take a
    letter a tenth of the picture high and leave a thing a quarter of it wide)."""
    from scipy.ndimage import gaussian_filter

    return np.clip(gaussian_filter(pics.astype(np.float32), sigma=(0, sigma, sigma, 0), mode="nearest") + 0.5, 0, 255).astype(np.uint8)


def sheet(model: Learned, path: str, params: np.ndarray | None = None, names: list[str] | None = None, per_row: int = 10, size: int = 128) -> str:
    """Pictures on one sheet: of the parameters given, each with its name; or, with none, the code's own square
    (each code's mask in one colour: the look's atlas)."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    if params is None:
        side = per_row
        at = (np.arange(side) + 0.5) / side
        params = np.zeros((side * side, model.look.P), dtype=np.float32)
        params[:, 0:3] = (0.25, 0.5, 0.5)
        if model.look.two:
            params[:, 3:6] = (0.9, 0.5, 0.5)
        code = model.look.code
        params[:, model.look.P - code] = np.tile(at, side)
        if code > 1:
            params[:, model.look.P - code + 1] = np.repeat(at, side)
        if code > 2:
            params[:, model.look.P - code + 2 :] = 0.5
        names = None
    pics = model.pictures(params, size)
    rows = -(-len(pics) // per_row)
    label = 16 if names else 0
    out = Image.new("RGB", (per_row * (size + 4) + 4, rows * (size + 4 + label) + 4), (244, 241, 234))
    draw = ImageDraw.Draw(out)
    for i, pic in enumerate(pics):
        x, y = 4 + (i % per_row) * (size + 4), 4 + (i // per_row) * (size + 4 + label)
        out.paste(Image.fromarray(pic), (x, y))
        if names:
            draw.text((x, y + size + 2), names[i][:22], fill=(31, 29, 26))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    out.save(path)
    return path


def smells(kind: str = "S3") -> space.Space:
    """The smells with their points in one space (`space.load`), each asked for by the same words whichever the
    space: another space holds fewer molecules, and a smell that borrows its neighbours' words would borrow among
    those alone."""
    s = space.load(kind=kind)
    if kind != "S3":
        whole = space.load()
        at = {smi: i for i, smi in enumerate(whole.smiles)}
        s.asked = [whole.asked[at[smi]] for smi in s.smiles]
        s.borrowed = np.array([whole.borrowed[at[smi]] for smi in s.smiles])
    return s


def spread(x: np.ndarray, n: int, seed: int = 0) -> np.ndarray:
    """`n` of the points `x`, each the farthest from those taken before it: the space's whole extent, few of a crowd."""
    rng = np.random.default_rng(seed)
    pick = [int(rng.integers(len(x)))]
    d = np.linalg.norm(x - x[pick[0]], axis=1)
    for _ in range(min(n, len(x)) - 1):
        pick.append(int(d.argmax()))
        d = np.minimum(d, np.linalg.norm(x - x[pick[-1]], axis=1))
    return np.array(pick)


def atlas(model: Learned, s: space.Space, path: str, among: np.ndarray | None = None, cols: int = 12, rows: int = 9, size: int = 112,
          read: bool = False) -> str:  # fmt: skip
    """The smell space as a map of the look: smells spread over the space's whole extent (`spread`, among `among`:
    a held-out fold's), laid by the space's first two directions on a grid (columns by the first, each column's
    smells by the second), each as its picture with its words. What is near in the space is near on the sheet: a
    person sees whether neighbours look alike and how the look changes across the space. `read`: the points the
    student reads from the structure, not the space's own."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    among = np.arange(len(s)) if among is None else among
    q = (s.q_read if read else s.q)[among]
    x = model.reduce(q)
    pick = spread(x[:, :8], cols * rows)
    order = pick[np.argsort(x[pick, 0])]
    cells = [col[np.argsort(x[col, 1])] for col in np.array_split(order, cols)]
    pics = model.pictures(model.params(q[order], s.irritant[among][order]), size)
    of = {int(i): k for k, i in enumerate(order)}
    out = Image.new("RGB", (cols * (size + 6) + 6, rows * (size + 32) + 6), (244, 241, 234))
    draw = ImageDraw.Draw(out)
    for c, col in enumerate(cells):
        for r, i in enumerate(col):
            px, py = 6 + c * (size + 6), 6 + r * (size + 32)
            out.paste(Image.fromarray(pics[of[int(i)]]), (px, py))
            words = [w.strip() for w in s.asked[among[i]].split(",")]
            draw.text((px, py + size + 1), ", ".join(words[:2])[:21], fill=(31, 29, 26))
            draw.text((px, py + size + 13), ", ".join(words[2:4])[:21], fill=(90, 86, 80))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    out.save(path)
    return path


def walks(model: Learned, s: space.Space, pairs: list[tuple[int, int]], names: list[tuple[str, str]], path: str, steps: int = 9, size: int = 128) -> str:
    """Each pair of smells and the straight line between them in the space, as pictures: whether the look goes
    from one to the other by small steps, and what the half-way point (a mixture's, about) looks like."""
    from pathlib import Path

    from PIL import Image, ImageDraw

    out = Image.new("RGB", (steps * (size + 4) + 4, len(pairs) * (size + 22) + 4), (244, 241, 234))
    draw = ImageDraw.Draw(out)
    w = np.linspace(0.0, 1.0, steps)[:, None]
    for r, ((a, b), (na, nb)) in enumerate(zip(pairs, names)):
        q = (1.0 - w) * s.q[a] + w * s.q[b]
        g = (1.0 - w[:, 0]) * np.nan_to_num(s.irritant[a]) + w[:, 0] * np.nan_to_num(s.irritant[b])
        pics = model.pictures(model.params(q.astype(np.float32), g), size)
        for k, pic in enumerate(pics):
            out.paste(Image.fromarray(pic), (4 + k * (size + 4), 4 + r * (size + 22)))
        draw.text((4, 4 + r * (size + 22) + size + 3), f"{na}  to  {nb}", fill=(31, 29, 26))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    out.save(path)
    return path


def run(device: str = "cpu", fold: int = 0, code: int = CODE, two: bool = False, steps: int = STEPS, shuffle: bool = False,
        on: tuple = TRAINED_ON, by: tuple = SCORED_BY, said=lambda line: print(line, flush=True), grid: int = GRID, against: bool = True,
        kind: str = "print", smell: str = "S3", linear: bool = False, warm: int = 0, spend: float | None = None, tell: float = 0.0,
        fixed: dict | None = None) -> dict:  # fmt: skip
    """One fold: the look and its mapping trained on the other folds' smells against `on` (each smell asked for by
    `Space.asked`, with the term against depiction unless `against` is False), the fold's smells scored by `by`.
    The trained model is kept in the cache by what was asked. `kind` "bands": the mapping alone trained, to
    `procedural.bands`' knobs and two colours (no term against depiction: a procedure draws no thing). `smell`:
    which space a smell's point is of (`smells`: S1 is OpenPOM's embedding, the user's "POM smell manifold").
    `spend`: the seconds this run may train (`fit`'s `until`); one that stops there returns `unfinished` alone and
    the same command run again goes on. `tell`: the weight of `fit`'s term that spreads looks as smells; `fixed`:
    knobs of the bands held at a value and left out of the mapping (`FIXED`: the two a smell does not decide)."""
    import time

    import torch

    from . import dream, rank
    from .encoders import Encoder

    s = smells(smell)
    train, held = np.flatnonzero(s.fold != fold), np.flatnonzero(s.fold == fold)  # a fold under 0: every smell trained on, none scored
    name = f"print_c{code}{'_two' if two else ''}_g{grid}_f{fold}_s{steps}_{'-'.join(on)}{'_dealt' if shuffle else ''}{'' if against else '_plain'}{space.asked_tag()}"
    more = {"grid": grid}
    if kind == "bands":
        against, more = False, {"kind": kind}
        code, two = look(kind=kind).code, True
        name = f"bands_{'all' if fold < 0 else f'f{fold}'}_s{steps}_{'-'.join(on)}{'_dealt' if shuffle else ''}{space.asked_tag()}"
    name += ("" if smell == "S3" else f"_{smell}") + ("_linear" if linear else "") + (f"_warm{warm}" if warm else "")
    name += (f"_tell{tell:g}" if tell else "") + (f"_k{9 - len(fixed)}" if fixed else "")
    if linear:
        more["linear"] = True
    if warm:
        more["warm"] = warm
    if tell:
        more["tell"] = tell
    if fixed:
        assert kind == "bands"
        more["fixed"] = fixed
        code = code - len(fixed)
    model = kept(name)
    if model is None:
        critics, texts, kinds = [], [], []
        for enc_name in on:
            critics.append(dream.Critic(Encoder(enc_name, device)))
            t = space.prompts_of(rank._Kept(enc_name), s.asked)
            texts.append(t[train] - t[train].mean(axis=0))
            kinds.append(torch.tensor(dream.kinds_of(critics[-1].enc), device=device))
        if warm and not shuffle:  # the found parameters, kept by the smell's own name for every mapping taught them
            more |= {"names": [s.smiles[i] for i in train], "store": found_store(kind, on)}
        model = fit(s.q[train], s.irritant[train], texts, critics, code=code, two=two, steps=steps, shuffle=shuffle, said=said,
                    kinds=kinds if against else None, part=cache.made("learned", f"{name}.part"),
                    until=None if spend is None else time.monotonic() + spend, **more)  # fmt: skip
        if model.unfinished:
            said(f"{name}: unfinished at {model.unfinished}: run it again")
            return {"name": name, "unfinished": model.unfinished}
        keep(model, name)
        del critics
        if device == "mps":
            torch.mps.empty_cache()
    out = {"name": name, "kind": kind, "space": smell, "smells": len(s), "linear": linear, "warm": warm, "tell": tell, "fixed": fixed or {}, "code": code, "two": two, "grid": grid, "P": model.look.P, "fold": fold, "steps": steps, "trained_on": list(on), "dealt": shuffle,
           "asked": space.ASKED, "against_depiction": against, "held": len(held), "by": {}}  # fmt: skip
    if not len(held):
        return out
    for enc_name in by:
        enc = Encoder(enc_name, device)
        out["by"][enc_name] = score(model, s, held, train, enc)
        said(f"{name} by {enc_name}: " + ", ".join(f"{k} {v:.3f}" for k, v in out["by"][enc_name].items()))
        del enc
    # a word a person could read in a picture: 120 of the held-out smells' pictures through the machine's own reader
    pick = held[np.random.default_rng(0).choice(len(held), min(120, len(held)), replace=False)]
    words = dream.worded(dream.letters(model.pictures(model.params(s.q_read[pick], s.irritant[pick])), limit=400))
    out["read_for_letters"] = len(pick)
    out["lettered"] = {s.asked[i][:40]: w for i, w in zip(pick, words) if w}
    said(f"{name}: a word read in {len(out['lettered'])} of {len(pick)} pictures")
    return out
