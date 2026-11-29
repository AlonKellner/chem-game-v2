#!/usr/bin/env bash
# The gates' queue held to what it says (tools/gate_queue.sh; ctest `gate_queue`): runs asked for a second apart
# go one after the other in the order asked; runs asked for at once never overlap; a dead run's ticket holds
# nobody; the status is the command's; a run inside a run goes straight through; the wait is bounded; no ticket
# is left behind. Sleeps, no work: about 35 s of the clock. (Stage 118) A run
# starts in the tail of the one ahead, and not before.
set -uo pipefail
q="$(cd "$(dirname "$0")" && pwd)/gate_queue.sh"
dir=$(mktemp -d "${TMPDIR:-/tmp}/gate_queue_test.XXXXXX")
trap 'rm -rf "$dir"' EXIT
unset GATE_QUEUE_HELD GATE_QUEUE GATE_QUEUE_WAIT_S # (a gate runs this held)
export GATE_QUEUE_DIR="$dir/queue" GATE_QUEUE_POLL_S=1
log="$dir/log"
failed=0
say() {
	if [ "$1" = 0 ]; then echo "ok: $2"; else
		echo "FAIL: $2"
		failed=1
	fi
}
run() { "$q" bash -c "echo start $1 >> $log; sleep 2; echo end $1 >> $log" > "$dir/$1.out"; }

run a &
sleep 1
run b &
sleep 1
run c &
wait
[ "$(tr '\n' ' ' < "$log")" = "start a end a start b end b start c end c " ]
say $? "one at a time, in the order asked ($(tr '\n' ' ' < "$log"))"
grep -q "waiting behind" "$dir/b.out"
say $? "a waiting run says whom it waits behind"

: > "$log"
run d &
run e &
run f &
wait
awk '{ if ($1 == "start") { if (open) bad = 1; open = 1 } else open = 0 } END { exit bad || NR != 6 }' "$log"
say $? "three asked for at once never overlap ($(tr '\n' ' ' < "$log"))"

printf '999999\n/nowhere\na dead run\n' > "$GATE_QUEUE_DIR/0000000001-0999999"
t0=$(date +%s)
"$q" true
[ $(($(date +%s) - t0)) -le 3 ] && [ ! -e "$GATE_QUEUE_DIR/0000000001-0999999" ]
say $? "a dead run's ticket is swept and holds nobody"

"$q" bash -c 'exit 7'
[ $? -eq 7 ]
say $? "the command's status"

t0=$(date +%s)
"$q" "$q" "$q" true
[ $(($(date +%s) - t0)) -le 3 ]
say $? "a run inside a run goes straight through"

[ "$(GATE_QUEUE=0 "$q" bash -c 'echo ${GATE_QUEUE_HELD:-}')" = 1 ] && [ -z "$(ls "$GATE_QUEUE_DIR")" ]
say $? "GATE_QUEUE=0 runs with no ticket, and what it runs asks no more"

("$q" sleep 6) &
sleep 2
t0=$(date +%s)
GATE_QUEUE_WAIT_S=2 "$q" true > "$dir/bound.out"
[ $(($(date +%s) - t0)) -le 5 ] && grep -q "going on beside" "$dir/bound.out"
say $? "it stops waiting at its limit, and says so"
wait

# (Stage 118) a run in its tail lets the next start: nothing left to start, a core of twelve busy
: > "$log"
"$q" bash -c "echo start long >> $log; sleep 1; echo '0 1' > \$GATE_QUEUE_STATUS/build-core; sleep 5; echo end long >> $log" > "$dir/long.out" &
sleep 1
"$q" bash -c "echo start short >> $log; echo end short >> $log" > "$dir/short.out"
wait
[ "$(tr '\n' ' ' < "$log")" = "start long start short end short end long " ] && grep -q "in the tail" "$dir/short.out"
say $? "a run starts in the tail of the one ahead ($(tr '\n' ' ' < "$log"))"
: > "$log"
"$q" bash -c "echo start busy >> $log; echo 3 9 > \$GATE_QUEUE_STATUS/build-core; sleep 4; echo end busy >> $log" > /dev/null &
sleep 1
"$q" bash -c "echo start after >> $log; echo end after >> $log" > /dev/null
wait
[ "$(tr '\n' ' ' < "$log")" = "start busy end busy start after end after " ]
say $? "not while the one ahead has entries left to start ($(tr '\n' ' ' < "$log"))"

[ -z "$(ls -A "$GATE_QUEUE_DIR")" ]
say $? "no ticket left behind"
exit $failed
