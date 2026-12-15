#!/bin/sh
# DEBUG497: one experiment's golden under each trial limit
for m in 1 2; do
	echo "LIMIT $m"
	M497=$m native/build-core/chem_tool verify "$1" --modes strict --check bench/verify
done
true
