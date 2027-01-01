"""Edit the two cast recordings, synchronise lips and mix the rain in stereo."""

from pathlib import Path

from studio.dialogue import dialogue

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

    root = project.parents[1]
    room = dialogue(project, work, FRAMES, FPS, library=("name", "yes"))
    mix = underpass(root / "sound", room) + room.reflections + room.dry
    mix[-s.ix(0.34) :] *= np.cos(np.linspace(0, np.pi / 2, s.ix(0.34)))[:, None] ** 2
    mix *= min(1, s.db(-1.5) / np.max(np.abs(mix)))
    s.write(work / "mix.wav", mix)
