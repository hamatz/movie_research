"""Keep surf, wind and fabric out of the actors' articulation channels."""

from pathlib import Path

from studio.dialogue import dialogue

from . import FPS, FRAMES, STUDY


def shore(path, length):
    import numpy as np

    from studio import mix as s

    # Place the long breaker immediately before the last inhalation.
    start = s.ix(2.28)
    sea = s.load(path, 2)[start : start + length]
    if len(sea) != length:
        raise ValueError("波音の長さを確認してください")
    sea = s.band(sea, 62, 14600)
    t = np.arange(length) / s.SR
    swell = np.interp(
        t,
        [
            0,
            1.7,
            2.6,
            5.8,
            6.7,
            8,
            9.1,
            12.8,
            15.5,
            16.5,
            17.4,
            20.5,
            21.8,
            22.58,
            23.5,
            24.1,
            26.2,
            28.65,
            29.5,
        ],
        [0, 1, -4, -2, 0, 0, -3, -3, -1.8, 1.5, -2.8, -3, 0, 2.5, -3, -4, -3.8, -2, 0],
    )
    sea *= s.db(-33.0 + swell[:, None]) / np.sqrt(np.mean(sea * sea))
    # A low fabric sound, just as the hands close. No impact on the rail.
    air = np.random.default_rng(903).standard_normal(s.ix(0.52))
    u = np.arange(len(air)) / s.SR
    wool = s.band(air, 370, 3400)
    wool *= np.sin(u * np.pi / 0.52) ** 2 * s.db(-30.0)
    i = s.ix(11.86)
    sea[i : i + len(wool)] += wool[:, None] * [0.88, 1.0]
    return sea


def score(project: Path, work: Path):
    import numpy as np

    room = dialogue(project, work, FRAMES, FPS)
    water = shore(project.parents[1] / "sound" / "sea_rain.wav", len(room.dry))
    # Pan the actors subtly toward their respective sides of the railing.
    mix = water + room.mouthed @ np.array([[0.964, 1.0], [1.0, 0.964]], "f")
    finish(mix, work)


def finish(mix, work):
    import numpy as np

    from studio import mix as s

    mix[: s.ix(0.28)] *= np.sin(np.linspace(0, np.pi / 2, s.ix(0.28)))[:, None] ** 2
    mix[-s.ix(0.59) :] *= np.cos(np.linspace(0, np.pi / 2, s.ix(0.59)))[:, None] ** 2
    mix *= min(s.db(1.35), s.db(-1.6) / np.max(np.abs(mix)))
    s.write(work / "mix.wav", mix)


def study(project: Path, work: Path):
    """Keep a continuous shore recording across the tighter picture edit."""
    import numpy as np

    from studio import mix as s

    src = s.load(project.parents[1] / "sound" / "sea_rain.wav", 2)
    duration = sum(end - start for start, end in STUDY) / FPS
    bed = s.band(s.cut(src, 6.83, 6.83 + duration), 68, 14400)
    bed *= s.db(-24.5) / np.sqrt(np.mean(bed**2))
    finish(bed, work)
    # Only the involuntary lip and jaw motions in the actor's reaction
    # survive. Use the original clock even where the cut skips ahead.
    (work / "speech.tsv").write_text(
        "frame actor width gap jaw round teeth tongue key\n"
        + "".join(f"{n} -1 0.91 0 0 0 0 0 -\n" for n in range(FRAMES))
    )
