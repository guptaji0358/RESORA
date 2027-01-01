"""Regressions for the 2027-01-01 audit (BS-2 to BS-6)."""
from __future__ import annotations

import argparse
import io
import json
import os
import sqlite3
import tempfile
import unittest
from pathlib import Path

from PIL import Image

from scripts.engine.command import Context
from scripts.engine.commands import analytics, difference, duplicates, scan
from scripts.engine.imaging.discovery import discover
from scripts.engine.protocol import EXIT_INVALID_INPUT, BackendError, CancelToken, Emitter, heartbeat
from scripts.engine.reports.atomic import atomic_write


def run(command, argv: list[str], params: dict | None = None):
    parser = argparse.ArgumentParser()
    command.add_arguments(parser)
    ctx = Context(emit=Emitter(io.StringIO()), cancel=CancelToken(), params=params or {})
    return command.run(parser.parse_args(argv), ctx)


class AuditFixes(unittest.TestCase):
    def setUp(self) -> None:
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def image(self, name: str, colour: str = "red") -> Path:
        path = self.root / name
        Image.new("RGB", (64, 48), colour).save(path)
        return path

    def test_heartbeat_reports_once_per_interval(self) -> None:
        now, sent = [0.0], []
        tick = heartbeat(lambda: None, lambda *a: sent.append(a), "discovering files", lambda: now[0])
        for now[0] in (0.5, 1.0, 1.5, 2.1):
            tick()
        self.assertEqual(sent, [(0, None, "discovering files")] * 2)

    def test_discovery_checks_every_entry_of_one_folder(self) -> None:
        for name in ("a.png", "b.png", "c.png"):
            self.image(name)
        calls = []
        discover(self.root, False, {".png"}, lambda: calls.append(1))
        self.assertGreaterEqual(len(calls), 4)

    def test_damaged_cache_entry_is_ignored_and_repaired(self) -> None:
        first = self.root / "a.png"
        Image.effect_noise((64, 48), 60).save(first)
        Image.effect_noise((64, 48), 60).save(self.root / "b.png")
        cache = self.root / "cache.db"
        argv = [str(self.root), "--cache", str(cache)]
        run(duplicates, argv)
        db = sqlite3.connect(cache)
        db.execute("UPDATE fp SET dhash='zz'")
        db.commit()
        db.close()
        self.assertIn("damaged", run(duplicates, argv)["cache_warning"])
        self.assertIsNone(run(duplicates, argv)["cache_warning"])

    def test_difference_refuses_a_hard_link_to_an_input(self) -> None:
        a, b = self.image("a.png"), self.image("b.png", "blue")
        alias = self.root / "alias.png"
        os.link(a, alias)
        before = a.read_bytes()
        with self.assertRaises(BackendError):
            run(difference, [str(a), str(b), "--output", str(alias)])
        self.assertEqual(a.read_bytes(), before)

    def test_report_keeps_an_existing_tmp_file(self) -> None:
        other = self.root / "rep.csv.tmp"
        other.write_text("user data")
        atomic_write(self.root / "rep.csv", lambda fh: fh.write("x"))
        self.assertEqual(other.read_text(), "user data")
        self.assertEqual(sorted(p.name for p in self.root.iterdir()), ["rep.csv", "rep.csv.tmp"])

    def test_wrong_parameter_types_are_invalid_input(self) -> None:
        folder = str(self.root)
        cases = [(scan, [], {"folder": 123}), (scan, [folder], {"recursive": "false"}),
                 (scan, [folder], {"csv": 5}), (analytics, [], {"folder": 123}),
                 (duplicates, [folder], {"similar": "false"}), (duplicates, [folder], {"cache_path": 5})]
        for command, argv, params in cases:
            with self.subTest(params=params), self.assertRaises(BackendError) as caught:
                run(command, argv, params)
            self.assertEqual(caught.exception.exit_code, EXIT_INVALID_INPUT)


if __name__ == "__main__":
    unittest.main()
