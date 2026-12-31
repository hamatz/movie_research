"""Resolve the private edit, independent of its location and the calling directory."""

from __future__ import annotations

import json
import re
from dataclasses import dataclass, replace
from pathlib import Path

from .episodes.ch37.calibration import EYES, LENSES, REN_EYES
from .episodes.ch37.edit import FRAMES, SHOTS

STUDIO = Path(__file__).resolve().parent
LOCAL = STUDIO.parent / "experiments/002/local"
DEFAULT_PROJECT = LOCAL / "production"


@dataclass(frozen=True)
class Shot:
    id: int
    start: int
    end: int
    label: str
    gaze: str | None = None
    camera: str | None = None

    def with_take(self, gaze=None, camera=None) -> Shot:
        """Only use moves calibrated for the current performer. Never edit the shot list."""
        options = {}
        for kind, name in (("gaze", gaze), ("camera", camera)):
            if name is None:
                continue
            current = getattr(self, kind)
            if not current:
                raise ValueError(
                    f"カット {self.id} は {kind} の差し替えに対応していません"
                )
            if not re.fullmatch(r"[\w-]+", name):
                raise ValueError(f"拡張子を除いた名前を指定してください {name}")
            options[kind] = str(Path(current).with_name(name + ".tsv"))
        return replace(self, **options)

    def environment(self, root: Path) -> dict[str, str]:
        settings = {"STUDIO_START": str(self.start)}
        for name, file in (
            ("STUDIO_ACTION", self.gaze),
            ("STUDIO_CAMERA", self.camera),
        ):
            if file:
                target = (root / file).resolve()
                if not target.is_relative_to(root.resolve()) or not target.is_file():
                    raise ValueError(
                        f"カット {self.id} のファイルを確認してください {file}"
                    )
                settings[name] = str(target)
        return settings


def validate_motion(shot: Shot, field: str, directory: str | None):
    file = getattr(shot, field)
    if directory is None and file is None:
        return
    if (
        not directory
        or not isinstance(file, str)
        or not re.fullmatch(directory + r"/[\w-]+\.tsv", file)
    ):
        raise ValueError(
            f"カット {shot.id} と {field} の組み合わせを確認してください {file}"
        )


def load_shots(root: Path) -> list[Shot]:
    rows = json.loads((root / "shots.json").read_text(encoding="utf-8"))
    shots = []
    cursor = 0
    for i, row in enumerate(rows, 1):
        shot = Shot(**row)
        if (
            any(type(v) is not int for v in (shot.id, shot.start, shot.end))
            or shot.id != i
            or shot.start != cursor
            or shot.start >= shot.end
        ):
            raise ValueError(f"カット {i} の順番またはフレーム範囲を確認してください")
        actor = "aoi" if i in EYES else "ren" if i in REN_EYES else None
        validate_motion(shot, "gaze", f"{actor}/actions" if actor else None)
        validate_motion(shot, "camera", "camera" if i in LENSES else None)
        cursor = shot.end
        shots.append(shot)
    if len(shots) != SHOTS or cursor != FRAMES:
        raise ValueError(f"第37話は {SHOTS} カット {FRAMES} コマです")
    return shots


def apply_edit(root: Path, shots: list[Shot], name: str) -> list[Shot]:
    """Keep the approved edit intact and share the same art, sound and timing."""
    if not re.fullmatch(r"[\w-]+", name):
        raise ValueError("編集名には拡張子を付けないでください")
    changes = json.loads(
        (root / "edits" / (name + ".json")).read_text(encoding="utf-8")
    )
    if not isinstance(changes, dict):
        raise TypeError("カット番号ごとに演技やカメラを指定してください")
    result = shots.copy()
    for key, moves in changes.items():
        if (
            not re.fullmatch(r"[1-9][0-9]*", key)
            or int(key) > len(shots)
            or not isinstance(moves, dict)
            or not moves
            or set(moves) - {"gaze", "camera"}
            or not all(isinstance(v, str) and v for v in moves.values())
        ):
            raise ValueError(f"編集指定を確認してください {name} カット {key}")
        i = int(key) - 1
        result[i] = shots[i].with_take(**moves)
    return result


def select(shots: list[Shot], number=None, gaze=None, camera=None) -> list[Shot]:
    if number is None:
        if gaze or camera:
            raise ValueError("別テイクには --shot でカットを指定してください")
        return shots
    if not 1 <= number <= len(shots):
        raise ValueError(f"カット番号は 1〜{len(shots)} です")
    return [shots[number - 1].with_take(gaze, camera)]
