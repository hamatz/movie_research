"""Two 135-frame reactions at original speed, only the rain and sea audible."""

import argparse
import subprocess as sp
from pathlib import Path

from studio.project import DEFAULT_PROJECT
from studio.render import new_file
from studio.verify import probe

from . import FPS


def compare(short, shore, output, root=DEFAULT_PROJECT):
    frames = 135
    gap = 0.25
    duration = frames / FPS
    graph = (
        f"[0:v]trim=end_frame={frames},setpts=PTS-STARTPTS[a];"
        f"[1:v]trim=end_frame={frames},setpts=PTS-STARTPTS[b];"
        f"[a][b]concat=n=2:v=1:a=0,fade=in:s=0:n=4,fade=out:s={frames * 2 - 9}:n=8[pic];"
        "[2:a]asetpts=PTS-STARTPTS,"
        "volume=20dB,afade=in:d=0.17[rain];"
        "[3:a]asetpts=PTS-STARTPTS,volume=17dB[sea];"
        f"[rain][sea]acrossfade=d={gap}:c1=qsin:c2=qsin,afade=out:st={duration * 2 - 0.45}:d=0.45[snd]"
    )
    with new_file(output) as temp:
        sp.run(
            [
                "ffmpeg",
                "-nostdin",
                "-v",
                "error",
                "-xerror",
                "-n",
                "-ss",
                str(577 / FPS),
                "-t",
                "5.75",
                "-i",
                short,
                "-ss",
                str(910 / FPS),
                "-t",
                "5.75",
                "-i",
                shore,
                "-ss",
                "51.8",
                "-t",
                str(duration + gap / 2),
                "-i",
                root / "sound/sea_rain.wav",
                "-ss",
                "2",
                "-t",
                str(duration + gap / 2),
                "-i",
                root / "sound/sea_rain.wav",
                "-filter_complex",
                graph,
                "-map",
                "[pic]",
                "-map",
                "[snd]",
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
                "-colorspace",
                "bt709",
                "-color_trc",
                "bt709",
                "-color_primaries",
                "bt709",
                "-c:a",
                "aac",
                "-b:a",
                "192k",
                "-movflags",
                "+faststart",
                temp,
            ],
            check=True,
        )
        streams = probe(temp, "-show_entries", "stream=codec_type,duration,nb_frames")[
            "streams"
        ]
        if (
            [s["codec_type"] for s in streams] != ["video", "audio"]
            or int(streams[0]["nb_frames"]) != 2 * frames
            or abs(float(streams[1]["duration"]) - 2 * duration) > 0.001
        ):
            raise RuntimeError("比較映像の尺と環境音を確認してください")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    for name in ("short", "shore", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    compare(args.short, args.shore, args.output)
