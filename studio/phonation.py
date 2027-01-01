"""Direct vowel shapes on top of one actor's dry mono track at a time."""

import math
from dataclasses import dataclass

# Width, opening, protrusion, visible upper teeth, tongue.
SHAPES = {
    "a": (1.05, 0.88, 0.03, 0.17, 0.73),
    "i": (1.07, 0.31, 0.02, 0.16, 0.26),
    "u": (0.56, 0.32, 0.88, 0.032, 0.17),
    "e": (1.02, 0.61, 0.09, 0.19, 0.59),
    "o": (0.70, 0.74, 0.82, 0.044, 0.38),
    "s": (0.84, 0.115, 0.16, 0.075, 0.10),
    "m": (0.85, 0, 0.08, 0, 0),
    "-": (0.91, 0, 0, 0, 0),
}


@dataclass(frozen=True)
class Guide:
    role: int
    start: int
    end: int
    keys: dict[int, str]

    def __post_init__(self):
        if (
            self.role not in (0, 1)
            or self.start >= self.end
            or not self.keys
            or min(self.keys) < self.start
            or max(self.keys) >= self.end
            or not set(self.keys.values()) <= SHAPES.keys()
        ):
            raise ValueError(f"Invalid articulation guide: {self}")

    def at(self, n):
        return self.keys.get(max((f for f in self.keys if f <= n), default=-1), "-")


def performance(levels, guides):
    """Discrete contacts, eased vowel transitions and a delayed jaw."""
    old, jaw = 0.0, 0.0
    for n, channels in enumerate(levels):
        cue = next((g for g in guides if g.start <= n < g.end), None)
        if not cue:
            old, jaw = 0.0, 0.0
            yield n, -1, 0.91, 0.0, 0.0, 0.0, 0.0, 0.0, "-"
            continue
        key = cue.at(n)
        if n == cue.start:
            old, jaw = 0.0, 0.0

        def pose(frame, cue=cue):
            code = cue.at(frame) if cue.start <= frame < cue.end else "-"
            return SHAPES[code]

        width, gap, purse, teeth, tongue = (
            l * 0.18 + mid * 0.68 + r * 0.14
            for l, mid, r in zip(pose(n - 1), pose(n), pose(n + 1))
        )
        level = min(1.0, math.sqrt(max(0.0, channels[cue.role]) / 0.18))
        target = gap * (0.34 + 0.67 * level) if key not in ("m", "-") else 0
        if key == "m":
            target = 0.0
        else:
            target = 0.78 * target + 0.22 * old
        if target < 0.018:
            target = 0.0
        jaw = 0.56 * jaw + 0.44 * (0.42 * target + 0.09 * old)
        old = target
        yield (
            n,
            cue.role,
            width,
            target,
            jaw,
            purse,
            min(teeth, target * 0.51),
            tongue,
            key,
        )
