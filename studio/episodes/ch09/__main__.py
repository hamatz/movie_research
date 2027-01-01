"""Render the dawn sequence, a frame range or the acting study without dialogue."""

import argparse
import subprocess as sp
from pathlib import Path

from studio.build import build
from studio.project import DEFAULT_PROJECT
from studio.shortfilm import check_range, encode

from . import FPS, FRAMES, STUDY
from .sound import score, study


def render(output: Path, root=DEFAULT_PROJECT, first=0, end=FRAMES, *, silent=False):
    check_range(output, first, end, FRAMES)
    spans = [(first, end)]
    if silent:
        if (first, end) != (0, FRAMES):
            raise ValueError("台詞のない試写版は全編を指定してください")
        spans = STUDY
        end = sum(b - a for a, b in spans)
    root = root.resolve()
    project = root / "shorts/ch09"
    work = root / ".build/ch09"
    binary = build(work, {"coast"}, episode="ch09")["coast"]
    with encode(
        output,
        work,
        project,
        study if silent else score,
        first,
        end,
        end if silent else FRAMES,
        FPS,
        captions=not silent,
    ) as (session, env, pipe):
        for a, b in spans:
            sp.run(
                [binary, str(a), str(b), session / "speech.tsv"],
                cwd=project,
                env=env,
                stdout=pipe,
                check=True,
            )


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=Path)
    parser.add_argument("--first", type=int, default=0)
    parser.add_argument("--end", type=int, default=FRAMES)
    parser.add_argument("--silent", action="store_true", help="波音と芝居だけの試写版")
    args = parser.parse_args()
    render(args.output, first=args.first, end=args.end, silent=args.silent)
