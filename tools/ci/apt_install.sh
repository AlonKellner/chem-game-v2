#!/usr/bin/env bash
# (Stage 406, docs/TDD_406_APT_RETRIED.md) a Linux runner's packages installed, the index read again where its mirror
# fails. Three times on 2026-12-10 a runner's `apt-get update` exited 0 with an empty index, and every package was
# "Unable to locate" (exit 100): a job lost and a gate run again. Each try reads the index afresh (its lists cleared
# after a failed one, each fetch retried by apt itself), then installs; three tries, 15 s apart (APT_WAIT_S).
#   tools/ci/apt_install.sh [--no-update] PACKAGE...   (--no-update: the index this job read already, tried first)
#   tools/ci/apt_install.sh --self-test
# APT_GET is the command (default "sudo apt-get"); APT_LISTS the index's directory to clear (default
# /var/lib/apt/lists, under sudo).
set -uo pipefail

tries=${APT_TRIES:-3}
wait_s=${APT_WAIT_S:-15}

install() {
	local update=1
	[ "${1:-}" = --no-update ] && { update=0; shift; }
	[ $# -gt 0 ] || { echo "usage: tools/ci/apt_install.sh [--no-update] PACKAGE..." >&2; return 2; }
	local get=${APT_GET:-sudo apt-get} lists=${APT_LISTS:-/var/lib/apt/lists}
	local i rc=1
	for ((i = 1; i <= tries; i++)); do
		if [ $update = 1 ] && ! $get update -q -o Acquire::Retries=3 > /dev/null; then
			rc=$?
		elif $get install -y -q -o Acquire::Retries=3 "$@" > /dev/null; then
			[ $i -gt 1 ] && echo "apt_install: installed on try $i of $tries"
			return 0
		else
			rc=$?
		fi
		echo "apt_install: try $i of $tries failed (exit $rc)$([ $i -lt $tries ] && echo "; the index read again in ${wait_s} s")" >&2
		[ $i -lt $tries ] || break
		sleep "$wait_s"
		# the index as the mirror left it is the likeliest fault: read afresh
		if [ -z "${APT_LISTS:-}" ]; then sudo rm -rf "$lists"/* 2> /dev/null; else rm -rf "${lists:?}"/*; fi
		update=1
	done
	echo "apt_install: every try failed: $*" >&2
	return "$rc"
}

self_test() {
	local dir; dir=$(mktemp -d) || return 1
	trap 'rm -rf "$dir"' RETURN
	mkdir -p "$dir/lists"
	# a fake apt-get: `update` writes an index unless the mirror is down (FAIL_UPDATES of them, counted in a file);
	# `install` fails (100) without the index
	cat > "$dir/apt" <<-'EOF'
	#!/usr/bin/env bash
	echo "$*" >> "$FAKE/calls"
	n=$(cat "$FAKE/updates" 2> /dev/null || echo 0)
	case "$1" in
	update) echo $((n + 1)) > "$FAKE/updates"; [ "$n" -lt "${EMPTY_UPDATES:-0}" ] || touch "$FAKE/lists/index"; exit 0 ;;
	install) [ -e "$FAKE/lists/index" ] || { echo "E: Unable to locate package $5" >&2; exit 100; }; exit 0 ;;
	esac
	EOF
	chmod +x "$dir/apt"
	local fail=0
	run() { # EMPTY_UPDATES, whether the job's index is read already (read|none), the expected outcome, the arguments
		local empty=$1 index=$2 want=$3; shift 3
		rm -f "$dir/calls" "$dir/updates" "$dir/lists/index"
		[ "$index" = read ] && touch "$dir/lists/index"
		FAKE=$dir EMPTY_UPDATES=$empty APT_GET="$dir/apt" APT_LISTS="$dir/lists" APT_WAIT_S=0 \
			bash "$0" "$@" > /dev/null 2>&1
		local got=$?; updates=$(cat "$dir/updates" 2> /dev/null || echo 0)
		if { [ "$want" = ok ] && [ $got != 0 ]; } || { [ "$want" != ok ] && [ $got != "$want" ]; }; then
			echo "self-test: empty updates $empty, index $index, $*: exit $got, wanted $want" >&2; fail=1
		fi
	}
	reads() { [ "$updates" = "$1" ] || { echo "self-test: $2 (the index read $updates times, wanted $1)" >&2; fail=1; }; }
	local updates
	run 0 none ok ninja-build ccache; reads 1 "a sound mirror reads the index once"
	run 1 none ok ninja-build; reads 2 "an empty index once: the second try"
	run 2 none ok ninja-build; reads 3 "an empty index twice: the third try"
	run 3 none 100 ninja-build                # empty every time: a failure, apt's exit kept
	run 0 read ok --no-update llvm-21; reads 0 "--no-update with the job's index: no update"
	run 0 none ok --no-update llvm-21; reads 1 "--no-update without one: read on the second try"
	run 0 none 2                           # no package named: usage
	[ $fail = 0 ] && echo "apt_install self-test: ok"
	return $fail
}

if [ "${1:-}" = --self-test ]; then self_test; exit $?; fi
install "$@"
