#!/usr/bin/env bash
# (Stage 189, docs/WORKFLOW.md, "One gate at a time") a long run below what a person waits on, by the scheduler's
# class rather than nice alone: on macOS `nice` does not keep a run off the performance cores, so a verification's
# sanitizer run took 4-5 of them all day (2026-12-04: a load of 42-48 on 12 cores). The class is inherited by
# everything the command starts.
#
#   tools/qos.sh CLASS COMMAND...
#
# CLASS: utility (yields to every interactive run, uses any core when the machine is quiet), background (efficiency
# cores only, throttled disk: about a thirtieth of the speed under the day's load, 2026-12-04), or none (as it is).
# Off macOS, or without taskpolicy, every class is none. Never for what measures CPU time (verify_golden.*, which holds
# each experiment's pace since Stage 399: data/pace.json's
# floors are the performance cores' seconds).
set -uo pipefail
[ $# -lt 2 ] && { echo "usage: tools/qos.sh utility|background|none COMMAND..." >&2; exit 2; }
class=$1
shift
# (Stage 210) the class checked on every OS: off macOS an unknown one ran as none (Linux's runners, the qos entry)
case "$class" in
utility | background | none | "") ;;
*) echo "tools/qos.sh: no class '$class' (utility, background, none)" >&2; exit 2 ;;
esac
if [ "$(uname -s)" = Darwin ] && command -v taskpolicy > /dev/null 2>&1; then
	case "$class" in
	utility) exec taskpolicy -c utility "$@" ;;
	background) exec taskpolicy -b "$@" ;;
	none | "") exec "$@" ;;
	*) echo "tools/qos.sh: no class '$class' (utility, background, none)" >&2; exit 2 ;;
	esac
fi
exec "$@"
