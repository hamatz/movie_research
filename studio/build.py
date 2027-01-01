"""Each renderer is a standalone translation unit. Never synthesize C++ at build time."""

import hashlib
import os
import shlex
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from tempfile import TemporaryDirectory

from .project import STUDIO


def build(
    destination: Path, names: set[str], *, episode: str = "ch37"
) -> dict[str, Path]:
    destination.mkdir(parents=True, exist_ok=True)
    compiler = os.environ.get("CXX", "clang++")
    flags = [compiler, "-std=c++20", "-O3", "-Wall", "-I", str(STUDIO)]
    libs = shlex.split(
        subprocess.check_output(
            ["pkg-config", "--cflags", "--libs", "cairo"], text=True
        )
    )
    base = hashlib.sha256(subprocess.check_output([compiler, "--version"]))
    base.update(repr(flags + libs).encode())
    for path in sorted(STUDIO.rglob("*.hpp")):
        base.update(str(path.relative_to(STUDIO)).encode())
        base.update(path.read_bytes())

    def compile_one(name: str):
        source = STUDIO / "episodes" / episode / (name + ".cpp")
        binary = destination / name
        stamp = destination / (name + ".build-id")
        key = base.copy()
        key.update(source.read_bytes())
        if (
            os.access(binary, os.X_OK)
            and stamp.exists()
            and stamp.read_text() == key.hexdigest()
        ):
            return name, binary
        with TemporaryDirectory(dir=destination) as work:
            target = Path(work) / name
            subprocess.run([*flags, source, *libs, "-o", target], check=True)
            target.replace(binary)
            stamp.write_text(key.hexdigest())
        return name, binary

    with ThreadPoolExecutor(max_workers=3) as workers:
        return dict(workers.map(compile_one, sorted(names)))
