#!/usr/bin/env bash
# OpenPOM's published ensemble on a GitHub runner (make smell-openpom): DGL has no wheel for this Mac, so the teacher
# of docs/roadmap/SMELL.md §4 is asked there. The pipeline's interpreter lists the molecules (the rows', the panel's);
# OpenPOM's own (Python 3.10, torch 2.4 for the CPU, DGL for it) answers; $OUT/openpom.npz comes back.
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
"$SMELL_CACHE/venv/bin/python" -I tools/smell/run.py sums | tee "$OUT/sums.txt"
"$SMELL_CACHE/venv/bin/python" -I tools/smell/run.py molecules >"$OUT/molecules.txt"

POM="$PWD/.ci/openpom"
mkdir -p "$POM"
git lfs install --skip-repo >/dev/null
git clone -q --depth 1 https://github.com/BioMachineLearning/openpom "$POM/src"
git -C "$POM/src" rev-parse HEAD | tee "$OUT/openpom_commit.txt"
ls -l "$POM/src/models/ensemble_models/experiments_1/"
uv venv -q --python 3.10 "$POM/venv"
PY="$POM/venv/bin/python"
uv pip install -q --python "$PY" torch==2.4.0 --index-url https://download.pytorch.org/whl/cpu
uv pip install -q --python "$PY" dgl==2.4.0 -f https://data.dgl.ai/wheels/torch-2.4/repo.html
uv pip install -q --python "$PY" --prerelease allow deepchem dgllife "numpy<2" pandas rdkit pydantic pyyaml \
	scikit-learn scipy
uv pip install -q --python "$PY" --no-deps "$POM/src"
uv pip freeze --python "$PY" >"$OUT/openpom_freeze.txt"
"$PY" tools/smell/openpom_embed.py "$OUT/molecules.txt" "$POM/src" "$OUT/openpom.npz" 2>&1 | grep -v Warning | tee "$OUT/log.txt"
