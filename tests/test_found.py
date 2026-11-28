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

    def test_card_paths_are_found_os(self):
        """The card's folders as the app makes them (plugin/plugin_files.h, model/card_folders.h, shell/project_store.cpp):
        FoundOS/, never Melodee/, everywhere in docs/ and on the device's web page (Found OS 0.8.6). Melodee's name stays
        where it names something else (the Melodee Poly, PD and Chip plug-ins, upstream credits, licenses): none of those
        is a card path, and a URL's own path is left alone."""
        import re
        code = (ROOT / "src/melodee/plugin/plugin_files.h").read_text() + (ROOT / "core/src/melodee/model/card_folders.h").read_text()
        self.assertIn('"FoundOS" / "Plugins"', code)
        self.assertIn('"FoundOS" / "Samples"', code)
        files = sorted(p for p in (ROOT / "docs").rglob("*") if p.is_file() and p.suffix in (".md", ".html", ".txt", ".json"))
        files.append(ROOT / "src/melodee/web/static/device.html")
        hits = []
        for path in files:
            for n, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
                if re.search(r"(?<![/\w.-])Melodee/|`Melodee` folder|everything it writes is in `Melodee`", line):
                    hits.append(f"{path.relative_to(ROOT)}:{n}: {line.strip()[:100]}")
        self.assertEqual(hits, [])
        guide = (ROOT / "docs/guide/plug-ins.md").read_text()
        self.assertIn("FoundOS/Plugins", guide)
        self.assertIn("Melodee Poly", (ROOT / "docs/MELODEE.md").read_text())  # the plug-in's name, kept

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

    def test_boot_intro_types_pops_and_credits(self):
        """Found OS's boot intro (Worn PK, 2026-11-27: FOUND OS, "the sample FOUND logo pop", the FM-1's intro, the
        palette's colors): on the ground the cursor blinks, FOUND OS types a letter every 110 ms, the cursor returns
        and pops into Sample Found's mark, then the credit screen, then the app; and none of Melodee's boot art is in
        the source (THIRD_PARTY.md, Boot art)."""
        import base64, re, struct, zlib
        ui = ROOT / "src/melodee/ui"
        # No Melodee art: its files are gone, nothing names its license or its maker, and the pictures that are there
        # are the intro's (a full-screen picture, as the night city was, fails the boxes below).
        self.assertFalse((ui / "boot_logo.cpp").exists() or (ui / "boot_backdrop.cpp").exists(), "Melodee's boot art files")
        for path in sorted((ROOT / "src").rglob("*")):
            if path.is_file() and path.suffix in (".cpp", ".h"):
                text = path.read_text(errors="replace")
                for word in ("LicenseRef-Melodee-Logo", "LicenseRef-Melodee-Backdrop", "smallcutekitty", "boot_logo_png", "boot_backdrop_png"):
                    self.assertNotIn(word, text, f"{path.relative_to(ROOT)} names {word}")

        def rgba(png):
            at, idat, w, h, color = 8, b"", 0, 0, 6
            while at < len(png):
                n, kind = struct.unpack(">I4s", png[at:at + 8])
                body = png[at + 8:at + 8 + n]
                if kind == b"IHDR":
                    w, h, depth, color = struct.unpack(">IIBB", body[:10])
                    self.assertEqual(depth, 8)
                elif kind == b"IDAT":
                    idat += body
                at += 12 + n
            bpp = 4 if color == 6 else 3
            raw, rows, prev, k = zlib.decompress(idat), [], bytearray(w * bpp), 0
            for _ in range(h):
                f, line = raw[k], bytearray(raw[k + 1:k + 1 + w * bpp]); k += 1 + w * bpp
                for i in range(len(line)):
                    a = line[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
                    if f == 1: line[i] = (line[i] + a) & 255
                    elif f == 2: line[i] = (line[i] + b) & 255
                    elif f == 3: line[i] = (line[i] + (a + b) // 2) & 255
                    elif f == 4:
                        p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                        line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
                rows.append(bytes(line)); prev = line
            return w, h, [[tuple(r[x * bpp:x * bpp + 3]) + ((r[x * bpp + 3],) if bpp == 4 else (255,)) for x in range(w)] for r in rows]

        art = (ui / "boot_art.cpp").read_text()
        n = [float(v) for v in re.findall(r"-?\d+(?:\.\d+)?", art[art.index("boot_layout {"):art.index("};", art.index("boot_layout {"))])]
        size, cap, k, mark_x, mark_y, x0, base, mark_w = n[:8]
        reveal, cursor = [int(v) for v in n[8:17]], [int(v) for v in n[17:26]]
        return_x, credit_top, credit_mark_y = (int(v) for v in n[26:29])
        x0, base, cap = int(x0), int(base), int(cap)
        self.assertEqual((int(size), cap, int(mark_x), int(mark_y), x0, base), (65, 43, 30, 100, 85, 142), "the mockup's layout")

        def picture(name):
            data = base64.b64decode("".join(re.findall(r'"([A-Za-z0-9+/=]+)"', art[art.index(name + "[]"):art.index(";", art.index(name + "[]"))])))
            return rgba(data)
        def box(rows, test):
            pts = [(x, y) for y, row in enumerate(rows) for x, p in enumerate(row) if test(p)]
            return (min(x for x, _ in pts), max(x for x, _ in pts), min(y for _, y in pts), max(y for _, y in pts)) if pts else None
        _, _, word = picture("boot_word_png")
        wl, wr, wt, wb = box(word, lambda p: p[3] > 0)
        self.assertTrue(x0 <= wl and wr < 300 and base - cap - 2 <= wt and wb <= base + 1, f"the word's picture: {wl}-{wr}, {wt}-{wb}")
        _, _, mark = picture("boot_cursor_png")
        self.assertTrue(box(mark, lambda p: p[3] > 0)[2] >= base, "the cursor's picture sits on the baseline")
        _, _, credit = picture("boot_credit_png")
        cl, cr, ct, cb = box(credit, lambda p: p[3] > 0)
        self.assertTrue(ct >= credit_top + 74 + 20 and cb < 240 and 40 < cl and cr < 280, f"the credit's picture: {cl}-{cr}, {ct}-{cb}")

        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        spec = (ROOT / "src/melodee/ui/palettes.h").read_text()
        palettes = {m.group(1): m for m in re.finditer(r'\{"([A-Z ]+)", 0x([0-9A-F]{6}), (?:0x[0-9A-F]{6}, ){5}0x([0-9A-F]{6})', spec)}
        order = re.findall(r'\{"([A-Z ]+)", 0x', spec)
        hexrgb = lambda h: tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
        pink = (0xEC, 0x5C, 0x80)
        times = [200, 600, 900, 1350, 2100, 2300, 2700, 2740, 3000, 4500, 6300]
        for name in ("CANDY", "NEON"):
            bg, ink = hexrgb(palettes[name].group(2)), hexrgb(palettes[name].group(3))
            with tempfile.TemporaryDirectory() as temp:
                env = dict(os.environ, MELODEE_PALETTE=str(order.index(name)))
                done = subprocess.run([str(binary), "--melodee-boot", temp, ",".join(map(str, times))], capture_output=True, text=True,
                                      timeout=120, env=env)
                self.assertEqual(done.returncode, 0, done.stderr)
                self.assertIn("intro_ms=5900", done.stdout)
                f = {t: rgba((Path(temp) / f"boot-at-{t}.png").read_bytes())[2] for t in times}
            drawn = lambda t: box(f[t], lambda p: p[:3] != bg)
            sun = lambda t: sum(1 for row in f[t] for p in row if p[:3] == pink)
            full = lambda t: sum(1 for row in f[t] for p in row if p[:3] == ink)
            self.assertIsNone(drawn(200), f"{name} 0.2 s: the ground alone")
            self.assertTrue(all(p[:3] == bg for p in f[200][0]), f"{name}: the ground is the palette's")
            c = drawn(600)
            self.assertTrue(c and x0 - 1 <= c[0] and c[1] <= x0 + 26 and c[2] >= base, f"{name} 0.6 s: the cursor at the start {c}")
            self.assertIsNone(drawn(900), f"{name} 0.9 s: the cursor blinked off")
            c = drawn(1350)
            self.assertTrue(c and c[0] >= x0 and c[1] <= cursor[1] + 26 and c[2] < base, f"{name} 1.35 s: F and the cursor after it {c}")
            c = drawn(2100)
            near = lambda a, b: abs(a - b) <= 1 # an edge pixel's faintest coverage can round to the ground
            self.assertTrue(c and all(near(a, b) for a, b in zip(c, (wl, wr, wt, wb))), f"{name} 2.1 s: FOUND OS whole, no cursor, no mark {c}")
            self.assertGreater(full(2100), 1000, f"{name}: the word in the palette's text color")
            c = drawn(2300)
            self.assertTrue(c and c[0] >= return_x and c[0] < x0 and sun(2300) == 0, f"{name} 2.3 s: the cursor where the mark goes {c}")
            whole = sun(3000)
            self.assertTrue(0 < sun(2700) < whole < sun(2740), f"{name} the pop: 55 % {sun(2700)}, 112 % {sun(2740)}, whole {whole}")
            c = drawn(3000)
            self.assertTrue(c[0] >= mark_x and near(c[1], wr), f"{name} 3 s: the mark beside the word {c}")
            c = drawn(4500)
            self.assertTrue(c[2] == credit_mark_y and c[3] <= cb and near(c[0], cl) and sun(4500) > whole, f"{name} 4.5 s: the credit screen {c}")
            self.assertEqual(sun(6300), 0, f"{name} 6.3 s: the intro has faded out over the app")


if __name__ == "__main__":
    unittest.main()
