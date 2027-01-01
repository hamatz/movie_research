"""Render the short, booking the same sign and reply as the memory in ch37."""

import argparse
import subprocess as sp
from pathlib import Path

from studio.build import build
from studio.project import DEFAULT_PROJECT
from studio.shortfilm import check_range, encode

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
    check_range(output, first, end, FRAMES)
    binaries = build(work, {"rain"}, episode="ch03")
    binaries.update(build(work, {"stage"}))
    with encode(output, work, project, score, first, end, FRAMES, FPS) as (
        session,
        env,
        pipe,
    ):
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
                settings["STUDIO_TEETH"] = str(project / "acting" / take / "teeth.tsv")
            sp.run(
                command,
                cwd=base,
                env=settings,
                stdout=pipe,
                check=True,
            )


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=Path)
    parser.add_argument("--first", type=int, default=0)
    parser.add_argument("--end", type=int, default=FRAMES)
    parser.add_argument("--take", choices=("original", "steady"), default="steady")
    args = parser.parse_args()
    render(args.output, first=args.first, end=args.end, take=args.take)
