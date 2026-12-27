#!/usr/bin/env python3
"""Structural validator regression tests; never launch MotionForge/render."""
from copy import deepcopy
import json
from pathlib import Path
import tempfile
import unittest

from validate_native_project import validate


class NativePreflightTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / "texture.png").write_bytes(b"fixture only; no image decode claim")
        self.doc = {
            "format": 36, "created_in": "structural fixture",
            "project": {"tempo": 30, "video_width": 1920, "video_height": 1080},
            "templates": [{"id": "temp", "type": "model", "model_tex": "image"}],
            "timelines": [
                {"id": "actor", "type": "character", "parent": "root", "has_temp": True,
                 "temp": "temp", "keyframes": {"0": {"POS_X": 0}, "0.1": {"POS_X": 1}}},
                {"id": "camera", "type": "camera", "parent": "root", "temp": "null",
                 "keyframes": {"0": {}}},
            ],
            "resources": [{"id": "image", "type": "texture", "filename": "texture.png"}],
            "markers": [{"id": "s1", "position": 0, "motionforge_shot_camera": "camera",
                         "motionforge_shot_length": 30}],
        }
        self.path = self.root / "test.miproject"

    def check(self, doc=None, raw=None, portable=True):
        self.path.write_text(raw if raw is not None else json.dumps(doc or self.doc),
                             encoding="utf-8")
        return validate(self.path, portable)

    def assert_failure(self, doc, fragment):
        errors, _, _ = self.check(doc)
        self.assertTrue(any(fragment in msg for msg in errors), errors)

    def authored(self, tracks, templates=None):
        self.doc["timelines"].extend(tracks)
        if templates:
            self.doc["templates"].extend(templates)
        self.path.write_text(json.dumps(self.doc), encoding="utf-8")
        return validate(self.path, True, True)

    def test_policy_blocks_world_shape_and_allows_native_blocks(self):
        world = {"id": "world", "type": "folder", "name": "Minecraft World", "parent": "root", "keyframes": {"0": {}}}
        shape = {"id": "cube", "type": "shape", "name": "Cube 1", "parent": "world", "keyframes": {"0": {}}}
        errors, _, counts = self.authored([world, shape])
        self.assertTrue(any("Minecraft world/environment role" in x for x in errors))
        self.assertEqual(counts["authored_shapes"], 1)
        shape.update(type="block", name="Water")
        self.doc["timelines"] = self.doc["timelines"][:2]
        self.assertEqual(self.authored([world, shape])[0], [])

    def test_policy_blocks_shape_template_and_cap(self):
        template = {"id": "shape-template", "type": "shape", "name": "Primitive"}
        tracks = [{"id": f"decor{i}", "type": "model", "temp": "shape-template",
                   "parent": "root", "keyframes": {"0": {}}} for i in range(33)]
        errors, _, counts = self.authored(tracks, [template])
        self.assertEqual(counts["authored_shapes"], 33)
        self.assertTrue(any("exceed the 32" in x for x in errors))
        # Legacy/imported user projects are not restricted unless this gate is requested.
        self.assertEqual(validate(self.path, True)[0], [])

    def test_policy_rejects_single_fluid_shape(self):
        shape = {"id": "fake-water", "type": "shape", "name": "BlueWater", "parent": "root", "keyframes": {"0": {}}}
        self.assertTrue(any("Authoring policy" in x for x in self.authored([shape])[0]))

    def test_valid_fractional_and_portable(self):
        errors, warnings, counts = self.check()
        self.assertEqual(errors + warnings, [])
        self.assertEqual(counts["keyframes"], 3)

    def test_native_miobject_without_project_settings(self):
        doc = deepcopy(self.doc)
        doc.pop("project")
        self.path = self.path.with_suffix(".miobject")
        self.assertEqual(self.check(doc)[0], [])

    def test_duplicate_id_across_tables(self):
        doc = deepcopy(self.doc)
        doc["resources"][0]["id"] = "actor"
        self.assert_failure(doc, "duplicate ID")

    def test_duplicate_raw_key(self):
        errors, _, _ = self.check(raw='{"format":36,"format":37}')
        self.assertTrue(any("Duplicate JSON" in m for m in errors))

    def test_missing_template(self):
        self.doc["timelines"][0]["temp"] = "lost"
        self.assert_failure(self.doc, "unresolved reference")

    def test_cross_parent_cycle(self):
        self.doc["timelines"][0]["parent"] = "camera"
        self.doc["timelines"][1]["parent"] = "actor"
        self.assert_failure(self.doc, "Parent cycle")

    def test_fraction_duplicate(self):
        self.doc["timelines"][0]["keyframes"]["0.10"] = {}
        self.assert_failure(self.doc, "duplicate numeric key position")

    def test_huge_position(self):
        self.doc["timelines"][0]["keyframes"]["1e99999999"] = {}
        self.assert_failure(self.doc, "safety limit")

    def test_nonfinite(self):
        self.doc["timelines"][0]["keyframes"]["1"] = {"POS_X": float("inf")}
        self.assert_failure(self.doc, "Non-finite JSON")

    def test_huge_float_exponent(self):
        raw = json.dumps(self.doc).replace('"POS_X": 0', '"POS_X": 1e999')
        self.assertTrue(any("non-finite" in m for m in self.check(raw=raw)[0]))

    def test_missing_resource(self):
        self.doc["resources"][0]["filename"] = "missing.png"
        self.assert_failure(self.doc, "missing local resource")
        self.assertEqual(self.check(portable=False)[0], [])

    def test_escape(self):
        self.doc["resources"][0]["filename"] = "../other.png"
        self.assert_failure(self.doc, "nonportable/unsafe")
        self.doc["resources"][0]["filename"] = r"C:\Windows\test.png"
        self.assert_failure(self.doc, "nonportable/unsafe")

    def test_foreign_camera(self):
        self.doc["markers"][0]["motionforge_shot_camera"] = "actor"
        self.assert_failure(self.doc, "not a camera")

    def test_shot_overlap(self):
        self.doc["markers"].append({"id": "s2", "position": 29,
                                   "motionforge_shot_camera": "camera",
                                   "motionforge_shot_length": 20})
        self.assert_failure(self.doc, "overlaps")
        self.doc["markers"][1]["position"] = 30
        self.assertEqual(self.check()[0], [])


if __name__ == "__main__":
    unittest.main()

