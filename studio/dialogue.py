"""Score voice, optional Japanese captions and articulation at a common frame rate."""

import json
from pathlib import Path

from studio.phonation import Guide, performance
from studio.voice import Voice


def dialogue(project: Path, work: Path, frames: int, fps: int, *, library=()):
    import numpy as np

    from studio import mix as s

    room = s.Room(frames / fps)
    root = project.parents[1]
    voice = Voice(
        **json.loads((project.parents[1] / "ren/voices/youth.json").read_text())
    )
    captions = []
    guides = []
    for i, line in enumerate(json.loads((project / "dialogue.json").read_text()), 1):
        on, role, name, take, a, b, gain, speed, text, phonemes = line
        pitch = 0.956
        if role == "ren":
            take, a, pitch = voice.apply(
                name, take, a, b, 0.80 if name in library and name == "name" else 0.82
            )
        directory = root / role / "voices" if name in library else project / "voice"
        room.speak(
            on, role, directory / f"{name}_{take:03d}.wav", a, b, gain, pitch, speed
        )
        stop = on + (b - a) / speed
        captions.append(f"{i}\n{s.stamp(on)} --> {s.stamp(stop)}\n{text}\n\n")
        keys = {
            round((on + float(k) / speed) * fps): key
            for k, key in (p.split("/") for p in phonemes.split())
        }
        guides.append(
            Guide(int(role == "ren"), round(on * fps), round(stop * fps), keys)
        )
    rms = np.sqrt(np.mean(room.mouthed.reshape(frames, -1, 2) ** 2, axis=1))
    rows = ["frame actor width gap jaw round teeth tongue key"]
    for n, role, *params, key in performance(rms, guides):
        rows.append(f"{n} {role} " + " ".join(f"{v:.6f}" for v in params) + " " + key)
    (work / "speech.tsv").write_text("\n".join(rows) + "\n")
    (work / "captions.srt").write_text("".join(captions))
    return room
