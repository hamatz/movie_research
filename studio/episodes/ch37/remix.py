"""Rebuild a dialogue mix from the original private chapter 37 session, in memory."""

import argparse
import json
import subprocess
import sys
import wave
from pathlib import Path

from studio.captions import deselect_subtitles
from studio.project import DEFAULT_PROJECT, LOCAL
from studio.render import new_file
from studio.voice import Voice

from .edit import FPS, FRAMES


def assemble(voice: Voice):
    # Only this optional mastering command needs the legacy session and its
    # NumPy/SciPy environment. Normal studio renders use the published mix.
    import numpy as np

    session = LOCAL / "chapter37"
    saved_path = sys.path.copy()
    try:
        sys.path.insert(0, str(session))
        import edit
    finally:
        sys.path[:] = saved_path

    s, ix = edit.s, edit.ix
    original = s.speak

    def line(on, role, name, num, a, b, gain=0.0, space="shore", pitch=None, speed=1.0):
        if role == "ren":
            num, a, pitch = voice.apply(
                name, num, a, b, 0.82 if pitch is None else pitch
            )
        original(on, role, name, num, a, b, gain, space, pitch, speed)

    def mix(duration, score):
        s.SECONDS, s.T = duration, ix(duration)
        s.voices = np.zeros((s.T, 2), dtype="f")
        s.dry = np.zeros_like(s.voices)
        s.mouthed = np.zeros_like(s.voices)
        score()
        return s.dry + s.voices

    def pcm(x):
        return np.clip(np.rint(x * 32767), -32767, 32767).astype("<i2")

    # The earlier dialogue insert was printed to 16-bit PCM before cutting.
    # Preserve that rounding and the original rain reverb on both sides.
    s.speak = line
    try:
        insert = pcm(mix(60, s.dialogue)).astype("f") / 32768
        dialogue = mix(edit.DURATION, edit.speak_all)
    finally:
        s.speak = original
    fade = dialogue[ix(167.3) : ix(169.6)]
    fade *= edit.db(np.linspace(0, -39, len(fade)))[:, None]
    split = ix(edit.BACK)
    dialogue[ix(edit.NEW) : ix(edit.NEW) + split] += insert[:split]
    dialogue[ix(edit.TAILSHIFT) + split : ix(edit.TAILSHIFT + 57)] += insert[
        split : ix(57)
    ]
    x = dialogue + edit.ocean()
    peak = 0.64 + 0.28 * np.tanh((abs(x) - 0.64) / 0.28)
    combined = pcm(np.where(abs(x) > 0.64, np.sign(x) * peak, x))
    with wave.open(str(session / "gaze/work/waves.wav")) as f:
        if (f.getframerate(), f.getnchannels(), f.getsampwidth()) != (48000, 2, 2):
            raise ValueError("波音のフォーマットを確認してください")
        waves = np.frombuffer(f.readframes(f.getnframes()), "<i2").reshape(-1, 2)
    film = np.concatenate([combined[: ix(35)], waves, combined[ix(35.75) :]])
    if film.shape != (FRAMES * 48000 // FPS, 2):
        raise ValueError("本編と音声の尺が違います")
    return film


def master(project: Path, profile: Path, output: Path):
    if output.suffix.lower() not in {".wav", ".mp4"}:
        raise ValueError("音声の出力先は .wav か .mp4 を指定してください")
    with new_file(output) as tmp:
        film = assemble(Voice(**json.loads(profile.read_text(encoding="utf-8"))))
        if output.suffix.lower() == ".wav":
            with wave.open(str(tmp), "wb") as wav:
                wav.setparams((2, 2, 48000, len(film), "NONE", ""))
                wav.writeframes(film.tobytes())
            return
        subprocess.run(
            [
                "ffmpeg",
                "-v",
                "error",
                "-xerror",
                "-n",
                "-f",
                "s16le",
                "-ar",
                "48000",
                "-ac",
                "2",
                "-i",
                "pipe:0",
                "-i",
                project / "sound-text.mp4",
                "-map",
                "0:a:0",
                "-map",
                "1:s:0",
                "-c:a",
                "aac",
                "-b:a",
                "192k",
                "-metadata:s:a:0",
                "language=jpn",
                "-c:s",
                "copy",
                "-disposition:s:0",
                "0",
                tmp,
            ],
            input=film.tobytes(),
            check=True,
        )
        deselect_subtitles(tmp)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(
        description="第37話の録音から蓮の声を調整して字幕付き音声を保存する"
    )
    cli.add_argument("profile", type=Path)
    cli.add_argument("output", type=Path)
    cli.add_argument("--project", type=Path, default=DEFAULT_PROJECT)
    args = cli.parse_args()
    master(args.project, args.profile, args.output)
