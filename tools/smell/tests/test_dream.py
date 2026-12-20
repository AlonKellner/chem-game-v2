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
