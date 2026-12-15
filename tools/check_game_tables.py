"""Stage 148 (GAME_SPEC §13, A lab's tables; docs/TDD_148_TABLES.md): the lab layer names the core's built-in species
table and reaction list in one file alone, native/game/src/tables.cpp. Everything else under native/game reads the
tables of the lab it works for (lab/tables.hpp: Lab::tables(), a view's `table`, table_of), so a lab opened on other
tables is read by them everywhere. A call written in a comment is not a call.

Stage 478 (GAME_SPEC §4.1 "A table set"; docs/TDD_478_TABLES_IN_PLAY.md): and what goes with a table goes by the lab's
table: what its species do to light (`table.media()`, never the build's `chem::optics::spectrum(species)` and its like),
its electrodes' couples and materials (`table.electrodes()`, never `chem::builtin_materials()` and its like), a
reaction's texts (lab::written_terms, lab::reaction_note). The named things of the room and the glass that are no
species (`chem::optics::surface("steel")`, an emitter, a scatterer) are the build's still, and pass.

    python3 -I tools/check_game_tables.py [--self-test]   (from the repository's root; ctest game_tables)
"""
import os
import re
import sys

ROOT = 'native/game'
ALLOWED = 'native/game/src/tables.cpp'
NAMED = re.compile(r'\bbuiltin_(species|reactions|half_reactions|materials|convection|media|media_shared|reaction_notes|written)\s*\('
	r'|\bchem::material_of\s*\('
	r'|\boptics::(kind|spectrum|lines|fine|refractive_index|index_density|extinction_index|molar_refraction|lwir_n|lwir_k)\s*\(')
# (Stage 478) files that still call the build's per-species optics, each with why: let through till they are moved to
# their table's media. Their calls of the built-in tables themselves are refused as anywhere
PENDING = {
	'native/game/src/refraction.cpp': 'Stage 474, queued to land beside Stage 478: reads by the build\'s media; to table.media() once both are on main',
}
TABLES = re.compile(r'\bbuiltin_(species|reactions)\s*\(')
SUFFIXES = ('.cpp', '.hpp', '.h', '.inc', '.glsl')


def code_of(text):
	"""The text with its comments blanked (a line's // to its end, a /* */ over lines), strings left as they are."""
	out = []
	i, n = 0, len(text)
	while i < n:
		c = text[i]
		if c == '"' or c == "'":
			j = i + 1
			while j < n and text[j] != c and text[j] != '\n':
				j += 2 if text[j] == '\\' else 1
			out.append(text[i:j + 1])
			i = j + 1
		elif text.startswith('//', i):
			while i < n and text[i] != '\n':
				i += 1
		elif text.startswith('/*', i):
			j = text.find('*/', i + 2)
			j = n if j < 0 else j + 2
			out.append('\n' * text.count('\n', i, j))
			i = j
		else:
			out.append(c)
			i += 1
	return ''.join(out)


def faults(path, text):
	"""Each line of a file that calls a built-in table, as (line number, the line)."""
	path = path.replace(os.sep, '/')
	if path == ALLOWED:
		return []
	named = TABLES if path in PENDING else NAMED
	out = []
	for k, line in enumerate(code_of(text).split('\n')):
		if named.search(line):
			out.append((k + 1, line.strip()))
	return out


def main():
	if '--self-test' in sys.argv:
		# it fires on a call of either, with its namespace or without, on a line that also has a comment; not on a call in
		# a comment, on another built-in accessor, or in the one file that may
		assert faults('native/game/src/x.cpp', 'const auto &t = chem::builtin_species();\n') == [(1, 'const auto &t = chem::builtin_species();')]
		assert faults('native/game/src/x.cpp', 'int a;\nfor (const Reaction &r : builtin_reactions ()) {} // all\n')[0][0] == 2
		assert faults('native/game/include/lab/x.hpp', '/* a\n note */ auto n = chem::builtin_reactions().size();\n')[0][0] == 2
		assert faults('native/game/src/x.cpp', '// into chem::builtin_reactions()\nint a; /* builtin_species() */\n') == []
		assert faults('native/game/src/x.cpp', 'auto m = chem::builtin_flow(); auto n = builtin_table();\n') == []
		# (Stage 478) and on what goes with the build's table: its media by species, its electrodes, its texts; not on a
		# table's own, nor on a named thing that is no species
		assert faults('native/game/src/x.cpp', 'auto m = chem::builtin_materials();\n')
		assert faults('native/game/src/x.cpp', 'auto n = builtin_reaction_notes();\n')
		assert faults('native/game/src/x.cpp', 'const int m = chem::material_of(id);\n')
		assert faults('native/game/src/x.cpp', 'const auto &s = chem::optics::spectrum(id);\n')
		assert faults('native/game/src/x.cpp', 'if (optics::kind (id) == optics::Kind::Absorb) {}\n')
		assert faults('native/game/src/x.cpp', 'const auto &s = table.media().spectrum(id); const auto &e = lit.refractive_index(id);\n') == []
		assert faults('native/game/src/x.cpp', 'auto m = table.electrodes().material_of(id); auto *w = chem::optics::surface("steel");\n') == []
		assert faults('native/game/src/x.cpp', 'const char *s = "// not a comment"; auto &t = builtin_species();\n'), 'a call after a string passed'
		assert faults(ALLOWED, 'return chem::builtin_species();\n') == []
		# a pending file's optics pass, its calls of a built-in table do not
		for path in PENDING:
			assert faults(path, 'const auto &n = chem::optics::refractive_index(id);\n') == []
			assert faults(path, 'const auto &t = chem::builtin_species();\n')
		print('game_tables self-test: ok')
		return 0
	bad = files = 0
	for folder, _, names in sorted(os.walk(ROOT)):
		for name in sorted(names):
			if not name.endswith(SUFFIXES):
				continue
			path = os.path.join(folder, name)
			files += 1
			for line, text in faults(path, open(path, encoding='utf-8').read()):
				print('%s:%d: %s' % (path, line, text))
				bad += 1
	if not os.path.exists(ALLOWED):
		print('%s is missing: the one file that names the built-in tables' % ALLOWED)
		bad += 1
	print('game_tables: %d files, %d calls of a built-in table outside %s' % (files, bad, ALLOWED))
	if bad:
		# (Stage 478) what to write in its place
		print('  read the lab\'s table\'s: table.media().spectrum(id) (kind, lines, fine, refractive_index, ...) for chem::optics::spectrum(id);')
		print('  table.electrodes() (halves(), materials(), material_of(id), convection()) for the built-in electrodes;')
		print('  lab::reaction_note(r) and lab::written_terms(r) for a reaction\'s texts; the table: Lab::tables(), a view\'s `table`, lab::table_of')
	return 1 if bad else 0


if __name__ == '__main__':
	sys.exit(main())
