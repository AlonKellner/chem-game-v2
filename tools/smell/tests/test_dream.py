"""Pictures optimised by gradient and what they are like, on a made-up critic and on made-up pictures (Stage 619)."""

import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import dream  # noqa: E402


class _MeanColour:
    """A made-up encoder: a picture's vector is its mean colour away from grey, beside a constant: the stronger the colour, the nearer its axis."""

    class enc:
        device = "cpu"

    def __call__(self, img):
        import torch

        v = img.mean(dim=(2, 3)) - 0.5
        return torch.nn.functional.normalize(torch.cat([v, 0.5 * torch.ones(len(v), 1)], dim=1), dim=-1)


def test_a_picture_is_drawn_towards_its_own_prompt_and_away_from_the_others():
    import torch

    t = torch.tensor([[1.0, 0.0, 0.0, 0.0], [0.0, 1.0, 0.0, 0.0], [0.0, 0.0, 1.0, 0.0]])  # red, green, blue
    for mode in dream.MODES:
        got = dream.dream([_MeanColour()], [t], [0, 1, 2], seed=0, steps=40, n_views=2, size=32, mode=mode)
        made = got["pictures"]
        assert made.shape == (3, 32, 32, 3) and made.dtype == np.uint8
        mean = made.reshape(3, -1, 3).mean(axis=1)
        assert mean.argmax(axis=1).tolist() == [0, 1, 2], mode
        apart = mean - mean.mean(axis=0)  # what the contrast asks: each beside the others, its own colour the most
        assert all(apart[i, i] > np.delete(apart[i], i).max() + 3 for i in range(3)), mode
        assert ("mask" in got) == (mode == "mask")


def test_a_mask_s_picture_is_its_two_colours_and_nothing_else():
    import torch

    p = dream.start(2, seed=5, size=32, mode="mask")
    with torch.no_grad():
        p["spectrum"] *= 400.0  # a mask far from a half
        img = dream.picture(p, 32).permute(0, 2, 3, 1).numpy()
        mask, c = dream.mask_of(p, 32).numpy(), torch.sigmoid(p["colours"]).numpy()
    assert mask.shape == (2, 32, 32) and c.shape == (2, 2, 3)
    assert np.allclose(img, c[:, 0][:, None, None, :] * (1 - mask[..., None]) + c[:, 1][:, None, None, :] * mask[..., None], atol=1e-5)
    m = dream.masked(mask[0], c[0])
    assert 0.0 <= m["cover"] <= 1.0 and m["crisp"] > 0.3 and set(dream.MASKED) <= set(m)
    flat = dream.masked(np.full((32, 32), 0.5, dtype=np.float32), c[0])
    assert flat["crisp"] == 0.0 and flat["cover"] == 0.5


def test_a_picture_from_its_spectrum_is_smooth_and_in_range():
    img = dream.picture(dream.start(2, seed=1, size=32), 32).detach().numpy()
    assert dream.picture(dream.start(2, seed=1, size=32, mode="mask"), 32).shape == (2, 3, 32, 32)
    assert img.shape == (2, 3, 32, 32) and img.min() >= 0.0 and img.max() <= 1.0
    assert np.abs(np.diff(img, axis=3)).mean() < 0.05  # a start near grey, no pixel noise


def test_the_views_keep_a_picture_s_views_together():
    import torch

    img = torch.stack([torch.full((3, 16, 16), 0.2), torch.full((3, 16, 16), 0.8)])
    v = dream.views(img, 3, np.random.default_rng(0), noise=0.0)
    assert v.shape == (6, 3, 16, 16)
    assert torch.allclose(v[:3], torch.tensor(0.2), atol=1e-5) and torch.allclose(v[3:], torch.tensor(0.8), atol=1e-5)


def _stripes(period: int, soft: bool = False, n: int = 128) -> np.ndarray:
    x = np.arange(n)[None, :].repeat(n, axis=0)
    wave = 0.5 + 0.5 * np.sin(2 * np.pi * x / period)
    v = wave if soft else (wave > 0.5).astype(float)
    return np.stack([v * 255] * 3, axis=-1).astype(np.uint8)


def test_the_attributes_tell_stripes_a_blob_and_two_colours():
    rng = np.random.default_rng(2)
    fine, coarse = dream.attributes(_stripes(8)), dream.attributes(_stripes(64))
    assert fine["detail"] > coarse["detail"] + 2.0  # eight times as fine: three octaves
    assert fine["one_way"] > 0.95 and fine["repeat"] > 0.9  # stripes run one way and repeat
    assert dream.attributes(_stripes(32))["sharpness"] > dream.attributes(_stripes(32, soft=True))["sharpness"] + 0.2
    y, x = np.mgrid[0:128, 0:128]
    blob = np.exp(-((x - 64) ** 2 + (y - 64) ** 2) / (2 * 20**2))
    round_ = dream.attributes(np.stack([blob * 255] * 3, axis=-1).astype(np.uint8))
    assert round_["one_way"] < 0.1 and round_["mirror"] > 0.95 and round_["detail"] < coarse["detail"] + 1.0
    flat = np.zeros((128, 128, 3), dtype=np.uint8)
    flat[:] = (200, 60, 60)
    one = dream.attributes(flat)
    two = flat.copy()
    two[:, 64:] = (40, 90, 200)
    assert one["colours"] < 1.05 and one["second_colour"] == 0.0 and one["chroma"] > 0.1
    assert 1.9 < dream.attributes(two)["colours"] < 2.1 and dream.attributes(two)["second_colour"] > 0.2
    noise = rng.integers(0, 255, (128, 128, 3)).astype(np.uint8)
    assert dream.attributes(noise)["detail"] > fine["detail"] and dream.attributes(noise)["repeat"] < 0.2


def test_an_attribute_that_is_the_smell_s_comes_again_and_the_start_s_does_not():
    rng = np.random.default_rng(3)
    truth = rng.uniform(0, 1, 14)
    first = {"colours": truth + 0.02 * rng.standard_normal(14), "mirror": rng.uniform(0, 1, 14)}
    again = {"colours": truth + 0.02 * rng.standard_normal(14), "mirror": rng.uniform(0, 1, 14)}
    same = dream.consistency(first, again)
    assert same["colours"] > 0.95 and abs(same["mirror"]) < 0.6


def test_a_picture_s_own_prompt_is_found_among_the_others():
    rng = np.random.default_rng(4)
    t = rng.standard_normal((20, 16))
    t /= np.linalg.norm(t, axis=1, keepdims=True)
    assert dream.words_of(t + 0.05 * rng.standard_normal(t.shape), t).mean() > 0.97
    assert abs(dream.words_of(t[rng.permutation(20)], t).mean() - 0.5) < 0.2


def test_patches_by_a_product_are_the_convolution_s_own_numbers():
    import torch

    torch.manual_seed(0)
    model = torch.nn.Sequential(torch.nn.Conv2d(3, 8, kernel_size=4, stride=4), torch.nn.Conv2d(8, 8, kernel_size=3, padding=1))
    x = torch.rand(2, 3, 16, 16)
    before = model(x)
    assert dream.patches_by_product(model) == 1  # the one that cuts patches; the other is left
    x.requires_grad_(True)
    after = model(x)
    assert torch.allclose(before, after, atol=1e-5)
    after.sum().backward()
    assert x.grad is not None and float(x.grad.abs().sum()) > 0


class _ShapeReader:
    """A made-up encoder that reads only where a picture's light is (its four quarters' lightness about its mean):
    blind to colour, and to which of two tones is the light one once both ways are taken."""

    name = "made-up"

    def images(self, frames):
        g = frames.astype(np.float64).mean(axis=-1) / 255.0
        h, w = g.shape[1] // 2, g.shape[2] // 2
        v = np.stack([g[:, :h, :w].mean(axis=(1, 2)), g[:, :h, w:].mean(axis=(1, 2)), g[:, h:, :w].mean(axis=(1, 2)), g[:, h:, w:].mean(axis=(1, 2))], axis=1)
        v = np.abs(v - v.mean(axis=1, keepdims=True)) + 1e-3
        return v / np.linalg.norm(v, axis=1, keepdims=True)

    def prompts(self, words, templates):
        ps = [p["words"] for p in dream.prompts()]
        out = np.full((len(words), 4), 0.05)
        for k, w in enumerate(words):
            if w in ps:
                out[k, ps.index(w) % 4] = 1.0
        return out / np.linalg.norm(out, axis=1, keepdims=True)


def test_a_mask_s_shape_and_its_colours_are_scored_apart(monkeypatch):
    rng = np.random.default_rng(3)
    n = len(dream.prompts())
    made = {}
    for seed in (0, 1):
        for i in range(n if seed == 0 else 8):
            m = np.full((32, 32), 0.5, dtype=np.float32)
            y, x = divmod(i % 4, 2)
            m[y * 16 : y * 16 + 16, x * 16 : x * 16 + 16] = 1.0 if (i + seed) % 2 else 0.0  # its quarter stands out, either way
            c = rng.random((2, 3)).astype(np.float32)
            pic = np.clip((c[0] * (1 - m[..., None]) + c[1] * m[..., None]) * 255 + 0.5, 0, 255).astype(np.uint8)
            made[(i, seed)] = {"picture": pic, "mask": m, "colours": c}
    monkeypatch.setattr(dream, "letters", lambda pictures, **_: [[("ab", 0.9), ("LEMON", 0.2)] for _ in pictures])
    got = dream.apart(made, enc=_ShapeReader())
    assert got["lettered"] == {} and got["pictures"] == len(made)  # too short, or not sure: no word
    assert got["shape_alone"] > 0.7  # the quarter says which of four prompts
    assert got["colour_alone"] < got["shape_alone"] - 0.15  # the colours on another smell's mask say less
    assert got["drawn_twice"] == 8 and 0.0 <= got["same_smell_twice"] <= 1.0

# ---- the learned look (smell/learned.py)


class _Planted:
    """A made-up encoder for a learned look: a picture's vector is its mean colour away from grey and how much
    more of it is in its upper half than its lower (a shape that is the same mirrored, as the views are), so a
    colour and a shape can each carry a meaning."""

    size = 32

    def __call__(self, img):
        import torch

        colour = img.mean(dim=(2, 3)) - 0.5
        light = img.mean(dim=1)
        side = (light[:, : light.shape[1] // 2].mean(dim=(1, 2)) - light[:, light.shape[1] // 2 :].mean(dim=(1, 2)))[:, None]
        return torch.nn.functional.normalize(torch.cat([colour, 4.0 * side], dim=1), dim=-1)


def test_the_colour_parameters_are_the_looks_own_colour_with_a_gradient():
    import torch

    from smell import learned, looks

    rng = np.random.default_rng(0)
    c = rng.random((64, 3))
    want = looks.srgb_of_oklab(looks.colour_lab(c)) if hasattr(looks, "srgb_of_oklab") else None
    got = learned.colour_torch(torch.tensor(c, dtype=torch.float32))
    assert got.shape == (64, 3) and float(got.min()) >= 0.0 and float(got.max()) <= 1.0
    back = looks.oklab_of_srgb(got.numpy().astype(np.float64))
    assert np.abs(back - looks.colour_lab(c)).max() < 0.02  # the same colour as every look's
    if want is not None:
        assert np.abs(got.numpy() - want).max() < 0.02
    x = torch.tensor(c, dtype=torch.float32, requires_grad=True)
    learned.colour_torch(x).sum().backward()
    assert float(x.grad.abs().sum()) > 0


def test_a_learned_look_is_a_mask_between_its_colour_and_the_background():
    import torch

    from smell import learned, render

    torch.manual_seed(0)
    drawn = learned.look(code=2, two=False, grid=4, side=32)
    assert drawn.P == 5
    p = torch.rand(3, 5)
    img = drawn(p)
    m = drawn.mask(p[:, 3:])
    fg = learned.colour_torch(p[:, :3])
    bg = torch.tensor(render.GREY)
    assert img.shape == (3, 3, 32, 32) and m.shape == (3, 1, 32, 32)
    assert torch.allclose(img, bg[None, :, None, None] * (1 - m) + fg[:, :, None, None] * m, atol=1e-6)
    assert learned.look(code=3, two=True, grid=4, side=32).P == 9
    v = learned.views(img.detach(), np.random.default_rng(0), 48, noise=0.0)
    assert v.shape == (3, 3, 48, 48)


def test_a_learned_look_and_its_mapping_find_a_planted_colour_and_shape_and_dealt_prompts_find_none():
    import torch

    from smell import learned, mappings, rank

    rng = np.random.default_rng(1)
    n = 600
    q = rng.normal(size=(n, mappings.K + 8)).astype(np.float32)
    # the truth: a smell's prompt is three of its point's directions as a colour and one as a side
    r = mappings.Reduce().fit(q)
    x = r(q)
    t = np.column_stack([np.tanh(x[:, 0]), np.tanh(x[:, 1]), np.tanh(x[:, 2]), 2.0 * np.tanh(x[:, 3])]).astype(np.float32)
    t = t - t.mean(axis=0)
    train, held = np.arange(0, 480), np.arange(480, n)
    scores = {}
    for dealt in (False, True):
        model = learned.fit(q[train], np.zeros(len(train)), [t[train]], [_Planted()], code=2, two=False, steps=250, batch=64, seed=0, shuffle=dealt, grid=4, side=32)
        p = model.params(q[held], np.zeros(len(held)))
        assert p.shape == (len(held), 5) and p.min() >= 0 and p.max() <= 1
        pics = model.pictures(p, size=32)
        assert pics.shape == (len(held), 32, 32, 3) and pics.dtype == np.uint8
        with torch.no_grad():
            z = _Planted()(torch.tensor(pics.astype(np.float32) / 255.0).permute(0, 3, 1, 2)).numpy()
        scores[dealt] = rank._words(z - z.mean(axis=0), t[held])
        if not dealt:
            plain = p.copy()
            plain[:, :3] = (0.7, 0.5, 0.5)  # every picture one colour: only the mask can answer
            with torch.no_grad():
                zs = _Planted()(torch.tensor(model.pictures(plain, size=32).astype(np.float32) / 255.0).permute(0, 3, 1, 2)).numpy()
            shape_alone = rank._words(zs - zs.mean(axis=0), t[held])
    assert scores[False] > 0.8, scores
    assert abs(scores[True] - 0.5) < 0.1, scores
    assert shape_alone > 0.6, shape_alone


def test_a_learned_look_is_kept_and_read_back_the_same(tmp_path, monkeypatch):
    from smell import cache, learned, mappings

    monkeypatch.setattr(cache, "made", lambda kind, name: tmp_path / name)
    rng = np.random.default_rng(2)
    q = rng.normal(size=(80, mappings.K + 4)).astype(np.float32)
    t = rng.normal(size=(80, 4)).astype(np.float32)
    model = learned.fit(q, np.zeros(80), [t], [_Planted()], code=2, two=True, steps=3, batch=16, grid=4, side=32)
    learned.keep(model, "a")
    again = learned.kept("a")
    assert learned.kept("b") is None
    p, p2 = model.params(q, np.zeros(80)), again.params(q, np.zeros(80))
    assert np.allclose(p, p2, atol=1e-6)
    assert np.array_equal(model.pictures(p[:4], 32), again.pictures(p[:4], 32))
    assert again.look.two and again.look.P == 8


def test_words_read_in_pictures_are_the_sure_ones_of_three_letters_or_more():
    read = [[("MUSK", 1.0)], [("vi", 0.9), ("29", 0.8)], [("COFFEE", 0.3)], [], [("so ap", 0.6), ("x", 0.9)]]
    assert learned_words(read) == ["MUSK", "", "", "", "so ap"]


def learned_words(read):
    return dream.worded(read)


def test_a_cut_mask_is_made_of_its_low_waves_alone():
    import torch

    p = dream.start(1, seed=3, size=32, mode="mask")
    with torch.no_grad():
        p["spectrum"] += 0.5 * torch.randn(p["spectrum"].shape, generator=torch.Generator().manual_seed(0))
        free, cut = dream.mask_of(p, 32).numpy()[0], dream.mask_of(p, 32, cut=2).numpy()[0]
    logit = np.log(cut / (1 - cut))
    f = np.abs(np.fft.fft2(logit))
    wave = np.abs(np.fft.fftfreq(32) * 32)
    beyond = (wave[:, None] > 2.5) | (wave[None, :] > 2.5)
    assert f[beyond].max() < 1e-3 * f.max()  # nothing finer than two cycles
    assert np.abs(np.diff(cut, axis=1)).mean() < 0.5 * np.abs(np.diff(free, axis=1)).mean()  # and so smoother than the free one
    assert dream.numbers(2) == 25 and dream.numbers(0, 32) == 32 * 32


def test_mirrored_views_and_the_abstract_share():
    import torch

    img = torch.zeros(1, 3, 16, 16)
    img[:, :, :, :8] = 1.0  # light on the left
    v = dream.views(img, 64, np.random.default_rng(0), noise=0.0, flip=True)
    left = (v[:, :, :, :6].mean(dim=(1, 2, 3)) > v[:, :, :, 10:].mean(dim=(1, 2, 3))).float().mean()
    assert 0.25 < float(left) < 0.75  # half the views are mirrored
    kinds = torch.eye(len(dream.ABSTRACT) + len(dream.DEPICTS))
    seen = torch.stack([kinds[0], kinds[len(dream.ABSTRACT) + 2]])
    share = dream.abstract_of(seen, kinds)
    assert float(share[0]) > 0.9 and float(share[1]) < 0.1


def test_a_description_is_read_without_its_things():
    from smell import experience

    said = "banana, fruity, pear, ripe, solvent, sweet; pear-like ; sweetish, like bitter almonds"
    assert experience.words(said) == ["fruity", "ripe", "solvent", "sweet", "bitter"]
    assert experience.words(said, experience.QUALITIES) == ["ripe", "sweet", "bitter"]
    assert experience.words("rose") == [] and experience.prompt("sharp penetrating; acrid") == "sharp, penetrating, acrid"
    assert experience.tier_of("rose") == "thing" and experience.tier_of("floral") == "family" and experience.tier_of("warm") == "quality"


def test_a_mask_s_edge_is_its_boundary_s_length_whatever_its_form():
    import torch

    n = 64
    half = torch.zeros(1, n, n)
    half[:, :, n // 2 :] = 1.0  # one straight cut across: one picture width of edge
    box = torch.zeros(1, n, n)
    box[:, 16:48, 16:48] = 1.0  # a square of half the side: four half-widths, corners and all
    speckle = (torch.rand(1, n, n, generator=torch.Generator().manual_seed(0)) > 0.5).float()
    e = [float(dream.edge_of(m)[0]) for m in (half, box, speckle)]
    assert abs(e[0] - 1.0) < 0.05 and abs(e[1] - 2.0) < 0.1 and e[2] > 20
    assert abs(dream.masked(half[0].numpy(), np.zeros((2, 3), dtype=np.float32) + 0.5)["edge"] - 1.0) < 0.05
    # a cost on the edge leaves a made-up critic's picture with less of it
    t_ = torch.tensor([[1.0, 0.0, 0.0, 0.0], [0.0, 1.0, 0.0, 0.0], [0.0, 0.0, 1.0, 0.0]])
    free = dream.dream([_MeanColour()], [t_], [0, 1, 2], seed=0, steps=30, n_views=2, size=32, mode="mask")
    dear = dream.dream([_MeanColour()], [t_], [0, 1, 2], seed=0, steps=30, n_views=2, size=32, mode="mask", edge=2.0)
    length = lambda got: float(dream.edge_of(torch.tensor(got["mask"])).mean())  # noqa: E731
    assert length(dear) < length(free)


def test_a_mask_that_comes_again_is_told_from_one_that_does_not_and_can_be_paid_for():
    import torch

    n = 64
    g = torch.Generator().manual_seed(0)
    tile = torch.rand(16, 16, generator=g)
    tiled = tile.repeat(4, 4)[None]
    once = torch.nn.functional.interpolate(torch.rand(1, 1, 8, 8, generator=g), size=(n, n), mode="bicubic")[0]
    r = [float(dream.repeat_of(m)[0]) for m in (tiled, once)]
    assert r[0] > 0.9 and r[1] < 0.5
    grey = np.repeat((np.clip(tiled[0].numpy(), 0, 1) * 255).astype(np.uint8)[..., None], 3, axis=-1)
    assert abs(dream.attributes(grey)["repeat"] - r[0]) < 0.1  # the attribute's own peak, softly
    t_ = torch.tensor([[1.0, 0.0, 0.0, 0.0], [0.0, 1.0, 0.0, 0.0], [0.0, 0.0, 1.0, 0.0]])
    free = dream.dream([_MeanColour()], [t_], [0, 1, 2], seed=0, steps=30, n_views=2, size=32, mode="mask")
    paid = dream.dream([_MeanColour()], [t_], [0, 1, 2], seed=0, steps=30, n_views=2, size=32, mode="mask", repeat=2.0)
    again = lambda got: float(dream.repeat_of(torch.tensor(got["mask"])).mean())  # noqa: E731
    assert again(paid) > again(free)


class _ElementReader:
    """A made-up encoder: a picture's vector is how striped it is each way; a text's is its words'."""

    device = "cpu"

    def images(self, pictures):
        x = pictures.astype(np.float64).mean(axis=-1) / 255.0
        across, down = np.abs(np.diff(x, axis=2)).mean(axis=(1, 2)), np.abs(np.diff(x, axis=1)).mean(axis=(1, 2))
        v = np.stack([across, down, np.full(len(x), 0.05)], axis=1)
        return v / np.linalg.norm(v, axis=1, keepdims=True)

    def texts(self, words):
        v = np.array([[1.0, 0.0, 0.05] if ("grain" in w or "streak" in w or "brushed" in w) else [0.0, 1.0, 0.05] if "zigzag" in w or "chevron" in w else [0.3, 0.3, 0.05] for w in words])
        return v / np.linalg.norm(v, axis=1, keepdims=True)

    def prompts(self, words, templates):
        return self.texts(words)


def test_the_elements_of_a_mask_are_read_from_it_colourless():
    bars = np.zeros((48, 48), dtype=np.float32)
    bars[:, ::6] = 1.0  # stripes across: the made-up reader's grain
    rows = bars.T.copy()  # the made-up reader's zigzag
    made = {(0, 0): {"mask": bars, "picture": None}, (1, 0): {"mask": rows, "picture": None}}
    got = dream.elements(made, enc=_ElementReader(), study="experience")
    keys = list(got["smells"])
    assert got["smells"][keys[0]]["mask"] == "grain" and got["smells"][keys[1]]["mask"] == "zigzag"
    assert set(got["share"]) == set(dream.ELEMENTS) and abs(sum(got["share"].values()) - 1.0) < 0.01
