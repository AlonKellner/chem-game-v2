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


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(prog="smell", description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)

    p = sub.add_parser("fetch", help="download every source the ledger names, each held to its hash")
    p.add_argument("--pin", action="store_true", help="give a file the ledger has no hash for the one read now")
    p.add_argument("sources", nargs="*", help="these sources alone")

    sub.add_parser("where", help="print the cache's directory")
    sub.add_parser("rows", help="make each set's table and say how many molecules each holds")

    args = ap.parse_args(argv)
    if args.cmd == "fetch":
        from smell import cache

        for path in cache.fetch_all(pin=args.pin, only=args.sources or None):
            print(path)
        return 0
    if args.cmd == "where":
        from smell import cache

        print(cache.root())
        return 0
    if args.cmd == "rows":
        from smell import datasets

        print(datasets.summary())
        return 0
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
