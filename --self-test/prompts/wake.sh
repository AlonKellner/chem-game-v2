#!/bin/bash
# The inbox's wake loop: ends on a new inbox request (past the last one handled) or after an hour (HOURLY),
# printing why; HOURLY (an hour since the last HOURLY of any loop, kept in last_hourly, so request wakes do not reset it) runs the efficiency monitor (with usage) and prints the TODO's standing duties.
# usage: bash wake.sh LAST_HANDLED_ID (re-asks under an old id fire too: open, and asked since the last loop started)
I=~/Library/Caches/chem-game-v2/inbox
# keep the inbox worktree on main, so inbox-decide runs main's own tools (Watch 12-27: 1619-1627)
(cd ~/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/inbox && git fetch -q origin main && git checkout -q --detach origin/main) 2>/dev/null
LAST=${1:?last handled request id}
STAMP=$I/last_hourly
[ -f $STAMP ] || date +%s > $STAMP
# a request fires when it is open and either new (id past LAST) or asked (again) since the loop before this one started
LOOK=$(cat $I/last_look 2>/dev/null || echo 0)
date +%s > $I/last_look
newreq() { python3 -I $I/open_requests.py 2>/dev/null | awk -F: -v l="$LAST" -v t="$LOOK" '$1+0>l+0 || $4+0>t+0 {print $1":"$2":"$3":"$4":"$5}' ; }
# batching (user 12-27, fewer inbox turns): a question, or a sign-off whose ask has waited BATCH s, or any in the file
# inbox/wake_now (touched to force a wake), wakes at once; younger sign-offs wait so that several are judged in one wake
BATCH=${BATCH:-1200}
while :; do
	n=$(newreq)
	if [ -n "$n" ]; then
		now=$(date +%s)
		fire=$(echo "$n" | awk -F: -v now="$now" -v b="$BATCH" '$5!="signoff" || now-$4>=b {f=1} END {print f+0}')
		if [ "$fire" = 1 ] || [ -f $I/wake_now ]; then rm -f $I/wake_now; echo "NEW REQUEST"; echo "$n" | cut -d: -f1-3,5; python3 -I $I/user_requests.py 2>&1; exit 0; fi
	fi
	if [ $(( $(date +%s) - $(cat $STAMP) )) -ge 3600 ]; then
		date +%s > $STAMP
		echo "HOURLY"
		# (2026-12-29T17:18Z, the user: "a strict and concrete TODO list which automatically reminds the Judge") every request of the user's: overdue, no one owner, not on the list, landed and not told
		python3 -I $I/user_requests.py --all 2>&1
		python3 -I $I/efficiency.py --usage
		# (2026-12-29) the calibrated planner beside the old one until 01-02: judged on 12-30, 12-31, 01-01 (planner_new/REPORT.md)
		python3 -I $I/planner_new/sessions_plan.py 2>&1 | grep -E "^PLAN: (now W|best W|days|use by kind|keep|NO FORECAST|busy)" | sed "s/^PLAN/NEW PLAN/" | tee -a $I/planner_new/hourly.log
		python3 -I $I/look_trial.py 2>&1 | head -12  # (12-31: show first, prove after, to 01-05: each look stage against the marks)
		# the daily Fable review audit (Stage 1632/1638; Watch 12-27: background, from a tree on main; a second call ends at once)
		(cd ~/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/inbox && nohup make -s review-audit IF_DUE=1 >> $I/review_audit.log 2>&1 &) >/dev/null 2>&1
		[ "$(date -u +%Y%m%d%H)" -ge 2027010201 ] && (cd ~/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/inbox && nohup make -s review-landed >> $I/review_landed.log 2>&1 &) >/dev/null 2>&1  # (Stage 1788, 12-31: what landed is read once main's full run and verify-main have reported, at most every 6 h)
		(nohup ~/MyDir/Code/Personal/chem-game-play/play.sh warm >> $I/play_warm.log 2>&1 &) >/dev/null 2>&1  # (12-28: the user's own play folder built ahead, only while no game is open)
		sed -n '/^## Standing duties/,/^## With the user/p' $I/TODO.md | head -12
		exit 0
	fi
	sleep 60
done
