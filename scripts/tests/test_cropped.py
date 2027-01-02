"""Cropped, bordered and edited copies found by local detail (OpenCV)."""
from __future__ import annotations

import io
import random
import unittest
from unittest import mock
import argparse

from PIL import Image, ImageDraw

from scripts.engine.command import Context
from scripts.engine.commands import difference as cmd
from scripts.engine.duplicates import cropped, features
from scripts.engine.protocol import CancelToken, Emitter
from scripts.tests.test_duplicates import Base


def scene(seed: int, size=(1600, 1200)) -> Image.Image:
    """Many small shapes: enough local detail to recognise a part of it."""
    rng = random.Random(seed)
    img = Image.new("RGB", size, (128, 128, 128))
    draw = ImageDraw.Draw(img)
    for _ in range(250):
        x, y = rng.randrange(size[0]), rng.randrange(size[1])
        box = [x, y, x + rng.randrange(15, 160), y + rng.randrange(15, 160)]
        fill = tuple(rng.randrange(256) for _ in range(3))
        (draw.ellipse if rng.random() < 0.4 else draw.rectangle)(box, fill=fill)
    return img


class Cropped(Base):
    def rows(self, result) -> dict[str, str]:
        self.assertEqual(len(result["similar_groups"]), 1)
        return {f["name"]: f.get("verdict", "base") for f in result["similar_groups"][0]["files"]}

    def test_crop_forms_a_group_without_a_score(self):
        base = scene(1)
        self.save(base, "full.png")
        self.save(base.crop((200, 100, 1000, 900)), "part.png")
        self.save(scene(2), "other.png")
        r = self.scan()
        self.assertEqual(self.rows(r), {"full.png": "base", "part.png": "cropped"})
        self.assertEqual(r["similar_groups"][0]["category"], "Cropped or edited")
        self.assertNotIn("lowest_similarity", r["similar_groups"][0])
        self.assertEqual(r["stats"]["cropped_files"], 1)

    def test_crop_joins_the_existing_group_and_no_file_is_listed_twice(self):
        base = scene(1)
        self.save(base, "a_full.png")
        self.save(base.resize((800, 600)), "b_small.png")
        self.save(base.crop((100, 100, 1300, 1000)), "c_part.png")
        r = self.scan()
        self.assertEqual(self.rows(r), {"a_full.png": "base", "b_small.png": "visually_same",
                                        "c_part.png": "cropped"})
        self.assertEqual(r["stats"]["similar_files"], 3)

    def test_indexed_search_finds_the_same_crop(self):
        base = scene(1)
        self.save(base, "full.png")
        self.save(base.crop((200, 100, 1000, 900)), "part.png")
        for seed in range(2, 6):
            self.save(scene(seed), f"other{seed}.png")
        with mock.patch.object(cropped, "DIRECT_LIMIT", 0):
            self.assertEqual(self.rows(self.scan()), {"full.png": "base", "part.png": "cropped"})

    def test_difference_command_lines_up_a_crop_and_an_edit(self):
        base = scene(1)
        edited = base.crop((100, 100, 1300, 1000))
        ImageDraw.Draw(edited).rectangle([100, 100, 500, 350], fill=(0, 0, 0))
        a = self.save(base, "a.png")
        for name, image, verdict in (("part.png", base.crop((200, 100, 1000, 900)), "cropped"),
                                     ("edit.png", edited, "edited")):
            b = self.save(image, name)
            out = self.root / ("diff_" + name)
            r = cmd.run(argparse.Namespace(files=[], output=None),
                        Context(Emitter(io.StringIO()), CancelToken(), {"files": [str(a), str(b)], "output": str(out)}))
            self.assertEqual(r["verdict"], verdict, name)
            with Image.open(out) as shown:
                self.assertEqual(shown.size, image.size if max(image.size) <= 1024 else shown.size)
            self.assertEqual(r["changed_percent"] > 1, verdict == "edited", r["changed_percent"])

    def test_mirrored_crop_is_found_and_lined_up(self):
        base = scene(1)
        part = base.crop((200, 100, 1000, 900))
        for name, method in (("mirror.png", Image.Transpose.FLIP_LEFT_RIGHT),
                             ("flip.png", Image.Transpose.FLIP_TOP_BOTTOM)):
            a, b = self.save(base, "full.png"), self.save(part.transpose(method), name)
            for limit in (60, 0):  # every pair, and through the feature index
                with mock.patch.object(cropped, "DIRECT_LIMIT", limit):
                    r = self.scan()
                self.assertEqual(self.rows(r), {"full.png": "base", name: "cropped"}, limit)
                self.assertEqual(r["similar_groups"][0]["files"][1]["transform"], "mirrored")
            for files in ([str(a), str(b)], [str(b), str(a)]):
                out = self.root.parent / (self.root.name + "_diff.png")
                self.addCleanup(out.unlink, missing_ok=True)
                d = cmd.run(argparse.Namespace(files=[], output=None), Context(
                    Emitter(io.StringIO()), CancelToken(), {"files": files, "output": str(out)}))
                self.assertEqual((d["verdict"], d["transform"]), ("cropped", "mirrored"))
                self.assertLess(d["changed_percent"], 1)
            b.unlink()

    def test_mirroring_does_not_relate_different_pictures(self):
        for seed in range(1, 7):
            self.save(scene(seed).transpose(Image.Transpose.FLIP_LEFT_RIGHT if seed % 2 else
                                            Image.Transpose.ROTATE_180), f"{seed}.png")
        self.assertEqual(self.scan()["similar_groups"], [])

    def test_a_collapsed_transform_is_not_a_match(self):
        """Unrelated pictures once grouped: every match pointed at one spot (scale 0)."""
        import numpy as np

        first, second = features.describe(scene(1).convert("L")), features.describe(scene(2).convert("L"))
        flat = np.array([[0.0, 0.0, 300.0], [0.0, 0.0, 40.0]])
        pairs = [[mock.Mock(distance=1, queryIdx=i, trainIdx=i), mock.Mock(distance=100)] for i in range(40)]
        with mock.patch("cv2.BFMatcher") as matcher, mock.patch(
                "cv2.estimateAffinePartial2D", return_value=(flat, np.ones((40, 1)))):
            matcher.return_value.knnMatch.return_value = pairs
            self.assertIsNone(features.align(first, second))

    def test_slight_crop_reads_the_same_in_the_list_and_in_differences(self):
        base = scene(1)
        a = self.save(base, "a.png")
        b = self.save(base.crop((32, 24, 1589, 1192)), "b.png")  # same shape: a fingerprint match too
        group = self.scan()["similar_groups"][0]
        d = cmd.run(argparse.Namespace(files=[], output=None),
                    Context(Emitter(io.StringIO()), CancelToken(), {"files": [str(a), str(b)]}))
        self.assertEqual((group["files"][1]["verdict"], d["verdict"]), ("cropped", "cropped"))
        self.assertGreaterEqual(group["files"][1]["similarity"], 90)  # found by the fingerprint stage

    def test_difference_reports_the_part_the_first_image_does_not_show(self):
        base = scene(1)
        a, b = self.save(base.crop((0, 0, 800, 1200)), "half.png"), self.save(base, "full.png")
        d = cmd.run(argparse.Namespace(files=[], output=None), Context(
            Emitter(io.StringIO()), CancelToken(), {"files": [str(a), str(b)], "output": str(self.root / "d.png")}))
        self.assertAlmostEqual(d["outside_percent"], 50, delta=3)
        self.assertLess(d["changed_percent"], 1)

    def test_the_verdict_does_not_depend_on_which_file_comes_first(self):
        """Seen on real pictures: one direction reports the whole frame on both sides, the other does not."""
        base = scene(1)
        ImageDraw.Draw(base).rectangle([0, 0, 120, 120], fill=(255, 255, 255))
        other = base.copy()
        ImageDraw.Draw(other).rectangle([0, 0, 120, 120], fill=(0, 0, 0))
        ImageDraw.Draw(other).rectangle([400, 300, 900, 700], fill=(0, 0, 0))
        a, b = self.save(base, "a.png"), self.save(other, "b.png")

        def lopsided(first, second):
            return features.Alignment(features.EDITED, None, 0.05, 0.98, same_frame=first.grey[0, 0] > 128)

        with mock.patch.object(features, "align", lopsided):
            for files in ([str(a), str(b)], [str(b), str(a)]):
                r = cmd.run(argparse.Namespace(files=[], output=None),
                            Context(Emitter(io.StringIO()), CancelToken(), {"files": files}))
                self.assertEqual(r["verdict"], "similar_only", files)
            for bases, others in (([a], [b]), ([b], [a])):
                found = cropped.find_cropped(bases, others, lambda: None, lambda *_: None)
                self.assertEqual([m.verdict for _, m in found[0][1]], ["similar_only"], bases)


if __name__ == "__main__":
    unittest.main()
