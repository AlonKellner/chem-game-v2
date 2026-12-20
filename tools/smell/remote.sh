#!/usr/bin/env bash
# The smell pipeline on a GitHub runner (make smell-remote WHAT='e1 ...'): its interpreter made from the pinned
# requirements, its sources fetched and held to the ledger's hashes, one command of run.py run, and what the command
# kept (each fold's predictions) brought back in $OUT beside the sums that say the rows and folds are this machine's.
set -euo pipefail
OUT="${OUT:-.ci/out}"
mkdir -p "$OUT"
export SMELL_CACHE="$PWD/.ci/smell"
export HF_HUB_OFFLINE=1 TOKENIZERS_PARALLELISM=false
command -v uv >/dev/null || pipx install -q uv
uv venv -q --python 3.12 "$SMELL_CACHE/venv"
uv pip install -q --only-binary :all: --torch-backend cpu --python "$SMELL_CACHE/venv/bin/python" \
	-r tools/smell/requirements.txt
python3 -I tools/smell/run.py fetch >/dev/null
PY="$SMELL_CACHE/venv/bin/python"
"$PY" -I tools/smell/run.py sums | tee "$OUT/sums.txt"
"$PY" -I tools/smell/run.py "$@" 2>&1 | tee "$OUT/log.txt"
if [ -d "$SMELL_CACHE/made/e1" ]; then
	mkdir -p "$OUT/made"
	cp -R "$SMELL_CACHE/made/e1" "$OUT/made/e1"
fi
