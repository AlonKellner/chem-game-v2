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


def _noise(x, y, seed: int, least: float = 0.5, most: float = 2.5, waves: int = 10):
    """A fixed smooth field of about unit spread: a sum of waves of `least` to `most` cycles a unit, each as strong
    as it is long (what a shader sums as well)."""
    import torch

    rng = np.random.default_rng(seed)
    f = np.exp(rng.uniform(np.log(least), np.log(most), waves))
    a = rng.uniform(0, 2 * np.pi, waves)
    phase = rng.uniform(0, 2 * np.pi, waves)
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


def bands(q, size: int = SIZE, crisp: float = 10.0):
    """The "bands" look's masks (n, size, size) in 0 to 1 of knobs `q` (n, 9) in 0 to 1; differentiable."""
    import torch

    scale, teeth, direction, curl, wiggle, point, breakup, rough, cover = (q[:, k, None, None] for k in range(9))
    x, y = _grid(size)
    x, y = x[None], y[None]
    turn = 2.5 * np.pi * curl * torch.exp(-(x * x + y * y) / 0.6)
    xr, yr = x * torch.cos(turn) - y * torch.sin(turn), x * torch.sin(turn) + y * torch.cos(turn)
    xr = xr + 0.3 * rough * _noise(x, y, 1)[0]
    yr = yr + 0.3 * rough * _noise(x, y, 2)[0]
    th = np.pi * direction
    u, v = xr * torch.cos(th) + yr * torch.sin(th), yr * torch.cos(th) - xr * torch.sin(th)
    f = 0.5 * 2.0 ** (4.0 * scale)  # half a band to 8 a unit: 1 to 16 across the picture
    g = 0.75 * 2.0 ** (4.0 * teeth)  # 1.5 to 24 teeth across the picture
    phi = f * (u + 1.2 * wiggle / g * swing(g * v, point))
    field = torch.cos(2 * np.pi * phi) + breakup * torch.cos(2 * np.pi * g * v) + 0.8 * rough * _noise(x, y, 3, 1.0, 5.0)[0]
    level = (1.0 - 2.0 * cover) * (1.0 + 0.6 * breakup)
    return torch.sigmoid(crisp * (field - level))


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
