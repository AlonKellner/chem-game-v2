#!/usr/bin/env python3
"""OpenPOM's published ensemble asked about a list of molecules (run on a Linux runner: tools/smell/openpom_remote.sh).

    openpom_embed.py SMILES.txt OPENPOM_DIR OUT.npz

Runs in OpenPOM's own interpreter (Python 3.10, torch 2.2, DGL 2.1: none of which this pipeline's has), so it imports
nothing of the pipeline. For each molecule: the ten models' mean of the 138 label probabilities and of the 256-wide
embedding before the last layer (the "principal odour map", S1 of docs/roadmap/SMELL.md §4). A molecule OpenPOM's
featurizer refuses keeps NaN rows.

The weights were fitted on GS-LF (Leffingwell's CC BY-NC labels and a scrape of GoodScents): research only, and its
answers about a GS-LF molecule are not held out.
"""

from __future__ import annotations

import sys

import numpy as np


def main(smiles_file: str, repo: str, out: str) -> int:
    import deepchem as dc
    from openpom.feat.graph_featurizer import GraphConvConstants, GraphFeaturizer
    from openpom.models.mpnn_pom import MPNNPOMModel

    smiles = [line.strip() for line in open(smiles_file, encoding="utf-8") if line.strip()]
    featurizer = GraphFeaturizer()
    graphs, ok = [], []
    for i, s in enumerate(smiles):
        try:
            g = featurizer.featurize([s])
            if len(g) == 1 and hasattr(g[0], "node_features") and g[0].edge_index.shape[1] > 0:
                graphs.append(g[0])
                ok.append(i)
        except Exception:  # a molecule its featurizer cannot draw as a graph: left NaN
            pass
    print(f"openpom: {len(ok)} of {len(smiles)} molecules featurized", flush=True)
    data = dc.data.NumpyDataset(np.array(graphs, dtype=object))
    probs, embs = [], []
    for i in range(1, 11):
        model = MPNNPOMModel(
            n_tasks=138, batch_size=128, class_imbalance_ratio=None, loss_aggr_type="sum", node_out_feats=100,
            edge_hidden_feats=75, edge_out_feats=100, num_step_message_passing=5, mpnn_residual=True,
            message_aggregator_type="sum", mode="classification", number_atom_features=GraphConvConstants.ATOM_FDIM,
            number_bond_features=GraphConvConstants.BOND_FDIM, n_classes=1, readout_type="set2set", num_step_set2set=3,
            num_layer_set2set=2, ffn_hidden_list=[392, 392], ffn_embeddings=256, ffn_activation="relu",
            ffn_dropout_p=0.12, ffn_dropout_at_input_no_act=False, weight_decay=1e-5, self_loop=False,
            optimizer_name="adam", log_frequency=32, model_dir=f"{repo}/models/ensemble_models/experiments_{i}",
            device_name="cpu",
        )  # fmt: skip
        model.restore(f"{repo}/models/ensemble_models/experiments_{i}/checkpoint2.pt")
        probs.append(np.asarray(model.predict(data)).reshape(len(ok), 138))
        embs.append(np.asarray(model.predict_embedding(data)).reshape(len(ok), -1)[:, :256])
        print(f"openpom: model {i} read", flush=True)
    labels = np.full((len(smiles), 138), np.nan, dtype=np.float32)
    latent = np.full((len(smiles), 256), np.nan, dtype=np.float32)
    labels[ok] = np.mean(probs, axis=0)
    latent[ok] = np.mean(embs, axis=0)
    each = np.full((10, len(smiles), 256), np.nan, dtype=np.float32)
    each[:, ok] = np.asarray(embs)
    np.savez_compressed(out, smiles=np.array(smiles), labels=labels, latent=latent, latent_each=each)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(*sys.argv[1:4]))
