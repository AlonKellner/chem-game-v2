"""Stage 177 (GAME_SPEC §13 Save and load, §18 D6; docs/TDD_177_DECLARED_STATE.md): every member of a struct of the
lab's state is declared, in a record of native/game/src/state_tables.cpp: saved as a field (its key, its encoding,
its default, whether the digest reads it), or named derived, with what makes it again. A member added to an item, a
part, a cell or an edge and declared nowhere fails here, so a save cannot leave it out silently (the oven's square
and the C9 ledger were, until Stage 177).

    python3 -I tools/check_lab_state.py CHEM_TOOL [--self-test]   (from the repository's root; ctest lab_state_declared)

CHEM_TOOL is the built chem_tool: `chem_tool state` prints the declarations.
"""
import json
import re
import subprocess
import sys

# each struct of the lab's state: where it is declared, the record that declares it, and its members' prefix in that
# record (a member's member: an item's spirit burner's, "spirit.")
STRUCTS = [
	('native/game/src/lab_impl.hpp', 'struct Item {', 'item', ''),
	('native/game/src/lab_impl.hpp', 'struct Spirit {', 'item', 'spirit.'),
	('native/game/include/lab/lab.hpp', 'struct ThermalSettings {', 'item', 'thermal.'),
	('native/game/include/lab/signals.hpp', 'struct Part {', 'part', ''),
	('native/game/include/lab/signals.hpp', 'struct Wire {', 'wire', ''),
	('native/game/include/lab/signals.hpp', 'struct Rig {', 'rig', ''),
	('native/game/include/lab/signals.hpp', 'struct ControlSetting {', "control's setting", ''),
	('native/game/src/lab_impl.hpp', 'struct Event {', 'event', ''),
	('native/game/src/lab_impl.hpp', 'struct Binned {', "trash's element", ''),
	('native/game/include/lab/lab.hpp', 'struct Notice {', 'notice', ''),
	('native/game/include/lab/lab.hpp', 'struct NoteEntry {', "notebook's page", ''),
	('native/game/include/lab/lab.hpp', 'struct NoteLogger {', "notebook's logger", ''),
	('native/game/include/lab/lab.hpp', 'struct Goal {', 'goal', ''),
	('native/game/include/lab/lab.hpp', 'struct GoalTerm {', "goal's term", ''),
	('native/game/src/lab_impl.hpp', 'struct Tubing {', 'tubing', 'tubing.'),
	('native/game/src/lab_impl.hpp', 'struct Lab::Impl {', 'bench', ''),
	('native/core/include/chem/world.hpp', 'struct CellMeta {', 'cell', 'meta.'),
	('native/core/include/chem/world.hpp', 'struct Edge {', 'edge', ''),
]


def code_of(text):
	"""The text with its comments removed."""
	text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
	return re.sub(r'//[^\n]*', '', text)


def body_of(text, head):
	"""The text inside a struct's braces."""
	at = text.index(head)
	start = text.index('{', at)
	depth = 0
	for k in range(start, len(text)):
		if text[k] == '{':
			depth += 1
		elif text[k] == '}':
			depth -= 1
			if depth == 0:
				return text[start + 1:k]
	raise ValueError('no end to ' + head)


def members_of(body):
	"""The names of a struct body's data members: its own statements (nested structs' and functions' bodies left
	out), less declarations of functions, types, constants and aliases."""
	body = code_of(body)
	out, depth, statement = [], 0, ''
	for c in body:
		if c == '{':
			depth += 1
			if depth == 1:
				statement += '{'
			continue
		if c == '}':
			depth -= 1
			if depth == 0:
				statement += '}'
				# a function's or a nested type's body ends its statement; a braced initializer does not
				if re.search(r'\)\s*(const)?\s*(noexcept)?\s*(->\s*[\w:<>,\s]+)?\{\}$', statement) or re.match(r'\s*(struct|enum|class|union)\b', statement):
					statement = ''
			continue
		if depth > 0:
			continue
		statement += c
		if c == ';':
			out += names_in(statement)
			statement = ''
	return out


def names_in(statement):
	s = statement.strip().rstrip(';').strip()
	if not s or re.match(r'(using|friend|static|enum|struct|class|template|typedef|constexpr|public|private)\b', s) or re.search(r'\boperator\b', s):
		return []
	head = re.match(r'^([^=({]*)\(', s)
	if head is not None:
		return []  # a function
	s = re.sub(r'\{[^{}]*\}', '', s)  # braced initializers
	depth, clean = 0, ''
	for c in s:  # template arguments and parentheses out
		if c in '<(':
			depth += 1
		elif c in '>)':
			depth -= 1
		elif depth == 0:
			clean += c
	names = []
	for i, part in enumerate(clean.split(',')):
		part = part.split('=')[0].strip()
		words = part.split()
		if not words:
			continue
		name = re.sub(r'\[.*$', '', words[-1]).strip('*&')
		if re.match(r'^[A-Za-z_]\w*$', name) and (i > 0 or len(words) > 1):
			names.append(name)
	return names


def declared_members(declared):
	by_record = {}
	for f in declared:
		by_record.setdefault(f['record'], set()).update(f['members'])
	return by_record


def check(declared, read):
	by_record = declared_members(declared)
	missing = []
	for path, head, record, prefix in STRUCTS:
		names = members_of(body_of(read(path), head))
		if not names:
			missing.append('%s %s: no members found (has its header moved?)' % (path, head))
		have = by_record.get(record, set())
		heads = {m.split('.')[0] for m in have}
		for name in names:
			whole = prefix + name
			if whole not in have and (prefix or name not in heads) and not any(m.startswith(whole + '.') for m in have):
				missing.append("%s %s: `%s` is declared in no record (the record \"%s\" in native/game/src/state_tables.cpp: "
					"a field, or derived with what makes it again)" % (path, head.rstrip(' {'), name, record))
	return missing


# (D6) what the digest's code calls each record's instances (Lab::digest, native/game/src/lab_report.cpp)
DIGEST = 'native/game/src/lab_report.cpp'
NAMES = {
	'item': [r'item\.', r'x\.'],
	'cell': [r'meta\.', r'world\.meta\([^)]*\)\s*\.', r'cell\.'],
	'edge': [r'e\.', r'world\.edges\(\)\[i\]\.'],
	'part': [r'p\.'],
	'rig': [r'r\.'],
	'wire': [r'w\.'],
	'tubing': [r't\.'],
	"controller's trial": [r't\.'],
	"trash's element": [r'b\.'],
	'drop in the air': [r'drop\.'],
	'stream in the air': [r'stream\.'],
	'bench': [r'm\.'],
	'save': [r'world\.', r'm\.sim->'],
}
# a struct's members the digest reaches through another name: a piston's (`Piston &p = world.meta(...).piston`)
THROUGH = {'meta.piston.': [r'p\.'], 'state.': [r'cell\.']}
# the records whose instances the digest never reads (the bench's moments, the supplies' templates)
CONTAINERS = {'cells', 'edges', 'items', 'events', 'signals', 'trash', 'trials', 'supplies', 'tubings', 'goals', 'notebook', 'notices'}


def digest_of(read):
	text = code_of(read(DIGEST))
	at = text.index('std::string Lab::digest() const {')
	return text[at:text.index('\n}\n', at)]


def names_member(digest, record, member):
	prefixes, name = NAMES.get(record, []), member
	for head, through in THROUGH.items():
		if member.startswith(head):
			prefixes, name = prefixes + through, member[len(head):]
	for head in ('meta.', 'tubing.'):
		if name.startswith(head):
			name = name[len(head):]
	tail = r'\s*\.\s*'.join(re.escape(p) for p in name.split('.'))
	return any(re.search(r'(?<![\w.])' + prefix + r'\s*' + tail + r'\b', digest) for prefix in prefixes)


def check_digest(declared, read):
	"""Each field declared digested has a member the digest's code names; none declared not digested has."""
	digest, out = digest_of(read), []
	for f in declared:
		if not f['key'] or f['digest'] == 'derived' or f['key'] in CONTAINERS:
			continue
		named = any(names_member(digest, f['record'], m) for m in f['members'])
		if named != (f['digest'] == 'digested'):
			out.append('%s.%s: declared %s, but Lab::digest %s it (native/game/src/state_tables.cpp: its record, '
				'or the digest)' % (f['record'], f['key'], f['digest'], 'reads' if named else 'does not read'))
	return out


def read_file(path):
	with open(path, encoding='utf-8') as f:
		return f.read()


def main():
	tool = next((a for a in sys.argv[1:] if not a.startswith('--')), None)
	if tool is None:
		print('usage: check_lab_state.py CHEM_TOOL [--self-test]')
		return 2
	declared = json.loads(subprocess.run([tool, 'state'], check=True, capture_output=True, text=True).stdout)
	if '--self-test' in sys.argv:
		# a member added to an item and declared nowhere is found; one declared is not
		item = read_file('native/game/src/lab_impl.hpp').replace('struct Item {', 'struct Item {\n\tdouble undeclared_m3 = 0.0; // a field no record has', 1)
		reader = lambda p: item if p == 'native/game/src/lab_impl.hpp' else read_file(p)
		found = check(declared, reader)
		if not any('`undeclared_m3`' in m for m in found):
			print('lab_state_declared self-test: an undeclared member was not found')
			return 1
		# a declaration taken away is found missing
		less = [f for f in declared if not (f['record'] == 'item' and 'home_col' in f['members'])]
		if not any('`home_col`' in m for m in check(less, read_file)):
			print('lab_state_declared self-test: a declaration taken away was not missed')
			return 1
		# a field declared digested that the digest does not read is found, and the other way about
		flipped = [dict(f) for f in declared]
		for f in flipped:
			if f['record'] == 'item' and f['key'] == 'swirl':
				f['digest'] = 'not digested'
			if f['record'] == 'item' and f['key'] == 'label':
				f['digest'] = 'digested'
		found = check_digest(flipped, read_file)
		if not any(m.startswith('item.swirl:') for m in found) or not any(m.startswith('item.label:') for m in found):
			print('lab_state_declared self-test: a digest class made wrong was not found')
			return 1
		print('lab_state_declared self-test: ok')
		return 0
	missing = check(declared, read_file) + check_digest(declared, read_file)
	for m in missing:
		print(m)
	if missing:
		print('lab_state_declared: %d members of the lab\'s state declared nowhere, or read by the digest otherwise than declared' % len(missing))
		return 1
	print('lab_state_declared: every member of the lab\'s state is declared (%d fields)' % len(declared))
	return 0


if __name__ == '__main__':
	sys.exit(main())
