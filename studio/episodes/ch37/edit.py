"""Scene dispatch and format for the approved edit of episode 37."""

from dataclasses import dataclass

FPS = 24
WIDTH, HEIGHT = 1280, 720
SHOTS, FRAMES = 60, 4734
FADES = "fade=t=in:st=0:d=0.44,fade=t=out:st=195.95:d=1.21"


@dataclass(frozen=True)
class Renderer:
    name: str
    score: str


def renderer(shot: int) -> Renderer:
    if shot in (1, 2, 11):
        return Renderer("palms", "whisper")
    if shot in (3, 8, 10):
        return Renderer("arm", "arm")
    if shot in (4, 5, 7, 9):
        return Renderer("tide", "breath")
    if shot in (12, 13, 14, 15, 18, 19, 20, 21, 22, 23, 24, 28, 31, 32, 36):
        return Renderer("faces", "speech")
    if shot in (29, 35):
        return Renderer("voice", "declaration")
    if shot in (33, 34):
        return Renderer("profile", "speech")
    return Renderer("stage", "speech")
