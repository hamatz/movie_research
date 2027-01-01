"""Stream one shot at a time. Only raw pixels produced by a renderer reach the encoder."""

from __future__ import annotations

import hashlib
import os
import re
import subprocess as sp
from contextlib import contextmanager
from pathlib import Path
from tempfile import TemporaryDirectory
from typing import BinaryIO

from .captions import deselect_subtitles
from .episodes.ch37.edit import FADES, FPS, FRAMES, HEIGHT, WIDTH, renderer
from .project import Shot

FRAME_SIZE = WIDTH * HEIGHT * 4


def read_reference(file: Path) -> list[str]:
    lines = file.read_text().splitlines()
    if len(lines) != FRAMES or any(not re.fullmatch("[0-9a-f]{64}", s) for s in lines):
        raise ValueError(f"基準ファイルの形式またはコマ数が違います {file}")
    return lines


def draw(
    root: Path,
    shot: Shot,
    binary: Path,
    output: BinaryIO | None,
    reference: list[str] | None = None,
    record=None,
):
    env = {k: v for k, v in os.environ.items() if not k.startswith("STUDIO_")}
    env.update(shot.environment(root))
    score = root / "scores" / (renderer(shot.id).score + ".tsv")
    args = [binary, str(shot.start), str(shot.end), score]
    digest = hashlib.sha256()
    with sp.Popen(args, cwd=root, env=env, stdout=sp.PIPE) as process:
        try:
            for n in range(shot.start, shot.end):
                frame = process.stdout.read(FRAME_SIZE)
                if len(frame) != FRAME_SIZE:
                    raise RuntimeError(
                        f"カット {shot.id} の {n} コマ目で停止しました "
                        f"({binary.name} exit {process.wait()})"
                    )
                signature = hashlib.sha256(frame).hexdigest()
                if reference is not None and signature != reference[n]:
                    raise ValueError(
                        f"基準と異なります。カット {shot.id}、本編 {n} コマ目、"
                        f"カット内 {n - shot.start} コマ目"
                    )
                digest.update(bytes.fromhex(signature))
                if record is not None:
                    print(signature, file=record)
                if output is not None:
                    output.write(frame)
            if process.stdout.read(1) or process.wait() != 0:
                raise RuntimeError(f"カット {shot.id} の出力に異常があります")
        finally:
            if process.poll() is None:
                process.kill()
    return digest.hexdigest()


def encoder_args(
    root: Path, shots: list[Shot], output: Path, sound: Path | None = None
):
    full = shots[0].start == 0 and shots[-1].end == FRAMES
    start, length = shots[0].start, shots[-1].end - shots[0].start
    cmd = [
        "ffmpeg",
        "-v",
        "error",
        "-xerror",
        "-nostdin",
        "-n",
        "-f",
        "rawvideo",
        "-framerate",
        str(FPS),
        "-pixel_format",
        "bgr0",
        "-video_size",
        f"{WIDTH}x{HEIGHT}",
        "-i",
        "-",
    ]
    if not full:
        cmd += ["-ss", f"{start / FPS:.9f}", "-t", f"{length / FPS:.9f}"]
    cmd += ["-i", sound or root / "sound-text.mp4", "-map", "0:v", "-map", "1:a:0"]
    filters = "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p"
    if full:
        filters = FADES + "," + filters
        cmd += [
            "-map",
            "1:s:0",
            "-c:a",
            "copy",
            "-c:s",
            "copy",
            "-disposition:s:0",
            "0",
        ]
    else:
        cmd += ["-c:a", "aac", "-b:a", "192k"]
    cmd += [
        "-vf",
        filters,
        "-c:v",
        "libx264",
        "-threads",
        "5",
        "-preset",
        "veryfast",
        "-g",
        str(FPS * 2),
        "-colorspace",
        "bt709",
        "-color_trc",
        "bt709",
        "-color_primaries",
        "bt709",
        "-crf",
        "13",
        "-movflags",
        "+faststart",
        output,
    ]
    return cmd


@contextmanager
def new_file(output: Path):
    if output.exists():
        raise FileExistsError(f"保存済みのファイルを保護しました {output}")
    output.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=output.parent) as d:
        temp = Path(d) / output.name
        yield temp
        # Atomic publication, including when two renders race for the same take.
        os.link(temp, output)


@contextmanager
def encode(root: Path, shots: list[Shot], output: Path, sound: Path | None = None):
    if output.suffix.lower() != ".mp4":
        raise ValueError("出力先の拡張子は .mp4 です")
    with new_file(output) as temp:
        with sp.Popen(encoder_args(root, shots, temp, sound), stdin=sp.PIPE) as proc:
            try:
                yield proc.stdin
                proc.stdin.close()
                if proc.wait() != 0:
                    raise RuntimeError("FFmpeg が正常に終了しませんでした")
            finally:
                if proc.poll() is None:
                    proc.kill()
        if shots[0].start == 0 and shots[-1].end == FRAMES:
            deselect_subtitles(temp)
