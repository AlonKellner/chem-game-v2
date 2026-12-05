# (Stage 191) A CI gate's settings for a tree and a level, sourced by .github/workflows/gate.yml's plan and shards
# alike (a shard's environment must be its plan's: tools/gate_cache.py checks it): RUN, the make target that runs the
# tree's entries (core-run, asan-run: each tree's environment said once, in the Makefile); LIMITS, the release tree's
# fast tier at the commit level; GATE_LEVEL; at the full level, every sanitizer entry (ASAN_MOST_S, ASAN_OWN_MOST_S).
#   . tools/ci/gate_env.sh TREE LEVEL
case "$2" in
full) export GATE_LEVEL=merge ;;
*) export GATE_LEVEL=commit ;;
esac
LIMITS=""
if [ "$1" = asan ]; then
	RUN=asan-run
	[ "$2" = full ] && export ASAN_MOST_S=0 ASAN_OWN_MOST_S=0
else
	RUN=core-run
	[ "$2" = full ] || LIMITS="--limit build-core:10"
fi
export RUN LIMITS
