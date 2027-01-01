"""Named takes are private data. A new take never overwrites its source."""

from pathlib import Path

from .project import Shot
from .render import new_file

SHELVES = ("aoi/actions", "ren/actions", "ren/motions", "camera")


def inventory(root: Path, shots: list[Shot]):
    uses = {}
    for shot in shots:
        for file in (shot.gaze, shot.camera, shot.motion):
            if file:
                uses.setdefault(file, []).append(shot.id)
    for shelf in SHELVES:
        for path in sorted((root / shelf).glob("*.tsv")):
            relative = path.relative_to(root).as_posix()
            yield relative, uses.get(relative, [])


def fork_take(root: Path, shot: Shot, *, gaze=None, camera=None, motion=None) -> Path:
    if sum(map(bool, (gaze, camera, motion))) != 1:
        raise ValueError("演技かカメラのどちらかを選んでください")
    variant = shot.with_take(gaze, camera, motion)
    key = "gaze" if gaze else "motion" if motion else "camera"
    if getattr(shot, key) is None:
        raise ValueError("複製元の演技を --edit で指定してください")
    source = (root / getattr(shot, key)).resolve()
    target = root / getattr(variant, key)
    if not source.is_relative_to(root.resolve()) or not target.resolve().is_relative_to(
        root.resolve()
    ):
        raise ValueError("素材フォルダを確認してください")
    with new_file(target) as temp:
        temp.write_bytes(source.read_bytes())
    return target
