"""The mappings and their scoring, on planted answers: no encoder and no table is read (Stage 602)."""

import sys
from pathlib import Path

import numpy as np
import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import e0, looks, mappings, priors  # noqa: E402


def test_the_colour_s_parameters_are_found_again_from_the_colour():
    rng = np.random.default_rng(0)
    c = rng.uniform(0.02, 0.98, (300, 3))
    again = looks.colour_params(looks.colour_lab(c))
    assert np.abs(again - c).max() < 0.02
    grey = looks.colour_params(np.array([[0.625, 0.0, 0.0]]))
    assert np.allclose(grey, [[0.5, 0.5, 0.5]], atol=1e-6)


def test_a_colour_past_the_screen_is_the_nearest_the_parameters_reach():
    p = looks.colour_params(np.array([[0.7, 0.6, 0.0], [1.2, 0.0, 0.0], [0.1, 0.0, 0.0]]))
    assert p.min() >= 0.0 and p.max() <= 1.0
    assert p[0, 1] == pytest.approx(1.0) and p[1, 0] == 1.0 and p[2, 0] == 0.0


def test_the_table_says_the_published_pairs():
    """A word a published pair names has its colour in the pair's region, and its harshness on the pair's side."""
    t, k = priors.table(), e0.known()
    at = {name: i for i, name in enumerate(t["words"])}
    shown = looks.colour_lab(looks.colour_params(np.nan_to_num(t["lab"], nan=0.5)))
    met = 0
    for pair in k["colour"]:
        # the table's words that a pair's word begins ("caramel": caramellic), but for a compound's other part
        named = [name for w in pair["words"].split(",") for name in at if name.startswith(w.strip()) and " " not in name]
        met += bool(named)
        for w in named:
            assert e0.inside(k["regions"][pair["expect"]], lab=shown[[at[w]]])[0], (w, pair["expect"], shown[at[w]])
    assert met >= 7  # "putrid, rotten" is no word of the vocabulary by itself
    for pair in k["shape"]:
        for w in (w.strip() for w in pair["words"].split(",")):
            if w in at and np.isfinite(t["harshness"][at[w]]):
                assert (t["harshness"][at[w]] > 0.5) == (pair["expect"] == "spiky"), w


def test_every_value_of_the_table_is_in_range():
    t = priors.table()
    assert len(t["words"]) > 200
    for name in ("harshness", "fineness"):
        v = t[name][np.isfinite(t[name])]
        assert v.min() >= 0.0 and v.max() <= 1.0
    lab = t["lab"][np.isfinite(t["lab"][:, 0])]
    assert 0.15 < lab[:, 0].min() and lab[:, 0].max() <= 1.0


@pytest.mark.parametrize("look_id", [e["id"] for e in looks.looks()])
def test_a_look_s_parameters_and_the_canonical_channels_are_each_other_s(look_id):
    rng = np.random.default_rng(1)
    canon = rng.uniform(0, 1, (20, len(priors.CHANNELS)))
    p = priors.to_look(look_id, canon)
    assert p.shape == (20, looks.width(look_id))
    back = priors.from_look(look_id, p)
    known = np.isfinite(back[0])
    assert np.allclose(back[:, known], canon[:, known]) and known[:3].all()


def test_a_smell_s_channels_are_its_words():
    t = priors.table()
    w = np.zeros((3, len(t["words"])))
    w[0, t["words"].index("lemon")] = 1.0
    w[1, t["words"].index("burnt")] = 1.0
    w[2, t["words"].index("natural")] = 1.0  # a word that says nothing: the defaults
    canon = priors.channels(w, t, irritancy=np.array([0.0, 1.0, 0.0]))
    k = e0.known()
    lab = looks.colour_lab(canon[:, :3])
    assert e0.inside(k["regions"]["yellow"], lab=lab[[0]])[0] and e0.inside(k["regions"]["dark"], lab=lab[[1]])[0]
    harsh = canon[:, priors.CHANNELS.index("harshness")]
    assert harsh[1] > t["harshness"][t["words"].index("burnt")]  # an irritant is harsher than its words
    assert np.allclose(canon[2, 1:3], 0.5, atol=1e-6)  # no colour said: grey


def test_the_decoder_reads_a_smell_s_words_back():
    rng = np.random.default_rng(2)
    names = priors.table()["words"]
    pick = rng.integers(0, 40, 600)
    texts = [names[i] for i in pick]
    axes = rng.standard_normal((40, mappings.K))
    x = axes[pick] + 0.3 * rng.standard_normal((600, mappings.K))
    d = priors.Decoder(ridge=1.0).fit(x[:500], texts[:500])
    top = d.weights(x[500:]).argmax(axis=1)
    assert (np.array([names[i] for i in top]) == np.array(texts[500:])).mean() > 0.9


class _Planted:
    """A look as a made-up encoder sees it: a fixed linear map of its parameters."""

    def __init__(self, p, d=48, seed=3):
        import torch

        self.a = torch.tensor(np.random.default_rng(seed).standard_normal((p, d)).astype(np.float32))

    def torch(self, params):
        return (params - 0.5) @ self.a

    def __call__(self, params):
        import torch

        return self.torch(torch.tensor(np.asarray(params, dtype=np.float32))).numpy()


def _planted(n=1500, seed=4):
    rng = np.random.default_rng(seed)
    p = looks.width("V2")
    x = rng.standard_normal((n, mappings.K)).astype(np.float32)
    truth = 1.0 / (1.0 + np.exp(-(x[:, :8] @ rng.standard_normal((8, p)))))  # the mapping that was planted
    sur = _Planted(p)
    t = sur(truth) + 0.1 * rng.standard_normal((n, 48)).astype(np.float32)  # each smell's prompt: its true picture
    points = rng.uniform(0, 1, (4000, p)).astype(np.float32)
    tr = mappings.Train("V2", x[:1200], np.zeros(1200), [""] * 1200, t[:1200], sur, (points, sur(points)))
    return tr, x[1200:], truth[1200:], sur


def _agreement(sur, got, truth):
    a, b = sur(got), sur(truth)
    return float(np.mean(np.sum(a * b, axis=1) / (np.linalg.norm(a, axis=1) * np.linalg.norm(b, axis=1))))


@pytest.mark.parametrize("mapping,least", [("M3", 0.8), ("M4", 0.8)])
def test_a_planted_mapping_is_recovered_on_smells_held_out(mapping, least):
    tr, x, truth, sur = _planted()
    got = mappings.make(mapping).fit(tr).params(x, np.zeros(len(x)))
    assert got.shape == truth.shape and got.min() >= 0.0 and got.max() <= 1.0
    assert _agreement(sur, got, truth) > least


@pytest.mark.parametrize("mapping", ["M0r", "M0s"])
def test_a_null_recovers_nothing(mapping):
    tr, x, truth, sur = _planted()
    got = mappings.make(mapping).fit(tr).params(x, np.zeros(len(x)))
    assert abs(_agreement(sur, got, truth)) < 0.2


def test_the_components_spread_each_parameter_evenly():
    tr, x, _, _ = _planted()
    got = mappings.make("M1").fit(tr).params(x)
    assert got.shape[1] == looks.width("V2")
    assert np.all(np.abs(np.quantile(got, [0.25, 0.5, 0.75], axis=0) - np.array([[0.25], [0.5], [0.75]])) < 0.08)


def _made_up_space(n=400, seed=5):
    """Smells with made-up descriptors: each has two of twelve, its text their names, a published word among them."""
    from smell import space

    rng = np.random.default_rng(seed)
    names = ["lemon", "mint", "strawberry", "caramellic", "burnt", "pungent", "sweet", "creamy", "woody", "rose", "fishy", "earthy"]
    lab = np.zeros((n, len(names)), dtype=np.float32)
    for i in range(n):
        lab[i, rng.choice(len(names), 2, replace=False)] = 1.0
    texts = [", ".join(names[j] for j in np.flatnonzero(row)) for row in lab]
    q = lab @ rng.standard_normal((len(names), 16))
    return space.Space([str(i) for i in range(n)], q, q, np.zeros(n), lab, names, texts, np.arange(n) % 5), rng


def test_the_measures_tell_a_true_picture_from_a_dealt_one():
    """A picture that is its smell's own prompt scores the most; the same pictures dealt to other smells, nothing."""
    from smell import rank

    s, rng = _made_up_space()
    held = np.arange(len(s))
    axes = rng.standard_normal((len(s.label_names), 24))
    t = s.labels @ axes  # each smell's prompt: its descriptors'
    t = t - t.mean(axis=0)
    label_t = axes - axes.mean(axis=0)
    # a look of five parameters whose colour and harshness are the table's for the smell's words
    table = priors.table()
    w = np.zeros((len(s), len(table["words"])))
    for i, row in enumerate(s.labels):
        for j in np.flatnonzero(row):
            w[i, table["words"].index(s.label_names[j])] = 1.0
    params = priors.to_look("V3", priors.channels(w / w.sum(axis=1, keepdims=True), table))
    true = rank.measures(s, held, "V3", params, t + 0.05 * rng.standard_normal(t.shape), t, label_t)
    assert true["words"] > 0.97 and true["labels"] > 0.9 and true["near"] > 0.5 and true["apart"] > 0.9
    assert true["people_colour"] > 0.75 and true["people_shape"] > 0.9
    deal = rng.permutation(len(s))
    dealt = rank.measures(s, held, "V3", params[deal], t[deal], t, label_t)
    for name in ("words", "labels", "apart", "people_colour", "people_shape"):
        assert abs(dealt[name] - 0.5) < 0.08, (name, dealt[name])
    assert abs(dealt["near"]) < 0.05


def test_a_look_with_no_harshness_shows_no_shape():
    from smell import rank

    s, rng = _made_up_space()
    t = rng.standard_normal((len(s), 8))
    m = rank.measures(s, np.arange(len(s)), "V0", rng.uniform(0, 1, (len(s), 3)), t, t, rng.standard_normal((len(s.label_names), 8)))
    assert m["people_shape"] == 0.5 and 0.0 < m["dims"] <= 1.0


def test_the_ranking_orders_rows_by_their_mean_rank_each_measure_its_own_way():
    from smell import rank

    def row(look, good):
        r = {"look": look, "mapping": "M2"}
        for name, sense in rank.RANKED.items():
            r[name] = [0.5 + 0.2 * good * sense, 0.0]
        return r

    report = {"rows": [row("V1", 0), row("V2", 1), row("V3", -1)]}
    rank.rank(report)
    assert [r["look"] for r in report["rows"]] == ["V2", "V1", "V3"]
    assert report["rows"][0]["mean_rank"] == 1.0 and report["rows"][2]["mean_rank"] == 3.0


def test_an_order_s_spread_is_said_from_fold_to_fold():
    from smell import rank

    def row(look, folds):
        r = {"look": look, "mapping": "M2", "by_fold": {}}
        for name, sense in rank.RANKED.items():
            r["by_fold"][name] = [0.5 + 0.1 * sense * f for f in folds]
            r[name] = [float(np.mean(r["by_fold"][name])), 0.0]
        return r

    # V1 is better in every fold: no spread; V2 and V3 change places from fold to fold: some
    report = {"rows": [row("V1", [3, 3, 3, 3]), row("V2", [1, 0, 1, 0]), row("V3", [0, 1, 0, 1.1])]}
    rank.rank(report)
    by = {r["look"]: r for r in report["rows"]}
    assert report["rows"][0]["look"] == "V1" and by["V1"]["mean_rank_sd"] == 0.0
    assert by["V2"]["mean_rank_sd"] > 0.4 and by["V3"]["mean_rank_sd"] > 0.4


# Stage 607: the whole picture, its shape too


def _planted_loud_colour(n=1500, seed=6, loud=6.0):
    """A made-up encoder to which a colour is most of a picture (its three parameters `loud` times the others')."""
    import torch

    from smell import tables

    rng = np.random.default_rng(seed)
    p = looks.width("V2")
    colour = tables.colour_of("V2")
    sur = _Planted(p, seed=seed)
    sur.a = sur.a * torch.tensor(np.where(colour, loud, 1.0).astype(np.float32))[:, None]
    x = rng.standard_normal((n, mappings.K)).astype(np.float32)
    truth = 1.0 / (1.0 + np.exp(-(x[:, :8] @ rng.standard_normal((8, p)))))
    t = sur(truth) + 0.1 * rng.standard_normal((n, 48)).astype(np.float32)
    points = rng.uniform(0, 1, (4000, p)).astype(np.float32)
    tr = mappings.Train("V2", x[:1200], np.zeros(1200), [""] * 1200, t[:1200], sur, (points, sur(points)))
    return tr, x[1200:], truth[1200:], t[1200:], sur, colour


def _alike(got, truth, cols):
    return float(np.mean([np.corrcoef(got[:, i], truth[:, i])[0, 1] for i in np.flatnonzero(cols)]))


def test_the_shape_asked_alone_finds_the_planted_shape_once_the_colour_s_part_is_taken_out():
    """Where a colour is most of a picture, the shape asked alone (M6) finds the planted shape on smells held out,
    the colour no worse than M4's. Asked without taking the colour's part out of both sides, the shape is asked to
    say what the words say of the colour, and the planted shape is not found: why M6 takes it out. (On this made-up
    encoder M4 finds the shape too: whether M6 finds more of it on a real one is the leaderboard's to say.)"""
    tr, x, truth, _, _, colour = _planted_loud_colour()
    m4 = mappings.make("M4").fit(tr).params(x, np.zeros(len(x)))
    m6 = mappings.make("M6").fit(tr).params(x, np.zeros(len(x)))
    plain = mappings.EndToEnd(shape=1.0, apart=False).fit(tr).params(x, np.zeros(len(x)))
    assert _alike(m6, truth, ~colour) > 0.9 and _alike(m4, truth, ~colour) > 0.9
    assert _alike(plain, truth, ~colour) < _alike(m6, truth, ~colour) - 0.2
    assert _alike(m6, truth, colour) > _alike(m4, truth, colour) - 0.05


def test_a_plain_colour_replaces_every_colour_and_no_shape():
    from smell import rank

    rng = np.random.default_rng(7)
    p = rng.uniform(0, 1, (5, looks.width("V5"))).astype(np.float32)
    got = rank.plain("V5", p, (0.9, 0.4, 0.6))
    names = [c for c, _ in looks.channels("V5")]
    for i, name in enumerate(names):
        if name in ("lightness", "green_red", "blue_yellow"):
            assert np.allclose(got[:, i], (0.9, 0.4, 0.6)[("lightness", "green_red", "blue_yellow").index(name)])
        elif name.endswith("_2"):  # the second colour: the first's opposite, so the two still differ
            assert np.allclose(got[:, i], 1.0 - (0.9, 0.4, 0.6)[("lightness", "green_red", "blue_yellow").index(name[:-2])])
        else:
            assert np.array_equal(got[:, i], p[:, i])


def test_the_words_are_asked_of_the_shape_and_of_the_colour_apart():
    """A mapping whose shape is the planted one and whose colour is dealt to other smells is told by its shape and
    not by its colour; the other way about, by its colour and not its shape; a look of colour alone has no shape."""
    from smell import rank

    _, _, truth, t, sur, colour = _planted_loud_colour()
    deal = np.random.default_rng(8).permutation(len(truth))
    by_shape = truth.copy()
    by_shape[:, colour] = truth[deal][:, colour]
    got = rank.shape_words("V2", by_shape, t, sur)
    # a prompt says the colour too, and loudly: the shape alone meets a part of it
    assert got["words_shape"] > 0.65 and abs(got["words_colour"] - 0.5) < 0.08 and got["shape_spread"] > 0.1
    by_colour = truth.copy()
    by_colour[:, ~colour] = truth[deal][:, ~colour]
    got = rank.shape_words("V2", by_colour, t, sur)
    assert got["words_colour"] > 0.8 and abs(got["words_shape"] - 0.5) < 0.08
    flat = rank.shape_words("V0", truth[:, :3], t, lambda q: sur(np.column_stack([q, np.full((len(q), 2), 0.5)])))
    assert flat["words_shape"] == 0.5 and flat["shape_spread"] == 0.0


def test_two_sets_of_parameters_are_alike_where_they_go_together():
    from smell import rank

    rng = np.random.default_rng(9)
    p = rng.uniform(0, 1, (200, 5))
    q = p.copy()
    q[:, 3:] = rng.uniform(0, 1, (200, 2))  # the colour the same, the shape another's
    colour = np.array([True, True, True, False, False])
    assert rank.alike(p, q, colour) > 0.999 and abs(rank.alike(p, q, ~colour)) < 0.2
    flat = p.copy()
    flat[:, 3] = 0.5  # one shape for every smell goes with nothing
    assert rank.alike(p, flat, np.array([False, False, False, True, False])) == 0.0
