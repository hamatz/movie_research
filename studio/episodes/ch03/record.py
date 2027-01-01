"""Record the episode's new lines using the shared local cast."""

import sys
from pathlib import Path

from studio.project import DEFAULT_PROJECT
from studio.record import session


def record(root: Path, names: list[str]):
    session(root, root / "shorts/ch03", names)


if __name__ == "__main__":
    record(DEFAULT_PROJECT, sys.argv[1:])
