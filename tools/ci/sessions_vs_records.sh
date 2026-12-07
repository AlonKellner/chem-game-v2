#!/usr/bin/env bash
# (Stages 191, 254; R-CORE-3, determinism.yml) Every session played by a chem_tool against its record (made on the Mac,
# arm64), with one thread and with four: each verdict a line, a row of the step's summary and a digests file.
#   tools/ci/sessions_vs_records.sh LABEL OUT_DIR CHEM_TOOL...   (CHEM_TOOL: the command, `node chem_tool.js` too)
# chem_tool run --check ends 0 digest for digest, 3 every reading within its instrument's resolution of the record's,
# else beyond. (Stage 257: the lab through chem::portable, every build's bits the Mac's) This ends 1 at any
# difference: beyond, a drift within resolution, or one thread against four. Each session's lab as
# opened is kept too (its save: tools/save_diff.py against the Mac's names what differs).
set -u
label=$1
out=$2
shift 2
mkdir -p "$out"
summary=${GITHUB_STEP_SUMMARY:-/dev/null}
rc=0
{
	echo "### $label"
	echo "| session | threads | verdict |"
	echo "|---|---|---|"
} >> "$summary"
for threads in 1 4; do
	for s in data/sessions/*.json; do
		n=$(basename "$s" .json)
		LAB_THREADS=$threads "$@" run "$s" --quiet --check "bench/sessions/$n.jsonl" \
			--save-at -1 "$out/$n.open.$threads.json" > "$out/$n.$threads.txt" 2>&1
		c=$?
		case $c in
		0) v="the same, digest for digest" ;;
		3)
			v="DRIFT: $(grep -m1 'every reading within' "$out/$n.$threads.txt")"
			echo "::error::$label $n ($threads): $v (the bits are no longer the Mac's: tools/save_diff.py names the fields)"
			rc=1
			;;
		*)
			v="BEYOND a resolution (exit $c)"
			rc=1
			tail -5 "$out/$n.$threads.txt"
			;;
		esac
		echo "$label: $n, $threads thread(s): $v"
		echo "| $n | $threads | $v |" >> "$summary"
	done
done
for s in data/sessions/*.json; do
	n=$(basename "$s" .json)
	# each command's digest, as a record (one thread): two builds' compared command by command
	"$@" run "$s" --quiet --record "$out/$n.jsonl" > /dev/null 2>&1
	if ! cmp -s "$out/$n.1.txt" "$out/$n.4.txt"; then
		echo "::error::$label $n: one thread and four differ"
		rc=1
	fi
done
[ $rc = 0 ] && echo "$label: one thread and four the same" | tee -a "$summary"
exit $rc
