"""Stage 180 (GAME_SPEC §13; docs/TDD_180_COMMANDS.md): a refusal is a reason, `refuse("id", "words", {values})`, in
native/game/src. Each id names one reason: the same words wherever it is given (what a replay's reader groups refusals by,
and what a table of another language is keyed on); each {name} in its words is given a value, and each value given
is in its words ({{ and }} are braces of the words themselves).

    python3 -I tools/check_lab_reasons.py [--self-test]   (from the repository's root; ctest lab_reasons)
"""
import glob
import re
import sys

CALL = re.compile(r'\brefuse\(\s*"(\w+)"\s*,\s*"((?:[^"\\]|\\.)*)"\s*(?:,\s*\{(.*?)\}\s*)?\)', re.S)
VALUE = re.compile(r'\{\s*"(\w+)"\s*,')


def placeholders(words):
	words = words.replace('{{', '').replace('}}', '')
	return set(re.findall(r'\{(\w+)\}', words))


def check(sources):
	"""What is wrong with the reasons in {path: text}: an id with two sets of words, a name without its value."""
	words_of, wrong, count = {}, [], 0
	for path, text in sorted(sources.items()):
		for m in CALL.finditer(text):
			count += 1
			rid, words, values = m.group(1), m.group(2), m.group(3) or ''
			line = text.count('\n', 0, m.start()) + 1
			if rid in words_of and words_of[rid][0] != words:
				wrong.append('%s:%d: the reason "%s" has other words than at %s' % (path, line, rid, words_of[rid][1]))
			words_of.setdefault(rid, (words, '%s:%d' % (path, line)))
			given = set(VALUE.findall(values))
			if placeholders(words) != given:
				wrong.append('%s:%d: the reason "%s" names %s and is given %s' % (path, line, rid, sorted(placeholders(words)), sorted(given)))
	return wrong, count, len(words_of)


def main():
	sources = {}
	for path in sorted(glob.glob('native/game/src/*.cpp')):
		with open(path, encoding='utf-8') as f:
			sources[path] = f.read()
	if '--self-test' in sys.argv:
		bad = dict(sources)
		bad['made_up.cpp'] = 'why = refuse("no_item", "there is no item at all"); why = refuse("x_y", "a {a} and {b}", { { "a", a } });'
		wrong, _, _ = check(bad)
		if not any('no_item' in w for w in wrong) and not any('"x_y"' in w for w in wrong):
			print('lab_reasons self-test: a reason made wrong was not found')
			return 1
		if not any('"x_y" names' in w for w in wrong):
			print('lab_reasons self-test: a name without its value was not found')
			return 1
		print('lab_reasons self-test: ok')
		return 0
	wrong, count, ids = check(sources)
	for w in wrong:
		print(w)
	if wrong:
		return 1
	print('lab_reasons: %d refusals, %d reasons, each with one set of words and its values' % (count, ids))
	return 0


if __name__ == '__main__':
	sys.exit(main())
