"""Test the animation and cue logic without unreleased art or audio."""

import unittest

from studio.episodes.ch03 import FRAMES, REPLY_START, SIGN_END
from studio.episodes.ch03.__main__ import segments
from studio.phonation import Guide, performance


class BookingTests(unittest.TestCase):
    def test_replay_boundaries(self):
        parts = list(segments())
        self.assertEqual(sum(b - a for _, a, b in parts), FRAMES)
        self.assertEqual(parts[-1], ("stage", 3235, 3301))
        self.assertEqual(
            list(segments(SIGN_END, REPLY_START)), [("rain", SIGN_END, REPLY_START)]
        )
        self.assertEqual(
            list(segments(REPLY_START - 1, REPLY_START + 1)),
            [("rain", REPLY_START - 1, REPLY_START), ("stage", 3235, 3236)],
        )

    def test_slice_matches_full_booking(self):
        def frame_ids(first, end):
            return [
                (name, n) for name, a, b in segments(first, end) for n in range(a, b)
            ]

        ids = frame_ids(0, FRAMES)
        for first in (
            0,
            1,
            SIGN_END - 1,
            SIGN_END,
            REPLY_START - 1,
            REPLY_START,
            FRAMES - 1,
        ):
            for last in (first + 1, min(first + 15, FRAMES), FRAMES):
                self.assertEqual(frame_ids(first, last), ids[first:last])

    def test_rejects_out_of_range(self):
        for a, b in [(-1, 4), (9, 9), (0, FRAMES + 1), (77, 44)]:
            with self.assertRaises(ValueError):
                list(segments(a, b))


class MouthTests(unittest.TestCase):
    def test_jaw_follows_vowel_and_lips_close_on_m(self):
        guide = Guide(0, 1, 6, {1: "a", 4: "m", 5: "i"})
        frames = list(performance([(0.2, 0.1)] * 7, [guide]))
        self.assertEqual(frames[0][1], -1)
        self.assertGreater(frames[3][4], frames[1][4])
        self.assertEqual(frames[4][3], 0)
        self.assertGreater(frames[4][4], 0)
        self.assertEqual(frames[6][3:5], (0, 0))

    def test_do_not_borrow_other_voice_energy_or_jaw(self):
        guide = Guide(1, 0, 4, {0: "o"})

        def speak(level):
            return list(performance([level] * 4, [guide]))

        self.assertEqual(speak((0, 0.15)), speak((0.84, 0.15)))
        self.assertGreater(speak((0, 0.15))[1][3], speak((0.15, 0))[1][3])
        reply = Guide(0, 4, 5, {4: "m"})
        self.assertEqual(
            list(performance([(0.4, 0.4)] * 5, [guide, reply]))[-1][3:5], (0, 0)
        )

    def test_reject_bad_key_and_invalid_actor(self):
        for role, keys in ((0, {}), (0, {3: "x"}), (1, {6: "o"}), (2, {3: "o"})):
            with self.assertRaises(ValueError):
                Guide(role, 3, 6, keys)
