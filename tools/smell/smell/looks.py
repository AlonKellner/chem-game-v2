"""The candidate looks as their GLSL text (docs/roadmap/SMELL.md §5; tools/smell/viz/).

One text serves the offline renderer (desktop GL) and the page (WebGL 2): only the first line and the precision
statements differ. `source(look_id, es)` is a whole fragment shader: the shared helpers, one look, the marks and the
frame that shows them.
"""

from __future__ import annotations

import json
from functools import lru_cache
from pathlib import Path

VIZ = Path(__file__).resolve().parent.parent / "viz"
P_MAX = 8
GL = "#version 410 core\n"
ES = "#version 300 es\nprecision highp float;\nprecision highp int;\n"
VERTEX = "in vec2 corner;\nvoid main() {\n\tgl_Position = vec4(corner, 0.0, 1.0);\n}\n"


@lru_cache(maxsize=1)
def declared() -> dict:
    return json.loads((VIZ / "looks.json").read_text(encoding="utf-8"))


def looks() -> list[dict]:
    return declared()["looks"]


def look(look_id: str) -> dict:
    for entry in looks():
        if entry["id"] == look_id:
            return entry
    raise KeyError(look_id)


def width(look_id: str) -> int:
    """How many parameters a look reads."""
    return len(look(look_id)["params"])


def channels(look_id: str) -> list[tuple[str, int]]:
    """Each parameter's canonical channel and its sense: -1 where the parameter falls as the channel rises."""
    return [(p[1], p[2] if len(p) > 2 else 1) for p in look(look_id)["params"]]


def _text(name: str) -> str:
    return (VIZ / name).read_text(encoding="utf-8")


def source(look_id: str, es: bool = False) -> str:
    parts = [ES if es else GL, _text("common.glsl"), _text(look(look_id)["file"]), _text("marks.glsl"), _text("frame.glsl")]
    return "\n".join(parts)


def vertex(es: bool = False) -> str:
    return (ES if es else GL) + VERTEX
