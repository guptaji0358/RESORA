"""Pixel verification of similar images: verdicts, turned copies, difference command."""
from __future__ import annotations

import argparse
import io
import unittest
from pathlib import Path

from PIL import Image, ImageDraw

from scripts.engine.command import Context
from scripts.engine.commands import difference as cmd
from scripts.engine.protocol import BackendError, CancelToken, Emitter
from scripts.tests.test_duplicates import Base, picture


class Verdicts(Base):
    def verdicts(self) -> dict[str, str]:
        r = self.scan()
        self.assertEqual(len(r["similar_groups"]), 1)
        anchor, *members = r["similar_groups"][0]["files"]
        return {anchor["name"]: "anchor", **{m["name"]: m["verdict"] for m in members}}

    def test_same_pixels_in_another_format_are_pixel_identical(self):
        base = picture(7, (640, 480))
        self.save(base, "a.png")
        self.save(base, "b.bmp")
        self.assertEqual(sorted(self.verdicts().values()), ["anchor", "pixel_identical"])
        self.assertEqual(self.scan()["stats"]["pixel_identical_files"], 1)

    def test_resized_and_recompressed_are_visually_same(self):
        base = picture(7, (640, 480))
        self.save(base, "a.png")
        self.save(base.resize((320, 240)), "b.png")
        self.save(base, "c.jpg", quality=50)
        self.assertEqual(sorted(self.verdicts().values()), ["anchor", "visually_same", "visually_same"])

    def test_local_edit_is_only_similar(self):
        base = picture(7, (640, 480))
        edited = base.copy()
        ImageDraw.Draw(edited).rectangle([300, 200, 330, 230], fill=(255, 0, 255))
        self.save(base, "a.png")
        self.save(edited, "b.png")
        self.assertEqual(sorted(self.verdicts().values()), ["anchor", "similar_only"])

    def test_turned_and_mirrored_copies_are_found(self):
        base = picture(7, (640, 480))
        self.save(base, "a.png")
        for name, method in (("left.png", Image.Transpose.ROTATE_90), ("half.png", Image.Transpose.ROTATE_180),
                             ("mirror.png", Image.Transpose.FLIP_LEFT_RIGHT)):
            self.save(base.transpose(method), name)
        r = self.scan()
        self.assertEqual(len(r["similar_groups"]), 1)
        self.assertEqual(r["similar_groups"][0]["count"], 4)
        for f in r["similar_groups"][0]["files"][1:]:
            self.assertEqual(f["verdict"], "pixel_identical", f["name"])
            self.assertTrue(f["transform"], f["name"])

    def test_a_pixel_identical_copy_scores_100_percent(self):
        base = picture(7, (640, 480))
        self.save(base, "a.png")
        self.save(base.transpose(Image.Transpose.ROTATE_90), "b.png")
        group = self.scan()["similar_groups"][0]
        self.assertEqual([f["similarity"] for f in group["files"]], [100.0, 100.0])
        self.assertEqual(group["lowest_similarity"], 100.0)

    def test_cached_fingerprints_keep_every_orientation(self):
        base = picture(7, (640, 480))
        self.save(base, "a.png")
        self.save(base.transpose(Image.Transpose.ROTATE_180), "b.png")
        cache = str(self.root / "fp.db")
        self.scan(cache=cache)
        second = self.scan(cache=cache)
        self.assertEqual(second["stats"]["fingerprinted"], 0)
        self.assertEqual(second["stats"]["similar_groups"], 1)


class DifferenceCommand(Base):
    def run_cmd(self, params):
        parser = argparse.ArgumentParser()
        cmd.add_arguments(parser)
        return cmd.run(parser.parse_args([]), Context(Emitter(io.StringIO()), CancelToken(), params))

    def test_highlights_the_edited_area_only(self):
        base = picture(7, (640, 480))
        edited = base.copy()
        ImageDraw.Draw(edited).rectangle([300, 200, 340, 240], fill=(255, 0, 255))
        a, b = self.save(base, "a.png"), self.save(edited, "b.png")
        before = a.read_bytes(), b.read_bytes()
        out = self.root / "diff.png"
        r = self.run_cmd({"files": [str(a), str(b)], "output": str(out)})
        self.assertEqual(r["verdict"], "similar_only")
        self.assertTrue(0 < r["changed_percent"] < 2, r["changed_percent"])
        with Image.open(out) as image:
            self.assertEqual(image.getpixel((320, 220)), (255, 45, 45))
            self.assertNotEqual(image.getpixel((20, 20)), (255, 45, 45))
        self.assertEqual((a.read_bytes(), b.read_bytes()), before)

    def test_different_framing_writes_nothing(self):
        base = picture(7, (640, 480))
        a, b = self.save(base, "a.png"), self.save(base.crop((0, 0, 200, 480)), "b.png")
        out = self.root / "diff.png"
        r = self.run_cmd({"files": [str(a), str(b)], "output": str(out)})
        self.assertEqual((r["same_framing"], r["image"], out.exists()), (False, None, False))

    def test_refuses_to_overwrite_a_compared_image(self):
        a = self.save(picture(1), "a.png")
        b = self.save(picture(2), "b.png")
        for params in ({"files": [str(a), str(b)], "output": str(a)}, {"files": [str(a)]},
                       {"files": [str(a), str(Path(self.root) / "missing.png")]}):
            with self.assertRaises(BackendError):
                self.run_cmd(params)


if __name__ == "__main__":
    unittest.main()
