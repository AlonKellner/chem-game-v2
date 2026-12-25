#!/usr/bin/env bash
# (Stage 1389, docs/TDD_1389_A_KIT_CUT_SHORT.md) A shard's kit unpacked. One that arrived cut short is fetched once more from
# this run, and fails as before where the second is no better: a kit that is bad at its source is the build's failure, never
# hidden. (Watch, 2026-12-25: main's run 51782841788, shard 7: "unexpected end of file", five other shards read the same kit)
#   kit_unpack.sh NAME      # .ci/kit.tgz, the artifact NAME of this run
#   kit_unpack.sh --self-test
set -u

fetch() {  # NAME DIR: the artifact again (the self-test gives its own)
	python3 -I tools/ci.py gh run download "$GITHUB_RUN_ID" -R "$GITHUB_REPOSITORY" -n "$1" -D "$2"
}

unpack() {
	tar -xzf .ci/kit.tgz && return 0
	echo "::warning::kit $1: arrived cut short ($(wc -c < .ci/kit.tgz) bytes): fetched once more"
	rm -rf .ci/kit-again
	fetch "$1" .ci/kit-again || { echo "kit $1: not had again"; return 1; }
	mv .ci/kit-again/kit.tgz .ci/kit.tgz && tar -xzf .ci/kit.tgz && echo "kit $1: whole the second time"
}

self_test() (
	d=$(mktemp -d) && cd "$d" || exit 1
	trap 'rm -rf "$d"' EXIT
	mkdir -p .ci native whole
	head -c 300000 /dev/urandom > native/tests
	tar -czf whole/kit.tgz native/tests
	head -c 200000 whole/kit.tgz > whole/short.tgz
	want=$(cksum < native/tests)
	asked=0 again=kit.tgz
	fetch() { asked=$((asked + 1)); [ -n "$again" ] && mkdir -p "$2" && cp "whole/$again" "$2/kit.tgz"; }
	bad() { echo "kit_unpack: self-test failed: $1"; exit 1; }
	try() { rm -rf native; asked=0; cp "whole/$1" .ci/kit.tgz; unpack kit-x > said.txt 2>&1; }
	try kit.tgz || bad "a whole kit"
	[ "$asked" = 0 ] && [ "$(cksum < native/tests)" = "$want" ] || bad "a whole kit is not fetched again"
	try short.tgz || bad "a short kit, whole the second time"
	[ "$asked" = 1 ] && [ "$(cksum < native/tests)" = "$want" ] && grep -q "cut short (200000 bytes)" said.txt || bad "fetched once, whole, said"
	again=short.tgz
	try short.tgz && bad "short twice passes"
	[ "$asked" = 1 ] || bad "fetched more than once"
	again=
	try short.tgz && bad "not had again passes"
	echo "kit_unpack: self-test ok"
)

case "${1:-}" in
--self-test) self_test ;;
"") echo "kit_unpack.sh NAME"; exit 2 ;;
*) unpack "$1" ;;
esac
