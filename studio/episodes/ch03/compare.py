"""Compare the two dialogue performances in sync, with identical framing."""

import argparse
import subprocess
import unicodedata
from pathlib import Path

from studio.render import new_file
from studio.verify import probe

from . import FPS

FIRST, END = 377, 654


def panel(index, label, tint, font):
    # Hold each crop still. Both sides use the same screen-space coordinates,
    # even where the original changes to another drawing of the same actor.
    center = "if(between(n,47,101)+between(n,133,163)+gte(n,254),216,if(between(n,164,192),150,0))"
    return (
        f"[{index}:v]trim=end_frame={END - FIRST},setpts=PTS-STARTPTS,"
        f"crop=896:720:'{center}':0,pad=896:796:0:76:0x101827,"
        f"drawbox=x=0:y=73:w=iw:h=3:color={tint}:t=fill,"
        f"drawtext={font}:text='{label}':fontsize=31:fontcolor=white:"
        f"x=(w-tw)/2:y=(74-th)/2[side{index}]"
    )


def compare(original, revised, output):
    length = (END - FIRST) / FPS
    macfont = Path("/System/Library/Fonts/ヒラギノ角ゴシック W5.ttc")
    font = (
        f"fontfile='{unicodedata.normalize('NFD', str(macfont))}'"
        if macfont.is_file()
        else "font='sans-serif'"
    )
    graph = ";".join(
        [
            panel(0, "第1版", "0x829bb9", font),
            panel(1, "第2版", "0xffc783", font),
            "[side0][side1]hstack,drawbox=x=894:y=0:w=4:h=ih:color=0x101827:t=fill[image]",
            f"[1:a]atrim=duration={length},asetpts=PTS-STARTPTS,afade=in:d=0.06,afade=out:st={length - 0.075}:d=0.075[a]",
        ]
    )
    inputs = []
    for file in (original, revised):
        inputs.extend(["-ss", str(FIRST / FPS), "-t", str(length + 0.15), "-i", file])
    with new_file(output) as temp:
        subprocess.run(
            [
                "ffmpeg",
                "-nostdin",
                "-v",
                "error",
                "-xerror",
                "-n",
                *inputs,
                "-filter_complex",
                graph,
                "-map",
                "[image]",
                "-map",
                "[a]",
                "-c:v",
                "libx264",
                "-preset",
                "fast",
                "-threads",
                "4",
                "-crf",
                "13",
                "-pix_fmt",
                "yuv420p",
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
        tracks = probe(temp, "-show_entries", "stream=codec_type,nb_frames,duration")[
            "streams"
        ]
        if (
            [t["codec_type"] for t in tracks] != ["video", "audio"]
            or int(tracks[0]["nb_frames"]) != END - FIRST
            or abs(float(tracks[1]["duration"]) - length) > 0.002
        ):
            raise RuntimeError("左右の尺と音声を確認してください")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    for field in ("original", "revised", "output"):
        parser.add_argument(field, type=Path)
    args = parser.parse_args()
    compare(args.original, args.revised, args.output)
