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


# ---- the store is bounded (Stage 658): what the pipeline makes is made again by its commands, so the oldest of it
# goes when the store is past its most. (It reached 40 GB once, 32 of them renders of looks since dropped.)

MOST_GB = 12.0  # the most of what the store downloads and makes (SMELL_STORE_MOST_GB): the downloads are some 6.3
BOUNDED = ("data", "made")  # what the most is of: the interpreter beside them is as large as it was installed
KEPT = ("learned",)  # under `made/`: what a GPU found (a table of looks, a mapping) is never removed here


def most_gb() -> float:
    return float(os.environ.get("SMELL_STORE_MOST_GB") or MOST_GB)


def _files(under: Path) -> list[tuple[Path, int, float]]:
    out = []
    for dirpath, _, names in os.walk(under):
        for name in names:
            path = Path(dirpath) / name
            try:
                s = path.lstat()
            except OSError:
                continue
            out.append((path, s.st_size, max(s.st_atime, s.st_mtime)))
    return out


def sizes(at: Path | None = None) -> dict:
    """The store's bytes: in all, by its parts (the downloads, the interpreter, what is made), and what is made by
    its own parts."""
    at = at or root()
    parts = {p.name: sum(size for _, size, _ in _files(p)) for p in sorted(at.iterdir()) if p.is_dir()} if at.is_dir() else {}
    made_at = at / "made"
    made_parts = {p.name: sum(size for _, size, _ in _files(p)) if p.is_dir() else p.lstat().st_size for p in sorted(made_at.iterdir())} if made_at.is_dir() else {}
    return {"at": str(at), "bytes": sum(parts.values()), "bounded": sum(parts.get(p, 0) for p in BOUNDED), "parts": parts, "made": made_parts}


def bound(most: float | None = None, at: Path | None = None, dry: bool = False) -> dict:
    """What the store downloads and makes held to `most` GB (none: `most_gb`): while it is past that, the files under `made/` longest
    unused go, oldest first; never the downloads, the interpreter or what is `KEPT`. Warns and removes no more
    where those alone are past the most. What it did: the bytes before and after, the files removed."""
    at = at or root()
    most_bytes = (most_gb() if most is None else most) * 1e9
    before = sum(size for part in BOUNDED if (at / part).is_dir() for _, size, _ in _files(at / part))
    out = {"at": str(at), "most_gb": most_bytes / 1e9, "before": before, "after": before, "removed": 0, "freed": 0, "over": False}
    if before <= most_bytes:
        return out
    made_at = at / "made"
    can_go = sorted((f for f in _files(made_at) if f[0].relative_to(made_at).parts[0] not in KEPT), key=lambda f: f[2]) if made_at.is_dir() else []
    left = before
    for path, size, _ in can_go:
        if left <= most_bytes:
            break
        if not dry:
            try:
                path.unlink()
            except OSError:
                continue
        left -= size
        out["removed"] += 1
        out["freed"] += size
    out["after"], out["over"] = left, left > most_bytes
    return out


def said_of(got: dict, parts: dict | None = None) -> str:
    """`bound`'s result (and `sizes`') in lines."""
    gb = lambda b: f"{b / 1e9:.2f} GB"  # noqa: E731
    lines = []
    if parts:
        lines.append(f"the smell store, {parts['at']}: {gb(parts['bytes'])}; what it downloads and makes {gb(parts['bounded'])} of at most {got['most_gb']:g} GB (SMELL_STORE_MOST_GB)")
        lines += [f"  {name}: {gb(size)}" for name, size in parts["parts"].items()]
        lines += [f"    made/{name}: {gb(size)}" for name, size in sorted(parts["made"].items(), key=lambda kv: -kv[1]) if size >= 5e7]
    if got["removed"]:
        lines.append(f"the smell store was past its most ({gb(got['before'])} of {got['most_gb']:g} GB): the {got['removed']} files made longest ago removed, {gb(got['freed'])}; now {gb(got['after'])}")
    if got["over"]:
        lines.append(f"!! the smell store is {gb(got['after'])}, past its most of {got['most_gb']:g} GB, and nothing more of it is made again by a command: "
                     "the downloads (make smell-fetch brings one back) and the kept models are left as they are")  # fmt: skip
    return "\n".join(lines)
