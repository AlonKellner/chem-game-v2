#!/usr/bin/env python3
"""Every knob's code and id is its own (Stage 785; the inbox's request 405: two stages gave M12 to two knobs).

  tools/knob_codes.py              data/knobs.json: no code, no id twice; each id is the one native/game/include/lab/knobs.hpp
                                   lists at its place, and each code is the one its enum's comment names
  tools/knob_codes.py --self-test  a code given twice is found, and so is an id out of its place
"""
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent


def problems(knobs, header):
	found = []
	for key in ("code", "id"):
		seen = {}
		for k in knobs:
			value = k.get(key)
			if value in seen:
				found.append(f"{key} {value} is {seen[value]}'s and {k.get('id')}'s")
			seen.setdefault(value, k.get("id"))
	ids = re.search(r"KNOB_IDS\[KNOBS\]\s*=\s*\{(.*?)\};", header, re.S)
	listed = re.findall(r'"([^"]+)"', ids.group(1)) if ids else []
	codes = {int(n): c for n, c in re.findall(r"^\s*\w+\s*=\s*(\d+),\s*//\s*([A-Z]+\d+)\b", header, re.M)}
	if [k.get("id") for k in knobs] != listed:
		found.append("data/knobs.json's ids are not knobs.hpp's KNOB_IDS, in its order")
	for n, k in enumerate(knobs):
		if n in codes and codes[n] != k.get("code"):
			found.append(f"{k.get('id')}: code {k.get('code')} in data/knobs.json, {codes[n]} in knobs.hpp")
	return found


def main(argv):
	knobs = json.loads((ROOT / "data/knobs.json").read_text())["knobs"]
	header = (ROOT / "native/game/include/lab/knobs.hpp").read_text()
	if "--self-test" in argv:
		twice = [dict(k) for k in knobs]
		twice[-1]["code"] = twice[-2]["code"]
		moved = list(reversed(knobs))
		if not problems(twice, header) or not problems(moved, header) or problems(knobs, header):
			print("knob_codes: the self-test failed: a code given twice, or ids out of place, was not found (or the data was refused)")
			return 1
		print("knob_codes: self-test ok")
		return 0
	found = problems(knobs, header)
	for p in found:
		print(f"knob_codes: {p}")
	if found:
		return 1
	print(f"knob_codes: {len(knobs)} knobs, every code and id its own")
	return 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
