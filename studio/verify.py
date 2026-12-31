"""Verify an encoded episode against an approved MP4, independently of the renderer."""

import argparse
import json
import re
import subprocess
from fractions import Fraction
from pathlib import Path
from statistics import mean

from .episodes.ch37.edit import FPS, FRAMES, HEIGHT, WIDTH


def ffmpeg(*args):
    return subprocess.check_output(
        ["ffmpeg", "-v", "error", "-xerror", "-nostdin", *args]
    )


def require(ok, message):
    if not ok:
        raise ValueError(message)


def probe(file: Path, *args):
    return json.loads(
        subprocess.check_output(["ffprobe", "-v", "error", "-of", "json", *args, file])
    )


def inspect(file: Path):
    video, audio, captions = probe(file, "-show_streams")["streams"]
    require(
        (video["width"], video["height"]) == (WIDTH, HEIGHT)
        and int(video["nb_frames"]) == FRAMES
        and video["pix_fmt"] == "yuv420p"
        and video["color_space"] == "bt709"
        and Fraction(video["avg_frame_rate"]) == FPS
        and Fraction(video["duration"]) == Fraction(FRAMES, FPS),
        f"映像形式または尺が違います {file}",
    )
    packets = probe(file, "-select_streams", "v:0", "-show_entries", "packet=pts")[
        "packets"
    ]
    pts = sorted(int(p["pts"]) for p in packets)
    step = Fraction(video["time_base"]) * FPS
    require(
        len(pts) == FRAMES and all(x * step == i for i, x in enumerate(pts)),
        f"映像のタイムスタンプにずれがあります {file}",
    )
    require(
        (int(audio["sample_rate"]), audio["channels"]) == (48000, 2)
        and Fraction(audio["duration"]) == Fraction(FRAMES, FPS)
        and captions["tags"]["language"] == "jpn"
        and captions["disposition"]["default"] == 0,
        f"音声形式または字幕の初期状態が違います {file}",
    )


def compare(master: Path, result: Path):
    for file in [master, result]:
        inspect(file)
    print(f"{WIDTH}×{HEIGHT}  {FPS} fps  {FRAMES} frames  {FRAMES / FPS:.2f} s")
    for codec in ("copy", "pcm_s16le"):

        def audio(file, audio_codec=codec):
            return ffmpeg(
                "-i", file, "-map", "0:a:0", "-c:a", audio_codec, "-f", "hash", "-"
            )

        require(audio(master) == audio(result), f"音声の差分を検出しました {codec}")
    subs = ffmpeg("-i", result, "-map", "0:s:0", "-f", "srt", "-")
    require(
        subs == ffmpeg("-i", master, "-map", "0:s:0", "-f", "srt", "-"),
        "字幕本文またはタイミングが違います",
    )
    print(f"音声・字幕一致  {subs.count(b'-->')} 件  字幕は初期オフ")
    # Compression differences are expected. Report them separately from raw equivalence.
    stats = ffmpeg(
        "-i",
        master,
        "-i",
        result,
        "-filter_complex",
        "[0:v][1:v]ssim=stats_file=-",
        "-an",
        "-sn",
        "-f",
        "null",
        "-",
    )
    scores = [float(x) for x in re.findall(rb"All:([-0-9.]+)", stats)]
    require(len(scores) == FRAMES, "デコード後のコマ数に差があります")
    print(
        f"SSIM  mean {mean(scores):.6f}  min {min(scores):.6f}  frame {scores.index(min(scores))}"
    )


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description="再圧縮した第37話を元のMP4と照合する")
    cli.add_argument("master", type=Path)
    cli.add_argument("result", type=Path)
    args = cli.parse_args()
    compare(args.master, args.result)
