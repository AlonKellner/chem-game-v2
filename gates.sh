#!/usr/bin/env bash
# The gates, in order, with one timed summary (docs/WORKFLOW.md):
#   LEVEL=commit (make gate): the core build, ctest (RelWithDebInfo, build-core),
#     the extension build, the Godot host's suite, the goldens unchanged. The
#     result cache (tools/gate_cache.py): a ctest entry or the Godot suite whose
#     inputs are the same as when it last passed is not run again (GATE_CACHE=0:
#     run everything).
#   LEVEL=full (make gates-full, Stage 68): the merge gate with every sample of the truth's comparisons (LAB_SPARSE=1;
#     the others take every third) and every entry under the sanitizers (the others, those of 30 s or less in the
#     release tree and 20 s or less under the sanitizers: ASAN_MOST_S, ASAN_OWN_MOST_S).
#   LEVEL=merge (make gates): the same, and ctest under ASan+UBSan (build-asan),
#     side by side with the rest from the start (Stage 40: every ctest entry a test
#     case, the machine kept full; docs/TDD_40_GATES.md). Its cache takes only
#     what passed at a merge gate (Stage 68): run again after a failure, it runs
#     what failed and what changed.
#   SKIP_GODOT=1: every engine-free gate (no extension build, no Godot suite).
#   One full gate at a time on the machine: LEVEL=merge and full take a ticket and wait their turn behind any other
#     worktree's (tools/gate_queue.sh; GATE_QUEUE=0: beside them, as before); (Stage 118) LEVEL=commit runs at once,
#     niced.
# Every gate runs even after a failure; the exit status is nonzero if any failed.
# Logs: $LOGDIR (printed).
#
#   LEVEL=commit ./gates.sh     # or: make gate
#   LEVEL=merge ./gates.sh      # or: make gates
#   LEVEL=full ./gates.sh       # or: make gates-full
#   SKIP_GODOT=1 make gate
set -uo pipefail
cd "$(dirname "$0")"
if [ -z "${GATE_QUEUE_HELD:-}" ]; then
	if [ "${LEVEL:-merge}" = commit ]; then
		# (Stage 118) a commit gate is a few minutes of short entries (the fast tier): at once, niced below what the
		# user waits on, not behind another worktree's full gate
		export GATE_QUEUE_HELD=1
		exec nice -n "${GATE_NICE:-10}" env LEVEL=commit ./gates.sh "$@"
	elif [ -x tools/gate_queue.sh ]; then
		exec tools/gate_queue.sh env LEVEL="${LEVEL:-merge}" ./gates.sh "$@" # (back here with GATE_QUEUE_HELD, at its turn)
	fi
fi
LEVEL="${LEVEL:-merge}"
# (Stage 676) the tree this gate judges, its edits with it: a commit made while it runs is not what it ran (the pass was
# written on whatever HEAD was at its end, and make gate then said nothing had changed since)
gated_tree() { git rev-parse "$(git stash create 2> /dev/null | grep . || echo HEAD)^{tree}"; }
tree0=$(gated_tree)
LOGDIR=$(mktemp -d "${TMPDIR:-/tmp}/chem_gates.XXXXXX")
declare -a NAMES SECS RESULTS
status=0

gate() {
	local name=$1
	shift
	local t0=$(date +%s)
	echo "== $name"
	if "$@" > "$LOGDIR/$name.log" 2>&1; then
		RESULTS+=("ok")
	else
		RESULTS+=("FAIL")
		status=1
		tail -30 "$LOGDIR/$name.log"
	fi
	NAMES+=("$name")
	SECS+=($(( $(date +%s) - t0 )))
}

# a gate in the background (gate_join collects it, in the summary's order)
declare -a BG_NAMES BG_PIDS BG_T0
gate_bg() {
	local name=$1
	shift
	echo "== $name (in the background)"
	("$@" > "$LOGDIR/$name.log" 2>&1; rc=$?; date +%s > "$LOGDIR/$name.end"; exit $rc) &
	BG_NAMES+=("$name")
	BG_PIDS+=($!)
	BG_T0+=($(date +%s))
}
gate_join() {
	local i
	for i in "${!BG_PIDS[@]}"; do
		if wait "${BG_PIDS[$i]}"; then
			RESULTS+=("ok")
		else
			RESULTS+=("FAIL")
			status=1
			tail -30 "$LOGDIR/${BG_NAMES[$i]}.log"
		fi
		NAMES+=("${BG_NAMES[$i]}")
		SECS+=($(( $(cat "$LOGDIR/${BG_NAMES[$i]}.end" 2>/dev/null || date +%s) - BG_T0[i] )))
	done
	BG_NAMES=() BG_PIDS=() BG_T0=()
}

# the result cache at the gate's level (tools/gate_cache.py, Stage 68): a merge gate takes only what passed at a merge
# gate (a full gate's passes are merge passes); GATE_CACHE=0 runs everything
export GATE_LEVEL=$LEVEL
[ "$LEVEL" = full ] && export GATE_LEVEL=merge
# (Stage 68) how the gates sample the truth's heaviest comparisons (LAB_SPARSE: every third sample, as the sanitizer
# build always has; a full gate, every one) and which entries the sanitizers run (those of 30 s or less in the
# release tree and 20 s or less under the sanitizers, ASAN_MOST_S and ASAN_OWN_MOST_S; a full gate, all)
if [ "$LEVEL" = full ]; then
	export GATE_SPARSE="${GATE_SPARSE:-1}" ASAN_MOST_S="${ASAN_MOST_S:-0}" ASAN_OWN_MOST_S="${ASAN_OWN_MOST_S:-0}"
else
	export GATE_SPARSE="${GATE_SPARSE:-3}"
fi
cached() {
	python3 -I tools/gate_cache.py "$@"
}

# a changed golden is a behaviour change: judged and approved, then committed
goldens_unchanged() {
	local d mark
	d=$(git diff --stat -- bench)
	# (Stage 284) the working tree against the index: a re-record meant is staged (git add bench), not a gate failed
	[ -z "$d" ] || { echo "$d"; echo "!! bench/ changed and not staged: a re-record you meant (make sessions, verify-record): git add bench; else git checkout -- bench"; return 1; }
	# (Stage 118) a merge that changed a session's record on both sides marked it (tools/merge_golden.sh): the merged
	# build's own record is owed (make land, or make sessions APPROVED=1)
	mark="$(git rev-parse --git-dir)/golden_rerecord"
	if [ -s "$mark" ]; then
		echo "!! to re-record on the merged build (make land, or make sessions APPROVED=1):"
		sed 's/^/   /' "$mark"
		return 1
	fi
	# (Stage 358) the shader's budgets both sides changed (tools/merge_budget.sh): written again on the merged source
	mark="$(git rev-parse --git-dir)/budget_rewrite"
	if [ -s "$mark" ]; then
		echo "!! files written from source (the shader's budgets, the credits) to write again on the merged source (make budgets):"
		sed 's/^/   /' "$mark"
		return 1
	fi
	# (Stage 359) the experiments both sides made records of (tools/merge_records.py): made again on the merged build
	# (Stage 1008; the inbox's C on q714) a warning, not a failure: the train makes them once on its tip, before its CI
	mark="$(git rev-parse --git-dir)/records_remake"
	if [ -s "$mark" ]; then
		echo "!! experiments' records both sides made, the train's to make on its tip (no make records here unless your own code moved them; make remake to see them now):"
		sed 's/^/   /' "$mark"
	fi
}

# the Godot extension, then the Godot host's suite. The commit level keys the
# suite on the host (its project, its adapter, chem_api.h, the data, Godot), not
# on the game inside the extension: a game-only change is checked by the C++
# hosts on the C API at a commit, by every host at a merge.
godot_gate() {
	make native PICTURES=0 || return 1 # (Stage 84: the suite reads no picture of the supplies; the native tests hold their capture)
	local godot_bin
	godot_bin=$(command -v "${GODOT_BIN:-godot}" || true)
	cached step gut --inputs engines/godot native/hosts/godot native/capi/include run_tests_parallel.sh data bench \
		${godot_bin:+"file:$godot_bin"} -- env SKIP_BUILD=1 ./run_tests_parallel.sh
}

# (Stage 118) what merging main would leave, as a line: conflicts are seen when they arise, not at landing
[ "$(git rev-parse --abbrev-ref HEAD 2> /dev/null)" != main ] && git rev-parse -q --verify main > /dev/null &&
	python3 -I tools/land.py check 2> /dev/null | head -3
wall0=$(date +%s)
load0=$(sysctl -n vm.loadavg 2>/dev/null | awk '{print $2}' || cut -d' ' -f1 /proc/loadavg 2>/dev/null)
# the sanitizers' build and run, from the start, beside everything else; (Stage 189) in the scheduler's utility class
# (tools/qos.sh, GATE_ASAN_QOS: utility, background or none): it yields to every build and run a person waits on, and
# takes every core when the machine is quiet. The sanitizers' tree holds no pace_* entry (no CPU floor to miss)
if [ "$LEVEL" != commit ]; then
	gate_bg asan tools/qos.sh "${GATE_ASAN_QOS:-utility}" make asan-gate
fi
gate core make core
# (Stage 75) the step's cost, the demo played unchecked once (about a minute of one core), in instructions a step
# against main's where this branch left it: a warning past GATE_STEPCOST_WARN percent, never a failure
if [ "$LEVEL" != commit ] || [ -n "${GATE_STEPCOST:-}" ]; then
	gate_bg stepcost python3 -I tools/gate_cache.py stepcost native/build-core/chem_tool data/sessions/demo.json
fi
# side by side: ctest, the Godot extension and suite
# (Stage 118) GATE_FAST_S=s, the fast tier: no entry whose quietest recent run took over s seconds in the release tree
# (this worktree's and every other's costs). The commit gate's and a land's (tools/land.py): 10 s; the long ones are
# `make gates`' (optional: Stage 119) and main's verification's (tools/verify_main.py). GATE_FAST_S=0: every entry.
if [ "$LEVEL" = commit ] && [ -z "${GATE_FAST_S+set}" ]; then
	GATE_FAST_S=10
fi
[ "${GATE_FAST_S:-0}" = 0 ] && GATE_FAST_S=
# (Stage 120) GATE_TEST_BUDGET_S=s: of what is to run, the cheapest first as fit s seconds of the machine (the cores its
# other work leaves); the rest the pre-land's and main's verification's. (Stage 121) A commit gate's and a land's: 30
# (the user's goal: a stage from its start to main in about a minute, past the writing); 0: no budget.
if [ "$LEVEL" = commit ] && [ -z "${GATE_TEST_BUDGET_S+set}" ]; then
	GATE_TEST_BUDGET_S=30
fi
[ "${GATE_TEST_BUDGET_S:-0}" = 0 ] && GATE_TEST_BUDGET_S=
# (Stage 337) GATE_RESULTS_OUT=file: what ran and what passed, as a CI shard's (the train reads a failure's entries)
# (Stage 414, docs/TDD_414_GATE_RETRY.md) a failed entry run once more, as CI's release tree and the train's gates do
# (Stage 346): one that passes then is said ("!! flaky") and not cached. A pace check's CPU floor missed beside the
# gate's own parallel jobs (heating_curve: 46-49 lab s a CPU second against 50.4, alone 57-59 at the same load)
# passes alone; a real slowdown misses alone too. GATE_RETRY=0: none. Never the sanitizers' tree (make asan-gate)
gate_bg ctest env LAB_SPARSE="$GATE_SPARSE" GATE_RETRY="${GATE_RETRY:-1}" python3 -I tools/gate_cache.py ctest native/build-core \
	${GATE_FAST_S:+--limit build-core:$GATE_FAST_S} ${GATE_TEST_BUDGET_S:+--budget $GATE_TEST_BUDGET_S} \
	${GATE_RESULTS_OUT:+--results-out "$GATE_RESULTS_OUT"}
if [ -z "${SKIP_GODOT:-}" ]; then
	gate_bg godot godot_gate
fi
gate_join
gate goldens goldens_unchanged

echo
printf "%-10s %6s  %s\n" gate secs result
for i in "${!NAMES[@]}"; do
	printf "%-10s %6d  %s\n" "${NAMES[$i]}" "${SECS[$i]}" "${RESULTS[$i]}"
done
grep -h "Passing (\|gate_cache:\|^step cost:\|^!! the step\|^!! flaky\|^!! pace" "$LOGDIR"/{ctest,asan,godot,stepcost}.log 2>/dev/null
# what the time went to (Stage 68): each ctest run's summed seconds and its slowest entries, so a slow new test is
# seen at its first gate
for run in ctest asan; do
	[ -s "$LOGDIR/$run.log" ] || continue
	sed -nE 's/.*Test +#[0-9]+: ([^ ]+) .* ([0-9.]+) sec$/\2 \1/p' "$LOGDIR/$run.log" | sort -rn > "$LOGDIR/$run.times"
	[ -s "$LOGDIR/$run.times" ] || continue
	printf "%s: %d entries, %d s summed; the slowest:" "$run" "$(wc -l < "$LOGDIR/$run.times")" "$(awk '{s += $1} END {printf "%d", s}' "$LOGDIR/$run.times")"
	head -"${GATE_SLOWEST:-8}" "$LOGDIR/$run.times" | awk '{printf " %s %ds,", $2, $1}' | sed 's/,$//'
	echo
done
# (Stage 68) the release run's budget: an entry over GATE_BUDGET_S seconds is named (it does not fail the gate: a
# machine's load moves the times). A new long play belongs with what makes the long ones short (docs/WORKFLOW.md,
# "What keeps the gates quick"): a fixture, parts, sparse(), coarse frames where only its end is held.
if [ "$LEVEL" != full ] && [ -s "$LOGDIR/ctest.times" ]; then # (a full gate takes every sample: its times are longer by design)
	over=$(awk -v most="${GATE_BUDGET_S:-60}" '$1 > most {printf " %s %ds,", $2, $1}' "$LOGDIR/ctest.times" | sed 's/,$//')
	[ -n "$over" ] && echo "!! over the budget of ${GATE_BUDGET_S:-60} s an entry:$over"
fi
printf "%-10s %6d  %s   (wall; LEVEL=%s%s, LAB_SPARSE=$GATE_SPARSE, logs: %s)\n" total "$(( $(date +%s) - wall0 ))" "$([ $status = 0 ] && echo ok || echo FAIL)" "$LEVEL" "${SKIP_GODOT:+, SKIP_GODOT}" "$LOGDIR"
# (Stage 118) the run in the shared history (tools/gate_report.py reads it): its level, wall, each gate's seconds, the
# machine's load when it started and how long it waited its turn, what ran and what the cache kept
# (Stage 121) a pass on a clean tree, by its commit: a pre-land with nothing to merge takes it (tools/land.py, gated)
if [ $status = 0 ] && [ "$(git rev-parse 'HEAD^{tree}')" != "$tree0" ]; then
	echo "gate: the tree changed while it ran: its pass is not kept for $(git rev-parse --short HEAD) (make gate again)"
elif [ $status = 0 ] && [ -z "$(git status --porcelain --untracked-files=no 2> /dev/null)" ]; then
	echo "$(git rev-parse HEAD) $LEVEL $(date +%s)" > "$(git rev-parse --git-dir)/gate_passed"
fi
GATE_RECORD_LOAD="$load0" GATE_RECORD_WAITED="${GATE_QUEUE_WAITED_S:-0}" GATE_RECORD_WALL=$(( $(date +%s) - wall0 )) \
	GATE_RECORD_NAMES="${NAMES[*]}" GATE_RECORD_SECS="${SECS[*]}" GATE_RECORD_RESULTS="${RESULTS[*]}" \
	python3 -I tools/gate_report.py record --level "$LEVEL" --status "$status" --logs "$LOGDIR" || true
exit $status
