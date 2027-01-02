#!/bin/bash
# A session started FRESH at a stage boundary (the user 2026-12-27: the fresh-start trial): its long transcript is not
# resumed; a new session of the same name starts from the handover it wrote, so each turn re-reads a small context.
# Usage (by the session itself, in the background, as the LAST thing of a turn, right after its make ask or a land):
#   nohup bash ~/Library/Caches/chem-game-v2/inbox/fresh_start.sh NAME >/dev/null 2>&1 &
# Needs ~/Library/Caches/chem-game-v2/inbox/handovers/NAME.md, written by the session just before (see TRIAL below).
# Waits 90 s so the turn ends, stops the old session, starts the new one, records it in fresh_starts.log (the planner's).
set -u
# WAS=OldName: the running session has another name (the rename Inbox -> Judge, 12-27)
n="${1:?name}"
INBOX="$HOME/Library/Caches/chem-game-v2/inbox"
REPO="$HOME/MyDir/Code/Personal/chem-game-v2"
CLAUDE="$HOME/.local/bin/claude"
TRIAL=(Screen Watch Judge Flow Year1 Puzzle Torch Mishap Chem Speed Pack Sep Wall Artifact Playtest)   # all: the user, 2027-01-02T09:20:14Z (question 6a); the first seven: the user, 2026-12-28T15:12:08Z [q1876]: "Recommendation approved" (option A: at stage boundaries, past about 150k of context); Judge by the split, 12-27T14:09Z
h="$INBOX/handovers/$n.md"
log="$INBOX/fresh_starts.log"
ok=0; for t in "${TRIAL[@]}"; do [ "$t" = "$n" ] && ok=1; done
[ "$ok" = 1 ] || { echo "$(date -u +%FT%TZ) $n refused: not in the trial" >> "$log"; exit 1; }
[ -s "$h" ] || { echo "$(date -u +%FT%TZ) $n refused: no handover at $h" >> "$log"; exit 1; }
sleep 90
old=$("$CLAUDE" agents --json 2>/dev/null | python3 -I -c "import json,sys;d=json.load(sys.stdin);a=d if isinstance(d,list) else d.get('agents',[]);m=[x.get('id') for x in a if x.get('name') in ('$n', '${WAS:-$n}') and x.get('pid') and x.get('id')];print(m[-1] if m else '')")
oldsid=$(awk -F'\t' -v n="${WAS:-$n}" '$1==n {print $2}' "$INBOX/sessions.tsv" 2>/dev/null | tail -1)
[ -n "$old" ] && "$CLAUDE" stop "$old" >/dev/null 2>&1
sleep 5
m=(); case "$n" in Flow|Puzzle|Screen) m=(--model claude-sonnet-5-5);; Judge|Watch|Year1|Torch|Mishap|Artifact|Chem|Pack|Wall) m=(--model claude-opus-5-6);; esac
cp "$h" "$INBOX/handovers/$n.$(date -u +%m%d-%H%M).md"
extra=""; [ "$n" = Judge ] && extra=" You are the JUDGE of the front/judge split: also read docs/INBOX_SESSION.md and ~/Library/Caches/chem-game-v2/inbox/FRONT.md (what the Front does), then start your wake loop as the handover says."
prompt="You are the session named $n of chem-game-v2, started FRESH at a stage boundary (the user's fresh-start trial, 2026-12-27): your earlier transcript is not loaded, on purpose, so that every turn re-reads a small context. Read, in this order: your handover $h (written by your previous self just now: your role, your queue, what is in flight, the user's words that bind you); CLAUDE.md; docs/SESSIONS.md; then carry on with your queue. Keep make status current. At your next stage boundary (right after a make ask or a land), write a new handover to the same path and start fresh again: nohup bash $INBOX/fresh_start.sh $n >/dev/null 2>&1 &$extra"
(cd "$REPO" && "$CLAUDE" --bg ${m[@]+"${m[@]}"} --dangerously-skip-permissions --name "$n" "$prompt") >> "$INBOX/resume.log" 2>&1
sleep 8
new=$("$CLAUDE" agents --json 2>/dev/null | python3 -I -c "import json,sys;d=json.load(sys.stdin);a=d if isinstance(d,list) else d.get('agents',[]);m=[x.get('sessionId','') for x in a if x.get('name')=='$n' and x.get('pid')];print(m[-1] if m else '')")
if [ -n "$new" ]; then
	{ grep -v "^$n	" "$INBOX/sessions.tsv" 2>/dev/null; printf '%s\t%s\n' "$n" "$new"; } > "$INBOX/sessions.tsv.tmp" && mv "$INBOX/sessions.tsv.tmp" "$INBOX/sessions.tsv"
	echo "$(date -u +%FT%TZ) $n fresh: old $oldsid new $new" >> "$log"
else
	echo "$(date -u +%FT%TZ) $n FAILED to start fresh (old $oldsid stopped): resume it with resume_all.sh $n" >> "$log"
fi
