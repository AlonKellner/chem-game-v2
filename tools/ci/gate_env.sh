# (Stage 191) A CI gate's settings for a tree and a level, sourced by .github/workflows/gate.yml's plan and shards
# alike (a shard's environment must be its plan's: tools/gate_cache.py checks it): RUN, the make target that runs the
# tree's entries (core-run, asan-run: each tree's environment said once, in the Makefile); LIMITS, the release tree's
# fast tier at the commit level; GATE_LEVEL; at the full level, every sanitizer entry (ASAN_MOST_S, ASAN_OWN_MOST_S).
#   . tools/ci/gate_env.sh TREE LEVEL
# (Stage 787) GATE_TIER=commit at the full level: the commit gate's entries (its limits), the rest left to main's gate
# after the land; the passes are the full level's (a train whose every branch passed its own gate, preland.yml).
tier="$2"; [ "${GATE_TIER:-}" = commit ] && tier=commit
case "$2" in
full) export GATE_LEVEL=merge ;;
# (Stage 995, samples.yml) an entry's limit is ten times what it costs, and what is known is its cost at each third sample:
# at every one it takes up to nine times that (cold_deposits_lab.6: 568 s, cut at 300). So each has the most
every) export GATE_LEVEL=merge GATE_SPARSE=1 LAB_SPARSE=1 GATE_LIMIT_MIN_S=5400 GATE_LIMIT_MAX_S=5400; tier=full ;;
*) export GATE_LEVEL=commit ;;
esac
LIMITS=""
if [ "$1" = asan ]; then
	RUN=asan-run
	[ "$2" = full ] && export ASAN_MOST_S=0 ASAN_OWN_MOST_S=0
else
	RUN=core-run
	[ "$tier" = full ] || LIMITS="--limit build-core:11"  # (Stage 961: 10 at three entries at once; at four an entry takes a tenth longer)
	# (Stage 372) the commit gate runs the entries over its limit that the change reaches (keyed by what they reach,
	# not passed at it), the cheapest first, 1320 s of their cost at most: a branch meets its long entries' failures
	# itself, not a train of ten (2026-12-09: three of a train's four failures were such entries)
	[ "$tier" = full ] || export GATE_REACHED_MOST_S=1320  # (Stage 961: 1200 at three at once)
fi
# (Stage 346) each entry's own time limit from its cost (both trees); a failed entry run once more, the release
# tree's alone (a sanitizer's failure now and then is a memory error, not a flake)
export GATE_LIMITS=1
# (Stage 995: not at every sample, where an entry takes up to an hour and draws nothing by chance)
[ "$1" = asan ] || [ "$2" = every ] || export GATE_RETRY=1
# (Stage 363) the sanitizers' tree's limits at most its job's two hours, not the release tree's 900 s: its long entries
# run for an hour (ten times an entry's own cost still stops one that hangs)
[ "$1" = asan ] && export GATE_LIMIT_MAX_S=7200
# (Stage 958) a shard ends itself before its job's two hours (gate.yml's timeout-minutes), its times kept
export GATE_SHARD_MOST_S=6300
export RUN LIMITS
