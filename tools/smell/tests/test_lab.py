"""The lab's smell rows and the procedure that adds one (Stage 637): what a settled row is, and that the file is."""

from __future__ import annotations

import copy
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from smell import cache, lab  # noqa: E402

has_all = cache.path_of("keller_2016", "behavior.csv").exists() and cache.path_of("pubchem_odor", "odor_p1.json").exists()
has_minilm = cache.path_of("minilm", "config.json").exists()

GOOD = {
    "id": "ethyl acetate", "group": "sweet", "smiles": "CCOC(C)=O", "decision": "described", "words": "fruity, ethereal, sweet", "judged": ["sweet"],
    "said": [{"source": "pubchem_odor", "text": "Ether-like, fruity odor", "reference": "a handbook, p. 1"}],
    "threshold": {"ppm": 0.87, "kind": "measured", "source": "nagata_2003"},
    "pleasantness": {"value": 0.4, "basis": "its description: fragrant"}, "irritant": False,
}  # fmt: skip


def doc_of(*rows) -> dict:
    return {"format": lab.FORMAT, "rows": [copy.deepcopy(r) for r in rows]}


def test_a_settled_row_has_no_fault():
    assert lab.faults(doc_of(GOOD)) == []
    none = {"id": "nitrogen", "group": "game", "smiles": "N#N", "decision": "odourless", "species": ["nitrogen"],
            "said": [{"source": "pubchem_odor", "text": "Odorless gas"}]}  # fmt: skip
    kin = {"id": "ethyl propionate", "group": "sweet", "smiles": "CCC(=O)OCC", "decision": "relatives",
           "relatives": ["ethyl acetate"], "searched": "PubChem, NIOSH, Nagata 2003: no description"}  # fmt: skip
    assert lab.faults(doc_of(GOOD, none, kin), species=["nitrogen"]) == []


@pytest.mark.parametrize(
    "change, says",
    [
        ({"decision": "draft"}, "a draft"),
        ({"decision": "guessed"}, "its decision is none of"),
        ({"words": ""}, "no words"),
        ({"words": "banana, pineapple"}, "name only things"),
        ({"said": []}, "no source says how it smells"),
        ({"said": [{"source": "", "text": "fruity"}]}, "without its source"),
        ({"threshold": {"ppm": 0.0, "kind": "measured", "source": "x"}}, "no odour threshold"),
        ({"threshold": {"ppm": 1.0, "kind": "guessed", "source": "x"}}, "without its source or its kind"),
        ({"threshold": {"ppm": 1.0, "kind": "measured", "source": ""}}, "without its source or its kind"),
        ({"pleasantness": {"value": 1.5, "basis": "x"}}, "no pleasantness"),
        ({"pleasantness": {"value": 0.5, "basis": ""}}, "no pleasantness"),
        ({"irritant": None}, "whether it irritates"),
        ({"smiles": "not a molecule"}, "its structure is not read"),
        ({"group": "nice"}, "its group is none of"),
        ({"judged": []}, "the ones it names as judged"),
    ],
)
def test_each_way_a_described_row_is_not_settled_is_said(change, says):
    wrong = lab.faults(doc_of({**GOOD, **change}))
    assert len(wrong) == 1 and says in wrong[0] and wrong[0].startswith("ethyl acetate"), wrong


def test_an_odourless_row_and_a_row_by_its_relatives_say_what_they_rest_on():
    none = {"id": "argon", "group": "classic", "smiles": "[Ar]", "decision": "odourless"}
    assert "by no source and no search" in lab.faults(doc_of(none))[0]
    assert lab.faults(doc_of({**none, "searched": "PubChem: no statement; the Merck Index: odorless"})) == []
    kin = {"id": "ethyl propionate", "group": "sweet", "smiles": "CCC(=O)OCC", "decision": "relatives", "relatives": ["ethyl acetate"]}
    wrong = lab.faults(doc_of(kin))
    assert any("what was searched is not said" in w for w in wrong) and any("they are not rows here (ethyl acetate)" in w for w in wrong)


def test_a_species_that_can_be_in_the_air_without_a_row_says_the_command():
    wrong = lab.faults(doc_of(GOOD), species=["chlorine_gas"])
    assert wrong == ["chlorine_gas: the game's species can be in the air and has no settled row: make smell-row ID=chlorine_gas"]
    # a draft does not cover its species
    assert lab.uncovered(doc_of({**GOOD, "decision": "draft", "species": ["chlorine_gas"]}), ["chlorine_gas"]) == ["chlorine_gas"]


def test_mirror_images_are_two_rows_with_other_words():
    r = {**GOOD, "id": "(R)-carvone", "smiles": "CC1=CC[C@H](CC1=O)C(=C)C", "words": "minty, sweet, fresh", "judged": ["minty", "sweet", "fresh"]}
    s = {**GOOD, "id": "(S)-carvone", "smiles": "CC1=CC[C@@H](CC1=O)C(=C)C", "words": "minty, sweet, fresh", "judged": ["minty", "sweet", "fresh"]}
    wrong = lab.faults(doc_of(r, s))
    assert len(wrong) == 1 and "one constitution" in wrong[0] and "the same words" in wrong[0]
    assert lab.faults(doc_of(r, {**s, "words": "spicy, herbal, warm", "judged": ["spicy", "herbal", "warm"]})) == []
    assert lab.faults(doc_of(r, {**r})) != []  # and one id twice is said


def test_two_rows_of_one_id_are_said():
    assert any("two rows of one id" in w for w in lab.faults(doc_of(GOOD, GOOD)))


def test_pleasantness_is_measured_only_where_it_was_plainly_smelled():
    seen = {"said": [{"hedonic": 1.0, "odourless": False}], "keller": {"intensity": 72.0, "pleasantness": 0.5}}
    value, basis = lab.pleasantness_of(seen, estimate=-0.2)
    assert value == 0.7 and basis.startswith("measured")
    seen["keller"]["intensity"] = 12.0  # hardly smelled: the raters' mean is the scale's middle, not the smell's
    value, basis = lab.pleasantness_of(seen, estimate=-0.2)
    assert value == round(0.5 * lab.SIGN - 0.1, 2) and "equal parts" in basis
    assert lab.pleasantness_of({"said": [], "keller": None}, estimate=0.3) == (0.3, "estimated from its words (a ridge on Keller's ratings)")
    assert lab.pleasantness_of({"said": [{"hedonic": -1.0, "odourless": False}], "keller": None}) == (-lab.SIGN, "its description's own word (pleasant or foul)")
    assert lab.pleasantness_of({"said": [], "keller": None}) == (None, "")


def test_the_file_is_settled_and_covers_every_species_that_can_be_in_the_air():
    doc = lab.load()
    species = lab.airborne()
    assert len(species) >= 17 and "ammonia" in species and "steam" in species
    assert lab.faults(doc, species) == []


def test_the_file_holds_what_the_user_named():
    """The user's list (2026-12-20), by its three groups; the room's own air is odourless, so a room is neutral."""
    by = {r["id"]: r for r in lab.load()["rows"]}
    foul = ["hydrogen sulfide", "ethanethiol", "methanethiol", "triethylamine", "trimethylamine", "pyridine", "cadaverine", "butyric acid", "ammonia"]
    sharp = ["acetic acid", "chlorine", "bromine", "acetone", "diethyl ether", "formaldehyde"]
    sweet = ["isoamyl acetate", "ethyl acetate", "ethyl butyrate", "methyl salicylate", "benzaldehyde", "hydrogen cyanide",
             "(R)-limonene", "(S)-limonene", "(R)-carvone", "(S)-carvone"]  # fmt: skip
    for group, names in (("foul", foul), ("sharp", sharp), ("sweet", sweet)):
        for n in names:
            assert by[n]["group"] == group and by[n]["decision"] == "described", n
    for n in foul:
        assert by[n]["pleasantness"]["value"] < 0, n
    for n in sweet:  # but the limonene that smells of turpentine: "harsh" (Leffingwell)
        assert (by[n]["pleasantness"]["value"] > 0) == (n != "(S)-limonene"), n
    assert by["(R)-carvone"]["pleasantness"]["basis"].startswith("measured")  # the image Keller's raters smelled
    assert not by["(S)-carvone"]["pleasantness"]["basis"].startswith("measured")
    for n in ("nitrogen", "oxygen", "carbon dioxide", "steam"):
        assert by[n]["decision"] == "odourless", n
    assert by["(R)-carvone"]["words"] != by["(S)-carvone"]["words"]
    assert "smell" in by["hydrogen cyanide"]["note"]  # a share of people cannot smell it


@pytest.mark.skipif(not has_all, reason="the rows are not all in the cache (make smell-fetch)")
def test_what_is_found_for_a_compound_is_its_sources_statements_with_their_references():
    seen = lab.found("S")  # hydrogen sulfide
    assert 402 in seen["cids"] and any("rotten eggs" in s["text"] for s in seen["said"])
    assert all(s["reference"] and s["address"].startswith("https://pubchem.ncbi.nlm.nih.gov/compound/") for s in seen["said"])
    assert seen["abraham_ppm"] is not None and 1e-4 < seen["abraham_ppm"] < 1e-2
    assert seen["pubchem_ppm"] is not None and seen["pubchem_ppm"] > seen["abraham_ppm"]  # the older values read higher
    assert 0.5 < lab.hsdb_offset() < 1.2
    hurts = lab.found("N")["irritation"]  # ammonia: Ruth 1986's 72 mg/m3
    assert 90 < hurts["ppm"] < 115 and hurts["reference"] and hurts["address"].endswith("Odor-Threshold")
    text = lab.told("hydrogen sulfide", seen)
    assert "rotten eggs" in text and "Abraham" in text and "look in this order" not in text
    # a compound the cache is silent on: where else to look is said, and its draft is one
    silent = lab.found("CC1=CC[C@H](CC1=O)C(=C)C")
    assert silent["said"] == [] and "look in this order" in lab.told("(R)-carvone", silent)
    row = lab.draft("(R)-carvone", "CC1=CC[C@H](CC1=O)C(=C)C", silent, "sweet")
    assert row["decision"] == lab.DRAFT and "[C@H]" in row["smiles"] and row["threshold"]["kind"] == "estimated"
    assert any("a draft" in w for w in lab.faults({"format": lab.FORMAT, "rows": [row]}))


@pytest.mark.skipif(not has_all, reason="the rows are not all in the cache (make smell-fetch)")
def test_a_species_asked_for_by_its_id_is_drafted_under_the_compounds_name_and_a_settled_row_is_left():
    doc = {"format": lab.FORMAT, "rows": []}
    row, _, wrote = lab.row_for(doc, "isopropanol_vapour")
    assert wrote and row["id"] == "isopropanol" and row["species"] == ["isopropanol_vapour"] and row["decision"] == lab.DRAFT
    assert row["threshold"]["source"] == "abraham_2012" and row["smiles"] == "CC(C)O"
    doc["rows"][0] = {**row, "decision": "described", "words": "alcoholic, sharp"}
    again, _, wrote = lab.row_for(doc, "isopropanol_vapour")
    assert not wrote and again["words"] == "alcoholic, sharp"
    with pytest.raises(SystemExit, match="no structure known"):
        lab.row_for(doc, "unobtainium")


@pytest.mark.skipif(not (has_all and has_minilm), reason="the rows or the sentence encoder are not in the cache")
def test_the_table_places_mirror_images_apart_and_the_users_groups_mostly_with_their_own():
    t = lab.table(lab.load())
    pair = next(m for m in t["mirror"] if set(m["rows"]) == {"(R)-carvone", "(S)-carvone"})
    assert pair["apart"] > 0.1
    assert t["groups"]["nearest_is_own_group"] > 0.6
    assert all(t["asked"][i] for i in t["ids"])


def test_a_word_no_source_says_is_named_as_judged():
    """(Stage 684) a row's words are its sources' or the author's, and it says which."""
    r = {"words": "fruity, sour, rancid butter", "said": [{"source": "a handbook", "text": "Fruity odor"}, {"source": "a page", "says": "of butter gone rancid"}]}
    assert lab.unsaid(r) == ["sour"]
    doc = lab.load()
    for row in doc["rows"]:
        if row["decision"] == "described":
            assert sorted(row.get("judged", [])) == sorted(lab.unsaid(row)), row["id"]
    assert not any("effingwell" in s["source"] and "text" in s for row in doc["rows"] for s in row.get("said", []))


def test_a_record_holds_no_sources_words():
    """(Stage 684) the panel's and the pictures' records: how much was said, never what."""
    from smell import dream, panel

    kept = panel.recorded({"model": "m", "members": [{"name": "a", "said": "one, two; three", "words": ["four"]}]})
    assert kept["members"] == [{"name": "a", "words": ["four"], "said_characters": 15}] and "TERMS.md" in kept["removed"]
    ps = [{"key": "a", "words": "one, two", "said": "one, two, three"}]
    assert dream.asked_of(ps, "experience") == {"words_asked": {"a": 2}} and dream.asked_of(ps, "things") == {"asked": {"a": "one, two"}}
    root = panel.FILE.parents[2]
    import json

    assert all("said" not in m for m in json.loads((root / "bench/smell/panel.json").read_text())["members"])
    assert all("asked" not in s for s in json.loads((root / "bench/smell/dream.json").read_text())["studies"].values() if s["study"] != "things")
