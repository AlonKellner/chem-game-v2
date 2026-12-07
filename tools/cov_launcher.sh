#!/usr/bin/env bash
# The coverage tree's test launcher (Stage 118, tools/impact.py): an entry run with its own profile and its own log of
# the files it opens, so what each entry reaches is known apart from the others.
#   cov_launcher.sh COMMAND...      # (ctest: the test executables' TEST_LAUNCHER in native/build-cov)
# The entry's name is CHEM_CTEST_NAME (each entry's environment there). CHEM_COV_DIR: where (default: the tree's
# Testing/impact); its NAME/ gets NAME's profiles (%p: one a process) and reads.txt (tests/support/trace_reads.c,
# inserted when built: every path opened, a line each).
set -uo pipefail
name=${CHEM_CTEST_NAME:-unnamed}
dir="${CHEM_COV_DIR:-$PWD/Testing/impact}/$name"
mkdir -p "$dir"
export LLVM_PROFILE_FILE="$dir/%p.profraw"
export CHEM_TRACE_READS_FILE="$dir/reads.txt"
lib="${CHEM_TRACE_READS_LIB:-}"
if [ -n "$lib" ] && [ -f "$lib" ]; then
	case "$(uname -s)" in
	Darwin) export DYLD_INSERT_LIBRARIES="$lib" ;;
	*) export LD_PRELOAD="$lib${LD_PRELOAD:+:$LD_PRELOAD}" ;;  # (Stage 274: Linux's runners make the map)
	esac
fi
exec "$@"
