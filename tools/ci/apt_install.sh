#!/usr/bin/env bash
# (Stage 406, docs/TDD_406_APT_RETRIED.md) a Linux runner's packages installed, the index read again where its mirror
# fails. Three times on 2026-12-10 a runner's `apt-get update` exited 0 with an empty index, and every package was
# "Unable to locate" (exit 100): a job lost and a gate run again. Each try reads the index afresh (its lists cleared
# after a failed one, each fetch retried by apt itself), then installs; three tries, 15 s apart (APT_WAIT_S).
#   tools/ci/apt_install.sh [--no-update] PACKAGE...   (--no-update: the index this job read already, tried first)
#   tools/ci/apt_install.sh --self-test
# APT_GET is the command (default "sudo apt-get"); APT_LISTS the index's directory to clear (default
# /var/lib/apt/lists, under sudo).
# (Stage 415, docs/TDD_415_RUNNERS_NOT_TRAINS.md) APT_DEBS=DIR: the packages' files kept there (setup-linux keeps DIR
# in GitHub's cache, keyed by the runner's image and the packages): where DIR holds them for these packages
# (DIR/packages says which), they are installed from it with dpkg, no mirror asked; else installed from the mirror,
# their files downloaded into DIR, and DIR/packages written. A dpkg that fails falls back to the mirror. APT_DPKG is
# dpkg's command (default "sudo dpkg").
set -uo pipefail

tries=${APT_TRIES:-3}
wait_s=${APT_WAIT_S:-15}

install() {
	local update=1
	[ "${1:-}" = --no-update ] && { update=0; shift; }
	[ $# -gt 0 ] || { echo "usage: tools/ci/apt_install.sh [--no-update] PACKAGE..." >&2; return 2; }
	local get=${APT_GET:-sudo apt-get} lists=${APT_LISTS:-/var/lib/apt/lists}
	local debs=${APT_DEBS:-} keep=()
	if [ -n "$debs" ]; then
		# (Stage 415) the kept files: every package these name, installed without the mirror
		if [ "$(cat "$debs/packages" 2> /dev/null)" = "$*" ]; then
			local files=("$debs"/*.deb)
			if [ ! -e "${files[0]}" ]; then
				echo "apt_install: from $debs: the image has every package"
				return 0
			fi
			if ${APT_DPKG:-sudo dpkg} -i "${files[@]}" > /dev/null; then
				echo "apt_install: from $debs: ${#files[@]} packages' files, no mirror asked"
				return 0
			fi
			echo "apt_install: dpkg failed on $debs's files: the mirror asked" >&2
		fi
		mkdir -p "$debs/partial" && rm -f "$debs"/*.deb "$debs/packages"
		keep=(-o "Dir::Cache::archives=$debs" -o APT::Keep-Downloaded-Packages=true)
	fi
	local i rc=1
	for ((i = 1; i <= tries; i++)); do
		if [ $update = 1 ] && ! $get update -q -o Acquire::Retries=3 > /dev/null; then
			rc=$?
		elif $get install -y -q -o Acquire::Retries=3 ${keep[@]+"${keep[@]}"} "$@" > /dev/null; then
			[ $i -gt 1 ] && echo "apt_install: installed on try $i of $tries"
			if [ -n "$debs" ]; then
				# (the files apt fetched, readable for the cache's save; what it names, for the next job)
				${APT_CHMOD:-sudo chmod} -R a+rX "$debs" 2> /dev/null
				echo "$*" > "$debs/packages" 2> /dev/null || ${APT_TEE:-sudo tee} "$debs/packages" <<< "$*" > /dev/null
			fi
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
	install) [ -e "$FAKE/lists/index" ] || { echo "E: Unable to locate package $5" >&2; exit 100; }
		# (Stage 415) a package's file where the archives are given (the image lacks every package but "ccache")
		for a in "$@"; do case "$a" in Dir::Cache::archives=*) to=${a#*=} ;; esac; done
		if [ -n "${to:-}" ]; then for a in "$@"; do case "$a" in -* | *=* | install) ;; ccache) ;; *) touch "$to/$a.deb" ;; esac; done; fi
		exit 0 ;;
	esac
	EOF
	chmod +x "$dir/apt"
	cat > "$dir/dpkg" <<-'EOF'
	#!/usr/bin/env bash
	echo "dpkg $*" >> "$FAKE/calls"
	[ -z "${DPKG_FAILS:-}" ]
	EOF
	chmod +x "$dir/dpkg"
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
	# (Stage 415) the files kept: the first job asks the mirror and keeps them; the next installs them, no mirror asked
	local debs=$dir/debs
	rm -rf "$debs"
	kept() { APT_DEBS=$debs APT_DPKG="$dir/dpkg" APT_CHMOD=true run "$@"; }
	kept 0 none ok ninja-build ccache; reads 1 "the first job: the mirror asked"
	[ -e "$debs/ninja-build.deb" ] && [ ! -e "$debs/ccache.deb" ] && [ "$(cat "$debs/packages")" = "ninja-build ccache" ] ||
		{ echo "self-test: the first job kept no files (or the image's own)" >&2; fail=1; }
	kept 3 none ok ninja-build ccache; reads 0 "the next job: from the kept files, the mirror down"
	grep -q "^dpkg -i .*ninja-build.deb" "$dir/calls" || { echo "self-test: the kept files not installed" >&2; fail=1; }
	kept 3 none 100 ninja-build ccache glslang-tools  # other packages than those kept: the mirror, here down
	[ ! -e "$debs/packages" ] || { echo "self-test: a failed install left its packages named" >&2; fail=1; }
	kept 0 none ok ninja-build; DPKG_FAILS=1 kept 0 none ok ninja-build; reads 1 "dpkg failed: the mirror asked"
	rm -f "$debs"/*.deb; echo ccache > "$debs/packages"
	kept 3 none ok ccache; reads 0 "every package the image's: nothing to install, the mirror not asked"
	[ $fail = 0 ] && echo "apt_install self-test: ok"
	return $fail
}

if [ "${1:-}" = --self-test ]; then self_test; exit $?; fi
install "$@"
