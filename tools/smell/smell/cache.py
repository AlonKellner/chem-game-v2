"""Where the pipeline keeps what it downloads and makes, and how a download is held to what was read.

Nothing fetched is committed (docs/roadmap/SMELL.md §10): each source's file lives in a directory of its own under
the cache, and `sources.json` (committed) says where it came from, under which terms, and its SHA-256 as first read.
A later fetch that gives other bytes is refused, so a result can be traced to the rows it was made from.
"""

from __future__ import annotations

import hashlib
import json
import os
import sys
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
LEDGER = HERE.parent / "sources.json"
AGENT = "smell-research-client"  # a generic client name: no person's or project's details leave the machine


def root() -> Path:
    """The cache: SMELL_CACHE, else beside the game's other caches."""
    env = os.environ.get("SMELL_CACHE")
    if env:
        return Path(env)
    home = Path.home()
    mac = home / "Library" / "Caches"
    return (mac if mac.is_dir() else home / ".cache") / "chem-game-v2" / "smell"


def ledger() -> dict:
    with open(LEDGER, encoding="utf-8") as f:
        return json.load(f)


def write_ledger(doc: dict) -> None:
    with open(LEDGER, "w", encoding="utf-8") as f:
        json.dump(doc, f, indent="\t", ensure_ascii=False)
        f.write("\n")


def sha256_of(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def path_of(source: str, name: str) -> Path:
    """A source's file in the cache: each source a directory of its own."""
    return root() / "data" / source / name


def fetch(source: str, name: str, *, pin: bool = False, quiet: bool = False) -> Path:
    """The file `name` of `source`, downloaded once and held to the ledger's hash.

    pin: a file the ledger has no hash for is given the one read now (the first fetch of a new source).
    """
    row = ledger()["sources"][source]["files"][name]
    path = path_of(source, name)
    if not path.exists() and "url" not in row:
        raise SystemExit(f"{source}/{name}: made from other fetches ({row.get('made', '?')}), not downloaded by itself")
    if not path.exists():
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(path.suffix + ".part")
        req = urllib.request.Request(row["url"], headers={"User-Agent": AGENT})
        with urllib.request.urlopen(req, timeout=120) as r, open(tmp, "wb") as f:
            for block in iter(lambda: r.read(1 << 20), b""):
                f.write(block)
        tmp.replace(path)
        if not quiet:
            print(f"fetched {source}/{name} ({path.stat().st_size} bytes)", file=sys.stderr)
    return hold(source, name, pin=pin)


def hold(source: str, name: str, *, pin: bool = False) -> Path:
    """The cache's copy of a source's file held to the ledger's hash (pin: a file with none is given the one read)."""
    doc = ledger()
    row = doc["sources"][source]["files"][name]
    path = path_of(source, name)
    got = sha256_of(path)
    want = row.get("sha256")
    if want is None:
        if not pin:
            raise SystemExit(f"{source}/{name}: the ledger has no sha256 for it (fetch --pin writes the one read)")
        row["sha256"] = got
        row["bytes"] = path.stat().st_size
        write_ledger(doc)
    elif want != got:
        raise SystemExit(
            f"{source}/{name}: its bytes are not the ledger's (sha256 {got[:12]}.. against {want[:12]}..): "
            f"the source changed, or the cache's copy at {path} is damaged"
        )
    return path


def fetch_all(*, pin: bool = False, only: list[str] | None = None) -> list[Path]:
    out = []
    for source, entry in ledger()["sources"].items():
        if only and source not in only:
            continue
        for name, row in entry["files"].items():
            if "url" in row:
                out.append(fetch(source, name, pin=pin))
    return out


def made(*parts: str) -> Path:
    """A file the pipeline makes itself (features, folds, a model): under the cache's `made/`."""
    p = root() / "made" / Path(*parts)
    p.parent.mkdir(parents=True, exist_ok=True)
    return p
