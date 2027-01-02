"""The host's shader of a smell's disc holds the Python's own numbers (Stage 1992; tools/smell_shader.py)."""

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "smell")]

import smell_shader  # noqa: E402


def test_the_hosts_waves_peak_and_face_are_the_pythons():
    held = (ROOT / "engines" / "godot" / "shaders" / "smell_glyph.gdshader").read_text(encoding="utf-8")
    waves, peak, face = smell_shader.waves_made()
    assert smell_shader.waves_in(held) == waves
    assert (smell_shader.number_in(held, "u_peak"), smell_shader.number_in(held, "u_face")) == (peak, face)
