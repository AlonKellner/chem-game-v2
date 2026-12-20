"""The structures of the compounds PubChem's odour annotations name, asked of PubChem (PUG REST).

Standard library alone, as cache.py: every download runs with the machine's own python3 (the Makefile's
smell-fetch), which has its certificates; the pipeline's interpreter then only reads what the cache holds.
"""

from __future__ import annotations

import csv
import io
import json
import time
import urllib.parse
import urllib.request

from . import cache

_PUG = "https://pubchem.ncbi.nlm.nih.gov/rest/pug/compound/cid/property/ConnectivitySMILES,MolecularWeight/CSV"
SOURCES = ("pubchem_odor", "pubchem_odor_threshold")


def one_cid(row: dict) -> int | None:
    """The compound an annotation is about; None for one about a mixture or a class (several CIDs, or none)."""
    cids = row.get("LinkedRecords", {}).get("CID", [])
    return int(cids[0]) if len(cids) == 1 else None


def annotations(source: str) -> list[dict]:
    out = []
    for name in cache.ledger()["sources"][source]["files"]:
        with open(cache.fetch(source, name), encoding="utf-8") as f:
            out += json.load(f)["Annotations"]["Annotation"]
    return out


def structures(pin: bool = False):
    """structures.csv (cid, smiles, mass) in the cache: asked once, 200 CIDs a request, then held to its hash."""
    path = cache.path_of("pubchem_structures", "structures.csv")
    if not path.exists():
        cids = sorted({c for src in SOURCES for r in annotations(src) if (c := one_cid(r))})
        rows = []
        for i in range(0, len(cids), 200):
            body = urllib.parse.urlencode({"cid": ",".join(map(str, cids[i : i + 200]))}).encode()
            req = urllib.request.Request(_PUG, data=body, headers={"User-Agent": cache.AGENT})
            with urllib.request.urlopen(req, timeout=120) as r:
                rows += list(csv.DictReader(io.StringIO(r.read().decode("utf-8"))))
            time.sleep(0.3)  # under PubChem's five requests a second
        path.parent.mkdir(parents=True, exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="") as f:
            w = csv.writer(f)
            w.writerow(["cid", "smiles", "mass"])
            for r in rows:
                w.writerow([r["CID"], r["ConnectivitySMILES"], r["MolecularWeight"]])
    return cache.hold("pubchem_structures", "structures.csv", pin=pin)
