#!/usr/bin/env python3
"""The smell pipeline's one entry (docs/roadmap/SMELL.md, T-SMELL): `python -I tools/smell/run.py <command>`.

Run by the Makefile's smell-* targets with the pipeline's own interpreter (make smell-env). `-I` keeps the
interpreter to its own packages, so this file names the package's directory itself.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))


def found_wide(args) -> int:
    """`found --wide` (Stage 654): the table of looks by words, found a part at a time."""
    import time

    import numpy as np
    import torch

    from smell import dream, learned, mappings, tell
    from smell.encoders import Encoder

    began = time.time()
    smells = tell.lab_smells(tell.wide_doc())
    words = list(dict.fromkeys(smells["words"]))  # each distinct words once, the lab's own first
    first = {w: k for k, w in reversed(list(enumerate(smells["words"])))}
    q = smells["q"][[first[w] for w in words]]
    table = learned.found_table(args.name)
    polish = 0.0
    if args.start:  # (Stage 659) several starts' middle, polished: every row from the kept table `--start`, a part at a time against all the others
        polish = args.rate
        if table is None:
            start = learned.found_table(args.start)
            assert start is not None, f"no kept table {args.start}"
            table = learned.Found(start.ids, start.rows, config=start.config | {"start": args.start, "rate": args.rate, "polished": list(start.config.get("polished", []))})
    if table is None:
        source, own = learned.found_table(args.source), tell.lab_smells()
        assert source is not None, f"no kept table {args.source}"
        assert len(set(own["words"])) == len(own["words"]), "two of the lab's rows of the same words"
        table = learned.Found(own["words"], source.of(own["ids"]), config=source.config | {"by": "words", "source": args.source, "part": args.part})
    at = {w: k for k, w in enumerate(words)}
    gone = [w for w in table.ids if w not in at]
    if gone:
        print(f"{len(gone)} of the kept table's words are no row's now (a row corrected): they stay kept, asked by nothing")
    rows, done = np.zeros((len(words), table.rows.shape[1]), dtype=np.float32), np.zeros(len(words), dtype=bool)
    here = [w for w in table.ids if w in at]
    rows[[at[w] for w in here]], done[[at[w] for w in here]] = table.of(here), True
    if polish:
        assert done.all(), f"{int((~done).sum())} rows of the table to polish are not found"
        done = np.array([w in set(table.config["polished"]) for w in words])
    print(f"{len(smells['ids'])} rows of {len(words)} distinct words; {int(done.sum())} found, {int((~done).sum())} to find", flush=True)
    if done.all():
        return 0
    critics = [dream.Critic(Encoder(name, args.device)) for name in args.on.split(",")]
    ts = [dream.texts_of(c.enc, tell.asked(words)) for c in critics]
    ts = [mappings._unit(t - t.mean(axis=0)) for t in ts]
    qs = mappings._unit(q - q.mean(axis=0))
    rng = np.random.default_rng([args.seed, int(done.sum())])
    torch.manual_seed(args.seed)
    tell_by = float(table.config.get("tell", args.tell))
    if "scales" not in table.config:
        table.config["scales"] = [round(float(v), 5) for v in learned._range(table.look, critics[0], torch.as_tensor(qs), np.random.default_rng(args.seed))]
    order = np.random.default_rng(args.seed).permutation(len(words))
    took = []

    def until() -> bool:
        took.append(time.time())
        longest = max((b - a for a, b in zip(took, took[1:])), default=0.0)
        return bool(args.spend) and time.time() - began + longest > args.spend

    def kept(rows, done):
        keep = np.arange(len(words)) if polish else np.flatnonzero(done)
        if polish:
            table.config["polished"] = [words[k] for k in np.flatnonzero(done)]
        learned.found_keep(learned.Found(gone + [words[k] for k in keep], np.concatenate([table.of(gone), rows[keep]]) if gone else rows[keep], config=table.config), args.name)
        print(f"kept: {int(done.sum())} of {len(words)} after {time.time() - began:.0f} s", flush=True)

    rows, done = learned.found_by_parts(table.look, critics, ts, qs, rows, done, order, rng, args.part, args.steps, tell_by, scales=tuple(table.config["scales"]),
                                        until=until, kept=kept, said=lambda line: print(line, flush=True), l1=float(table.config.get("l1", 0.0)), polish=polish)  # fmt: skip
    print(f"{int(done.sum())} of {len(words)} found" + ("" if done.all() else ": run it again to go on"))
    return 0


def main(argv: list[str] | None = None) -> int:
    """A command run, and after it the store held to its most (Stage 658: `cache.bound`)."""
    try:
        return _main(argv)
    finally:
        from smell import cache

        got = cache.bound()
        if got["removed"] or got["over"]:
            print(cache.said_of(got), file=sys.stderr)


def _main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="smell", description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("fetch", help="download every source the ledger names, each held to its hash")
    p.add_argument("--pin", action="store_true", help="give a file the ledger has no hash for the one read now")
    p.add_argument("sources", nargs="*", help="these sources alone")

    sub.add_parser("where", help="print the cache's directory")
    sub.add_parser("rows", help="make each set's table and say how many molecules each holds")

    p = sub.add_parser("e1", help="E1: each model's hold-out by split (is a smell predicted from a structure?)")
    p.add_argument("--models", default="null,student,student_trees,student_taught,student_small,formula,formula_trees,forest")
    p.add_argument("--splits", default="grouped,random,small")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--record", help="write the results to this file (bench/smell/e1.json)")

    p = sub.add_parser("panel", help="the lab panel, each predicted by a model fitted on every other row")
    p.add_argument("--model", default="student")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--record", help="write the report to this file (bench/smell/panel.json)")

    sub.add_parser("molecules", help="print every molecule of the rows and of the panel, a line each")
    sub.add_parser("sums", help="a hash of the molecules' order and of each split's folds: the same on two machines?")
    p = sub.add_parser("take", help="a remote run's kept predictions into the cache, if its sums are this machine's")
    p.add_argument("dir", help="the run's fetched directory (it holds sums.txt and made/e1)")
    p = sub.add_parser("mixtures", help="Snitz 2013: do mixtures rated alike lie near in each smell space?")
    p.add_argument("--model", default="student_trees")
    p.add_argument("--record", help="write the report to this file (bench/smell/mixtures.json)")
    p = sub.add_parser("s1", help="OpenPOM's embedding as a smell space: what it places, what the student reads of it")
    p.add_argument("--take", help="first keep this openpom.npz (a run of make smell-openpom) in the cache")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--record", help="write the report to this file (bench/smell/s1.json)")
    p = sub.add_parser("page", help="the candidate looks on one HTML page, their own GLSL in WebGL 2")
    p.add_argument("--out", default="build/smell/looks.html")
    p = sub.add_parser("e0", help="E0: does a picture's encoder carry any signal for a smell's words?")
    p.add_argument("--encoders", default="siglip2,clip_laion")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--device", default="cpu", help="cpu, or mps: the GPU (held: make smell-e0 DEVICE=mps)")
    p.add_argument("--record", help="write the reports to this file (bench/smell/e0.json)")
    p = sub.add_parser("axes", help="each look's parameters measured: seen by the encoder, alike, even to the eye")
    p.add_argument("--encoder", default="siglip2")
    p.add_argument("--looks", help="these looks alone (V2,V3)")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--record", help="write the report to this file (bench/smell/axes.json)")
    p = sub.add_parser("cost", help="each look's milliseconds a frame over a whole screen, on this machine's GPU")
    p.add_argument("--record", help="write the report to this file (bench/smell/cost.json)")
    p = sub.add_parser("tables", help="each look's render table: parameter points and their pictures' vectors")
    p.add_argument("--encoders", default="siglip2,clip_laion")
    p.add_argument("--n", type=int, default=2048)
    p.add_argument("--device", default="cpu", help="cpu, or mps: the GPU (held: make smell-tables)")
    p.add_argument("--looks")
    p.add_argument("--jobs", type=int, default=4)
    p = sub.add_parser("rank", help="the mappings by the looks, cross-validated: the leaderboard")
    p.add_argument("--looks")
    p.add_argument("--mappings")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--record", help="write the leaderboard to this file (bench/smell/leaderboard.json)")
    p.add_argument("--space", default="S3", help="S3 (the descriptions' vectors), S1 (OpenPOM's embedding), S2 (the descriptors)")
    p.add_argument("--common", action="store_true", help="only the molecules all three spaces hold")
    p.add_argument("--rendered", help="these combinations truly rendered (V2:M5,V3:M2), on --device; --record: their file")
    p.add_argument("--on", help="the encoder the mappings are trained against (the ledger's name)")
    p.add_argument("--by", help="the encoder they are scored by, another")
    p.add_argument("--device", default="cpu")
    p = sub.add_parser("agree", help="two encoders' mappings of the same smells: do they lead to the same picture?")
    p.add_argument("--a", required=True)
    p.add_argument("--b", required=True)
    p.add_argument("--looks")
    p.add_argument("--mappings")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--record", help="write the report to this file (bench/smell/agreement.json)")
    p = sub.add_parser("texts", help="every smell's prompt (its words of experience), every descriptor and the vocabulary by each encoder's text side, kept in the cache")
    p.add_argument("--encoders", default="clip_laion,siglip2,clip_h14")
    p.add_argument("--device", default="cpu")
    p.add_argument("--jobs", type=int, default=4)
    p = sub.add_parser("learned", help="a look that is learned (a mask between two colours from a code), trained with its mapping on four folds and scored on the fifth")
    p.add_argument("--device", default="cpu", help="cpu, or mps: the GPU (held: make smell-learned)")
    p.add_argument("--fold", type=int, default=0)
    p.add_argument("--code", type=int, default=2, help="how many numbers the mask is drawn from")
    p.add_argument("--two", action="store_true", help="the background's colour a parameter too")
    p.add_argument("--steps", type=int, default=3000)
    p.add_argument("--dealt", action="store_true", help="the zero: the prompts dealt to other smells")
    p.add_argument("--grid", type=int, default=8, help="the mask's own numbers: a square of so many a side, enlarged smoothly")
    p.add_argument("--plain", action="store_true", help="without the term against depiction")
    p.add_argument("--on", default="clip_laion", help="the encoders trained against, by commas")
    p.add_argument("--by", default="siglip2,clip_h14", help="the encoders that score")
    p.add_argument("--out", default="build/smell", help="where the sheets go")
    p.add_argument("--record", help="merge the result into this file (bench/smell/learned.json)")
    p.add_argument("--linear", action="store_true", help="the mapping with no hidden layer")
    p.add_argument("--spend", type=float, help="the seconds this run may train: it stops there with what it has, and the same command goes on from it")
    p.add_argument("--warm", type=int, default=0, help="so many smells are first given parameters found for their words alone, and the mapping taught those (bands)")
    p.add_argument("--space", default="S3", choices=["S1", "S2", "S3"], help="which space a smell's point is of: S3 its description's vector, S1 OpenPOM's embedding, S2 the descriptors")
    p.add_argument("--kind", default="print", choices=["print", "bands"], help="the look trained through: a learned mask, or the bands' nine knobs (the mapping alone trained)")
    p.add_argument("--tell", type=float, default=0.0, help="(Stage 639) the weight of the term that spreads looks as smells: colourless pictures as far apart as their smells")
    p.add_argument("--seven", action="store_true", help="(Stage 639) the bands' direction and cover held, seven knobs mapped")
    p = sub.add_parser("found", help="(Stage 639) the lab's smells' looks found together through the encoders, with no mapping: a table")
    p.add_argument("--device", default="cpu", help="cpu, or mps: the GPU (held: make smell-found)")
    p.add_argument("--name", default="lab", help="what the table is kept as")
    p.add_argument("--steps", type=int, default=240)
    p.add_argument("--tell", type=float, default=2.0, help="the weight of the term that spreads looks as smells (0: each picture's own words alone)")
    p.add_argument("--on", default="clip_laion", help="the encoders found against, by commas")
    p.add_argument("--seed", type=int, default=0)
    p.add_argument("--add", help="rows found against the kept table as it stands, by commas: no row of it moves (a compound added later)")
    p.add_argument("--start", help="(Stage 659) a kept table whose rows the finding starts from (to polish them), not random settings")
    p.add_argument("--rate", type=float, default=0.05, help="the first step's size (smaller to polish)")
    p.add_argument("--l1", type=float, default=0.0, help="(Stage 659) what a number that has a nothing pays for being away from it (learned.NOTHING)")
    p.add_argument("--side", type=int, default=0, help="(Stage 659) the side of the pictures the finding draws (112; 224 with --edge)")
    p.add_argument("--pin", help="(Stage 659's ablation) numbers every row has the same, name=value by commas (front+lightness, front+colour+a, ..., scale, ..., softness)")
    p.add_argument("--edge", default="", choices=["", "sharp", "learned", "two", "balanced"], help="(Stage 659) the finding sees the edge a pixel wide; or each row's softness (before the morph) is its own number; or two: that and the softness laid on after the morph")
    p.add_argument("--without", help="rows left out of the finding, by commas (to add them after)")
    p.add_argument("--hold", default="", help="knobs held at their value, by commas (direction: the overlay draws one for the whole plane; cover)")
    p.add_argument("--wide", action="store_true", help="(Stage 654) the wide table: a look for each distinct words of the lab's rows and of every compound the sources describe, "
                   "found a part at a time against the rows found before it, kept after each part and taken up again where it stopped")  # fmt: skip
    p.add_argument("--source", default="lab_d8", help="with --wide: the kept table of the lab's own looks it begins from (none of them moves)")
    p.add_argument("--part", type=int, default=64, help="with --wide: how many rows a part finds")
    p.add_argument("--spend", type=float, default=0.0, help="with --wide: no part is begun that would end after so many seconds (0: all of them)")
    p = sub.add_parser("middle", help="(Stage 659) one table of several starts': each row from its most central start (the L1 medoid)")
    p.add_argument("--of", required=True, help="the kept tables (the starts), by commas")
    p.add_argument("--name", required=True, help="what the table is kept as")
    p.add_argument("--how", default="medoid", choices=["medoid", "median"])
    p.add_argument("--against", help="another kept table: how far the two agree")
    p.add_argument("--own", help="a kept table of the lab's own rows (by name), final: a table kept by words takes the lab's rows from it, and a polish passes them over")
    p = sub.add_parser("bake", help="(Stage 684) the table the game ships, data/smell/table.json, of the rows and a found table kept by words")
    p.add_argument("--name", required=True, help="the found table (wide16)")
    p.add_argument("--out", help="write it here and not to data/smell/table.json")
    p = sub.add_parser("rest", help="(Stage 659) a kept table's numbers put at their nothing where the eye cannot tell and the recognition holds")
    p.add_argument("--device", default="cpu")
    p.add_argument("--name", required=True, help="the kept table")
    p.add_argument("--keep", help="what the table at rest is kept as (none: reported alone)")
    p.add_argument("--keep-lab", help="of a table kept by words: the lab's rows of it kept by name too, as this")
    p.add_argument("--by", default="clip_laion", help="the encoder the recognition is held by: the finding's own, so that the encoder the tables are scored by (SigLIP 2) still takes no part in what it scores")
    p.add_argument("--margin", type=float, default=None, help="how much of the recognition may be lost (tell.REST)")
    p.add_argument("--kind", action="store_true", help="the looser reading: a number at rest where the look stays the same in kind (D2's eye), wherever its bands are")
    p.add_argument("--loose", default="", help="the numbers judged in kind, by commas (curl,wiggle,breakup,rough: the form's four in kind, the softnesses pixel by pixel)")
    p.add_argument("--seen", default="", help="the share of a look's pixels that may change (tell.SEEN); several by commas: each tried and reported, the first kept")
    p = sub.add_parser("relatives", help="(Stage 639) how relatives' smells differ: learned on four folds' rows, a fold's rows given a relative's smell and scored")
    p.add_argument("--fold", type=int, default=0)
    p.add_argument("--space", default="S3", choices=["S1", "S2", "S3"])
    p.add_argument("--record", help="write the result into this file (bench/smell/relatives.json)")
    p.add_argument("--table", help="(Stage 654) a kept table of looks (wide): the rule learned on its rows' own numbers, every row in turn held out by fold and given its relatives' look")
    p.add_argument("--by", default="none", help="with --table: the encoder that scores the pictures too (siglip2), or none: the eye's stand-in alone")
    p.add_argument("--device", default="cpu")
    p.add_argument("--out", default="build/smell", help="with --table: where the sheet of the lab's rows as if they had none goes")
    p.add_argument("--strength", type=float, help="with --table: how much of the spread between relatives' looks is given (tell.ALTERED)")
    p = sub.add_parser("tell", help="(Stage 639) whether smells are told apart by a kept mapping's looks: the lab's smells and a fold's held-out ones")
    p.add_argument("--model", required=True, help="a kept mapping's name (what smell-learned printed), or several by commas")
    p.add_argument("--device", default="cpu", help="cpu, or mps: the GPU (held: make smell-tell)")
    p.add_argument("--by", default="siglip2", help="the encoder that scores (none: only what needs no encoder)")
    p.add_argument("--fold", type=int, default=0)
    p.add_argument("--space", default="S3", choices=["S1", "S2", "S3"])
    p.add_argument("--out", default="build/smell", help="where the sheets go")
    p.add_argument("--record", help="merge the result into this file (bench/smell/tell.json)")
    p.add_argument("--sharp", action="store_true", help="(Stage 658) every picture with its edge a pixel wide, as the game draws it; the run is named <model>:sharp")
    p = sub.add_parser("told", help="how much of each of the bands' parameters found for a smell's words alone the smell's point tells, fold by fold")
    p.add_argument("--space", default="S1,S3", help="the spaces asked, by commas")
    p.add_argument("--again", type=int, default=0, help="so many of the smells found a second time with other dice, for the ceiling (wants --device mps: the GPU, held)")
    p.add_argument("--device", default="cpu")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--record", help="merge the result into this file (bench/smell/learned.json)")
    p = sub.add_parser("dream", help="pictures optimised by gradient for a smell's prompt: drawn, measured, scored by another encoder")
    p.add_argument("--device", default="cpu", help="cpu, or mps: the GPU (held: make smell-dream)")
    p.add_argument("--out", default="build/smell/dream.png", help="the sheet of every picture")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--record", help="merge the report into this file (bench/smell/dream.json)")
    p.add_argument("--study", default="experience", choices=["things", "experience", "qualities"], help="what is asked for: real smells' experience words (families and qualities), their qualities alone, or the first study's source-led word lists")
    p.add_argument("--plain", action="store_true", help="without the term against depiction (and no second drawing): what the term does")
    p.add_argument("--modes", help="mask or rgb, by commas (things alone has both)")
    p.add_argument("--cut", type=int, help="a mask of waves of at most so many cycles across the picture (4; 0: every frequency)")
    p.add_argument("--count", type=int, help="only the first so many smells (a multiple of 14)")
    p.add_argument("--edge", type=float, default=0.0, help="what a picture width of a mask's edge costs: a budget on detail that says nothing of its form (0: none)")
    p.add_argument("--repeat", type=float, default=0.0, help="what a mask that comes again wholly somewhere else is paid: a pattern and not a scene, no motif given (0: nothing)")
    p.add_argument("--second", type=int, default=14, help="how many of the first smells are drawn again from other noise (0: none)")
    p = sub.add_parser("procedural", help="a look of a few knobs fitted to the gradient study's masks (Stage 619)")
    p.add_argument("--look", default="bands", choices=["bands"])
    p.add_argument("--study", default="experience", choices=["experience", "qualities"])
    p.add_argument("--cut", type=int)
    p.add_argument("--edge", type=float, default=0.01)
    p.add_argument("--repeat", type=float, default=0.0)
    p.add_argument("--count", type=int, default=14)
    p.add_argument("--table", type=int, help="how many random settings of the knobs a fit starts from (2048; 512 for the words)")
    p.add_argument("--steps", type=int, help="the gradient's steps (60; 80 for the words)")
    p.add_argument("--knobs", action="store_true", help="only the sheet of what each knob does")
    p.add_argument("--speak", action="store_true", help="the knobs found for each smell's words, not for a target")
    p.add_argument("--screen", help="one made-up screen of these smells' plumes (names of the record's, by commas) three ways")
    p.add_argument("--device", default="cpu")
    p.add_argument("--jobs", type=int, default=4)
    p.add_argument("--out", default="build/smell")
    p.add_argument("--record")
    p = sub.add_parser("report", help="the leaderboard as a page")
    p.add_argument("--record", default="bench/smell/leaderboard.json")
    p.add_argument("--out", default="build/smell/leaderboard.html")
    p = sub.add_parser("gallery", help="the blind gallery as a page")
    p.add_argument("--out", default="build/smell/gallery.html")
    p.add_argument("--selftest", action="store_true", help="open the page in a headless Chrome and walk it")
    p = sub.add_parser("verdict", help="the gallery's saved choices, ranked")
    p.add_argument("file")
    p.add_argument("--record", help="write what was read to this file (bench/smell/verdict.json)")
    p = sub.add_parser("review", help="(Stage 658) the review page: every look drawn live by the bands' shader, nothing forced; or its saved answers read")
    p.add_argument("--out", default="build/smell/review.html")
    p.add_argument("--lab", default="lab_d8", help="the lab's kept table of looks")
    p.add_argument("--wide", default="wide", help="the wide kept table")
    p.add_argument("--backdrop", default=None, help="a picture of the game's bench for the looks to lie over (none: a wall and a bench)")
    p.add_argument("--box", default=None, help="the bench in that picture: left,top,right,bottom")
    p.add_argument("--selftest", action="store_true", help="open the page in a headless Chrome and have it check itself")
    p.add_argument("--read", default=None, help="a saved file of answers: say what it holds")
    p.add_argument("--record", default=None, help="with --read: write what it holds to this file (bench/smell/review.json)")
    p.add_argument("--knobs", default=None, help="(Stage 659) the knobs' panel in place of the page (build/smell/knobs.html): kept tables to choose from, name=label by semicolons")
    p = sub.add_parser("store", help="(Stage 658) the smell store's size by its parts; held to its most")
    p.add_argument("--most", type=float, default=None, help="GB (none: SMELL_STORE_MOST_GB, else 12)")
    p.add_argument("--dry", action="store_true", help="say what would go and remove nothing")
    p = sub.add_parser("judge", help="the independent judge: what it would cost, sent, taken")
    p.add_argument("step", choices=["estimate", "sheet", "send", "take"])
    p.add_argument("--only", type=int, help="send: the first so many trials of each kind (a small trial of the cost)")
    p.add_argument("--yes", action="store_true", help="send: the cost was said to the user and they said go")
    p.add_argument("--out", default="build/smell/judge")
    p.add_argument("--record", help="take: write the judge's answers, read, to this file (bench/smell/judge.json)")
    sub.add_parser("psycho", help="intensity's growth with concentration, fitted from Keller's two dilutions")
    p = sub.add_parser("row", help="a compound's smell row: what every source in the cache says of it, and its draft (Stage 637)")
    p.add_argument("--id", required=True, help="the compound's name, or one of the game's species' ids")
    p.add_argument("--smiles", default=None, help="its structure, with its stereo marks where mirror images smell differently")
    p.add_argument("--cid", type=int, default=None, help="its PubChem compound, where the constitution has several")
    p.add_argument("--group", default=None, help="game, foul, sharp, sweet or classic")
    p.add_argument("--dry", action="store_true", help="say what is found and write nothing")
    p = sub.add_parser("table", help="the settled smell rows as a table: refused while a row is not settled (Stage 637)")
    p.add_argument("--record", default=None, help="the record's path (bench/smell/rows.json)")

    args = ap.parse_args(argv)
    if args.cmd == "store":
        from smell import cache

        parts = cache.sizes()
        print(cache.said_of(cache.bound(args.most, dry=args.dry), parts))
        return 0
    if args.cmd == "review":
        import json
        import time

        from smell import review

        if args.knobs is not None:  # (Stage 659) the knobs' panel: name=label by semicolons (none: today's table)
            tables = dict(kv.split("=", 1) for kv in args.knobs.split(";") if kv) or None
            path = review.knobs_write("build/smell/knobs.html", tables)
            print(path)
            if args.selftest:
                got = review.selftest(path, 60)
                print("the panel's own check: " + ("ok" if got["program"] and got["drawn"] and not got["errors"] else "FAILED") + f" ({got})")
                return 0 if got["program"] and got["drawn"] and not got["errors"] else 1
            return 0
        if args.read:
            with open(args.read, encoding="utf-8") as f:
                v = review.read(json.load(f))
            print(review.said(v))
            if args.record:
                with open(args.record, "w", encoding="utf-8") as f:
                    json.dump(v, f, indent="\t", ensure_ascii=False)
                    f.write("\n")
            return 0
        behind = review.backdrop(args.backdrop, tuple(int(v) for v in args.box.split(",")) if args.box else None) if args.backdrop else None
        print(review.write(args.out, lab_table=args.lab, wide_table=args.wide, behind=behind, made=time.strftime("%Y-%m-%d %H:%M")))
        if args.selftest:
            got = review.selftest(args.out)
            store = got.pop("store", None)
            print(got)
            ok = (not got["errors"] and got["programs"] == 1 and got["colours"] < 2e-3 and got["blend"] < 1e-4 and got["intensity"] < 1e-5 and got["glyph"] < 1.0
                  and got["drawn"] == got["tiles"] and got["blank"] == 0 and store is not None and len(review.read(store)["rows"]) == 1)  # fmt: skip
            print("the review page's own check: " + ("ok" if ok else "FAILED"))
            return 0 if ok else 1
        return 0
    if args.cmd == "fetch":
        from smell import cache

        for path in cache.fetch_all(pin=args.pin, only=args.sources or None):
            print(path)
        if not args.sources or "pubchem_structures" in args.sources:
            from smell import pubchem_fetch

            print(pubchem_fetch.structures(pin=args.pin))
        return 0
    if args.cmd == "row":
        import json

        from smell import lab

        doc = lab.load()
        row, seen, wrote = lab.row_for(doc, args.id, args.smiles, args.cid, args.group, estimate=lab.estimator())
        print(lab.told(row["id"], seen))
        print()
        print(json.dumps(row, indent="\t", ensure_ascii=False))
        if row["decision"] in lab.DECISIONS:
            print(f"\n{row['id']}: settled ({row['decision']})" + ("; the species added to it" if wrote else "; nothing written"))
        elif args.dry:
            print(f"\n{row['id']}: a draft, not written (--dry)")
        else:
            print(f"\n{row['id']}: a draft written to tools/smell/lab_smells.json: settle it (tools/smell/README.md, \"A compound's smell\"), then make smell-table")
        if wrote and not args.dry:
            lab.save(doc)
        return 0
    if args.cmd == "table":
        import json

        from smell import lab

        doc = lab.load()
        wrong = lab.faults(doc, lab.airborne())
        if wrong:
            print("\n".join(wrong))
            print(f"\n{len(wrong)} to settle: nothing made")
            return 1
        t = lab.table(doc)
        _, fit = lab.pleasantness_fit()
        print(f"{t['rows']} rows: {t['described']} described, {t['odourless']} odourless, {t['relatives']} by their relatives")
        for name, near in t["nearest"].items():
            print(f"  {name:22s} asked: {t['asked'][name]:44s} nearest: {', '.join(near)}")
        print(f"the user's three groups: {t['groups']['nearest_is_own_group']:.2f} of {t['groups']['rows']} rows have a nearest row of their own group")
        for m in t["mirror"]:
            print(f"one constitution, two rows: {' and '.join(m['rows'])}: {m['apart']:.3f} apart")
        print(f"pleasantness from a description's vector: r {fit['held_out_r']:.2f} on {fit['molecules']} molecules held out by fold")
        w = lab.wide(doc)
        print(f"beside them, by the procedure alone: {w['count']} (their thresholds: {w['thresholds']})")
        out = Path("build/smell/smells_wide.json")
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps(w["rows"], indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
        print(f"their drafts: {out} (not committed: no person has read them)")
        if args.record:
            keep = {k: t[k] for k in ("rows", "described", "odourless", "relatives", "asked", "nearest", "groups", "mirror")}
            Path(args.record).write_text(json.dumps({"format": "smell-rows-record/1", "table": keep, "pleasantness": fit,
                                                     "threshold_offset": lab.hsdb_offset(), "wide": {"count": w["count"], "thresholds": w["thresholds"]}},
                                                    indent=1, sort_keys=True) + "\n", encoding="utf-8")
        return 0
    if args.cmd == "where":
        from smell import cache

        print(cache.root())
        return 0
    if args.cmd == "rows":
        from smell import datasets

        print(datasets.summary())
        return 0
    if args.cmd == "e1":
        import torch

        from smell import e1

        torch.set_num_threads(max(1, args.jobs))
        results = e1.run(args.models.split(","), args.splits.split(","), jobs=args.jobs)
        print(e1.table_of(results))
        if args.record:
            e1.record(results, args.record)
        return 0
    if args.cmd == "molecules":
        from smell import inputs, panel

        rows = list(inputs.molecules())
        print("\n".join(rows + sorted({s for _, _, s in panel.members()} - set(rows))))
        return 0
    if args.cmd == "sums":
        from smell import e1

        print("\n".join(e1.sums()))
        return 0
    if args.cmd == "take":
        import shutil

        from smell import cache, e1

        src = Path(args.dir)
        theirs = (src / "sums.txt").read_text(encoding="utf-8").split()
        if theirs != " ".join(e1.sums()).split():
            print("smell take: the run's rows or folds are not this machine's; nothing taken", file=sys.stderr)
            return 1
        taken = 0
        for f in sorted((src / "made" / "e1").glob("*.npz")):
            to = cache.made("e1", f.name)
            if not to.exists():
                shutil.copyfile(f, to)
                taken += 1
        print(f"smell take: {taken} folds' predictions taken")
        return 0
    if args.cmd == "mixtures":
        import json

        from smell import mixtures

        report = mixtures.run(args.model)
        print(mixtures.table_of(report))
        if args.record:
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump(report, f, indent="\t")
                f.write("\n")
        return 0
    if args.cmd == "s1":
        import json

        import torch

        from smell import s1

        torch.set_num_threads(max(1, args.jobs))
        if args.take:
            s1.take(args.take)
        report = s1.run(args.jobs)
        print(s1.table_of(report))
        if args.record:
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump(report, f, indent="\t")
                f.write("\n")
        return 0
    if args.cmd == "page":
        from smell import page

        print(page.write(args.out))
        return 0
    if args.cmd == "e0":
        import json

        import torch

        from smell import e0

        torch.set_num_threads(max(1, args.jobs))
        reports = {}
        for name in args.encoders.split(","):
            reports[name] = e0.run(name, args.device)
            print(e0.table_of(reports[name]), flush=True)
        if args.record:
            import os

            kept = {}
            if os.path.exists(args.record):  # (Stage 607) the encoders not asked now keep what the record says of them
                with open(args.record, encoding="utf-8") as f:
                    kept = json.load(f).get("encoders", {})
            kept.update(reports)
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump({"format": "smell-e0/1", "encoders": kept}, f, indent="\t")
                f.write("\n")
        return 0
    if args.cmd == "axes":
        import json

        import torch

        from smell import axes

        torch.set_num_threads(max(1, args.jobs))
        report = axes.run(args.encoder, args.looks.split(",") if args.looks else None)
        if args.record:
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump(report, f, indent="\t")
                f.write("\n")
        return 0
    if args.cmd == "cost":
        import json

        from smell import looks, render

        report = {"format": "smell-cost/1", "looks": {}}
        for entry in looks.looks():
            report["looks"][entry["id"]] = render.cost(entry["id"])
            print(f"{entry['id']} {entry['name']:<14} {report['looks'][entry['id']]['median_ms']:.2f} ms a frame at 1920x1080")
        if args.record:
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump(report, f, indent="\t")
                f.write("\n")
        return 0
    if args.cmd == "tables":
        import torch

        from smell import tables

        torch.set_num_threads(max(1, args.jobs))
        tables.run(args.encoders.split(","), args.n, args.device, args.looks.split(",") if args.looks else None)
        if not args.looks:
            from smell import space

            space.run_texts(args.encoders.split(","), args.device)
        return 0
    if args.cmd == "rank":
        import json

        import torch

        from smell import rank

        torch.set_num_threads(max(1, args.jobs))
        rank.use(args.on, args.by)
        if args.rendered:
            from smell.encoders import Encoder

            enc = Encoder(rank.SCORED_BY, args.device)
            out = {"format": "smell-rendered/1", "about": "each measure by the surrogate, then by frames truly rendered", "rows": {}}
            for combo in args.rendered.split(","):
                look_id, mapping = combo.split(":")
                out["rows"][combo] = rank.rendered(look_id, mapping, enc)
                print(combo, out["rows"][combo], flush=True)
            if args.record:
                with open(args.record, "w", encoding="utf-8") as f:
                    json.dump(out, f, indent="\t")
                    f.write("\n")
            return 0
        report = rank.run(args.looks.split(",") if args.looks else None, args.mappings.split(",") if args.mappings else None,
                          kind=args.space, common=args.common)  # fmt: skip
        print("the order, by the mean rank over", ", ".join(rank.RANKED))
        for row in report["rows"]:
            print(f"  {row['mean_rank']:>6.2f} +- {row.get('mean_rank_sd', 0):.2f}  {row['look']} {row['mapping']}")
        if args.record:
            for row in report["rows"]:
                row.pop("params_rows", None)
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump(report, f, indent="\t")
                f.write("\n")
        return 0
    if args.cmd == "agree":
        import json

        import torch

        from smell import rank

        torch.set_num_threads(max(1, args.jobs))
        out = rank.agreement(args.a, args.b, args.looks.split(",") if args.looks else None, args.mappings.split(",") if args.mappings else None)
        if args.record:
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump(out, f, indent="\t")
                f.write("\n")
        return 0
    if args.cmd == "texts":
        import collections

        import torch

        from smell import space

        torch.set_num_threads(max(1, args.jobs))
        s = space.load()
        print(f"asked by {space.ASKED}: {len(s)} smells, {len(set(s.asked))} prompts apart, {int(s.borrowed.sum())} with their neighbours' words; "
              + "the commonest: " + "; ".join(f"{w} ({n})" for w, n in collections.Counter(s.asked).most_common(5)))  # fmt: skip
        space.run_texts(args.encoders.split(","), args.device)
        return 0
    if args.cmd == "found":
        import numpy as np
        import torch

        from smell import dream, learned, mappings, tell
        from smell.encoders import Encoder

        if args.wide:
            return found_wide(args)
        smells = tell.lab_smells()
        ids = smells["ids"]
        words = tell.asked(smells["words"])
        critics = [dream.Critic(Encoder(name, args.device)) for name in args.on.split(",")]
        ts = [dream.texts_of(c.enc, words) for c in critics]
        ts = [mappings._unit(t - t.mean(axis=0)) for t in ts]
        qs = mappings._unit(smells["q"] - smells["q"].mean(axis=0))
        fixed = {k: learned.FIXED[k] for k in args.hold.split(",") if k}
        args.edge = "two" if args.edge == "balanced" else args.edge  # (the first name of it, when it was a softness and its balance)
        drawn = learned.look(kind="bands", fixed=fixed or None, edge=args.edge or None, side=args.side or None)
        rng = np.random.default_rng(args.seed)
        torch.manual_seed(args.seed)
        say = lambda line: print(line, flush=True)  # noqa: E731
        config = {"kind": "bands", "found": True, "steps": args.steps, "tell": args.tell, "on": args.on, "seed": args.seed} | ({"fixed": fixed} if fixed else {})
        config |= {"edge": args.edge} if args.edge else {}
        config |= {"side": args.side} if args.side else {}
        config |= {"l1": args.l1} if args.l1 else {}
        if args.add:
            table = learned.found_table(args.name)
            new = [i for i in args.add.split(",") if i in ids]
            old = [i for i in table.ids if i not in new]
            at = {i: k for k, i in enumerate(ids)}
            a, b = [at[i] for i in new], [at[i] for i in old]
            tell_by = float(table.config.get("tell", args.tell))  # as the table was found: its held knobs, its term
            got = learned.found_together(table.look, critics, [t[a] for t in ts], qs[a], rng, args.steps, tell_by, frozen=(table.of(old), [t[b] for t in ts], qs[b]), said=say)
            model = learned.Found(old + new, np.concatenate([table.of(old), got]), config=table.config | {"added": table.config.get("added", []) + new})
        else:
            out_of = set((args.without or "").split(","))
            keep = [k for k, i in enumerate(ids) if i not in out_of]
            first = None
            if args.start:  # (Stage 659) polished from a kept table's rows (several starts' middle), in short and small steps
                first = learned.found_table(args.start).of([ids[k] for k in keep])
                config |= {"start": args.start, "rate": args.rate}
            pin = None
            if args.pin:  # (Stage 659's ablation) numbers every row has the same: "name=value" by commas, a name with "+" for spaces
                from smell import procedural

                names = learned.PARTS + [procedural.KNOBS["bands"][k] for k in drawn.free] + ["soft before", "soft after"][: getattr(drawn, "own", 0)]
                pin = {names.index(k.replace("+", " ")): float(v) for k, v in (kv.split("=") for kv in args.pin.split(","))}
                config |= {"pin": args.pin}
            got = learned.found_together(drawn, critics, [t[keep] for t in ts], qs[keep], rng, args.steps, args.tell, said=say, first=first, rate=args.rate, pin=pin, l1=args.l1)
            model = learned.Found([ids[k] for k in keep], got, config=config)
        print(learned.found_keep(model, args.name))
        return 0
    if args.cmd == "middle":  # (Stage 659) several starts' rows as one table
        import numpy as np

        from smell import learned

        starts = [learned.found_table(n) for n in args.of.split(",")]
        assert all(t is not None for t in starts), [n for n, t in zip(args.of.split(","), starts) if t is None]
        ids = starts[0].ids
        rows, which = learned.middle_of(np.stack([t.of(ids) for t in starts]), args.how)
        config = {k: v for k, v in starts[0].config.items() if k != "seed"} | {"of": args.of.split(","), "middle": args.how, "from": [int(w) for w in which]}
        if args.own:  # the lab's own rows are final before the wide rows are found against them: none of them moves
            from smell import tell

            own, lab_ = learned.found_table(args.own), tell.lab_smells()
            assert starts[0].config.get("by") == "words" and own is not None
            at = {w: k for k, w in enumerate(ids)}
            rows = rows.copy()
            rows[[at[w] for w in lab_["words"]]] = own.of(lab_["ids"])
            config |= {"own": args.own, "polished": list(lab_["words"])}
        print(learned.found_keep(learned.Found(ids, rows, config=config), args.name))
        if args.how == "medoid":
            print("rows of each start:", {n: int((which == k).sum()) for k, n in enumerate(args.of.split(","))})
        pairs = [learned.agree(starts[i].of(ids), starts[j].of(ids)) for i in range(len(starts)) for j in range(i + 1, len(starts))]
        if pairs:
            print("two starts agree (the pairs' mean): " + ", ".join(f"{k} {np.mean([p[k] for p in pairs]):.2f}" for k in pairs[0] if k != "each"))
        if args.against:
            a = learned.agree(rows, learned.found_table(args.against).of(ids))
            print(f"against {args.against}: " + ", ".join(f"{k} {v:.2f}" for k, v in a.items() if k != "each"))
        return 0
    if args.cmd == "bake":  # (Stage 684)
        from smell import lab, learned, shipped, tell

        model, doc = learned.found_table(args.name), lab.load()
        if model is None or model.config.get("by") != "words":
            print(f"{args.name}: no kept table by words")
            return 2
        wrong = lab.faults(doc, lab.airborne())
        if wrong:
            print("not baked, the rows are not settled:\n  " + "\n  ".join(wrong))
            return 1
        wide = lab.wide(doc)["rows"]
        lacks = sorted({r["words"] for r in doc["rows"] + wide if r.get("decision") == "described"} - set(model.ids))
        if lacks:
            print(f"not baked: {len(lacks)} rows' words have no look in {args.name} (make smell-found WIDE=1 NAME={args.name}): " + "; ".join(lacks[:5]))
            return 1
        table = shipped.bake(model, doc, wide, tell.ALTERED)
        to = Path(args.out) if args.out else shipped.FILE
        to.parent.mkdir(parents=True, exist_ok=True)
        to.write_text(shipped.text_of(table), encoding="utf-8")
        print(f"{to}: " + ", ".join(f"{v} {k}" for k, v in shipped.counts(table).items()))
        return 0
    if args.cmd == "rest":  # (Stage 659) numbers at their nothing where neither the eye nor the recognition can tell
        import json as _json

        from smell import learned, procedural, tell
        from smell.encoders import Encoder

        procedural.SHARP = True  # as the game draws
        model = learned.found_table(args.name)
        enc, smells, margin = Encoder(args.by, args.device), tell.lab_smells(), tell.REST if args.margin is None else args.margin
        shares = [float(v) for v in args.seen.split(",") if v] or [tell.SEEN]
        say = lambda line: print(line, flush=True)  # noqa: E731
        rows, report = tell.rested(model, enc, margin, shares[0], said=say, kind=args.kind or tuple(n for n in args.loose.split(",") if n))
        print(_json.dumps(report, indent=1))
        for share in [] if args.kind or args.loose or len(model.rows) > 200 else shares[1:]:  # what a looser or a stricter eye would do, reported alone (a wide table: the first alone, within a hold)
            tell.rested(model, enc, 1.0, share, said=say)
        if args.keep and report.get("kept", True):
            rested = learned.Found(model.ids, rows, config=model.config | {"rest": {k: v for k, v in report.items() if k != "numbers"}})
            print(learned.found_keep(rested, args.keep))
            if args.keep_lab:
                config = {k: v for k, v in rested.config.items() if k not in ("by", "polished", "scales")} | {"of_table": args.keep}
                print(learned.found_keep(learned.Found(smells["ids"], rested.of(smells["words"]), config=config), args.keep_lab))
        return 0
    if args.cmd == "relatives":
        import json

        from smell import learned, relatives

        if args.table:
            from smell import tell

            model = learned.found_table(args.table)
            if model is None:
                print(f"no kept table {args.table}")
                return 2
            enc = None
            if args.by != "none":
                from smell.encoders import Encoder

                enc = Encoder(args.by, args.device)
            got, each = tell.of_table(model, enc=enc, said=lambda line: print(line, flush=True), **({} if args.strength is None else {"strength": args.strength}))
            n, far = got["numbers"], got["from_its_nearest_relative"]
            print(f"{got['rows']} compounds of {got['distinct_words']} distinct words; {got['with_a_relative']} of them have a relative over the floor ({got['floor']}); "
                  f"{got['same_words_as_its_nearest_relative']} have their nearest relative's own words")  # fmt: skip
            print("F1 in the look's numbers, from its nearest relative: " + ", ".join(f"{k} {v}" for k, v in n["nearer"].items()))
            print("  from five relatives: " + ", ".join(f"{k} {v}" for k, v in got["of_five"]["nearer"].items()) + f"; with the shift {got['of_five']['nearer_with_the_shift']['with the shift']}")
            print(f"from its nearest relative's look at a strength of {got['strength']}, colour: given {far['colour_jnd']['given']} just-noticeable differences, true {far['colour_jnd']['true']}, "
                  f"a stranger {far['colour_jnd']['a_stranger']} (under one: given {far['colour_jnd']['given_under_one']}, true {far['colour_jnd']['true_under_one']}); "
                  f"form: given {far['form']['given']}, true {far['form']['true']}, a stranger {far['form']['a_stranger']}" + (f"; by {args.by}: {far[args.by]}" if args.by in far else ""))  # fmt: skip
            print("what else a row says, from five relatives: " + "; ".join(f"{k}: r {v['r']}, off by {v['off']} (the mean for all: {v['off_of_the_mean']})" for k, v in got["more"].items()))
            print("which numbers wander between a compound and its nearest relative (0.75 alike and over; 1.41: as two strangers'): " + ", ".join(f"{k} {v}" for k, v in n["wanders"]["0.75"].items()))
            print(f"F3: the same again {n['again']}; two compounds of the same relatives differ {n['two_differ']}")
            print(tell.no_row_sheet(each, tell.lab_smells()["ids"], f"{args.out}/table_{args.table}_no_row.png"))
            if args.record:
                Path(args.record).write_text(json.dumps({"format": "smell-relatives-rows/1", "table": args.table, "scored_by": args.by} | got, indent=1, sort_keys=True) + "\n", encoding="utf-8")
            return 0
        model, got, _ = relatives.of_space(learned.smells(args.space), args.fold)
        got |= {"space": args.space, "fold": args.fold, "spread_by_likeness": {f"{relatives.EDGES[b]:.2f}": round(float(v), 3) for b, v in enumerate(model.spread.mean(axis=1))}}
        print(f"relatives: {got['known']} rows known, {got['rows']} held out; under a likeness of {got['floor']} relatives tell nothing ({got['relatives_share']} of the held-out rows have one over it)")
        print("F1, nearer its own row's true smell than another's: " + ", ".join(f"{k} {v}" for k, v in got["nearer"].items()))
        print(f"F2, as far from its nearest relative as the true smell is: {got['apart']['ratio']} at a strength of {got['strength']}, {got['apart']['ratio_in_full']} in full, "
              f"{got['apart']['ratio_of_a_copy']} a copy; the directions' spreads go together at {got['directions']}")
        print(f"F3: the same again {got['again']}; two compounds of the same relatives differ {got['two_differ']}")
        if args.record:
            Path(args.record).write_text(json.dumps({"format": "smell-relatives/1"} | got, indent=1, sort_keys=True) + "\n", encoding="utf-8")
        return 0
    if args.cmd == "tell":
        import json

        import numpy as np

        from smell import learned, procedural, tell

        procedural.SHARP = bool(args.sharp)
        s = learned.smells(args.space)
        at = np.flatnonzero(s.fold == args.fold)
        enc = None
        if args.by != "none":
            from smell.encoders import Encoder

            enc = Encoder(args.by, args.device)
        for name in args.model.split(","):
            model = learned.found_table(name[6:]) if name.startswith("table:") else learned.kept(name)
            if model is None:
                print(f"{name}: no such kept mapping")
                return 2
            wide = getattr(model, "config", {}).get("by") == "words"  # (Stage 654) a table kept by words: every distinct words' look, not the lab's alone
            out = tell.measure(model, enc, held={"q": s.q[at], "irritant": s.irritant[at]}, said=lambda line, name=name: print(f"{name}: {line}", flush=True),
                               smells=tell.of_words(model) if wide else None)  # fmt: skip
            out |= {"scored_by": args.by, "fold": args.fold, "space": args.space, "config": model.config}
            d2 = out["d2"]
            print(f"{name}: D2: {len(d2['pairs'])} pairs the same to the eye, {len(d2['failures'])} of smells not alike; by colour {d2['colour_apart_share']} of pairs apart, by form {d2['form_apart_share']}")
            print(f"{name}: D4: " + ", ".join(f"{eye} {v['same_pairs']} the same ({v['failures']} not alike)" + (f", recognised {v['top1']}" if "top1" in v else "") for eye, v in out["d4"].items()))
            print(f"{name}: D5: spread " + ", ".join(f"{k} {v}" for k, v in out["d5_lab"]["spread"].items()) + f"; directions {out['d5_lab']['dims']}")
            if "d1" in out:
                print(f"{name}: D1 {out['d1']['top1']}; D3 on the lab's {out['d3_lab']}; S1 {out.get('s1_lab')}; M {out['m']}")
            if "p2" in out:
                print(f"{name}: S2 {out['s2']}; P2 {out['p2']}")
            p1 = out["p1"]
            print(f"{name}: P1: a pulse moves a look's colours by {p1['own']['median']} just-noticeable differences (the median at each smell's own pleasantness; the least {p1['own']['least']}, {p1['own']['under_one']} of {p1['own']['smells']} under one); "
                  "which way it goes read by " + ", ".join(f"{eye} {v['1.0']}/{v['0.25']}" for eye, v in p1["told"].items()) + " (at the most/a quarter)")
            if args.sharp:
                name += ":sharp"
            if wide:
                print(tell.words_sheet(model, f"{args.out}/{name.replace(':', '_')}_words.png"))
                out.pop("looks")  # the rows are the table's own: not said again, hundreds of them, in a record
                out["d1"] = {k: out["d1"][k] for k in ("top1", "chance")} | {"taken_for_another": len(out["d1"]["taken_for"])} if "d1" in out else None
                out["d2"] = out["d2"] | {"pairs": len(d2["pairs"]), "failures": len(d2["failures"]), "failures_farthest": sorted(d2["failures"], key=lambda p: -p["smells_apart"])[:12]}
            else:
                print(tell.sheet(model, f"{args.out}/{name.replace(':', '_')}_lab.png"))
                print(tell.moving(model, f"{args.out}/{name.replace(':', '_')}_moving.png"))
            if args.record:
                doc = json.loads(Path(args.record).read_text()) if Path(args.record).exists() else {"format": "smell-tell/1", "runs": {}}
                doc["runs"][name] = out
                Path(args.record).write_text(json.dumps(doc, indent=1, sort_keys=True) + "\n", encoding="utf-8")
        return 0
    if args.cmd == "learned":
        import json

        import numpy as np

        from smell import learned, space

        out = learned.run(args.device, args.fold, args.code, args.two, args.steps, args.dealt, tuple(args.on.split(",")), tuple(args.by.split(",")),
                          grid=args.grid, against=not args.plain, kind=args.kind, smell=args.space, linear=args.linear, warm=args.warm, spend=args.spend,
                          tell=args.tell, fixed=dict(learned.FIXED) if args.seven else None)  # fmt: skip
        if "unfinished" in out:
            return 0
        model = learned.kept(out["name"])
        if args.fold < 0:  # fitted on every smell: nothing held out to draw or score; make smell-tell asks it of the lab's smells
            print(f"{out['name']}: fitted on every smell and kept")
            return 0
        print(learned.sheet(model, f"{args.out}/{out['name']}_codes.png"))
        s = learned.smells(args.space)
        held = np.flatnonzero(s.fold == args.fold)
        if args.kind == "bands":  # the space as a map of the look, walks across it, and its knobs beside the ones found smell by smell
            from smell import dream, graph, procedural

            print(learned.atlas(model, s, f"{args.out}/{out['name']}_map.png", held))
            print(learned.atlas(model, s, f"{args.out}/{out['name']}_map_read.png", held, read=True))
            at = {smi: i for i, smi in enumerate(s.smiles)}
            named = {m["name"]: at.get(graph.canonical(m["smiles"])) for m in json.loads(dream.SMELLS.read_text(encoding="utf-8"))["smells"]}
            want = [("ammonia", "vanillin"), ("acetic acid", "diacetyl"), ("hexanal", "skatole"), ("menthol", "eugenol"), ("limonene", "indole"), ("ethyl acetate", "guaiacol")]
            want = [(a, b) for a, b in want if named.get(a) is not None and named.get(b) is not None]
            print(learned.walks(model, s, [(named[a], named[b]) for a, b in want], want, f"{args.out}/{out['name']}_walks.png"))
            record = Path("bench/smell/procedural.json")
            found = json.loads(record.read_text()).get("spoken", {}).get("bands_experience_spoken") if record.exists() else None
            if found:  # two ways to a smell's knobs: found for its words alone, and mapped from its point
                keys = [k for k in found["q"] if named.get(k) is not None]
                idx = np.array([named[k] for k in keys])
                mapped = model.params(s.q[idx], s.irritant[idx])[:, 6:]
                alone = np.array([found["q"][k] for k in keys])
                free = [procedural.KNOBS["bands"][k] for k in model.look.free]
                alone = alone[:, model.look.free]
                out["knobs_with_found"] = {name: round(float(np.corrcoef(mapped[:, j], alone[:, j])[0, 1]), 3) for j, name in enumerate(free)}
                out["knobs_with_found"]["smells"] = len(keys)
                out["knob_spread"] = {name: round(float(v), 3) for name, v in zip(free, model.params(s.q[held], s.irritant[held])[:, 6:].std(axis=0))}
                print("each knob, mapped from the point against found for the words alone (" + str(len(keys)) + " smells): " + ", ".join(f"{k} {v}" for k, v in out["knobs_with_found"].items() if k != "smells"))
                print("each knob's spread over the held-out smells: " + ", ".join(f"{k} {v}" for k, v in out["knob_spread"].items()))
        pick = held[np.random.default_rng(0).choice(len(held), 60, replace=False)]
        print(learned.sheet(model, f"{args.out}/{out['name']}_smells.png", model.params(s.q_read[pick], s.irritant[pick]), [s.asked[i] for i in pick]))
        if args.record:
            doc = json.loads(Path(args.record).read_text()) if Path(args.record).exists() else {"format": "smell-learned/1", "runs": {}}
            doc["runs"][out["name"]] = out
            Path(args.record).write_text(json.dumps(doc, indent=1, sort_keys=True) + "\n")
        return 0
    if args.cmd == "told":
        import json

        import numpy as np
        import torch

        from smell import learned, rank, space

        torch.set_num_threads(max(1, args.jobs))
        have = learned.found_kept(learned.found_store())
        if not have:
            print("no found parameters kept: make smell-learned KIND=bands WARM=384 STEPS=0 first", file=sys.stderr)
            return 1
        again = learned.found_kept(learned.found_store(again=True))
        if args.again and len(again) < args.again:
            again = learned.found_again(args.device, learned.smells("S3"), have, args.again, said=lambda line: print(line, flush=True))
            np.savez(learned.found_store(again=True), names=np.array(list(again)), params=np.stack(list(again.values())).astype(np.float32))
        out = {}
        for kind in args.space.split(","):
            s = learned.smells(kind)
            got = out[kind] = learned.told(s, have, again=again or None, prompts=space.prompts_of(rank._Kept(learned.TRAINED_ON[0]), s.asked))
            cols = [c for c in ("ridge", "ridge_read", "ridge_whole", "network", "ridge_prompt", "ceiling") if c in got]
            print(f"\n{kind}: {got['smells']} smells' found parameters, {got['folds']} folds; the share of each a smell's point tells (0 nothing, 1 all)")
            print(f"{'':18}" + "".join(f"{c:>14}" for c in cols + ["spread"]))
            for name in list(got["ridge"]):
                print(f"{name:18}" + "".join(f"{got[c][name]:14.3f}" for c in cols) + (f"{got['spread'][name]:14.3f}" if name in got["spread"] else ""))
        if args.record:
            doc = json.loads(Path(args.record).read_text()) if Path(args.record).exists() else {"format": "smell-learned/1", "runs": {}}
            doc["told"] = out
            Path(args.record).write_text(json.dumps(doc, indent=1, sort_keys=True) + "\n")
        return 0
    if args.cmd == "dream":
        import json

        import torch

        from smell import dream

        torch.set_num_threads(max(1, args.jobs))
        things = args.study == "things"
        cut = (0 if things else dream.CUT) if args.cut is None else args.cut
        name = args.study + ("" if things else ("_plain" if args.plain else "") + (f"_cut{cut}" if cut else "_free") + (f"_edge{args.edge:g}" if args.edge else "") + (f"_repeat{args.repeat:g}" if args.repeat else ""))
        modes = tuple(args.modes.split(",")) if args.modes else None
        drawn = dream.run(args.device, study=args.study, against=False if args.plain else None, modes=modes, cut=cut, count=args.count, second=args.second, edge=args.edge, repeat=args.repeat)
        out = dream.report(drawn, args.study)
        out["against_depiction"] = not things and not args.plain
        out["cut"], out["edge_cost"], out["repeat_paid"], out["numbers_a_mask"] = cut, args.edge, args.repeat, dream.numbers(cut)
        out["headroom"] = dream.headroom(drawn, args.device, study=args.study)
        if "mask" in drawn:
            out["apart"] = dream.apart(drawn["mask"], args.device, study=args.study)
            print("the masks taken apart: " + ", ".join(f"{k} {v}" for k, v in out["apart"].items()))
            if not things:
                out["elements"] = el = dream.elements(drawn["mask"], args.device, study=args.study)
                print(f"the elements, by {el['scored_by']}: " + ", ".join(f"{k} {v}" for k, v in el["share"].items()) + f"; a mask's and its words' agree {el['agree']} (a seventh by chance), the tables together {el['together']}")
                print("  " + "; ".join(f"{k}: {v['mask']} (words: {v['words']})" for k, v in el["smells"].items()))
        for mode in drawn:
            print(dream.sheet(drawn[mode], args.out.replace(".png", f"_{name}_{mode}.png"), study=args.study))
            if any(seed for _, seed in drawn[mode]):
                print(dream.sheet(drawn[mode], args.out.replace(".png", f"_{name}_{mode}_again.png"), seed=1, study=args.study))
        h = out["headroom"]
        print(f"scored by {h['scored_by']}: drawn " + ", ".join(f"{k} {v:.3f}" for k, v in h["drawn"].items()) + "; each look's best: " + ", ".join(f"{k} {v:.3f}" for k, v in h["looks"].items()))
        for mode, doc in out["modes"].items():
            for part in ("attributes", "mask"):
                for attr, v in doc.get(part, {}).items():
                    again = f"  the same smell drawn twice: {v['consistency']:.2f}" if "consistency" in v else ""
                    print(f"  {mode:<5}{'(mask) ' if part == 'mask' else ''}{attr:<14} mean {v['mean']:.3f}  spread {v['spread']:.3f}  ({v['least']:.3f} to {v['most']:.3f}){again}")
        if args.record:
            doc = json.loads(Path(args.record).read_text()) if Path(args.record).exists() else {"format": "smell-dream/2", "removed": dream.REMOVED, "studies": {}}
            doc["studies"][name] = out
            Path(args.record).write_text(json.dumps(doc, indent="\t") + "\n")
        return 0
    if args.cmd == "procedural":  # (Stage 619) a look of a few knobs fitted to the gradient study's masks
        import json

        import numpy as np
        import torch

        from smell import dream, procedural
        from smell.encoders import Encoder

        torch.set_num_threads(max(1, args.jobs))
        print(procedural.knobs_sheet(args.look, f"{args.out}/procedural_{args.look}_knobs.png"))
        if args.knobs:
            return 0
        if args.screen:  # one made-up screen of it three ways: what the overlay could be
            found = json.loads(Path("bench/smell/procedural.json").read_text())["spoken"][f"{args.look}_{args.study}_spoken"]
            names = args.screen.split(",")
            tones = {"ammonia": [[0.36, 0.25, 0.55], [0.35, 0.78, 0.80]], "vanillin": [[0.72, 0.52, 0.62], [0.96, 0.92, 0.84]], "hexanal": [[0.16, 0.45, 0.34], [0.45, 0.82, 0.42]],
                     "acetic acid": [[0.62, 0.16, 0.42], [0.36, 0.80, 0.52]], "diacetyl": [[0.25, 0.32, 0.62], [0.86, 0.66, 0.30]], "menthol": [[0.24, 0.30, 0.20], [0.50, 0.62, 0.48]]}  # fmt: skip
            smells = {n: {"q": found["q"][n], "colours": tones.get(n, [[0.3, 0.3, 0.4], [0.9, 0.85, 0.7]])} for n in names}
            print(procedural.screen(f"{args.out}/procedural_{args.look}_screen.png", smells))
            return 0
        args.table = args.table or (512 if args.speak else 2048)
        args.steps = args.steps or (80 if args.speak else 60)
        if args.speak:  # the knobs found for each smell's words, through the encoders the gradient study draws by
            ps = dream.prompts(args.study)
            encs = [Encoder(name, args.device) for name in dream.TRAINED_ON]
            texts = [torch.tensor(dream.texts_of(e, [p["words"] for p in ps]), device=args.device) for e in encs]
            got = procedural.speak([dream.Critic(e) for e in encs], texts, list(range(min(args.count, len(ps)))), args.look, table=args.table, steps=args.steps,
                                   said=lambda line: print(line, flush=True))  # fmt: skip
            del encs
            out = procedural.spoken(got, args.look, Encoder(dream.SCORED_BY, args.device), args.study)
            name = f"{args.look}_{args.study}_spoken"
            print(procedural.spoken_sheet(got, args.look, f"{args.out}/procedural_{name}.png", study=args.study))
            print(f"{args.look}'s knobs found for {out['smells']} smells' words, by {out['scored_by']}: both {out['both']}, shape alone {out['shape_alone']}, colour alone {out['colour_alone']}; its masks: " + ", ".join(f"{k} {v}" for k, v in out["mask"].items()))
            if "elements" in out:
                el = out["elements"]
                print("  the elements: " + ", ".join(f"{k} {v}" for k, v in el["share"].items()) + f"; a mask's and its words' agree {el['agree']} (a seventh by chance), the tables together {el['together']}")
                print("  " + "; ".join(f"{k}: {v['mask']} (words: {v['words']})" for k, v in el["smells"].items()))
            print("  each knob's spread over the smells: " + ", ".join(f"{k} {v}" for k, v in out["knob_spread"].items()))
            if args.record:
                doc = json.loads(Path(args.record).read_text()) if Path(args.record).exists() else {"format": "smell-procedural/1", "fits": {}}
                doc.setdefault("spoken", {})[name] = out
                Path(args.record).write_text(json.dumps(doc, indent="\t") + "\n")
            return 0
        cut = 0 if args.cut is None else args.cut
        made = dream.run(args.device, study=args.study, cut=cut, count=args.count, second=0, edge=args.edge, repeat=args.repeat)["mask"]
        n = sum((i, 0) in made for i in range(len(dream.prompts(args.study))))
        targets = np.stack([made[(i, 0)]["mask"] for i in range(n)])
        eye = Encoder(procedural.FIT_BY, args.device)
        fits = procedural.fit(targets, args.look, dream.Critic(eye), eye.images, n=args.table, steps=args.steps, said=lambda line: print(line, flush=True))
        del eye
        out = procedural.report(made, fits, args.look, Encoder(dream.SCORED_BY, args.device), args.study)
        name = f"{args.look}_{args.study}" + (f"_cut{cut}" if cut else "_free") + (f"_edge{args.edge:g}" if args.edge else "") + (f"_repeat{args.repeat:g}" if args.repeat else "")
        print(procedural.sheet(made, fits, args.look, f"{args.out}/procedural_{name}.png", study=args.study))
        print(f"{args.look} fitted to {n} masks ({name}), by {out['scored_by']}: words: the targets {out['words']['target']}, the fits {out['words']['fit']}; colourless: {out['shape']['target']}, {out['shape']['fit']}; a fit's nearness to its target {out['near']}")
        if "elements" in out:
            print(f"  a fit shows its target's element {out['elements']['agree']} of the time (a seventh by chance); the tables together {out['elements']['together']}")
            print("  " + "; ".join(f"{k}: {v['target']} -> {v['fit']}" for k, v in out["elements"]["smells"].items()))
        print("  each knob's spread over the smells: " + ", ".join(f"{k} {v}" for k, v in out["knob_spread"].items()))
        if args.record:
            doc = json.loads(Path(args.record).read_text()) if Path(args.record).exists() else {"format": "smell-procedural/1", "fits": {}}
            doc["fits"][name] = out
            Path(args.record).write_text(json.dumps(doc, indent="\t") + "\n")
        return 0
    if args.cmd == "report":
        from smell import report

        print(report.write(args.record, args.out))
        return 0
    if args.cmd == "gallery":
        from smell import gallery

        print(gallery.write(args.out))
        if args.selftest:
            got = gallery.selftest(args.out)
            print(got)
            n = len(final_names := gallery.final.FINALISTS)
            ok = got["parts"] == {1: 4, 2: 4, 3: 4, 4: 1, 5: 1} and got["letters"] == n and got["programs"] >= 5 and all(v > 1 for v in got["drawn"].values())
            print("the gallery's walk: " + ("ok" if ok else "FAILED"))
            return 0 if ok else 1
        return 0
    if args.cmd == "verdict":
        import json

        from smell import verdict

        v = verdict.run(args.file)
        print(verdict.table_of(v))
        if args.record:
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump(v, f, indent="\t")
                f.write("\n")
        return 0
    if args.cmd == "judge":
        import json

        from smell import judge

        ts = judge.trials()
        if args.step == "estimate":
            print(json.dumps(judge.estimate(ts), indent=1))
        elif args.step == "sheet":  # some trials as the judge would see them, for a person to look at first
            Path(args.out).mkdir(parents=True, exist_ok=True)
            renderers: dict = {}
            for kind in ("fits", "better", "stronger", "pleasant"):
                for k, t in enumerate([t for t in ts if t["kind"] == kind][:: max(1, len([t for t in ts if t["kind"] == kind]) // 4)][:4]):
                    for letter, spec in zip("AB", t["pictures"]):
                        Path(args.out, f"{kind}{k}_{letter}.png").write_bytes(judge.picture(renderers, spec))
                    Path(args.out, f"{kind}{k}.txt").write_text(t["text"] + f"\n(right: {t.get('right', t.get('names'))})\n", encoding="utf-8")
            print(args.out)
        elif args.step == "send":
            if not args.yes:
                print("the judge is paid for: say its estimate to the user first (judge estimate), then send with --yes")
                return 2
            print(json.dumps(judge.send(only=args.only)))
        else:
            got = judge.take()
            if got is None:
                print("the batch has not ended yet")
                return 3
            board = Path("bench/smell/leaderboard.json")
            v = judge.score(ts, got["answers"], json.loads(board.read_text(encoding="utf-8")) if board.exists() else None)
            v["usage"], v["dollars"], v["failed"], v["only"] = got["usage"], got["dollars"], got["failed"], got["only"]
            print(judge.table_of(v))
            print(f"paid: {got['usage']} tokens, ${got['dollars']}; failed: {got['failed']}")
            if args.record:
                with open(args.record, "w", encoding="utf-8") as f:
                    json.dump(v, f, indent="\t")
                    f.write("\n")
        return 0
    if args.cmd == "psycho":
        from smell import psycho_fit

        print(psycho_fit.growth())
        return 0
    if args.cmd == "panel":
        import json

        import torch

        from smell import panel

        torch.set_num_threads(max(1, args.jobs))
        report = panel.run(args.model, jobs=args.jobs)
        print(panel.table_of(report))
        if args.record:
            with open(args.record, "w", encoding="utf-8") as f:
                json.dump(panel.recorded(report), f, indent="\t")
                f.write("\n")
        return 0
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
