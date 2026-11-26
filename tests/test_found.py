# SPDX-License-Identifier: AGPL-3.0-only
"""Found OS's own pieces, built for the host: labels in mixed case (src/melodee/ui/mixed_case.h)."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class FoundTests(unittest.TestCase):
    def test_mixed_case(self):
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "mixed_case"
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "src"),
                            str(ROOT / "tests/found_mixed_case.cpp"), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=30)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("mixed case ok", result.stdout)

    def test_colors_drawn_and_lit_are_the_same(self):
        """The first five tracks: the screen's PHOS HI and the pads' shades must be one set of colors."""
        import re
        shades = (ROOT / "src/melodee/ui/shades.h").read_text()
        shades = shades[shades.index("track_shades"):]
        pads = re.findall(r"\{0x([0-9A-F]{6}),", shades)[:5]
        spec = (ROOT / "src/melodee/ui/palettes.h").read_text()
        spec = spec[spec.index('{"PHOS HI"'):].split("\n")[1]
        screen = re.findall(r"\{0x([0-9A-F]{6}),", spec)[:5]
        self.assertEqual(pads, screen)


if __name__ == "__main__":
    unittest.main()
