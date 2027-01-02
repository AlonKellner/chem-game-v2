#!/bin/bash
# The Front's wake loop (the user 2026-12-27, the front/judge split): ends when the Judge (session Judge) adds to
# for_user.md, printing the new part. Usage: bash front_wake.sh   (run in the background; one at a time)
I=~/Library/Caches/chem-game-v2/inbox
F=$I/for_user.md
touch $F
SEEN=$(cat $I/front_seen 2>/dev/null || echo 0)
while :; do
	n=$(wc -c < $F | tr -d ' ')
	if [ "$n" -gt "$SEEN" ]; then echo "FOR USER"; tail -c +$((SEEN+1)) $F | head -c 6000; echo $n > $I/front_seen; exit 0; fi
	sleep 60
done
