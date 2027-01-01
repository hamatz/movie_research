"""Render the short, booking the same sign and reply as the memory in ch37."""

import argparse
import os
import subprocess as sp
from pathlib import Path
from tempfile import TemporaryDirectory

from studio.build import build
from studio.captions import deselect_subtitles
from studio.project import DEFAULT_PROJECT
from studio.render import new_file
from studio.verify import probe

from . import FPS, FRAMES, REPLY_START, SIGN_END
from .sound import score


def segments(first=0, end=FRAMES):
    if not 0 <= first < end <= FRAMES:
        raise ValueError("フレーム範囲を確認してください")
    for a, b, renderer, source in (
        (0, SIGN_END, "stage", 3179),
        (SIGN_END, REPLY_START, "rain", SIGN_END),
        (REPLY_START, FRAMES, "stage", 3235),
    ):
        if a < end and first < b:
            yield renderer, source + max(first, a) - a, source + min(end, b) - a


def render(output: Path, root=DEFAULT_PROJECT, first=0, end=FRAMES, *, take="steady"):
    if take not in ("original", "steady"):
        raise ValueError("不明な演技指定です")
    root = root.resolve()
    project = root / "shorts/ch03"
    work = root / ".build/ch03"
    spans = list(segments(first, end))
    if output.suffix.lower() != ".mp4":
        raise ValueError("出力先に .mp4 を指定してください")
    binaries = build(work, {"rain"}, episode="ch03")
    binaries.update(build(work, {"stage"}))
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
            str(FPS),
            "-i",
            "pipe:0",
            "-ss",
            str(first / FPS),
            "-t",
            str((end - first) / FPS),
            "-i",
            session / "mix.wav",
        ]
        full = first == 0 and end == FRAMES
        if full:
            cmd += ["-i", session / "captions.srt"]
        cmd += ["-map", "0:v", "-map", "1:a"]
        if full:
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
            filters += ",fade=in:s=0:n=5,fade=out:s=712:n=7"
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
                for name, a, b in spans:
                    base, track = (
                        (root, root / "scores/speech.tsv")
                        if name == "stage"
                        else (project, session / "speech.tsv")
                    )
                    command = [binaries[name], str(a), str(b), track]
                    settings = env.copy()
                    if name == "rain" and take == "steady":
                        command.append(take)
                        settings["STUDIO_TEETH"] = str(
                            project / "acting" / take / "teeth.tsv"
                        )
                    sp.run(
                        command,
                        cwd=base,
                        env=settings,
                        stdout=encoder.stdin,
                        check=True,
                    )
            finally:
                encoder.stdin.close()
            if encoder.wait():
                raise RuntimeError("エンコードに失敗しました")
        if full:
            deselect_subtitles(temp)
        tracks = probe(temp, "-show_streams")["streams"]
        required = ["video", "audio"] + (["subtitle"] if full else [])
        if [s["codec_type"] for s in tracks] != required:
            raise RuntimeError("音声または字幕を確認してください")
        video, sound = tracks[:2]
        if (
            int(video["nb_frames"]) != end - first
            or video["r_frame_rate"] != f"{FPS}/1"
            or abs(float(sound["duration"]) - (end - first) / FPS) > 0.002
            or (full and tracks[-1]["disposition"]["default"])
        ):
            raise RuntimeError("映像と音声の長さ、字幕の初期状態を確認してください")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=Path)
    parser.add_argument("--first", type=int, default=0)
    parser.add_argument("--end", type=int, default=FRAMES)
    parser.add_argument("--take", choices=("original", "steady"), default="steady")
    args = parser.parse_args()
    render(args.output, first=args.first, end=args.end, take=args.take)
