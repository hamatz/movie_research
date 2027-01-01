"""Run two takes per cue with the existing offline Irodori v5 Small cast."""

import json
import os
import sys
from pathlib import Path

from studio.project import DEFAULT_PROJECT, STUDIO


def record(root: Path, names: list[str]):
    project = root / "shorts/ch03"
    script = json.loads((project / "record.json").read_text())
    output = project / "voice"
    output.mkdir(parents=True, exist_ok=True)
    jobs = {}
    for key in names or script:
        role, seed, line, direction = script[key]
        paths = [output / f"{key}_{n:03d}.wav" for n in (1, 2)]
        if all(p.exists() for p in paths):
            continue
        if any(p.exists() for p in paths):
            raise FileExistsError(f"録音済みのテイクを保護しました {key}")
        jobs[key] = (role, seed, line, direction, paths)
    if not jobs:
        return

    runtime = STUDIO.parent / ".local"
    os.environ.update(
        HF_HOME=str(runtime / "hf"),
        HF_HUB_OFFLINE="1",
        HF_HUB_DISABLE_TELEMETRY="1",
        MPLCONFIGDIR=str(runtime / "mpl"),
        PYTORCH_ENABLE_MPS_FALLBACK="1",
    )
    sys.path.insert(0, str(runtime / "Irodori-TTS"))
    import torch
    from irodori_tts.inference_runtime import (
        InferenceRuntime,
        RuntimeKey,
        SamplingRequest,
        default_runtime_device,
        save_wav,
    )

    torch.set_num_threads(4)
    folder = runtime / "hf/hub/models--Aratako--Irodori-TTS-v5-Small/snapshots"
    model = next(folder.glob("*/model.safetensors"), None)
    if model is None:
        raise FileNotFoundError(folder)
    engine = InferenceRuntime.from_key(
        RuntimeKey(
            checkpoint=str(model),
            model_device=default_runtime_device(),
            codec_device="cpu",
        )
    )
    for key, (role, seed, line, direction, paths) in jobs.items():
        ref = root / role / "voices" / f"{role}_002.wav"
        request = SamplingRequest(
            text=line,
            seed=seed,
            style_caption=direction,
            num_candidates=2,
            num_steps=24,
            ref_wav=str(ref),
        )
        result = engine.synthesize(request)
        for dest, data in zip(paths, result.audios, strict=True):
            save_wav(dest, data, result.sample_rate)
        print(key, flush=True)


if __name__ == "__main__":
    record(DEFAULT_PROJECT, sys.argv[1:])
