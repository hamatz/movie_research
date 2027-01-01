"""Command line for production, auditions and regression checks."""

import argparse
import subprocess
import sys
from contextlib import ExitStack
from pathlib import Path

from .build import build
from .episodes.ch37.approved import APPROVED
from .episodes.ch37.edit import renderer
from .library import fork_take, inventory
from .project import DEFAULT_PROJECT, LOCAL, load_shots, select, timeline
from .render import draw, encode, new_file, read_reference


def parser():
    cli = argparse.ArgumentParser(description="第37話の制作・試写・照合")
    cli.add_argument(
        "--project", type=Path, default=DEFAULT_PROJECT, help="素材フォルダ"
    )
    cli.add_argument("--edit", help="採用テイクを指定する編集名（edits/ 内）")
    commands = cli.add_subparsers(dest="command", required=True)
    init = commands.add_parser("prepare", help="第17版の素材を新しいフォルダに取り込む")
    init.add_argument("--source", type=Path, default=LOCAL)
    commands.add_parser("list", help="カットと演技・カメラを一覧にする")
    commands.add_parser("library", help="再利用できる動きと採用カットを表示する")
    fork = commands.add_parser("fork", help="今の演技またはカメラを別名で複製する")
    fork.add_argument("--shot", type=int, required=True)
    variant = fork.add_mutually_exclusive_group(required=True)
    variant.add_argument("--gaze", help="新しい目の演技名")
    variant.add_argument("--motion", help="新しい上半身の演技名")
    variant.add_argument("--camera", help="新しいカメラ名")
    commands.add_parser("build", help="描画プログラムをビルドする")
    record = commands.add_parser(
        "record", help="比較用に全コマのハッシュを新規保存する"
    )
    record.add_argument("output", type=Path)
    render = commands.add_parser("render", help="全編または1カットを書き出す")
    render.add_argument("output", type=Path)
    render.add_argument("--gaze", help="同じ人物の視線やまぶたの演技名")
    render.add_argument("--motion", help="上半身の演技名")
    render.add_argument("--camera", help="カメラの動きの名前")
    check = commands.add_parser("check", help="全編または1カットを圧縮前に照合する")
    for cmd in [render, check]:
        cmd.add_argument("--shot", type=int, help="カット番号")
        cmd.add_argument("--reference", type=Path, help="全コマの比較用ハッシュ")
    return cli


def main(args):
    root = args.project.expanduser().resolve()
    if args.command == "prepare":
        from .episodes.ch37.prepare import prepare

        prepare(args.source.expanduser().resolve(), root)
        print(root)
        return
    shots = load_shots(root)
    sound = None
    if args.edit:
        shots, sound = timeline(root, shots, args.edit)
    if args.command == "library":
        for file, uses in inventory(root, shots):
            print(file, "  ", ", ".join(f"#{i:02}" for i in uses) or "未採用")
        return
    if args.command == "fork":
        (shot,) = select(shots, args.shot)
        print(
            fork_take(
                root, shot, gaze=args.gaze, camera=args.camera, motion=args.motion
            )
        )
        return
    if args.command == "list":
        for shot in shots:
            print(
                f"{shot.id:02}  [{shot.start:4},{shot.end:4})  {shot.label}"
                f"  {shot.gaze or '-'}  {shot.camera or '-'}  {shot.motion or '-'}"
            )
        return
    if args.command in ("check", "render"):
        shots = select(
            shots,
            args.shot,
            getattr(args, "gaze", None),
            getattr(args, "camera", None),
            getattr(args, "motion", None),
        )
    reference = getattr(args, "reference", None)
    original = args.command == "check" and not reference
    if original and (root / "reference.sha256").is_file():
        reference = root / "reference.sha256"
    if reference:
        reference = read_reference(reference)
    binaries = build(root / ".build", {renderer(s.id).name for s in shots})
    if args.command == "build":
        print(" ".join(binaries))
        return
    with ExitStack() as stack:
        pipe = record = None
        if args.command == "render":
            pipe = stack.enter_context(
                encode(root, shots, args.output.resolve(), sound)
            )
        if args.command == "record":
            temp = stack.enter_context(new_file(args.output.resolve()))
            record = stack.enter_context(temp.open("x"))
        for s in shots:
            signature = draw(
                root, s, binaries[renderer(s.id).name], pipe, reference, record
            )
            if original and signature != APPROVED[s.id]:
                raise ValueError(f"第17版の基準と異なります。カット {s.id}")
            print(f"{s.id:02}  [{s.start:4},{s.end:4})  {signature[:16]}", flush=True)
    print(
        f"{len(shots)} カット、{shots[-1].end - shots[0].start} コマ"
        + ("、全コマ一致" if original or reference else "")
    )
    if args.command in ("render", "record"):
        print(args.output.resolve())


if __name__ == "__main__":
    try:
        main(parser().parse_args())
    except (
        ValueError,
        OSError,
        RuntimeError,
        TypeError,
        subprocess.CalledProcessError,
    ) as error:
        sys.exit(str(error))
