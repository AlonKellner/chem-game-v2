#!/usr/bin/env bash
# OpenPOM's published ensemble on a GitHub runner (make smell-openpom): DGL has no wheel for this Mac, so the teacher
# of docs/roadmap/SMELL.md §4 is asked there. The pipeline's interpreter lists the molecules (the rows', the panel's);
# OpenPOM's own (Python 3.10, torch 2.2 for the CPU, DGL 2.1) answers; $OUT/openpom.npz comes back.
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
# DGL's own wheel host (data.dgl.ai) no longer resolves: the last DGL on PyPI is 2.1.0, built for torch 2.1 to 2.2
uv pip install -q --python "$PY" torch==2.2.1 --index-url https://download.pytorch.org/whl/cpu
uv pip install -q --python "$PY" --prerelease allow dgl==2.1.0 torchdata==0.7.1 deepchem dgllife "numpy<2" pandas \
	rdkit pydantic pyyaml scikit-learn scipy packaging setuptools psutil requests tqdm networkx torch==2.2.1 --extra-index-url https://download.pytorch.org/whl/cpu \
	--index-strategy unsafe-best-match
uv pip install -q --python "$PY" --no-deps "$POM/src"
uv pip freeze --python "$PY" >"$OUT/openpom_freeze.txt"
# DGL aborts where its first import stopped half way (a dependency missing) and something imports it again: so it is
# imported once here, alone, and a failure is said plainly
"$PY" -c "import dgl, torch; print('dgl', dgl.__version__, 'torch', torch.__version__)"
"$PY" tools/smell/openpom_embed.py "$OUT/molecules.txt" "$POM/src" "$OUT/openpom.npz" 2>&1 | grep -v Warning | tee "$OUT/log.txt"
