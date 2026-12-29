#!/usr/bin/env python3 -I
"""(Stage 1725, note 5) set the squares of a puzzle's things in its bench file, positions only: relayout.py PUZZLE id=col,row ..."""
import re, sys
name = sys.argv[1]
p = f"data/puzzles/{name}.json"
s = open(p).read()
for a in sys.argv[2:]:
	i, pos = a.split("=")
	c, r = pos.split(",")
	m = re.search(r'("id": "%s",(?:(?!"id":).)*?"at": \[\s*)(\d+)(,\s*)(\d+)(\s*\])' % re.escape(i), s, re.S)
	assert m, (name, i)
	s = s[:m.start()] + m.group(1) + c + m.group(3) + r + m.group(5) + s[m.end():]
open(p, "w").write(s)
