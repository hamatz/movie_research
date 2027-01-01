"""Edit the two cast recordings, synchronise lips and mix the rain in stereo."""

import json
from pathlib import Path

from studio.phonation import Guide, performance
from studio.voice import Voice

from . import FPS, FRAMES


def underpass(sounds, room):
    import numpy as np

    from studio import mix as s

    ix = s.ix
    t = np.arange(len(room.dry)) / s.SR
    bed = np.zeros_like(room.dry)
    wet = s.band(s.cut(s.load(sounds / "sea_rain.wav", 2), 51.71, 58.45), 72, 15000)
    overlap = ix(0.88)
    phase = np.linspace(0, np.pi / 2, overlap)[:, None]
    for k, start in enumerate(range(0, len(t), len(wet) - overlap)):
        block = wet.copy()
        if k % 2:
            block = block[:, ::-1]
        if start:
            block[:overlap] *= np.sin(phase)
        block[-overlap:] *= np.cos(phase)
        count = min(len(wet), len(bed) - start)
        bed[start : start + count] += block[:count]
    levels = [
        (0, -31),
        (1.4, -34),
        (4, -35),
        (9, -35),
        (11, -33),
        (13, -35),
        (15.7, -33),
        (17, -35),
        (21, -35),
        (23.3, -31.5),
        (24.9, -36),
        (26, -37),
        (29.4, -34),
        (30, -35),
    ]
    envelope = np.interp(t, *zip(*levels))
    bed *= s.db(envelope[:, None]) / np.sqrt(np.mean(bed**2))
    bed[: ix(0.09)] *= np.linspace(0, 1, ix(0.09))[:, None]
    cloth = s.load(sounds / "cues.wav", 2)
    for on, a, b, level in [
        (10.19, 4.10, 4.87, -38),
        (11.22, 4.46, 5.81, -32),
        (14.58, 4.13, 4.70, -38),
        (22.65, 4.93, 5.61, -40),
    ]:
        x = s.cut(cloth, a, b).copy()
        x *= np.sin(np.linspace(0, np.pi, len(x)))[:, None] ** 0.65
        bed[ix(on) : ix(on) + len(x)] += x * (s.db(level) / np.sqrt(np.mean(x * x)))
    # Shoe contact: a short scuff and two damped low resonances.
    rng = np.random.default_rng(303)
    for when, level in [
        (10.58, -38),
        (11.38, -35),
        (11.83, -36),
        (12.36, -33),
        (12.67, -38),
    ]:
        u = t[: ix(0.21)]
        tap = (np.sin(760 * u) + 0.73 * np.sin(1120 * u)) * np.exp(-u * 42)
        tap += s.band(rng.normal(size=len(u)), 540, 3600) * np.exp(-u * 26)
        tap *= 1 - np.exp(-u * 1500)
        bed[ix(when) : ix(when) + len(u)] += (
            tap[:, None] * [0.81, 1.0] * s.db(level + 6.0)
        )
    return bed


def score(project: Path, work: Path):
    import numpy as np

    from studio import mix as s

    room = s.Room(FRAMES / FPS)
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
                name, take, a, b, 0.80 if name == "name" else 0.82
            )
        directory = (
            root / role / "voices" if name in ("name", "yes") else project / "voice"
        )
        room.speak(
            on, role, directory / f"{name}_{take:03d}.wav", a, b, gain, pitch, speed
        )
        stop = on + (b - a) / speed
        captions.append(f"{i}\n{s.stamp(on)} --> {s.stamp(stop)}\n{text}\n\n")
        keys = {
            round((on + float(k) / speed) * FPS): key
            for k, key in (p.split("/") for p in phonemes.split())
        }
        guides.append(
            Guide(int(role == "ren"), round(on * FPS), round(stop * FPS), keys)
        )
    rms = np.sqrt(np.mean(room.mouthed.reshape(FRAMES, -1, 2) ** 2, axis=1))
    rows = ["frame actor width gap jaw round teeth tongue key"]
    for n, role, *params, key in performance(rms, guides):
        rows.append(f"{n} {role} " + " ".join(f"{v:.6f}" for v in params) + " " + key)
    (work / "speech.tsv").write_text("\n".join(rows) + "\n")
    (work / "captions.srt").write_text("".join(captions))
    mix = underpass(root / "sound", room) + room.reflections + room.dry
    mix[-s.ix(0.34) :] *= np.cos(np.linspace(0, np.pi / 2, s.ix(0.34)))[:, None] ** 2
    mix *= min(1, s.db(-1.5) / np.max(np.abs(mix)))
    s.write(work / "mix.wav", mix)
