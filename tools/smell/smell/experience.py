"""A smell's description without its sources: the experience's own words (Stage 619).

The user (2026-12-20): "they should actually optimize for the abstract representation of a smell given the
descriptors of the smell ... Using smell descriptors detaches the source from its smelled experience, and that
should be the core of our efforts." A description names things (banana, rose, garlic), families of things as
adjectives (fruity, floral, sulfurous) and qualities of the experience (sweet, sharp, warm, heavy). An encoder asked
for a picture of the first draws the thing (`dream.py`, the first study). `experience.json` says which word is
which; `words` reads a description's words of the tiers asked, in the order said, each once.
"""

from __future__ import annotations

import json
import re
from functools import lru_cache
from pathlib import Path

FILE = Path(__file__).resolve().parent.parent / "experience.json"
TIERS = ("thing", "family", "quality")
EXPERIENCE = ("family", "quality")  # a prompt without things
QUALITIES = ("quality",)


@lru_cache(maxsize=1)
def table() -> dict:
    doc = json.loads(FILE.read_text(encoding="utf-8"))
    tier = {w: t for t in TIERS for w in doc[t]}
    assert len(tier) == sum(len(doc[t]) for t in TIERS), "a word is in two tiers"
    return {"tier": tier, "same": doc["same"]}


def tier_of(word: str) -> str | None:
    return table()["tier"].get(word)


def words(text: str, keep: tuple = EXPERIENCE) -> list[str]:
    """The description's words of the tiers kept, in the order said, each once. A phrase that is no word of the
    table ("sharp penetrating", "like bitter almonds", "sweet pungent") is read word by word, so its qualities are
    kept and what it compares the smell to is not."""
    t = table()
    out: list[str] = []
    for phrase in re.split(r"[,;.]", text.lower()):
        phrase = phrase.strip()
        found = [phrase] if phrase in t["tier"] else [w for w in re.findall(r"[a-z]+", phrase) if w in t["tier"]]
        for w in found:
            if t["tier"][w] in keep:
                w = t["same"].get(w, w)
                if w not in out:
                    out.append(w)
    return out


def prompt(text: str, keep: tuple = EXPERIENCE) -> str:
    return ", ".join(words(text, keep))
