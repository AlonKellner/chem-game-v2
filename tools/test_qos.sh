#!/usr/bin/env bash
# (Stage 189) tools/qos.sh: each class runs its command with its arguments and returns its status; on macOS the class
# is the process's own (taskpolicy, inherited); an unknown class is refused.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
fail=0
for c in utility background none; do
	out=$(tools/qos.sh "$c" printf '%s|%s' "a b" c) || { echo "qos $c: status $?"; fail=1; }
	[ "$out" = "a b|c" ] || { echo "qos $c: arguments '$out'"; fail=1; }
	tools/qos.sh "$c" sh -c 'exit 7'
	[ $? -eq 7 ] || { echo "qos $c: the command's status not returned"; fail=1; }
done
tools/qos.sh nothing true 2> /dev/null
[ $? -eq 2 ] || { echo "qos: an unknown class not refused"; fail=1; }
tools/qos.sh utility 2> /dev/null
[ $? -eq 2 ] || { echo "qos: no command not refused"; fail=1; }
if [ "$(uname -s)" = Darwin ] && command -v taskpolicy > /dev/null; then
	# background: the darwin background priority (getpriority(PRIO_DARWIN_PROCESS) is 1) on what it starts
	bg=$(tools/qos.sh background python3 -I -c "import ctypes;l=ctypes.CDLL(None);print(l.getpriority(4,0))")
	fg=$(python3 -I -c "import ctypes;l=ctypes.CDLL(None);print(l.getpriority(4,0))")
	[ "$bg" != "$fg" ] || { echo "qos background: the priority did not change ($bg)"; fail=1; }
fi
[ $fail = 0 ] && echo "qos: ok"
exit $fail
