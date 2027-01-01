"""Shared 48 kHz tools for dialogue edits. No effects on the articulation track."""

import subprocess
import wave

import numpy as np
from scipy import signal

SR = 48000


def ix(t):
    return round(t * SR)


def db(x):
    return 10 ** (x / 20.0)


def cut(x, a, b):
    return x[ix(a) : ix(b)]


def stamp(t):
    msec = round(t * 1000)
    hours, tail = divmod(msec, 3600000)
    minutes, tail = divmod(tail, 60000)
    seconds, ms = divmod(tail, 1000)
    return f"{hours:02d}:{minutes:02d}:{seconds:02d},{ms:03d}"


def write(path, values):
    if not np.isfinite(values).all():
        raise ValueError("Nonfinite samples")
    with wave.open(str(path), "wb") as fp:
        fp.setnchannels(values.shape[1])
        fp.setsampwidth(2)
        fp.setframerate(SR)
        fp.writeframes(
            np.clip(np.rint(values * 32767), -32767, 32767).astype("<i2").tobytes()
        )


def load(path, channels=1, speed=1.0, pitch=1.0):
    filters = []
    if pitch != 1.0:
        filters.extend([f"asetrate={round(SR * pitch)}", f"aresample={SR}"])
    if abs(speed / pitch - 1) > 0.001:
        filters.append(f"atempo={speed / pitch:.7f}")
    args = ["ffmpeg", "-v", "error", "-i", str(path)]
    if filters:
        args.extend(["-af", ",".join(filters)])
    data = subprocess.check_output(
        args + ["-ar", str(SR), "-ac", str(channels), "-f", "f32le", "-"]
    )
    a = np.frombuffer(data, dtype="<f4")
    return a if channels == 1 else a.reshape(-1, channels)


def band(x, lo, hi):
    return signal.sosfilt(
        signal.butter(2, [lo, hi], btype="bandpass", fs=SR, output="sos"), x, axis=0
    ).astype("f")


def level(x):
    frame = SR // 100
    energy = (x[: len(x) // frame * frame].reshape(-1, frame) ** 2).mean(axis=1)
    active = energy[energy > np.quantile(energy, 0.90) * 0.004]
    return np.sqrt(np.mean(active))


class Room:
    """Stereo dry mix, two-channel cue signal and reflections for a covered location."""

    def __init__(self, seconds):
        self.dry = np.zeros((ix(seconds), 2), "f")
        self.mouthed = np.zeros_like(self.dry)
        self.reflections = np.zeros_like(self.dry)

    def speak(self, on, role, path, a, b, gain, pitch, speed):
        if role not in {"ren", "aoi"} or not (
            on >= 0 and 0 <= a < b and pitch > 0 and speed > 0
        ):
            raise ValueError(f"Invalid cue {path}")
        src = load(path, 1, speed, pitch)
        v = cut(src, a / speed, b / speed).copy()
        start = ix(on)
        size = ix(0.017)
        if (
            start + len(v) > len(self.dry)
            or len(v) < 2 * size
            or len(v) + ix(0.02) < ix((b - a) / speed)
        ):
            raise ValueError(f"Check take length {path}")
        v = band(v, 85 if role == "ren" else 120, 9200)
        v *= db(-18.8 + gain) / level(v)
        fade = np.sin(np.linspace(0, np.pi * 0.5, size)) ** 2
        v[:size] *= fade
        v[-size:] *= fade[::-1]
        self.mouthed[start : start + len(v), int(role == "ren")] += v
        self.dry[start : start + len(v)] += v[:, None]
        # Staggered reflections under the bridge. Use the same seed and
        # delay profile as the dry take's original flashback.
        soft = band(v, 250, 5600)
        rng = np.random.default_rng(211 + int(role == "ren"))
        for channel in range(2):
            for p in np.geomspace(0.023, 0.40, 22):
                x = start + ix(p * rng.uniform(0.88, 1.17))
                n = min(len(v), len(self.dry) - x)
                if n > 0:
                    self.reflections[x : x + n, channel] += soft[:n] * (
                        0.108 * rng.choice([-1, 1]) * np.exp(-p * 3.3 / 0.40)
                    )
