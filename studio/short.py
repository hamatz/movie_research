"""Cut a short at 24 fps. Keep the voice in sync while adjoining room tones overlap."""

import argparse
import json
import subprocess
import wave
from pathlib import Path

from .episodes.ch37.edit import FPS
from .render import new_file
from .verify import probe

RATE = 48000
SAMPLES = RATE // FPS


def ranges(plan, frames):
    """Cut out-points are exclusive. Each handle is half an equal-power sound dissolve."""
    cuts = plan["cuts"]
    black = plan.get("black", 0)
    if (
        type(black) is not int
        or black < 0
        or not cuts
        or any(not isinstance(row, list) or len(row) != 3 for row in cuts)
    ):
        raise ValueError("終端とカットを確認してください")
    handles = [row[2] for row in cuts] + [black * SAMPLES]
    if handles[0]:
        raise ValueError("冒頭の音声の重なりは0です")
    for i, (start, stop, left) in enumerate(cuts):
        right = handles[i + 1]
        if (
            not all(type(n) is int for n in (start, stop, left, right))
            or not 0 <= start < stop <= frames
            or min(left, right) < 0
            or start * SAMPLES < left
            or stop * SAMPLES + right > frames * SAMPLES
            or (stop - start) * SAMPLES < left + right
        ):
            raise ValueError(f"カット {i + 1} の範囲か音声の余白が足りません")
        yield start, stop, left, right


def soundtrack(pcm, sections):
    import numpy as np

    parts = []
    with wave.open(str(pcm)) as w:
        if (w.getframerate(), w.getnchannels(), w.getsampwidth()) != (RATE, 2, 2):
            raise ValueError("音声には48kHzのステレオ16ビットPCMを使います")
        for start, stop, left, right in sections:
            w.setpos(start * SAMPLES - left)
            n = (stop - start) * SAMPLES + left + right
            samples = np.frombuffer(w.readframes(n), "<i2").reshape(-1, 2).astype(float)
            if len(samples) != n:
                raise ValueError("音声がカットの終端より短くなっています")
            if left:
                theta = np.linspace(0, np.pi / 2, left * 2)[:, None]
                parts[-1][-2 * left :] *= np.cos(theta)
                parts[-1][-2 * left :] += samples[: 2 * left] * np.sin(theta)
            parts.append(samples[2 * left :])
    data = np.concatenate(parts)
    for edge, length in ((data, 5800), (data[::-1], 16100)):
        n = min(length, len(data) // 2)
        edge[:n] *= np.sin(np.linspace(0, np.pi / 2, n))[:, None] ** 2
    data = np.rint(data)
    if data.min() < -32768 or data.max() >= 32768:
        raise ValueError("音声がクリップします。つなぎの位置を確認してください")
    return data.astype("<i2").tobytes()


def render(movie, pcm, plan, output):
    info = probe(
        movie,
        "-select_streams",
        "v:0",
        "-show_entries",
        "stream=nb_frames,r_frame_rate",
    )["streams"][0]
    if info["r_frame_rate"] != f"{FPS}/1":
        raise ValueError("映像のフレームレートを確認してください")
    cuts = list(ranges(plan, int(info["nb_frames"])))
    inputs = []
    filters = []
    total = 0
    for i, (start, stop, _, _) in enumerate(cuts):
        n = stop - start
        inputs.extend(
            ["-ss", f"{start / FPS:.9f}", "-t", f"{(n + 2) / FPS:.9f}", "-i", movie]
        )
        filters.append(f"[{i}:v]trim=end_frame={n},setpts=PTS-STARTPTS[v{i}]")
        total += n
    fade = min(10, max(1, total // 2))
    labels = "".join(f"[v{i}]" for i in range(len(cuts)))
    filters.append(
        labels + f"concat=n={len(cuts)}:v=1:a=0,fade=in:s=0:n={min(5, fade)},"
        f"fade=out:s={total - fade}:n={fade},tpad=stop={plan.get('black', 0)}:stop_mode=add:color=black,setsar=1[pic]"
    )
    with new_file(output) as tmp:
        subprocess.run(
            [
                "ffmpeg",
                "-nostdin",
                "-v",
                "error",
                "-xerror",
                "-n",
                *inputs,
                "-f",
                "s16le",
                "-ar",
                str(RATE),
                "-ac",
                "2",
                "-i",
                "pipe:0",
                "-filter_complex",
                ";".join(filters),
                "-map",
                "[pic]",
                "-map",
                f"{len(cuts)}:a:0",
                "-c:v",
                "libx264",
                "-threads",
                "4",
                "-preset",
                "veryfast",
                "-crf",
                "13",
                "-g",
                "48",
                "-colorspace",
                "bt709",
                "-color_trc",
                "bt709",
                "-color_primaries",
                "bt709",
                "-pix_fmt",
                "yuv420p",
                "-movflags",
                "+faststart",
                "-c:a",
                "aac",
                "-b:a",
                "192k",
                "-ar",
                str(RATE),
                "-metadata:s:a:0",
                "language=jpn",
                "-metadata",
                "title=" + plan.get("title", ""),
                tmp,
            ],
            input=soundtrack(pcm, cuts),
            check=True,
        )


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description="本編と非圧縮音声から短い場面をつなぐ")
    for name in ("movie", "pcm", "plan", "output"):
        cli.add_argument(name, type=Path)
    args = cli.parse_args()
    render(
        args.movie,
        args.pcm,
        json.loads(args.plan.read_text(encoding="utf-8")),
        args.output,
    )
