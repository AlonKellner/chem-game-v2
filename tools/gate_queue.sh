#!/usr/bin/env bash
# The gates' queue (docs/WORKFLOW.md, "One gate at a time"): a gate fills every core, and three sessions' gates
# side by side took three times as long each (a load of 60 on 12 cores, 9 minutes become 29). So a heavy run takes
# a ticket in a queue every worktree shares and waits its turn; they run in the order they asked.
#
#   tools/gate_queue.sh COMMAND...      # COMMAND when no earlier ticket's run is alive; its exit status
#
# A ticket is a file in $GATE_QUEUE_DIR (~/Library/Caches/chem-game-v2/gate_queue), named by the second it was
# taken and its process, holding that process, its directory and its command. A ticket whose process is gone is
# swept by whoever looks next, so a killed run holds nobody. A run inside a run (GATE_QUEUE_HELD) goes straight
# through. GATE_QUEUE=0: no queue. After GATE_QUEUE_WAIT_S seconds (an hour) it stops waiting and runs beside what
# is there, saying so: the wait is bounded. (Stage 118) It runs niced (GATE_NICE, 10), below what the user waits on;
# a land (tools/land.py) skips the queue at full priority.
# (Stage 118) A run starts in the tail of those ahead of it: a ticket's run says how far it is (its status, a file a
# ctest run in .status-TICKET/, written by tools/gate_cache.py: entries still to start, entries running; `expect`: the
# runs it will make, gates.sh's), and once every run ahead has none left to start and at most half the cores busy
# between them, the next goes, its ctest held to the machine's load (GATE_TEST_LOAD): what a gate's last long
# entries leave idle is used, and a short run does not wait out a long one.
set -uo pipefail
[ $# -eq 0 ] && exit 0
if [ "${GATE_QUEUE:-1}" = 0 ] || [ -n "${GATE_QUEUE_HELD:-}" ]; then
	export GATE_QUEUE_HELD=1 # (what it runs asks no more: gates.sh comes here once)
	exec "$@"
fi
dir="${GATE_QUEUE_DIR:-$HOME/Library/Caches/chem-game-v2/gate_queue}"
if ! mkdir -p "$dir" 2> /dev/null; then
	export GATE_QUEUE_HELD=1
	exec "$@" # (nowhere to queue: as before)
fi
ticket="$dir/$(date +%s)-$(printf '%07d' $$)"
# (written whole, then named: a ticket half written would read as a dead run's and be swept)
printf '%s\n%s\n%s\n' "$$" "$PWD" "$*" > "$dir/.$$.tmp" && mv "$dir/.$$.tmp" "$ticket"
status="$dir/.status-${ticket##*/}"
mkdir -p "$status"
gone() { rm -f "$ticket" "$status"/*; rmdir "$status" 2> /dev/null; }
trap gone EXIT
trap 'gone; exit 130' INT TERM HUP
ncpu=$(sysctl -n hw.ncpu 2> /dev/null || nproc 2> /dev/null || echo 4)
# in its tail: what it runs says so, every run it expects has none left to start, and they hold at most half the cores
in_tail() {
	local st="$dir/.status-$1" f busy=0 any=0 run
	[ -d "$st" ] || return 1
	if [ -s "$st/expect" ]; then
		for run in $(cat "$st/expect"); do [ -s "$st/$run" ] || return 1; done
	fi
	for f in "$st"/*; do
		[ -f "$f" ] && [ "${f##*/}" != expect ] || continue
		any=1
		read -r left running < "$f" || return 1
		[ "${left:-1}" = 0 ] || return 1
		busy=$((busy + ${running:-0}))
	done
	[ $any = 1 ] && [ $((busy * 2)) -le "$ncpu" ]
}

t0=$(date +%s)
said=""
# Two tickets taken in one second are ordered by their processes, and the later process may have looked before the
# earlier wrote: a second's pause, and every ticket of this one's second is there to be seen.
sleep 1
while :; do
	ahead=""
	for name in $(ls "$dir" 2> /dev/null | sort); do
		[ "$dir/$name" = "$ticket" ] && break
		pid=$(sed -n 1p "$dir/$name" 2> /dev/null)
		if [ -n "$pid" ] && kill -0 "$pid" 2> /dev/null; then
			ahead="$ahead $name"
		else
			rm -f "$dir/$name" "$dir/.status-$name"/* # (its run is gone)
			rmdir "$dir/.status-$name" 2> /dev/null
		fi
	done
	[ -z "$ahead" ] && break
	tail=1
	for name in $ahead; do in_tail "$name" || { tail=0; break; }; done
	if [ $tail = 1 ]; then
		echo "gate queue: going on in the tail of what is ahead ($(echo $ahead | wc -w | tr -d ' ') run(s), each with nothing left to start)"
		export GATE_TEST_LOAD="${GATE_TEST_LOAD:-$ncpu}" # (its ctest starts an entry only while the load leaves room)
		break
	fi
	if [ "$ahead" != "$said" ]; then
		echo "gate queue: waiting behind"
		for name in $ahead; do
			at=${name%%-*} # (BSD's date reads seconds with -r, GNU's with -d @)
			since=$(date -r "$at" +%H:%M:%S 2> /dev/null || date -d "@$at" +%H:%M:%S 2> /dev/null)
			echo "   $(sed -n 3p "$dir/$name" 2> /dev/null | cut -c1-120) in $(sed -n 2p "$dir/$name" 2> /dev/null), asked at $since"
		done
		said=$ahead
	fi
	waited=$(($(date +%s) - t0))
	if [ "$waited" -ge "${GATE_QUEUE_WAIT_S:-3600}" ]; then
		echo "gate queue: waited $waited s; going on beside what is running"
		break
	fi
	sleep "${GATE_QUEUE_POLL_S:-5}"
done
waited=$(($(date +%s) - t0))
[ "$waited" -gt 1 ] && echo "gate queue: waited $waited s for its turn"
export GATE_QUEUE_HELD=1 GATE_QUEUE_WAITED_S="$waited" GATE_QUEUE_STATUS="$status" # (Stage 118: the wait, its status)
# (Stage 118) a queued run below the user's own work: a build for a play, the game, a land (GATE_NICE, 10; 0: as is)
nice -n "${GATE_NICE:-10}" "$@"
exit $?
