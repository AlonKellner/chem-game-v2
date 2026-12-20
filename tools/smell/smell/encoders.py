"""A picture-and-text encoder (docs/roadmap/SMELL.md §2.2), read from the cache by the ledger's name.

Frames go in as sRGB bytes at the encoder's own size (render them at `size`, so nothing is resampled); what comes
back is a unit vector a row. An animation's embedding is its frames' mean, as a video encoder's nearly is.
"""

from __future__ import annotations

import numpy as np

from . import cache

# (Stage 607) the larger kin: a picture is rendered at the encoder's own size, so nothing is resampled
SIZE = {"siglip2": 224, "clip_laion": 224, "clip_l14": 224, "clip_h14": 224, "siglip2_so400m": 384}


class Encoder:
    def __init__(self, name: str = "siglip2", device: str = "cpu"):
        import torch
        from transformers import AutoModel, AutoProcessor

        path = str(cache.path_of(name, "config.json").parent)
        self.name, self.device, self.size = name, device, SIZE[name]
        self.torch = torch
        self.model = AutoModel.from_pretrained(path, use_safetensors=True).eval().to(device)
        self.processor = AutoProcessor.from_pretrained(path)

    @staticmethod
    def _unit(t) -> np.ndarray:
        if not hasattr(t, "norm"):  # an output object: its pooled vector
            t = t.pooler_output
        t = t / t.norm(dim=-1, keepdim=True)
        return t.float().cpu().numpy()

    def images(self, frames: np.ndarray, batch: int = 32) -> np.ndarray:
        """Frames (n, h, w, 3) of bytes as unit vectors."""
        out = []
        with self.torch.no_grad():
            for i in range(0, len(frames), batch):
                given = self.processor(images=list(frames[i : i + batch]), return_tensors="pt").to(self.device)
                out.append(self._unit(self.model.get_image_features(**given)))
        return np.concatenate(out)

    def clips(self, clips: np.ndarray, batch: int = 32) -> np.ndarray:
        """Animations (n, frames, h, w, 3) as unit vectors: each the mean of its frames'."""
        n, f = clips.shape[:2]
        each = self.images(clips.reshape((n * f,) + clips.shape[2:]), batch).reshape(n, f, -1).mean(axis=1)
        return each / np.linalg.norm(each, axis=1, keepdims=True)

    def texts(self, texts: list[str]) -> np.ndarray:
        pad = {"padding": "max_length", "max_length": 64} if self.name.startswith("siglip") else {"padding": True}
        with self.torch.no_grad():
            given = self.processor(text=texts, return_tensors="pt", truncation=True, **pad).to(self.device)
            return self._unit(self.model.get_text_features(**given))

    def prompts(self, words: list[str], templates: list[str]) -> np.ndarray:
        """Each entry's embedding as the mean over the templates it is put in."""
        each = np.stack([self.texts([t.format(w) for w in words]) for t in templates]).mean(axis=0)
        return each / np.linalg.norm(each, axis=1, keepdims=True)
