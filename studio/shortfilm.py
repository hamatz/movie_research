"""Shared 720p delivery for shorts, including partial renders and optional subtitles."""

import os
import subprocess as sp
from contextlib import contextmanager
from pathlib import Path
from tempfile import TemporaryDirectory

from .captions import deselect_subtitles
from .render import new_file
from .verify import probe


def check_range(output: Path, first: int, end: int, total: int):
    if not 0 <= first < end <= total:
        raise ValueError("フレーム範囲を確認してください")
    if output.suffix.lower() != ".mp4":
        raise ValueError("出力先に .mp4 を指定してください")


@contextmanager
def encode(output, work, project, score, first, end, total, fps, *, captions=True):
    check_range(output, first, end, total)
    with new_file(output) as temp, TemporaryDirectory(dir=work) as d:
        session = Path(d)
        score(project, session)
        cmd = [
            "ffmpeg",
            "-nostdin",
            "-loglevel",
            "error",
            "-xerror",
            "-n",
            "-f",
            "rawvideo",
            "-pixel_format",
            "bgr0",
            "-video_size",
            "1280x720",
            "-framerate",
            str(fps),
            "-i",
            "pipe:0",
            "-ss",
            str(first / fps),
            "-t",
            str((end - first) / fps),
            "-i",
            session / "mix.wav",
        ]
        full = first == 0 and end == total
        subtitled = full and captions
        if subtitled:
            cmd += ["-i", session / "captions.srt"]
        cmd += ["-map", "0:v", "-map", "1:a"]
        if subtitled:
            cmd += [
                "-map",
                "2:s",
                "-c:s",
                "mov_text",
                "-disposition:s:0",
                "0",
                "-metadata:s:s:0",
                "language=jpn",
            ]
        filters = "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p"
        if full:
            filters += f",fade=in:s=0:n=5,fade=out:s={total - 8}:n=7"
        cmd += [
            "-vf",
            filters,
            "-colorspace",
            "bt709",
            "-color_trc",
            "bt709",
            "-color_primaries",
            "bt709",
            "-c:v",
            "libx264",
            "-threads",
            "4",
            "-preset",
            "fast",
            "-g",
            "48",
            "-crf",
            "13",
            "-c:a",
            "aac",
            "-b:a",
            "192k",
            "-metadata:s:a:0",
            "language=jpn",
            "-movflags",
            "+faststart",
            temp,
        ]
        env = {k: v for k, v in os.environ.items() if not k.startswith("STUDIO_")}
        with sp.Popen(cmd, stdin=sp.PIPE) as encoder:
            try:
                yield session, env, encoder.stdin
            finally:
                encoder.stdin.close()
            if encoder.wait():
                raise RuntimeError("エンコードに失敗しました")
        if subtitled:
            deselect_subtitles(temp)
        tracks = probe(temp, "-show_streams")["streams"]
        required = ["video", "audio"] + (["subtitle"] if subtitled else [])
        if [s["codec_type"] for s in tracks] != required:
            raise RuntimeError("音声または字幕を確認してください")
        video, sound = tracks[:2]
        if (
            int(video["nb_frames"]) != end - first
            or video["r_frame_rate"] != f"{fps}/1"
            or abs(float(sound["duration"]) - (end - first) / fps) > 0.002
            or (subtitled and tracks[-1]["disposition"]["default"])
        ):
            raise RuntimeError("映像と音声の長さ、字幕の初期状態を確認してください")
