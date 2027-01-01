"""Initial calibration of the chapter 37 cast and lens paths. Private takes can evolve independently."""

# Authoring coordinates on individual head drawings. These belong with the cast.
SOCKETS = [
    [[799, 354.7, 0], [1160.6, 357.2, 0]],
    [[808.8, 355, 0.006], [1161.0, 362, 0.017]],
    [[799.5, 347.0, 0.065], [1159.6, 373.0, 0.069]],
    [[807.7, 339.6, 0.123], [1153.5, 403.4, 0.133]],
    [[808.6, 331.0, 0.17], [1156.9, 408.2, 0.19]],
    [[803.7, 340.0, 0.164], [1160.9, 405.4, 0.172]],
]
# Dialogue portraits with an independent shoulder and head performance.
REN_MOTION = {22, 29, 32}
EYES = {15: "recognition", 19: "search", 23: "repeat"}
# Local additive cues for the two lids, brow and pupil. A third time
# other than -1 returns that cue to rest. Keep overlapping beats separate.
REN_EYES = {
    4: (
        "call",
        """0 5 -1 -6 -1.3 -6 0 2.9
5 9 -1 12 3 10 0 0
12 17 -1 2 1.8 0 -2 0
17 25 -1 -11 -3 -7 0 -1.7
3 5 -1 0 0 0 1.7 0""",
    ),
    24: (
        "relief",
        """0 0 -1 4 1 0 -1 2.1
0 4 -1 -13 -3 -11 0 0
4 11 -1 4 3 0 0 0
15 22 -1 6 3 5 0 0
24 30 39 8 5 4 0 0
1 3 -1 0 0 0 5.7 -4.2
21 23 -1 0 0 0 -3 0
17 20 -1 0 0 0 0 2.2""",
    ),
    35: (
        "plea",
        """0 6 -1 -10 -3.6 -9 0 -3.3
7 15 -1 7 4 3 0 0
14 21 -1 14 5 -5 0 2
22 28 -1 -13 -3.7 4 0 0
31 35 -1 13 5 -5 0 0
36 42 -1 -17 -5 4 0 0
2 4 -1 0 0 0 4.7 0
17 19 -1 0 0 0 -2.6 0
37 39 -1 0 0 0 3.1 0
38 40 -1 0 0 0 0 -1.6""",
    ),
}
# Zoom and pivot in the native 1672-wide field. Local frames, one file per move.
LENSES = {
    3: ("shoulder", "0 1.041 1087 596"),
    4: ("shout", "0 1.079 731 463"),
    8: ("quiet", "0 1.044 963 572"),
    10: ("suspend", "0 1.257 948 394\n97 1.421 948 394"),
    12: ("lift", "0 1.075 877 432"),
    13: ("inhale", "0 1.036 794 405"),
    14: ("memory", "0 1.018 979 358\n16 1.030 979 358"),
    15: ("contact", "0 1.033 979 358"),
    19: ("question", "0 1.157 950 409"),
    23: ("answer", "0 1.077 1050 474\n34 1.069 1050 474"),
    24: ("reply", "0 1.051 695 934"),
    31: ("listen", "0 1.650 1125 680\n45 1.731 1125 680"),
    35: ("hold", "0 1.069 813 579"),
    36: ("apology", "0 1.041 936 508"),
}
