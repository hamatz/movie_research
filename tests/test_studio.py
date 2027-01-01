"""Media-free tests. Run from the repository root with unittest discovery."""

import json
import os
import shlex
import subprocess
import tempfile
import unittest
from pathlib import Path

from studio.episodes.ch37.calibration import EYES, LENSES, REN_EYES
from studio.episodes.ch37.edit import FRAMES, SHOTS, renderer
from studio.episodes.ch37.prepare import prepare
from studio.library import fork_take, inventory
from studio.project import STUDIO, apply_edit, load_shots, select, timeline
from studio.render import encoder_args, new_file, read_reference
from studio.short import ranges
from studio.voice import Voice


class ProductionTests(unittest.TestCase):
    def setUp(self):
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        self.root = Path(d.name)
        self.rows = []
        for i in range(1, SHOTS + 1):
            item = {
                "id": i,
                "label": "test",
                "start": i - 1,
                "end": FRAMES if i == SHOTS else i,
            }
            if i in EYES:
                item["gaze"] = f"aoi/actions/{EYES[i]}.tsv"
            if i in REN_EYES:
                item["gaze"] = f"ren/actions/{REN_EYES[i][0]}.tsv"
            if i in LENSES:
                item["camera"] = f"camera/{LENSES[i][0]}.tsv"
            self.rows.append(item)
        self.manifest = self.root / "shots.json"
        self.manifest.write_text(json.dumps(self.rows))

    def test_shot_boundaries(self):
        for key, value in (("start", 8), ("start", 10), ("id", 0), ("end", 9)):
            rows = [r.copy() for r in self.rows]
            rows[9][key] = value
            self.manifest.write_text(json.dumps(rows))
            with self.assertRaises(ValueError):
                load_shots(self.root)

    def test_audition_is_local_and_does_not_mutate_accepted_edit(self):
        shots = load_shots(self.root)
        original = self.manifest.read_bytes()
        (take,) = select(shots, 15, "search", "answer")
        self.assertEqual(take.gaze, "aoi/actions/search.tsv")
        self.assertEqual(take.camera, "camera/answer.tsv")
        self.assertEqual(shots[14].gaze, "aoi/actions/recognition.tsv")
        self.assertEqual(self.manifest.read_bytes(), original)
        self.assertEqual(select(shots, 24, "call")[0].gaze, "ren/actions/call.tsv")
        with self.assertRaises(ValueError):
            take.environment(self.root)
        for filename in (take.gaze, take.camera):
            (self.root / filename).parent.mkdir(parents=True)
            (self.root / filename).touch()
        self.assertEqual(take.environment(self.root)["STUDIO_START"], str(take.start))

    def test_edition_only_changes_the_selected_action(self):
        shots = load_shots(self.root)
        edits = self.root / "edits"
        edits.mkdir()
        path = edits / "test.json"
        path.write_text('{"15": {"gaze": "hesitation"}}')
        changed = apply_edit(self.root, shots, "test")
        self.assertEqual(changed[14].gaze, "aoi/actions/hesitation.tsv")
        self.assertEqual(changed[14].camera, shots[14].camera)
        self.assertEqual([s.id for s, t in zip(shots, changed) if s != t], [15])
        self.assertEqual(load_shots(self.root), shots)
        with self.assertRaises(ValueError):
            apply_edit(self.root, shots, "../test")
        for bad in [
            {"15": {"start": 2}},
            {"61": {"gaze": "test"}},
            {"4": {"gaze": "../test"}},
            {"3": {"gaze": "test"}},
        ]:
            path.write_text(json.dumps(bad))
            with self.assertRaises(ValueError):
                apply_edit(self.root, shots, "test")

    def test_new_moves_stay_independent_until_assigned(self):
        shots = load_shots(self.root)
        shot = shots[14]
        source = self.root / shot.gaze
        source.parent.mkdir(parents=True)
        source.write_text("0 0 0 0 0 1\n")
        copy = fork_take(self.root, shot, gaze="hesitation")
        self.assertEqual(copy.read_bytes(), source.read_bytes())
        copy.write_text("0 0 0 0.5 0 1\n")
        self.assertNotEqual(copy.read_bytes(), source.read_bytes())
        usage = dict(inventory(self.root, shots))
        self.assertEqual(usage[shot.gaze], [15])
        self.assertEqual(usage["aoi/actions/hesitation.tsv"], [])
        with self.assertRaises(FileExistsError):
            fork_take(self.root, shot, gaze="hesitation")

    def test_reject_wrong_performer_or_unsupported_take(self):
        shots = load_shots(self.root)
        for args in [(None, "search"), (1, "call"), (15, "../call"), (0,), (61,)]:
            with self.assertRaises(ValueError):
                select(shots, *args)
        self.rows[14]["gaze"] = "ren/actions/call.tsv"
        self.manifest.write_text(json.dumps(self.rows))
        with self.assertRaises(ValueError):
            load_shots(self.root)

    def test_no_video_fallback_and_all_renderers_exist(self):
        shots = load_shots(self.root)
        for shot in shots:
            source = STUDIO / "episodes/ch37" / (renderer(shot.id).name + ".cpp")
            self.assertTrue(source.is_file())
        cmd = encoder_args(self.root, shots, self.root / "out.mp4")
        self.assertEqual(
            [cmd[i + 1] for i, arg in enumerate(cmd) if arg == "-map"],
            ["0:v", "1:a:0", "1:s:0"],
        )
        self.assertEqual(cmd[cmd.index("-i") + 1], "-")
        self.assertEqual(cmd[cmd.index("-c:a") + 1], "copy")
        self.assertNotIn("1:s:0", encoder_args(self.root, [shots[0]], Path("one.mp4")))

    def test_performance_and_sound_are_selected_together(self):
        shots = load_shots(self.root)
        path = self.root / "edits" / "trial.json"
        path.parent.mkdir()
        path.write_text('{"29":{"motion":"lean"},"sound":"new"}')
        with self.assertRaises(ValueError):
            timeline(self.root, shots, "trial")
        sound = self.root / "sound/new.mp4"
        sound.parent.mkdir()
        sound.touch()
        selected, track = timeline(self.root, shots, "trial")
        self.assertEqual(sound, track)
        self.assertEqual([s.id for s in selected if s.motion], [29])
        active = selected[28]
        self.assertEqual(active.motion, "ren/motions/lean.tsv")
        source = self.root / active.motion
        source.parent.mkdir(parents=True)
        source.write_text("0 0 -1 0 0 0 0 0 0 0\n")
        self.assertEqual(
            active.environment(self.root)["STUDIO_MOTION"], str(source.resolve())
        )
        self.assertEqual(dict(inventory(self.root, selected))[active.motion], [29])
        variant = fork_take(self.root, active, motion="pause")
        self.assertEqual(variant.read_bytes(), source.read_bytes())
        self.assertEqual(
            select(shots, 22, motion="pause")[0].motion, "ren/motions/pause.tsv"
        )
        for selection in [selected, [active]]:
            cmd = encoder_args(self.root, selection, Path("out.mp4"), track)
            self.assertIn(sound, cmd)
            self.assertNotIn(self.root / "sound-text.mp4", cmd)
        self.assertIn(
            self.root / "sound-text.mp4",
            encoder_args(self.root, shots, Path("base.mp4")),
        )
        with self.assertRaises(ValueError):
            fork_take(self.root, shots[28], motion="absent")
        for bad in [
            {"32": {"motion": "../pause"}},
            {"35": {"motion": "lean"}},
            {"sound": "../new"},
            {"sound": 42},
        ]:
            path.write_text(json.dumps(bad))
            with self.assertRaises(ValueError):
                timeline(self.root, shots, "trial")

    def test_voice_tuning_can_keep_the_same_read_or_select_an_alternate(self):
        voice = Voice(
            2, {"line": 1}, {"line@3.5": {"take": 2, "start": 4, "semitones": 0.5}}
        )
        self.assertEqual(
            voice.apply("other", 1, 0, 3, 0.8), (1, 0, 0.8 * 2 ** (2 / 12))
        )
        self.assertEqual(voice.apply("line", 1, 0, 3, 0.8), (1, 0, 0.8 * 2 ** (1 / 12)))
        self.assertEqual(
            voice.apply("line", 1, 3.5, 6, 0.8), (2, 4, 0.8 * 2 ** (0.5 / 12))
        )
        for cue in [
            {"take": 0},
            {"start": -1},
            {"start": 2},
            {"speed": 1.2},
            {"semitones": float("nan")},
        ]:
            with self.assertRaises(ValueError):
                Voice(0, {}, {"x@0": cue}).apply("x", 1, 0, 2, 1)

    def test_short_keeps_audio_handles_inside_the_source(self):
        plan = {"cuts": [[16, 21, 0], [8, 16, 4800]], "black": 3}
        self.assertEqual(
            list(ranges(plan, 24)), [(16, 21, 0, 4800), (8, 16, 4800, 6000)]
        )
        for cuts in [
            [],
            [[0, 1]],
            [[2, 2, 0]],
            [[2, 4, 1]],
            [[0, 1, 0], [1, 7, 2001]],
            [[3, 6, 0], [0, 12, 4000]],
            [[0, 24, 0], [3, 6, 1000]],
        ]:
            with self.assertRaises(ValueError):
                list(ranges({"cuts": cuts}, 24))

    def test_existing_project_and_outputs_are_protected(self):
        with self.assertRaises(FileExistsError):
            prepare(self.root, self.root)
        target = self.root / "take.mp4"
        with self.assertRaises(RuntimeError), new_file(target) as staging:
            staging.write_bytes(b"incomplete")
            raise RuntimeError()
        self.assertFalse(target.exists())
        with new_file(target) as staging:
            staging.write_bytes(b"approved")
        with self.assertRaises(FileExistsError), new_file(target):
            self.fail()
        self.assertEqual(target.read_bytes(), b"approved")
        with self.assertRaises(ValueError):
            read_reference(target)

    def test_actor_and_camera_math(self):
        libs = shlex.split(
            subprocess.check_output(
                ["pkg-config", "--cflags", "--libs", "cairo"], text=True
            )
        )
        source = Path(__file__).resolve().with_name("rig_test.cpp")
        exe = self.root / "rig_test"
        subprocess.run(
            [
                os.environ.get("CXX", "clang++"),
                "-std=c++20",
                "-Wall",
                "-I",
                STUDIO,
                source,
                *libs,
                "-o",
                exe,
            ],
            check=True,
        )
        subprocess.run([exe], cwd=self.root, check=True)
