from __future__ import annotations

import re
import unittest
from pathlib import Path

from scripts.engine.imaging.metadata import candidate_extensions

SOURCE = Path(__file__).resolve().parents[1] / "gui/src/backend/workflow/importselection.cpp"


class ImportExtensionsTest(unittest.TestCase):
    def test_gui_file_import_accepts_everything_a_folder_scan_does(self) -> None:
        block = re.search(r"kExtensions\{(.*?)\};", SOURCE.read_text(encoding="utf-8"), re.S)
        assert block is not None
        gui = {"." + name for name in re.findall(r'"(\w+)"', block.group(1))}
        self.assertEqual(sorted(candidate_extensions() - gui), [])


if __name__ == "__main__":
    unittest.main()
