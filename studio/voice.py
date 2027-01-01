"""Actor tuning for the original recorded takes. No pitch shifting of the final mix."""

from dataclasses import dataclass
from math import isfinite


@dataclass(frozen=True)
class Voice:
    semitones: float
    takes: dict[str, float]
    cues: dict[str, dict]

    def apply(self, name, take, start, end, pitch):
        """Preserve cue time and playback speed. An alternate take can have a new in-point."""
        cue = self.cues.get(f"{name}@{start:g}", {})
        shift = cue.get("semitones", self.takes.get(name, self.semitones))
        take = cue.get("take", take)
        start = cue.get("start", start)
        if (
            set(cue) - {"semitones", "take", "start"}
            or type(take) is not int
            or take < 1
            or not 0 <= start < end
            or not isfinite(shift)
        ):
            raise ValueError(f"音声テイクの指定を確認してください {name}")
        return take, start, pitch * 2 ** (shift / 12)
