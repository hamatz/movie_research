"""One-time import of private drawings and performances. No legacy code is executed."""

import csv
import json
import shutil
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from .calibration import EYES, LENSES, REN_EYES, SOCKETS

# Paths here describe the previous workspace ONLY. The renderer uses the destination names.
ART = {
    "aoi": (
        "aoi/echo",
        "gaze/rise",
        "gaze/remember",
        "gaze/search",
        "gaze/blink",
        "gaze/between",
        "gaze/nod",
        "gaze/down",
        "gaze/arc",
        "gaze/smile",
    ),
    "ren": (
        "ren/name",
        "ren/plead",
        "ren/grip",
        "gaze/ren",
        "gaze/breath",
        "hands/model",
        "voice/profile",
        "voice/plea",
        "tide/ren",
    ),
    "sets": (
        "dialogue/east",
        "test32/shore",
        "tide/bay",
        "tide/beads",
        "tide/shore",
        "opening/shoulder",
        "opening/sand",
        "palms/first",
        "palms/touch",
        "voice/horizon",
        "voice/evening",
        "hands/shore",
        "hands/profile",
    ),
    "boards": (
        "arrival",
        "return",
        "blue",
        "recall",
        "continuity",
        "../memory",
        "../shore",
    ),
}
TABLES = {
    "timeline": "../chapter37/timeline.txt",
    "blocking": "dialogue/acting.tsv",
    "speech": "review/used.tsv",
    "teeth": "arch/used.tsv",
    "reach": "hands/used.tsv",
    "arm": "opening/used.tsv",
    "breath": "breath/used.tsv",
    "phrases": "breath/phrases.tsv",
    "whisper": "palms/used.tsv",
    "declaration": "voice/used.tsv",
}


def materialize(source: Path, root: Path):
    actors = source / "actors"
    for name in (
        "aoi",
        "ren",
        "sets",
        "boards",
        "scores",
        "aoi/actions",
        "ren/actions",
        "camera",
    ):
        (root / name).mkdir()
    for family, drawings in ART.items():
        for stem in drawings:
            origin = (
                source / "chapter37"
                if family == "boards" or stem.startswith("gaze/")
                else actors
            )
            filename = stem.replace("../", "").replace("/", "_") + ".png"
            shutil.copyfile(origin / (stem + ".png"), root / family / filename)
    for stem in ("aoi/echo", "ren/name", "ren/plead"):
        family = stem.split("/")[0]
        shutil.copyfile(
            actors / (stem + ".tsv"), root / family / (stem.replace("/", "_") + ".tsv")
        )
    for name, original in TABLES.items():
        shutil.copyfile(actors / original, root / "scores" / (name + ".tsv"))
    with (root / "aoi/sockets.tsv").open("w") as f:
        for i, (left, right) in enumerate(SOCKETS):
            print(i, *left, *right, sep="\t", file=f)

    with (actors / "glance/shots-v17.tsv").open() as f:
        cuts = list(csv.reader(f, delimiter="\t"))[1:]
    keys = [
        s.split()
        for s in (actors / "glance/used.tsv").read_text().splitlines()
        if s and not s.startswith("#")
    ]
    shots = []
    for row in cuts:
        j, first, end = map(int, (row[0], row[2], row[3]))
        shot = {"id": j, "start": first, "end": end, "label": row[7]}
        if j in EYES:
            name = EYES[j]
            shot["gaze"] = f"aoi/actions/{name}.tsv"
            with (root / shot["gaze"]).open("w") as f:
                print("# frame dx dy closed brow light cue", file=f)
                for n, *data in keys:
                    if first <= int(n) < end:
                        print(int(n) - first, *data, sep="\t", file=f)
        if j in REN_EYES:
            name, text = REN_EYES[j]
            shot["gaze"] = f"ren/actions/{name}.tsv"
            (root / shot["gaze"]).write_text(
                "# begin peak release upper lower brow dx dy\n" + text + "\n"
            )
        if j in LENSES:
            name, text = LENSES[j]
            shot["camera"] = f"camera/{name}.tsv"
            (root / shot["camera"]).write_text(
                "# frame zoom pivotX pivotY\n" + text + "\n"
            )
        shots.append(shot)
    (root / "shots.json").write_text(
        json.dumps(shots, ensure_ascii=False, indent=2) + "\n"
    )
    # The approved Japanese mix and timed text are inputs, not a video fallback.
    subprocess.run(
        [
            "ffmpeg",
            "-nostdin",
            "-v",
            "error",
            "-n",
            "-i",
            actors / "glance/umikyu-37-v17.mp4",
            "-map",
            "0:a:0",
            "-map",
            "0:s:0",
            "-map_metadata",
            "-1",
            "-c",
            "copy",
            "-metadata:s:a:0",
            "language=jpn",
            "-metadata:s:s:0",
            "language=jpn",
            root / "sound-text.mp4",
        ],
        check=True,
    )


def prepare(source: Path, target: Path):
    if target.exists():
        raise FileExistsError(
            f"既存の素材を保護しました。新しい出力先を指定してください。 {target}"
        )
    target.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=target.parent) as d:
        staging = Path(d) / "assets"
        staging.mkdir()
        materialize(source, staging)
        staging.rename(target)
