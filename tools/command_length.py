#!/usr/bin/env python3
"""No command the build generates is near what Windows takes (Stage 1472, docs/TDD_1472_A_LONG_COMMAND.md).

    command_length.py BUILD_NINJA      # its self-test, then each CUSTOM_COMMAND of the file held to MOST characters

Ninja runs a custom command on Windows through cmd.exe, which takes 8191 characters. A list of files in a command grows by
a name now and then, passes that on Windows alone, and fails there hours after its land. MOST leaves room for the longer
paths of another machine. A longer list goes by a file. (Compiles and links are not looked at: CMake gives those a
response file on Windows.)"""
import re
import sys

MOST = 4000


def commands(text):
	"""(length, what it makes) of each custom command."""
	for m in re.finditer(r'^build (.*?): CUSTOM_COMMAND\b.*\n((?:  .*\n)*)', text, re.M):
		c = re.search(r'^  COMMAND = (.*)', m.group(2), re.M)
		if c:
			yield len(c.group(1)), m.group(1).split(' ')[0]


def judge(text):
	"""What is wrong, a line each; none looked at is wrong too."""
	found = list(commands(text))
	if not found:
		return ['no custom command found: nothing was looked at']
	return [f'{what}: a command of {n} characters, over {MOST} (cmd.exe takes 8191): give its list by a file, as renderer_key.cmake takes LISTS'
		for n, what in found if n > MOST]


def self_test():
	def made(n):
		return f'build a.hpp | b/a.hpp: CUSTOM_COMMAND in.txt\n  COMMAND = {"x" * n}\n  DESC = d\n\nbuild all: phony a.hpp\n'
	assert judge(made(MOST)) == []
	assert len(judge(made(MOST + 1))) == 1 and judge(made(MOST + 1))[0].startswith('a.hpp: ')
	assert judge('build all: phony a.hpp\n') != []


if __name__ == '__main__':
	self_test()
	with open(sys.argv[1], encoding='utf-8') as f:
		wrong = judge(f.read())
	for w in wrong:
		print(f'command_length: !! {w}')
	sys.exit(1 if wrong else 0)
