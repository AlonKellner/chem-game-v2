#!/usr/bin/env python3
"""ctest session_record (Stage 147, GAME_SPEC §13, A record's readings): `chem_tool bench SESSION --check RECORD` tells a session whose
digests differ from its record by its readings. On the pressure session and copies of its record: the record itself,
0 (digest for digest); a digest changed and every reading as recorded, 3 (within); a reading moved under its
resolution, 3, and named; a reading moved beyond it and a danger 2.5 s early, 1, both named; a record with no
readings beside it, 1. (Stage 604) The record is the one the tool makes as the test begins (`bench --record`, 0.4 s),
not bench/sessions/pressure: a branch whose session moved from its record fails pressure_session, not this test of
the tool.

  test_session_record.py CHEM_TOOL
"""
import copy
import json
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SESSION = os.path.join(ROOT, "data", "sessions", "pressure.json")


def main(argv):
    if len(argv) != 2:
        print(__doc__)
        return 2
    tool = argv[1]
    with tempfile.TemporaryDirectory() as d:
        record = os.path.join(d, "made")
        r = subprocess.run([tool, "bench", SESSION, "--record", record + ".jsonl"], capture_output=True, text=True)
        assert r.returncode == 0, (r.returncode, r.stdout[-600:], r.stderr[-600:])
        digests = open(record + ".jsonl").read().splitlines()
        readings = [json.loads(line) for line in open(record + ".readings.jsonl")]
        assert len(digests) == len(readings), "the record's two files are of one session"

        def check(name, lines, read):
            with open(os.path.join(d, name + ".jsonl"), "w") as f:
                f.write("\n".join(lines) + "\n")
            if read is not None:
                with open(os.path.join(d, name + ".readings.jsonl"), "w") as f:
                    f.write("\n".join(json.dumps(r) for r in read) + "\n")
            r = subprocess.run([tool, "bench", SESSION, "--check", os.path.join(d, name + ".jsonl")], capture_output=True, text=True)
            return r.returncode, r.stdout

        code, out = check("same", digests, readings)
        assert code == 0 and "digest for digest" in out, (code, out[-600:])

        other = digests[:]
        line = json.loads(other[3])
        line["digest"] = "0" * 64
        other[3] = json.dumps(line, separators=(",", ":"), sort_keys=True)
        code, out = check("digest", other, readings)
        assert code == 3 and "every reading within its instrument's resolution" in out and "(0 moved" in out, (code, out[-600:])

        celsius = next(n for n in readings[5]["readings"] if n.endswith(" celsius"))
        within = copy.deepcopy(readings)
        within[5]["readings"][celsius][0] += 0.04
        code, out = check("within", other, within)
        assert code == 3 and "(1 moved" in out and celsius in out, (code, out[-600:])

        beyond = copy.deepcopy(readings)
        beyond[5]["readings"][celsius][0] += 0.3
        danger = next(n for n in beyond[-1]["readings"] if n.startswith("danger "))
        beyond[-1]["readings"][danger][0] -= 2.5
        code, out = check("beyond", other, beyond)
        assert code == 1 and "2 readings BEYOND" in out and celsius in out and danger in out, (code, out[-600:])

        code, out = check("alone", other, None)
        assert code == 1 and "no readings beside the record" in out, (code, out[-600:])
    print("session_record: ok")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
