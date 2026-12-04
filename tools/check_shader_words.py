#!/usr/bin/env python3
"""The per-pixel source names nothing by a word GLSL reserves (the ctest entry shader_words, Stage 165).

native/game/shader/optics_pixel.glsl is compiled as C++ by every engine-free build and as GLSL only by the
Godot host, in a window: a name that C++ takes and GLSL reserves (`half`, `input`, `sample`, `filter`) passes
every gate and stops the pass compiling on the GPU. This fails on one, outside comments.

  check_shader_words.py              # check the repository's source
  check_shader_words.py --self-test  # prove it fires on a corrupted copy
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "native", "game", "shader", "optics_pixel.glsl")
# GLSL 4.50's keywords and reserved words that C++ would take as a name (the shared source uses none as a keyword)
RESERVED = """
half fixed input output filter cast common partition active resource superp hvec2 hvec3 hvec4 fvec2 fvec3 fvec4
sample smooth flat patch buffer shared coherent restrict readonly writeonly attribute varying centroid invariant
precise subroutine layout uniform in out inout discard lowp mediump highp precision noperspective external
interface noinline
""".split()
WORD = re.compile(r"[A-Za-z_][A-Za-z_0-9]*")


def failures(text):
	text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
	found = []
	for number, line in enumerate(text.split("\n"), 1):
		code = line.split("//", 1)[0]
		for word in WORD.findall(code):
			if word in RESERVED:
				found.append("%d: `%s` is a word GLSL reserves: %s" % (number, word, code.strip()))
	return found


def main():
	text = open(SOURCE).read()
	if "--self-test" in sys.argv:
		broken = text + "\nfloat doubled(float x) {\n\tfloat half = x;\n\treturn half + half;\n}\n"
		fired = failures(broken)
		if failures(text) or len(fired) != 3:
			print("check_shader_words: the self-test did not fire as it should (%d)" % len(fired))
			return 1
		commented = text + "\n// a half of it, an input\n"
		if failures(commented):
			print("check_shader_words: a comment's word was taken for a name")
			return 1
		print("check_shader_words: self-test ok")
		return 0
	found = failures(text)
	for each in found:
		print("optics_pixel.glsl:" + each)
	print("check_shader_words: %d failures" % len(found))
	return 1 if found else 0


if __name__ == "__main__":
	sys.exit(main())
