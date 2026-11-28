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

    def test_render_pads_match_renders_own_code(self):
        """Render's pads in Found OS (render_chords.h) against Render for MPC's plugin: grids, voicings and the player."""
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "found_render"
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "src"),
                            "-I" + str(ROOT / "tests"), str(ROOT / "tests/found_render.cpp"), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=300)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("render ok", result.stdout)

    def test_render_engine_is_renders_own(self):
        """src/melodee/render: Render for MPC's engine, unchanged (17a3451). Change it in Render, then copy it again."""
        import hashlib
        want = {"engine.h": "56063660b51d28da53df8782142a11477b0ebfe6ecbf54022679006dcfe4d630",
                "engine_data.h": "df81c05c56b8d03b788843b9e496f0ce5c1ecd3fa86527dfdc5dabcd9e1d37ec"}
        for name, digest in want.items():
            got = hashlib.sha256((ROOT / "src/melodee/render" / name).read_bytes()).hexdigest()
            self.assertEqual(got, digest, name + " differs from Render's own")

    def test_render_layout_through_the_shell(self):
        """The Render layout as a hand plays it: a press, a strum from MIDI out's pass, Seq Record, what stops it."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-render-check"], capture_output=True, text=True, timeout=120)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_RENDER_CHECK checks=\d+ failed=0")

    def test_instrument_rule_through_the_shell(self):
        """One note a pad on a keygroup or plug-in track (Worn PK, 2026-11-27), PAD BANK's octaves A-H, an older
        project's chords as Scale, the Sample track opening Chop, and Akai's note names (src/melodee/instrument_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-instrument-check"], capture_output=True, text=True, timeout=120)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_INSTRUMENT_CHECK checks=\d+ failed=0")

    def test_project_b1_saves_in_place(self):
        """Project's B1 SAVE writes the open project's own file, Autosave On or Off; SHIFT + B1 SAVE AS makes a new one;
        no file yet, B1 is SAVE AS; status says melodee_unsaved (Worn PK, 2026-11-27; src/melodee/project_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-project-check"], capture_output=True, text=True, timeout=120)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_PROJECT_CHECK checks=\d+ failed=0")

    def test_no_melodee_updater(self):
        """Melodee's updater is gone (a Melodee release zip must never install over Found OS): nothing in the app calls
        the base's installer (drivers/sd_update.h, install/sd-update.sh), and the web page takes no release zip."""
        import re
        hits = []
        for path in sorted((ROOT / "src").rglob("*")):
            if path.suffix not in (".cpp", ".h", ".js", ".html") or not path.is_file():
                continue
            text = path.read_text(errors="replace")
            for pattern in (r"sd_update::", r'"drivers/sd_update\.h"', r"sd-update\.sh", r'"/update"', r"InstallUpdate\)\s*begin_update"):
                if re.search(pattern, text):
                    hits.append(f"{path.relative_to(ROOT)}: {pattern}")
        self.assertEqual(hits, [])

    def test_boot_logo_is_whole_once_wiped_in(self):
        """The boot wipe ends with every column of the logo at full strength (it used to leave the S faded)."""
        import base64, re, struct, zlib
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")

        def rgba(png):
            at, idat, w, h = 8, b"", 0, 0
            while at < len(png):
                n, kind = struct.unpack(">I4s", png[at:at + 8])
                body = png[at + 8:at + 8 + n]
                if kind == b"IHDR":
                    w, h, depth, color = struct.unpack(">IIBB", body[:10])
                    self.assertEqual((depth, color), (8, 6), "an 8-bit RGBA PNG")
                elif kind == b"IDAT":
                    idat += body
                at += 12 + n
            raw, rows, prev, k = zlib.decompress(idat), [], bytearray(w * 4), 0
            for _ in range(h):
                f, line = raw[k], bytearray(raw[k + 1:k + 1 + w * 4]); k += 1 + w * 4
                for i in range(len(line)):
                    a = line[i - 4] if i >= 4 else 0; b = prev[i]; c = prev[i - 4] if i >= 4 else 0
                    if f == 1: line[i] = (line[i] + a) & 255
                    elif f == 2: line[i] = (line[i] + b) & 255
                    elif f == 3: line[i] = (line[i] + (a + b) // 2) & 255
                    elif f == 4:
                        p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                        line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
                rows.append(bytes(line)); prev = line
            return w, h, rows

        src = (ROOT / "src/melodee/ui/boot_logo.cpp").read_text()
        logo = base64.b64decode("".join(re.findall(r'"([A-Za-z0-9+/=]+)"', src[src.index("boot_logo_png[]"):])))
        w, h, lrows = rgba(logo)
        with tempfile.TemporaryDirectory() as temp:
            done = subprocess.run([str(binary), "--melodee-boot", temp], capture_output=True, text=True, timeout=120)
            self.assertEqual(done.returncode, 0, done.stderr)
            # 30 frames a second: frame 50 is 1,650 ms in, after the wipe (1,400) and before the backdrop (1,700).
            _, _, frows = rgba((Path(temp) / "boot-050.png").read_bytes())
        ink = [(x, y) for y in range(h) for x in range(w) if lrows[y][x * 4 + 3] == 255]
        self.assertTrue(ink, "the logo has ink")
        right = max(x for x, _ in ink)
        faded = [(x, y) for x, y in ink if frows[y][x * 4:x * 4 + 3] != lrows[y][x * 4:x * 4 + 3]]
        self.assertEqual(faded, [], f"{len(faded)} logo pixels not at full strength, the last column {right}")


if __name__ == "__main__":
    unittest.main()
