"""Offline development pack builder. Run with the isolated Qwen-TTS interpreter."""
import argparse
from hashlib import sha256
import json
import os
from pathlib import Path

from voice_pack import LAB, PACK, CLIPS, RATE

os.environ.update(HF_HUB_OFFLINE="1", TRANSFORMERS_OFFLINE="1")

import numpy as np
from scipy.signal import resample_poly
import torch
from qwen_tts import Qwen3TTSModel


def pcm(samples, rate):
    wave = resample_poly(samples, RATE, rate)
    if not np.isfinite(wave).all():
        raise ValueError("Nonfinite samples")
    # Trim silence, leave a little air around consonants and fade the joins.
    active = np.flatnonzero(np.abs(wave) > 0.004)
    if active.size == 0:
        raise ValueError("Silent take")
    wave = wave[max(0, active[0]-480):active[-1]+640]
    if not RATE // 8 < len(wave) < RATE * 6:
        raise ValueError("Unexpected duration")
    ramp = np.linspace(0, 1, 80)
    wave[:80] *= ramp
    wave[-80:] *= ramp[::-1]
    wave *= min(.89 / max(abs(wave)), .095 / np.sqrt(np.mean(wave**2)))
    return np.rint(wave * 32767).astype("<i2").tobytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference", type=Path, default=LAB / "baselines/01-B/B.wav")
    parser.add_argument("--transcript", default="S H D agent credentials authenticated. Intelligent System Analytic Computer reactivated. All Isaac subsystems nominal.")
    parser.add_argument("--model", type=Path, default=LAB / "base")
    parser.add_argument("--out", type=Path, default=PACK)
    parser.add_argument("--seed", type=int, default=217)
    args = parser.parse_args()
    torch.set_num_threads(4)
    torch.manual_seed(args.seed)
    args.out.mkdir(parents=True, exist_ok=True)
    model = Qwen3TTSModel.from_pretrained(str(args.model.resolve()), device_map="cpu",
        dtype=torch.float32, attn_implementation="sdpa", local_files_only=True)
    prompt = model.create_voice_clone_prompt(ref_audio=str(args.reference.resolve()), ref_text=args.transcript)
    hashes = {}
    groups = [list(CLIPS)[:8], list(CLIPS)[8:15], list(CLIPS)[15:23], list(CLIPS)[23:]]
    for keys in groups:
        waves, sr = model.generate_voice_clone(text=[CLIPS[k] for k in keys], language="English",
            voice_clone_prompt=prompt, max_new_tokens=58, temperature=.65, subtalker_temperature=.75)
        for key, wave in zip(keys, waves, strict=True):
            data = pcm(wave, sr)
            print(key, round(len(data)/(2*RATE), 2), flush=True)
            (args.out / (key + ".raw")).write_bytes(data)
            hashes[key] = sha256(data).hexdigest()
    manifest = dict(format="openshd.pcm16le.mono.16000.v1", sha256=hashes, seed=args.seed,
                    reference_sha256=sha256(args.reference.read_bytes()).hexdigest(), text=CLIPS)
    (args.out / "pack.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf8")


if __name__ == "__main__":
    main()
