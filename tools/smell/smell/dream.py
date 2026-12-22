"""What an encoder draws for a smell (Stage 619; docs/roadmap/SMELL.md §5, §7).

The user (2026-12-20): "What happens if we optimize the gradient of an image for the prompt? What kind of images do
we get? What are their common attributes? How can we try to incorporate these attributes to build a new look which
will optimize the scores?"

A picture is optimised by gradient so that the encoders match it to one smell's prompt and not to the other
smells' (`dream`). Pixels optimised bare become noise an encoder scores and nobody sees, so the picture is held
smooth the usual way: it is the inverse Fourier transform of a spectrum that falls with frequency, and every step
looks at it through random crops, turns and noise. It is optimised against two encoders at once and **scored by a
third that took no part** (`headroom`): how much nearer its prompt it lies than the best picture each look can
make, which says how far the looks are from what an encoder would draw.

Two kinds of picture are drawn (`MODES`). **"rgb"**: every pixel free, the ceiling: what an encoder draws when
nothing holds it. **"mask"** (the user, the same day: "a mask and two colors, background and foreground, and the
mask interpolates between them ... This would avoid having too many degrees of freedom and will focus on patterns
which are reasonably possible for us"): two colours and one smooth mask between them, which is what a look is; so
what is found is a pattern a look could show, its palette the two colours and its shape the mask.

`attributes` measures a picture in terms a look could be given as parameters: how many colours and which, how
light and how contrasted, the size of its detail, whether it runs one way, how sharp its edges are, how it
repeats. `consistency` says which of them are the smell's and which the start's: a smell drawn twice from other
noise should give the same value where the attribute means something.
"""

from __future__ import annotations

import hashlib
import json
from pathlib import Path

import numpy as np

from . import cache, e0, looks

FILE = Path(__file__).resolve().parent.parent / "dream_prompts.json"
SIZE = 224
STEPS, VIEWS, CHUNK = 240, 4, 14
MODES = ("mask", "rgb")
TRAINED_ON, SCORED_BY = ("siglip2", "clip_laion"), "clip_h14"
ATTRIBUTES = ["lightness", "contrast", "chroma", "hue_x", "hue_y", "colours", "second_colour", "detail", "sharpness", "one_way", "mirror", "repeat"]
# a mask's own: how much of the picture is the foreground, how crisp the mask is, and the two colours
MASKED = ["cover", "crisp", "edge", "fg_lightness", "fg_a", "fg_b", "bg_lightness", "bg_a", "bg_b", "detail", "sharpness", "one_way", "mirror", "repeat"]


SMELLS = Path(__file__).resolve().parent.parent / "dream_smells.json"
# the studies. "things": the first, the stage author's own word lists, each led by a source's name (lemon, rose): its
# pictures are drawings of the source, and the user (2026-12-20) called it wrong: "they should actually optimize for
# the abstract representation of a smell given the descriptors of the smell ... Using smell descriptors detaches the
# source from its smelled experience". The others draw real smells from their described experience
# (`experience.py`): "experience" the families and the qualities, "qualities" the qualities alone.
STUDIES = ("things", "experience", "qualities")
DRAWN, STEPS_2 = 28, 160
# what a picture is pushed from, and towards, whatever its smell (the second studies' term against depiction)
ABSTRACT = ["an abstract pattern", "an abstract texture", "abstract shapes and colours", "a field of colour"]
DEPICTS = ["a picture of an object", "a drawing of a thing", "an illustration of a plant", "a picture of fruit", "a picture of food",
           "a picture of an animal", "a photo of a place", "a diagram", "text", "written words", "letters", "a logo", "a face", "a person"]  # fmt: skip


def prompts(study: str = "things") -> list[dict]:
    """The smells drawn, a key and the words each. "things": `dream_prompts.json`. The others: the first `DRAWN`
    of `dream_smells.json` whose own description in the rows has two words of experience and a quality, each
    with those words (`experience.words`)."""
    if study == "things":
        return json.loads(FILE.read_text(encoding="utf-8"))["prompts"]
    from . import experience, graph, space

    s = space.load()
    at = {smi: i for i, smi in enumerate(s.smiles)}
    keep = experience.EXPERIENCE if study == "experience" else experience.QUALITIES
    out = []
    for m in json.loads(SMELLS.read_text(encoding="utf-8"))["smells"]:
        i = at.get(graph.canonical(m["smiles"]))
        if i is not None and len(experience.words(s.texts[i])) >= 2 and experience.words(s.texts[i], experience.QUALITIES):
            out.append({"key": m["name"], "words": experience.prompt(s.texts[i], keep), "said": s.texts[i]})
    return out[:DRAWN]


# ---- the picture as a spectrum


def _scale(size: int, decay: float = 1.0, cut: int = 0):
    """Each frequency's weight (one over the frequency: large forms first). `cut`: only waves of at most that many
    cycles across the picture, each way, are kept, and the rest are nothing: a picture of few numbers, which can
    only be large and simple (the user, 2026-12-20: "requiring it to have a low dimensional compressed
    representation ... some regularization which prefers simpler forms"). 0: every frequency."""
    import torch

    fy = torch.fft.fftfreq(size)[:, None]
    fx = torch.fft.rfftfreq(size)[None, :]
    scale = 1.0 / torch.maximum(torch.sqrt(fx * fx + fy * fy), torch.tensor(1.0 / size)) ** decay
    if cut:
        scale = scale * ((fy.abs() * size <= cut + 0.5) & (fx * size <= cut + 0.5))
    return scale


def numbers(cut: int, size: int = SIZE) -> int:
    """How many numbers a mask is made of: every pixel's worth with no cut; with one, its kept waves' two each
    (less the ones a real picture fixes)."""
    return size * size if not cut else (2 * cut + 1) ** 2


def field(p: dict, size: int = SIZE, cut: int = 0):
    """What is cut at its middle to make a mask (n, 1, size, size), or a free picture's three channels."""
    import torch

    return torch.fft.irfft2(torch.view_as_complex(p["spectrum"]) * _scale(size, cut=cut), s=(size, size), norm="ortho")


def edge_of(mask):
    """How much edge each mask (n, h, w) has, in picture widths: the sum of its steps between neighbours. One
    straight cut across the picture is 1; a field of speckle some tens. What a simple form has little of, whatever
    the form is: a cost on it says nothing of where the edges go, so corners and straight lines are cheap and
    wiggles dear (the user, 2026-12-20: "some regularization which prefers simpler forms"; and of a form that
    would be given a symmetry: it "defeats the purpose if it's not naturally occurring": a budget, not a shape)."""
    import torch

    dx, dy = mask[:, 1:, 1:] - mask[:, 1:, :-1], mask[:, 1:, 1:] - mask[:, :-1, 1:]
    return torch.sqrt(dx * dx + dy * dy + 1e-8).sum(dim=(1, 2)) / mask.shape[-1]


def repeat_of(mask, temperature: float = 0.05):
    """How far each mask (n, h, w) comes again somewhere else: its self-similarity's peak a sixth of the picture
    or more away (`attributes`' repeat, with a soft peak so every near-best shift is pulled). A tiled mask is
    near 1, one of the free masks 0.07. What a pattern has and a scene has not, whatever its motif and whichever
    way it repeats (the user, 2026-12-20, of the free masks: "too complicated and not patterned enough, but their
    elements are the correct abstract direction"): a reward for it gives no motif and no lattice."""
    import torch

    h, w = mask.shape[-2:]
    c = mask - mask.mean(dim=(1, 2), keepdim=True)
    f = torch.fft.rfft2(c)
    ac = torch.fft.irfft2(f * torch.conj(f), s=(h, w))
    ac = ac / ac[:, :1, :1].clamp_min(1e-8)  # no shift: 1
    yy, xx = torch.meshgrid(torch.fft.fftfreq(h) * h, torch.fft.fftfreq(w) * w, indexing="ij")
    away = (torch.sqrt(yy * yy + xx * xx) >= min(h, w) / 6).flatten()
    far = ac.flatten(1)[:, away]
    return (far * torch.softmax(far / temperature, dim=1)).sum(dim=1)


# how an image's three channels go together (the usual decorrelation of colour, so one step moves a colour and not a channel)
_COLOUR = np.array([[0.26, 0.09, 0.02], [0.27, 0.00, -0.05], [0.27, -0.09, 0.03]], dtype=np.float32)
_COLOUR = _COLOUR / np.linalg.norm(_COLOUR, axis=0).max()


def picture(p: dict, size: int = SIZE, cut: int = 0):
    """What is optimised as pictures (n, 3, size, size) in 0 to 1; differentiable. "rgb": `spectrum` (n, 3, size,
    size // 2 + 1, 2), every pixel free. "mask": `spectrum` of one channel, the mask (its sigmoid), and `colours`
    (n, 2, 3), the background's and the foreground's (their sigmoids), the mask between them. `cut`: `_scale`'s."""
    import torch

    img = field(p, size, cut)
    if "colours" not in p:
        return torch.sigmoid(torch.einsum("nchw,dc->ndhw", img, torch.tensor(_COLOUR)))
    m = torch.sigmoid(img)  # (n, 1, h, w)
    c = torch.sigmoid(p["colours"])
    return c[:, 0, :, None, None] * (1.0 - m) + c[:, 1, :, None, None] * m


def mask_of(p: dict, size: int = SIZE, cut: int = 0):
    import torch

    return torch.sigmoid(field(p, size, cut))[:, 0]


def start(n: int, seed: int, size: int = SIZE, mode: str = "rgb") -> dict:
    import torch

    g = torch.Generator().manual_seed(seed)
    p = {"spectrum": (0.01 * torch.randn(n, 1 if mode == "mask" else 3, size, size // 2 + 1, 2, generator=g)).requires_grad_(True)}
    if mode == "mask":
        p["colours"] = (0.5 * torch.randn(n, 2, 3, generator=g)).requires_grad_(True)
    return p


def views(img, n: int, rng: np.random.Generator, noise: float = 0.03, flip: bool = False):
    """`n` looks at each picture: a random crop (0.6 to 1 of its side), turned up to 12 degrees, shifted, reflected
    at the border, with a little noise; `flip`: mirrored half the time (a thing says the same mirrored, a word
    does not: the first study's pictures wrote words). (m, 3, h, w) to (m * n, 3, h, w), a picture's views
    together."""
    import torch

    m = img.shape[0]
    scale = rng.uniform(0.6, 1.0, m * n)
    angle = np.radians(rng.uniform(-12, 12, m * n))
    shift = rng.uniform(-1, 1, (m * n, 2)) * (1.0 - scale)[:, None]
    theta = np.zeros((m * n, 2, 3), dtype=np.float32)
    side = np.where(rng.random(m * n) < 0.5, -1.0, 1.0) if flip else 1.0
    theta[:, 0, 0], theta[:, 0, 1], theta[:, 0, 2] = side * scale * np.cos(angle), -scale * np.sin(angle), shift[:, 0]
    theta[:, 1, 0], theta[:, 1, 1], theta[:, 1, 2] = scale * np.sin(angle), scale * np.cos(angle), shift[:, 1]
    rep = img.repeat_interleave(n, dim=0)
    grid = torch.nn.functional.affine_grid(torch.tensor(theta, device=img.device), list(rep.shape), align_corners=False)
    out = torch.nn.functional.grid_sample(rep, grid, mode="bilinear", padding_mode="reflection", align_corners=False)
    return (out + noise * torch.randn(out.shape, device=img.device)).clamp(0, 1)


# ---- the encoders as critics


def patches_by_product(model) -> int:
    """Each convolution that cuts a picture into patches (its step its own size, no padding) done as a product of
    the patches with its weights: the same numbers, and a gradient to the picture that the GPU gives at once (the
    convolution's own, with a step of 16 or 32, took it over a second a picture). How many were changed."""
    import torch

    def forward_of(conv):
        k = conv.kernel_size[0]
        d, c = conv.out_channels, conv.in_channels

        def forward(x):
            n, _, h, w = x.shape
            cut = x.reshape(n, c, h // k, k, w // k, k).permute(0, 2, 4, 1, 3, 5).reshape(n, (h // k) * (w // k), c * k * k)
            out = cut @ conv.weight.reshape(d, c * k * k).T.to(cut.dtype)
            if conv.bias is not None:
                out = out + conv.bias
            return out.reshape(n, h // k, w // k, d).permute(0, 3, 1, 2)

        return forward

    changed = 0
    for m in model.modules():
        if isinstance(m, torch.nn.Conv2d) and m.kernel_size == m.stride and m.kernel_size[0] == m.kernel_size[1] > 1 and m.padding == (0, 0) and m.groups == 1:
            m.forward = forward_of(m)
            changed += 1
    return changed


class Critic:
    """An encoder asked of pictures as tensors, so a gradient reaches the picture."""

    def __init__(self, enc):
        import torch

        self.enc, self.name, self.size = enc, enc.name, enc.size
        patches_by_product(enc.model)
        p = enc.processor.image_processor
        self.mean = torch.tensor(p.image_mean, device=enc.device)[None, :, None, None]
        self.std = torch.tensor(p.image_std, device=enc.device)[None, :, None, None]
        for w in enc.model.parameters():
            w.requires_grad_(False)

    def __call__(self, img):
        import torch

        x = img.to(self.enc.device)
        if x.shape[-1] != self.size:
            x = torch.nn.functional.interpolate(x, size=(self.size, self.size), mode="bilinear", antialias=True, align_corners=False)
        out = self.enc.model.get_image_features(pixel_values=(x - self.mean) / self.std)
        if not hasattr(out, "norm"):
            out = out.pooler_output
        return torch.nn.functional.normalize(out.float(), dim=-1)


def texts_of(enc, words: list[str]) -> np.ndarray:
    """Each smell's prompt by the encoder, less the neutral prompt, unit length (E0's centring)."""
    k = e0.known()
    t = enc.prompts(words, k["templates"]) - enc.prompts([k["neutral"]], k["templates"])[0]
    return t / np.linalg.norm(t, axis=1, keepdims=True)


def loss_of(seen, own, t, temperature: float = 0.07):
    """A contrast both ways: each picture's views pick its own prompt among every smell's (`t`), and each drawn
    prompt picks its own picture's views among the batch's. `seen`: (m * n, d) views; `own`: (m * n,) each view's
    prompt; the pictures are centred on the batch's mean, as E0 centres a grid."""
    import torch

    v = torch.nn.functional.normalize(seen - seen.mean(dim=0, keepdim=True), dim=-1)
    logits = v @ t.T / temperature
    to_text = torch.nn.functional.cross_entropy(logits, own)
    drawn = torch.unique(own)
    per = torch.stack([logits[own == k][:, drawn].mean(dim=0) for k in drawn])  # (pictures, drawn prompts)
    to_picture = torch.nn.functional.cross_entropy(per.T, torch.arange(len(drawn), device=per.device))
    return 0.5 * (to_text + to_picture)


def kinds_of(enc) -> np.ndarray:
    """`ABSTRACT` then `DEPICTS` as the encoder's own unit vectors (nothing taken off: a picture's whole vector
    is asked which it is)."""
    return enc.texts(ABSTRACT + DEPICTS)


def abstract_of(seen, kinds, temperature: float = 0.05):
    """Each picture's chance of being abstract and not a depiction or lettering, by one encoder: its vector
    (`seen`, unit, as the encoder gives it) among `kinds`, the abstract ones' share."""
    import torch

    return torch.softmax(seen @ kinds.T / temperature, dim=1)[:, : len(ABSTRACT)].sum(dim=1)


def dream(critics: list, texts: list, which: list[int], seed: int = 0, steps: int = STEPS, n_views: int = VIEWS, size: int = SIZE,
          mode: str = "rgb", said=None, flip: bool = False, kinds: list | None = None, cut: int = 0, edge: float = 0.0,
          repeat: float = 0.0) -> dict:  # fmt: skip
    """Pictures optimised each for the prompt `which` names among `texts` (one array of every smell's prompt
    vectors a critic), against every critic at once. `pictures`: (len(which), size, size, 3) of bytes; for a mask
    also `mask` (n, size, size) in 0 to 1 and `colours` (n, 2, 3) in 0 to 1, the background's then the foreground's.
    `kinds` (a critic's `kinds_of` each): the term against depiction, every view to be abstract by every critic.
    `edge`: what a picture width of a mask's edge costs (`edge_of`). `repeat`: what a mask that comes again
    wholly is paid (`repeat_of`)."""
    import torch

    rng = np.random.default_rng(seed)
    p = start(len(which), seed, size, mode)
    opt = torch.optim.Adam(list(p.values()), lr=0.05)
    own_cpu = torch.tensor(np.repeat(which, n_views))
    for step in range(steps):
        seen = views(picture(p, size, cut), n_views, rng, flip=flip)
        loss = edge * len(critics) * edge_of(mask_of(p, size, cut)).mean() if edge else 0.0
        if repeat:
            loss = loss - repeat * len(critics) * repeat_of(mask_of(p, size, cut)).mean()
        for k, (c, t) in enumerate(zip(critics, texts)):
            z = c(seen)
            loss = loss + loss_of(z, own_cpu.to(c.enc.device), t).cpu()
            if kinds is not None:
                loss = loss - torch.log(abstract_of(z, kinds[k]).clamp_min(1e-6)).mean().cpu()
        opt.zero_grad()
        loss.backward()
        opt.step()
        if said and (step % 20 == 19 or step == steps - 1):
            said(f"step {step + 1} of {steps}: loss {float(loss) / len(critics):.3f}")
    with torch.no_grad():
        out = {"pictures": np.clip(picture(p, size, cut).permute(0, 2, 3, 1).numpy() * 255.0 + 0.5, 0, 255).astype(np.uint8)}
        if mode == "mask":
            out["mask"] = mask_of(p, size, cut).numpy().astype(np.float32)
            out["colours"] = torch.sigmoid(p["colours"]).numpy().astype(np.float32)
    return out


CUT = 4  # the second studies' masks: waves of at most four cycles across the picture (81 numbers)


def run(device: str = "cpu", second: int = 14, said=lambda line: print(line, flush=True), study: str = "things", against: bool | None = None,
        modes: tuple | None = None, cut: int | None = None, count: int | None = None, edge: float = 0.0, repeat: float = 0.0) -> dict:  # fmt: skip
    """Every prompt of the study drawn in each mode, and as a mask the first `second` again from other noise (what
    `consistency` reads). `out[mode][(prompt, seed)]`: a dict of `picture` and, for a mask, `mask` and `colours`.
    Kept in the cache a chunk at a time, so a run that stops goes on where it was. "things" is as it was first run
    (both modes, `STEPS`); the others draw masks alone, `STEPS_2` steps, through mirrored views, of waves of at most
    `cut` cycles (`CUT`; 0: every frequency), each picture width of edge costing `edge`, a mask that comes again
    paid `repeat`, with the term against
    depiction unless `against` is False. `count`:
    only the first so many smells are drawn (each still told from every smell of the study)."""
    import torch

    from .encoders import Encoder

    first = study == "things"
    against = (not first) if against is None else against
    cut = (0 if first else CUT) if cut is None else cut
    ps = prompts(study)
    words = [p["words"] for p in ps]
    critics = texts = kinds = None
    out: dict = {}
    for mode in modes or (MODES if first else ("mask",)):
        again = second if mode == "mask" else 0
        drawn = len(ps) if count is None else min(count, len(ps))
        jobs = [(i, 0) for i in range(drawn)] + [(i, 1) for i in range(min(again, drawn))]
        if count is not None:  # a part's chunks are the whole's: its second drawings start where the whole's would
            jobs = [(i, 0) for i in range(drawn)] + [None] * (len(ps) - drawn) + [(i, 1) for i in range(min(again, drawn))]
        made_as = (TRAINED_ON, STEPS, VIEWS, SIZE, mode, 2) if first else (TRAINED_ON, STEPS_2, VIEWS, SIZE, mode, 3, against, ABSTRACT, DEPICTS, cut)
        if edge:
            made_as += (("edge", edge),)
        if repeat:
            made_as += (("repeat", repeat),)
        tag = hashlib.sha256((json.dumps([{"key": p["key"], "words": p["words"]} for p in ps]) + str(made_as)).encode()).hexdigest()[:12]
        out[mode] = {}
        for at in range(0, len(jobs), CHUNK):
            chunk = jobs[at : at + CHUNK]
            if chunk[0] is None:
                continue
            assert None not in chunk, "a part ends at a chunk's end"
            kept = cache.made("dream", f"{mode}_{tag}_{at:03d}.npz")
            if not kept.exists():
                if critics is None:
                    encs = [Encoder(name, device) for name in TRAINED_ON]
                    critics = [Critic(e) for e in encs]
                    texts = [torch.tensor(texts_of(e, words), device=device) for e in encs]
                    kinds = [torch.tensor(kinds_of(e), device=device) for e in encs] if against else None
                made = dream(critics, texts, [i for i, _ in chunk], seed=1000 * chunk[0][1] + at, mode=mode, steps=STEPS if first else STEPS_2,
                             flip=not first, kinds=kinds, cut=cut, edge=edge, repeat=repeat,
                             said=lambda line, at=at, mode=mode: said(f"{study} {mode} {at} to {at + len(chunk) - 1}: {line}"))  # fmt: skip
                np.savez(kept, **made)
            made = np.load(kept)
            for k, job in enumerate(chunk):
                out[mode][job] = {"picture": made["pictures"][k]} | ({"mask": made["mask"][k], "colours": made["colours"][k]} if mode == "mask" else {})
    return out


# ---- what a picture is like


def _oklab(rgb: np.ndarray) -> np.ndarray:
    return looks.oklab_of_srgb(rgb.reshape(-1, 3).astype(np.float64) / 255.0).reshape(rgb.shape)


def _blur(a: np.ndarray, k: int) -> np.ndarray:
    """A box mean over k by k, the picture cut to whole boxes."""
    h, w = (a.shape[0] // k) * k, (a.shape[1] // k) * k
    return a[:h, :w].reshape(h // k, k, w // k, k, *a.shape[2:]).mean(axis=(1, 3))


def attributes(img: np.ndarray) -> dict[str, float]:
    """A picture (h, w, 3) of bytes in terms a look could be given: each a number, most in 0 to 1.

    lightness, contrast: the mean of OKLab's L and its spread. chroma: the mean distance from grey. hue_x, hue_y:
    the mean a and b (which colour, and how much of it). colours: how many colours it takes (the effective number
    of the clusters of its pixels' colours, 1 to 6); second_colour: how far the second cluster is from the first.
    detail: where its lightness's spectrum has its middle, in octaves above one cycle a picture (0: one blob; 6:
    grain). sharpness: how much of its edge is in its strongest tenth of pixels (soft gradients near 0.25, hard
    lines towards 1). one_way: how far its edges run one direction (0: every way; 1: stripes). mirror: how alike
    it is to itself flipped left to right. repeat: the highest peak of its self-similarity away from no shift
    (a tiled picture near 1)."""
    from scipy.cluster.vq import kmeans2

    lab = _oklab(img)
    light = lab[..., 0]
    out = {"lightness": float(light.mean()), "contrast": float(light.std()), "chroma": float(np.hypot(lab[..., 1], lab[..., 2]).mean()),
           "hue_x": float(lab[..., 1].mean()), "hue_y": float(lab[..., 2].mean())}  # fmt: skip
    # the colours: clusters of the pixels (blurred four by four, so grain is no colour)
    small = _blur(lab, 4).reshape(-1, 3)
    centres, label = kmeans2(small, 6, minit="++", seed=0)
    weight = np.bincount(label, minlength=6) / len(label)
    order = np.argsort(-weight)
    centres, weight = centres[order], weight[order]
    merged_c, merged_w = [], []
    for c, w in zip(centres, weight):  # clusters nearer than a just-told step are one colour
        if w <= 0:
            continue
        for k, m in enumerate(merged_c):
            if np.linalg.norm(c - m) < 0.08:
                merged_c[k] = (m * merged_w[k] + c * w) / (merged_w[k] + w)
                merged_w[k] += w
                break
        else:
            merged_c.append(c)
            merged_w.append(w)
    share = np.array(merged_w) / sum(merged_w)
    out["colours"] = float(np.exp(-(share * np.log(share)).sum()))
    by = np.argsort(-share)
    out["second_colour"] = float(np.linalg.norm(merged_c[by[1]] - merged_c[by[0]])) if len(by) > 1 else 0.0
    # the size of its detail: the middle of the spectrum's power, in octaves
    f = np.fft.fftshift(np.abs(np.fft.fft2(light - light.mean())) ** 2)
    h, w = light.shape
    yy, xx = np.mgrid[-(h // 2) : h - h // 2, -(w // 2) : w - w // 2]
    radius = np.hypot(yy, xx)
    keep = radius >= 1
    out["detail"] = float((np.log2(radius[keep]) * f[keep]).sum() / max(f[keep].sum(), 1e-12))
    # its edges: how sharp, and whether they run one way (the structure tensor's coherence)
    gy, gx = np.gradient(light)
    mag = np.hypot(gx, gy)
    top = np.sort(mag.ravel())[-max(1, mag.size // 10) :]
    out["sharpness"] = float(top.sum() / max(mag.sum(), 1e-12))
    jxx, jyy, jxy = (gx * gx).mean(), (gy * gy).mean(), (gx * gy).mean()
    out["one_way"] = float(np.hypot(jxx - jyy, 2 * jxy) / max(jxx + jyy, 1e-12))
    centred = light - light.mean()
    out["mirror"] = float((centred * centred[:, ::-1]).sum() / max((centred**2).sum(), 1e-12))
    # how it repeats: the self-similarity's highest peak a sixth of the picture or more away
    ac = np.fft.fftshift(np.fft.ifft2(np.fft.fft2(centred) * np.conj(np.fft.fft2(centred))).real)
    ac /= max(ac.max(), 1e-12)
    out["repeat"] = float(np.clip(ac[radius >= min(h, w) / 6].max(), 0.0, 1.0))
    return out


def masked(mask: np.ndarray, colours: np.ndarray) -> dict[str, float]:
    """A mask and its two colours in a look's terms. cover: how much of the picture is the foreground. crisp: how
    far the mask is from a half everywhere (0: one fog; 1: two flat regions). The colours in OKLab. And the mask's
    own detail, sharpness, direction, mirror and repeat (`attributes` of the mask as a grey picture)."""
    grey = np.repeat((np.clip(mask, 0, 1) * 255.0 + 0.5).astype(np.uint8)[..., None], 3, axis=-1)
    shape = attributes(grey)
    lab = looks.oklab_of_srgb(np.clip(colours, 0, 1).astype(np.float64))
    step = np.hypot(mask[1:, 1:] - mask[1:, :-1], mask[1:, 1:] - mask[:-1, 1:])
    out = {"cover": float(mask.mean()), "crisp": float(np.abs(2.0 * mask - 1.0).mean()), "edge": float(step.sum() / mask.shape[-1]),
           "bg_lightness": float(lab[0, 0]), "bg_a": float(lab[0, 1]), "bg_b": float(lab[0, 2]),
           "fg_lightness": float(lab[1, 0]), "fg_a": float(lab[1, 1]), "fg_b": float(lab[1, 2])}  # fmt: skip
    return out | {k: shape[k] for k in ("detail", "sharpness", "one_way", "mirror", "repeat")}


def consistency(first: dict[str, np.ndarray], again: dict[str, np.ndarray]) -> dict[str, float]:
    """Each attribute's correlation between a smell's first picture and its second from other noise (`first`,
    `again`: an attribute's values over the same smells). Near 1: the smell's; near 0: the start's."""
    return {name: float(np.corrcoef(first[name], again[name])[0, 1]) if np.std(first[name]) > 1e-9 and np.std(again[name]) > 1e-9 else 0.0 for name in first}


# ---- how far the looks are from it


def words_of(picture: np.ndarray, t: np.ndarray) -> np.ndarray:
    """Each picture's own prompt among every smell's: the share of the others it beats (pictures and prompts in
    one order; the pictures centred on their own mean)."""
    v = picture - picture.mean(axis=0)
    v = v / np.maximum(np.linalg.norm(v, axis=1, keepdims=True), 1e-9)
    sim = v @ t.T
    own = np.diag(sim)
    return (sim < own[:, None]).sum(axis=1) / (len(t) - 1)


def headroom(drawn: dict, device: str = "cpu", by: str = SCORED_BY, pick_by: str = "siglip2", n: int = 2048, study: str = "things") -> dict:
    """The drawn pictures (each mode) and each look's best picture of the same prompts, scored by an encoder that
    took no part in either: `words_of`'s mean. A look's best picture of a prompt is its render table's row that
    `pick_by` puts nearest the prompt (the table's vectors centred on its mean), scored at the same row of `by`'s
    table."""
    from . import tables
    from .encoders import Encoder
    from .rank import _Kept

    ps = prompts(study)
    words = [p["words"] for p in ps]
    enc = Encoder(by, device)
    t_by = texts_of(enc, words)
    out = {"scored_by": by, "prompts": len(ps), "drawn": {}, "looks": {}}
    have = sorted(i for i in range(len(ps)) if all((i, 0) in made for made in drawn.values()))
    out["prompts"] = len(have)
    for mode, made in drawn.items():
        out["drawn"][mode] = round(float(words_of(enc.images(np.stack([made[(i, 0)]["picture"] for i in have])), t_by).mean()), 4)
    del enc
    picker = Encoder(pick_by, device)
    t_pick = texts_of(picker, words)
    del picker
    for entry in looks.looks():
        _, z_pick = tables.table(_Kept(pick_by), entry["id"], n)
        _, z_by = tables.table(_Kept(by), entry["id"], n)
        c = z_pick - z_pick.mean(axis=0)
        best = (c / np.linalg.norm(c, axis=1, keepdims=True) @ t_pick.T).argmax(axis=0)
        out["looks"][entry["id"]] = round(float(words_of(z_by[best[have]], t_by).mean()), 4)
    return out


def letters(pictures: np.ndarray, size: int = 448, limit: int = 240) -> list[list[tuple[str, float]]]:
    """What a person could read in each picture (n, h, w, 3): macOS's own text recognition (`letters.swift`, the
    pictures enlarged to `size`), each string with its confidence. An encoder reads lettering, so a picture
    optimised for a smell's words may write them; this says where it did. Empty lists where the machine has no
    `swift`."""
    import shutil
    import subprocess
    import tempfile

    from PIL import Image

    if not shutil.which("swift"):
        return [[] for _ in pictures]
    script = Path(__file__).resolve().parent.parent / "letters.swift"
    with tempfile.TemporaryDirectory() as d:
        files = []
        for i, pic in enumerate(pictures):
            files.append(f"{d}/{i:05d}.png")
            Image.fromarray(pic).resize((size, size), Image.LANCZOS).save(files[-1])
        got = subprocess.run(["swift", str(script), *files], capture_output=True, text=True, timeout=limit, check=True).stdout
    out = [[] for _ in pictures]
    for line in got.splitlines():
        part = line.split("\t")
        if part and part[0] in files:
            out[files.index(part[0])] = [(part[k], float(part[k + 1])) for k in range(1, len(part) - 1, 2)]
    return out


def worded(read: list[list[tuple[str, float]]], sure: float = 0.5) -> list[str]:
    """Each picture's words read with confidence: strings of three letters or more, at `sure` or above."""
    return [" ".join(text for text, c in each if c >= sure and sum(ch.isalpha() for ch in text) >= 3) for each in read]


def apart(made: dict, device: str = "cpu", by: str = SCORED_BY, enc=None, study: str = "things") -> dict:
    """The masks' pictures taken apart, by an encoder that took no part: how well a picture says its own words
    (`words_of`'s mean over the smells) as drawn (`both`), with its mask in black on white and white on black
    (`shape_alone`: no colour to answer), and with its two colours on another smell's mask (`colour_alone`: the
    masks dealt round). And `same_smell_twice`: of the smells drawn twice, how often a second mask, colourless, is
    nearest its own smell's first among the firsts."""
    from .encoders import Encoder

    ps = prompts(study)
    enc = enc or Encoder(by, device)
    t = texts_of(enc, [p["words"] for p in ps])
    n = sum((i, 0) in made for i in range(len(ps)))  # the first so many are drawn; each is told from every smell

    def grey(job):
        m = np.clip(made[job]["mask"], 0, 1)[..., None]
        return [np.repeat((m * 255.0 + 0.5).astype(np.uint8), 3, axis=-1), np.repeat(((1.0 - m) * 255.0 + 0.5).astype(np.uint8), 3, axis=-1)]

    def both_ways(jobs):  # a colourless mask's vector: the mean of its two polarities'
        z = enc.images(np.stack([g for job in jobs for g in grey(job)]))
        z = z.reshape(len(jobs), 2, -1).mean(axis=1)
        return z / np.linalg.norm(z, axis=1, keepdims=True)

    out = {"scored_by": by}
    whole = enc.images(np.stack([made[(i, 0)]["picture"] for i in range(n)]))
    out["both"] = round(float(words_of(whole, t).mean()), 4)
    if hasattr(enc, "texts"):  # how abstract the pictures are, by an encoder they were not drawn against
        import torch

        out["abstract"] = round(float(abstract_of(torch.tensor(whole), torch.tensor(kinds_of(enc))).mean()), 4)
    first = both_ways([(i, 0) for i in range(n)])
    out["shape_alone"] = round(float(words_of(first, t).mean()), 4)
    dealt = []
    for i in range(n):
        m = np.clip(made[((i + n // 2) % n, 0)]["mask"], 0, 1)[..., None]
        c = made[(i, 0)]["colours"]
        dealt.append(np.clip((c[0] * (1.0 - m) + c[1] * m) * 255.0 + 0.5, 0, 255).astype(np.uint8))
    out["colour_alone"] = round(float(words_of(enc.images(np.stack(dealt)), t).mean()), 4)
    twice = [i for i in range(n) if (i, 1) in made]
    if twice:
        again = both_ways([(i, 1) for i in twice])
        a, b = first[twice] - first[twice].mean(axis=0), again - again.mean(axis=0)
        sim = (b / np.linalg.norm(b, axis=1, keepdims=True)) @ (a / np.linalg.norm(a, axis=1, keepdims=True)).T
        out["drawn_twice"] = len(twice)
        out["same_smell_twice"] = round(float((sim.argmax(axis=1) == np.arange(len(twice))).mean()), 4)
    jobs = sorted(made)
    words = worded(letters(np.stack([made[job]["picture"] for job in jobs])))
    out["pictures"] = len(jobs)
    out["lettered"] = {f"{ps[i]['key']}{' (again)' if seed else ''}": w for (i, seed), w in zip(jobs, words) if w}
    return out


# What the user saw come again in the free masks (2026-12-20): "Swirls; Directional grain; Spikes and fuzz; Zigzag;
# Plumes and puffs and waves; Dots, drops or seed like; Dirt or stains". Each as a few prompts an encoder reads a
# colourless mask by.
ELEMENTS = {
    "swirls": ["a pattern of swirls", "spirals and curls", "swirling lines"],
    "grain": ["directional grain", "parallel streaks running one way", "brushed lines"],
    "spikes": ["spikes and fuzz", "sharp spiky shapes", "bristles and thorns"],
    "zigzag": ["a zigzag pattern", "chevrons", "jagged zigzag lines"],
    "plumes": ["plumes and puffs", "billowing waves", "soft clouds of smoke"],
    "dots": ["a pattern of dots", "drops and droplets", "scattered seeds"],
    "stains": ["stains and blotches", "smudges of dirt", "splatters"],
}


def elements(made: dict, device: str = "cpu", by: str = SCORED_BY, enc=None, study: str = "things") -> dict:
    """Which of `ELEMENTS` each drawn smell's mask shows, colourless, by an encoder that took no part, and which
    its words alone would pick. `share`: each element's mean share over the masks (a softmax of a mask's vector
    among the elements'). `smells`: each smell's element by its mask (its score less the masks' mean: what marks
    this mask among them) and by its words (its prompt among the elements' texts, the same way). `agree`: how often
    the two name one element (a seventh by chance); `together`: the correlation of the two tables, every smell by
    every element. A look that takes an element for a choice can be given it from the words where these are high."""
    from .encoders import Encoder

    ps = prompts(study)
    enc = enc or Encoder(by, device)
    names = list(ELEMENTS)
    e = np.stack([enc.texts(ELEMENTS[k]).mean(axis=0) for k in names])
    e = e / np.linalg.norm(e, axis=1, keepdims=True)
    n = sum((i, 0) in made for i in range(len(ps)))
    grey = []
    for i in range(n):
        m = np.clip(made[(i, 0)]["mask"], 0, 1)[..., None]
        grey += [np.repeat((m * 255.0 + 0.5).astype(np.uint8), 3, axis=-1), np.repeat(((1.0 - m) * 255.0 + 0.5).astype(np.uint8), 3, axis=-1)]
    z = enc.images(np.stack(grey)).reshape(n, 2, -1).mean(axis=1)
    z = z / np.linalg.norm(z, axis=1, keepdims=True)
    seen = z @ e.T  # (smells, elements)
    soft = np.exp((seen - seen.max(axis=1, keepdims=True)) / 0.05)
    share = (soft / soft.sum(axis=1, keepdims=True)).mean(axis=0)
    marked = seen - seen.mean(axis=0)
    t = texts_of(enc, [p["words"] for p in ps[:n]])
    said = t @ (e - e.mean(axis=0)).T
    said = said - said.mean(axis=0)
    out = {"scored_by": by, "share": {k: round(float(v), 3) for k, v in zip(names, share)},
           "smells": {ps[i]["key"]: {"mask": names[int(marked[i].argmax())], "words": names[int(said[i].argmax())]} for i in range(n)}}  # fmt: skip
    out["agree"] = round(float((marked.argmax(axis=1) == said.argmax(axis=1)).mean()), 3)
    a, b = marked - marked.mean(axis=1, keepdims=True), said - said.mean(axis=1, keepdims=True)
    out["together"] = round(float((a * b).sum() / max(np.sqrt((a * a).sum() * (b * b).sum()), 1e-12)), 3)
    return out


def sheet(made: dict, path: str, per_row: int = 7, size: int = 200, seed: int = 0, study: str = "things") -> str:
    """One mode's pictures on one sheet, in the prompts' order, each with its key below: the first of each smell
    (`seed` 0), or the ones drawn again from other noise (`seed` 1: the smells drawn twice)."""
    from PIL import Image, ImageDraw

    import textwrap

    ps = [(i, p) for i, p in enumerate(prompts(study)) if (i, seed) in made]
    rows = -(-len(ps) // per_row)
    told = study != "things"  # the words asked for, under the smell's name
    below = 26 + (40 if told else 0)
    out = Image.new("RGB", (per_row * (size + 8) + 8, rows * (size + below) + 8), (244, 241, 234))
    draw = ImageDraw.Draw(out)
    for k, (i, p) in enumerate(ps):
        x, y = 8 + (k % per_row) * (size + 8), 8 + (k // per_row) * (size + below)
        out.paste(Image.fromarray(made[(i, seed)]["picture"]).resize((size, size), Image.LANCZOS), (x, y))
        draw.text((x, y + size + 4), p["key"].upper() + (" (again)" if seed else ""), fill=(31, 29, 26))
        if told:
            for line, text in enumerate(textwrap.wrap(p["words"], 34)[:3]):
                draw.text((x, y + size + 17 + 12 * line), text, fill=(90, 86, 80))
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    out.save(path)
    return path


def _table(rows: list[dict], names: list[str], same: dict) -> dict:
    return {name: {"mean": round(float(np.mean([r[name] for r in rows])), 4), "spread": round(float(np.std([r[name] for r in rows])), 4),
                   "least": round(float(np.min([r[name] for r in rows])), 4), "most": round(float(np.max([r[name] for r in rows])), 4),
                   **({"consistency": round(same[name], 3)} if name in same else {})} for name in names}  # fmt: skip


REMOVED = ("The words each smell was asked by (\"asked\") are left out but for the study \"things\", whose prompts are this project's own "
           "(dream_prompts.json): the others' are the molecules' labels, a third party's (tools/smell/TERMS.md). Each study keeps how many "
           "words each smell was asked by. Made again from the cache: smell/dream.py's prompts(study).")


def asked_of(ps: list[dict], study: str) -> dict:
    """What a record says of the prompts: the words of the project's own; of the others how many (Stage 684)."""
    if study == "things":
        return {"asked": {p["key"]: p["words"] for p in ps}}
    return {"words_asked": {p["key"]: len([w for w in p["words"].split(",") if w.strip()]) for p in ps}}


def report(drawn: dict, study: str = "things") -> dict:
    """Each mode's pictures measured: every attribute's mean and spread over the smells; for the masks, each
    attribute's consistency between a smell's two pictures, and the mask's own terms."""
    ps = prompts(study)
    out: dict = {"study": study, "trained_on": list(TRAINED_ON), "prompts": len(ps), "steps": STEPS if study == "things" else STEPS_2,
                 **asked_of(ps, study), "modes": {}}  # fmt: skip
    for mode, made in drawn.items():
        ps = [p for i, p in enumerate(prompts(study)) if (i, 0) in made]
        rows = [attributes(made[(i, 0)]["picture"]) for i in range(len(ps))]
        doc = {"drawn": len(ps), "pictures": {p["key"]: {k: round(v, 4) for k, v in r.items()} for p, r in zip(ps, rows)}}
        same = {}
        if mode == "mask":
            twice = [i for i in range(len(ps)) if (i, 1) in made]
            doc["drawn_twice"] = len(twice)
            again = [attributes(made[(i, 1)]["picture"]) for i in twice]
            m_rows = [masked(made[(i, 0)]["mask"], made[(i, 0)]["colours"]) for i in range(len(ps))]
            m_again = [masked(made[(i, 1)]["mask"], made[(i, 1)]["colours"]) for i in twice]
            m_same = {}
            if len(twice) >= 3:
                same = consistency({n: np.array([rows[i][n] for i in twice]) for n in ATTRIBUTES}, {n: np.array([r[n] for r in again]) for n in ATTRIBUTES})
                m_same = consistency({n: np.array([m_rows[i][n] for i in twice]) for n in MASKED}, {n: np.array([r[n] for r in m_again]) for n in MASKED})
            doc["mask"] = _table(m_rows, MASKED, m_same)
            doc["masks"] = {p["key"]: {k: round(v, 4) for k, v in r.items()} for p, r in zip(ps, m_rows)}
        doc["attributes"] = _table(rows, ATTRIBUTES, same)
        out["modes"][mode] = doc
    return out
