#!/usr/bin/env python3
"""The Godot host's shader of a smell's disc (Stage 1992, T-SMELL-7; docs/roadmap/SMELL.md): engines/godot/shaders/smell_glyph.gdshader,
written from the research's one text of the bands, tools/smell/viz/bands.glsl, so the game draws what the user reviewed.

  tools/smell_shader.py           ctest smell_shader: the file is what this writes (its noise's waves read from the file itself;
                                  tools/smell/tests/test_shader.py holds them to the Python's)
  tools/smell_shader.py --write   written anew; the waves from tools/smell/smell/procedural.py where numpy is (the smell's own
                                  python: make smell-env), else kept
  tools/smell_shader.py --self-test
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BANDS = os.path.join(ROOT, "tools", "smell", "viz", "bands.glsl")
SHADER = os.path.join(ROOT, "engines", "godot", "shaders", "smell_glyph.gdshader")
TAKEN = ("float wave(", "float sg(", "float swing(", "float thin(", "float glyph_raw(", "vec2 face(")  # the glyph's own functions
COLOURS = ("FOUL", "FAIR", "NEUTRAL", "INK")

HEAD = """shader_type canvas_item;
render_mode unshaded;
// A smell's bands in a disc (Stage 1992, T-SMELL-7). Written by tools/smell_shader.py from tools/smell/viz/bands.glsl, the
// text the user reviewed: never edited by hand (ctest smell_shader). The host gives its numbers by CG_DRAW_SMELL (chem_api.h).

uniform float u_a[9];
uniform vec3 u_a_bg;
uniform vec3 u_a_fg;
uniform float u_soft;
uniform float u_after;
uniform float u_pleasant;
uniform float u_level;
uniform vec2 u_shift;
uniform float u_unit = 42.0; // the screen's own pixels a unit of the look: the disc's radius
const int u_sharp = 1;
const float u_peak = %(peak)s;
const float u_face = %(face)s;

"""

TAIL = """
void fragment() {
	vec2 p = UV * 2.0 - 1.0;
	float k[9];
	for (int i = 0; i < 9; i++) { k[i] = u_a[i]; }
	float gone;
	float f = glyph_raw(p, k, gone);
	// (bands.glsl's main, its glyph)
%(main)s
	COLOR = vec4(rgb, COLOR.a * clamp((1.0 - length(p)) * u_unit, 0.0, 1.0));
}
"""


def function(text, head):
    """A function of the text, from its comment's end to its closing brace."""
    at = text.index("\n" + head) + 1
    return text[at : text.index("\n}\n", at) + 3]


def made(bands, waves, peak, face):
    consts = "".join(re.search(r"^const vec3 %s = .*\n" % c, bands, re.M).group(0) for c in COLOURS)
    main = function(bands, "void main(")
    edge = main[main.index("\tfloat slope = ") : main.index("\tcolour = vec4(")]
    edge = edge.replace("mix(bg, fg, m)", "mix(u_a_bg, u_a_fg, m)").replace("float pc = clamp(pleasant,", "float pc = clamp(u_pleasant,").replace("vec2(at.x, -at.y)", "vec2(p.x, -p.y)")
    body = "\n".join(function(bands, h) for h in TAKEN)
    return HEAD % {"peak": peak, "face": face} + consts + "\n" + waves + "\n" + body + TAIL % {"main": edge.rstrip("\n")}


def waves_in(shader):
    return "".join(m.group(0) for m in re.finditer(r"const vec4 W\d\[10\] = \{\n(?:\tvec4\([^\n]*\n)+\};\n", shader))


def number_in(shader, name):
    return re.search(r"const float %s = ([0-9.]+);" % name, shader).group(1)


def waves_made():
    sys.path.insert(0, os.path.join(ROOT, "tools", "smell"))
    from smell import procedural, shader

    text = re.sub(r" = vec4\[\d+\]\(\n", " = {\n", shader.waves()).replace(")\n);\n", ")\n};\n").replace("));\n", ")\n};\n")
    return text, repr(procedural.PEAK), repr(procedural.FACE)


def check(bands, shader):
    want = made(bands, waves_in(shader), number_in(shader, "u_peak"), number_in(shader, "u_face"))
    return [] if want == shader and len(re.findall(r"^\tvec4\(", shader, re.M)) == 30 else ["smell_glyph.gdshader is not what tools/smell_shader.py writes from bands.glsl: run tools/smell_shader.py --write"]


def main():
    with open(BANDS, encoding="utf-8") as f:
        bands = f.read()
    old = open(SHADER, encoding="utf-8").read() if os.path.exists(SHADER) else ""
    if "--write" in sys.argv:
        try:
            parts = waves_made()
        except ImportError:
            parts = (waves_in(old), number_in(old, "u_peak"), number_in(old, "u_face"))
        with open(SHADER, "w", encoding="utf-8") as f:
            f.write(made(bands, *parts))
        return 0
    if "--self-test" in sys.argv:
        assert check(bands, old) == []
        assert check(bands, old.replace("1.2 * wiggle", "1.3 * wiggle")), "a number changed in the shader"
        assert check(bands.replace("1.2 * wiggle / g", "1.1 * wiggle / g"), old), "the bands changed"
        print("smell_shader: self-test passed")
        return 0
    wrong = check(bands, old)
    print("\n".join(wrong) or "smell_shader: the host's shader is bands.glsl's glyph")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
