#!/bin/bash
# After a host restart (or any time sessions are missing): resume every peer session, start the land conductor.
# Usage: bash ~/Library/Caches/chem-game-v2/inbox/resume_all.sh [--dry] [Name ...]
#   no names: every peer in PEERS. A peer already running (the CLI daemon answers for its id) is skipped.
#   Per-peer extra prompt: ~/Library/Caches/chem-game-v2/inbox/resume_notes/<Name>.txt (deleted once sent).
# The Judge (named Inbox until 2026-12-27) is a background session too: it is resumed with the peers. The Front is the user's own window.
set -u
INBOX="$HOME/Library/Caches/chem-game-v2/inbox"
REPO="$HOME/MyDir/Code/Personal/chem-game-v2"
PROJ="$HOME/.claude/projects/-Users-(the user)-MyDir-Code-Personal-chem-game-v2"
CLAUDE="$HOME/.local/bin/claude"
PEERS=(Judge Watch Flow Screen Chem Pack Torch Wall Sep Mishap Puzzle Year1 Playtest Speed Critic QA)  # 12-26: Gate closed, Artifact resting (the user)
DRY=0
[ "${1:-}" = "--dry" ] && { DRY=1; shift; }
[ $# -gt 0 ] && PEERS=("$@")
mkdir -p "$INBOX/resume_notes"
log="$INBOX/resume.log"
echo "== $(date -u '+%Y-%m-%d %H:%M UTC') resume_all ${PEERS[*]}" >> "$log"

# the newest transcript titled with the name (a resume makes a new id: always resume the newest)
# sessions.tsv (Name<TAB>id) is the registry, kept by this script; a name not in it is found by its title
REG="$INBOX/sessions.tsv"
newest_id() {
	local f id
	id=$(awk -F'\t' -v n="$1" '$1==n {print $2}' "$REG" 2>/dev/null | tail -1)
	[ -n "$id" ] && { echo "$id"; return; }
	f=$(cd "$PROJ" && grep -l -m1 "\"customTitle\":\"$1\"" $(ls -t *.jsonl | head -150) 2>/dev/null | head -1)
	echo "${f%.jsonl}"
}
remember() { # the id the daemon now runs under that name (a resume may make a new one)
	local id
	id=$("$CLAUDE" agents --json 2>/dev/null | python3 -I -c "import json,sys;d=json.load(sys.stdin);a=d if isinstance(d,list) else d.get('agents',[]);m=[x.get('sessionId','') for x in a if x.get('name')=='$1' and (x.get('state') or x.get('status'))!='blocked'];print(m[-1] if m else '')")
	[ -n "$id" ] || return 0
	{ grep -v "^$1	" "$REG" 2>/dev/null; printf '%s\t%s\n' "$1" "$id"; } > "$REG.tmp" && mv "$REG.tmp" "$REG"
}
running() { # the daemon answers for the id: it runs (no daemon socket: nothing runs)
	timeout 8 "$CLAUDE" logs "${1:0:8}" > /dev/null 2>&1
}

for n in "${PEERS[@]}"; do
	id=$(newest_id "$n")
	if [ -z "$id" ]; then echo "!! $n: no transcript titled $n" | tee -a "$log"; continue; fi
	if running "$id"; then echo "   $n: running ($id)" | tee -a "$log"; continue; fi
	prompt="The host restarted ($(date -u '+%Y-%m-%d %H:%M UTC')): every background job you had (gates, remote checks, records, make ask-wait, monitors, loops) was stopped. Check your worktree (git status, git log -3), make land-status and make news, rerun whatever was running, and carry on with your queue. Keep make status current."
	note="$INBOX/resume_notes/$n.txt"
	[ -s "$note" ] && prompt="$prompt From the Judge: $(cat "$note")"
	if [ "$DRY" = 1 ]; then echo "   $n: would resume $id"; continue; fi
	m=(); case "$n" in Critic) m=(--model claude-opus-5-5);; QA) m=(--model claude-opus-5-5);; Flow|Puzzle|Screen) m=(--model claude-sonnet-5-5);; Judge|Watch|Year1|Torch|Mishap|Artifact|Chem|Pack|Wall) m=(--model claude-opus-5-6);; esac; (cd "$REPO" && "$CLAUDE" --bg --resume "$id" ${m[@]+"${m[@]}"} --dangerously-skip-permissions --name "$n" "$prompt") >> "$log" 2>&1 \
		&& { echo "   $n: resumed $id" | tee -a "$log"; rm -f "$note"; sleep 3; remember "$n"; } \
		|| echo "!! $n: resume failed (see $log)" | tee -a "$log"
	sleep 2
done

# the land conductor: died with the host; nothing restarts it by itself. Started here, then checked by its process.
if [ "$DRY" = 0 ]; then
	if pgrep -f "train.py conduct" > /dev/null; then
		echo "conductor: runs (pid $(pgrep -f 'train.py conduct' | head -1))" | tee -a "$log"
	else
		(cd "$REPO/.claude/worktrees/inbox" 2>/dev/null || cd "$REPO"; python3 -I -c "
import sys
sys.path.insert(0, 'tools')
import train
print('conductor: start_conductor ' + ('started it' if train.start_conductor() else 'refused (conductor.lock held)'))") 2>&1 | tee -a "$log"
		sleep 5
		if pgrep -f "train.py conduct" > /dev/null; then echo "conductor: runs now" | tee -a "$log"
		elif tail -1 "$HOME/Library/Caches/chem-game-v2/land/train.log" 2>/dev/null | grep -q "the queue is empty"; then echo "conductor: started, the queue is empty: ended (normal; make land starts it)" | tee -a "$log"
		else echo "!! conductor NOT running: conductor.lock held by: $(lsof -t "$HOME/Library/Caches/chem-game-v2/land/conductor.lock" 2>/dev/null | tr '\n' ' '); run make land from any queued branch, or ask Gate/Watch" | tee -a "$log"; fi
	fi
fi
echo "Next (the Judge, in its own session): bash $INBOX/wake.sh <last request id>, run_in_background" | tee -a "$log"
