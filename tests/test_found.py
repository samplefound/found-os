# SPDX-License-Identifier: AGPL-3.0-only
"""Found OS's own pieces, built for the host: labels in mixed case (src/melodee/ui/mixed_case.h)."""
import os
from pathlib import Path
import platform
import re
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]


def rgba(png):
    """A PNG's width, height and rows of (r, g, b, a), with nothing but the standard library."""
    at, idat, w, h, color = 8, b"", 0, 0, 6
    while at < len(png):
        n, kind = struct.unpack(">I4s", png[at:at + 8])
        body = png[at + 8:at + 8 + n]
        if kind == b"IHDR":
            w, h, depth, color = struct.unpack(">IIBB", body[:10])
            assert depth == 8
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


class FoundTests(unittest.TestCase):
    def test_mixed_case(self):
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "mixed_case"
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "src"),
                            str(ROOT / "tests/found_mixed_case.cpp"), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=30)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("mixed case ok", result.stdout)

    def test_track_colors_are_the_logic_template(self):
        """Found OS 0.10.32 (Worn PK, 2026-12-11): tracks 1 to 14 light in his Logic template's colors, 1 and 2 the same
        red on purpose, and every palette's tracks 1 and 2 match too (each palette fits only the lightness)."""
        import re
        shades = (ROOT / "src/melodee/ui/shades.h").read_text()
        shades = shades[shades.index("track_shades {{"):]
        pads = re.findall(r"\{0x([0-9A-F]{6}),", shades)[:16]
        logic = ["DB2900", "DB2900", "DA5200", "D77700", "DD00D1", "00CE00", "00CD79", "00CECC", "008AA6", "4543E1",
                 "633FDE", "64CC00", "C9C900", "9D23D9"]
        self.assertEqual(pads[:14], logic)
        spec = (ROOT / "src/melodee/ui/palettes.h").read_text()
        for name in ("NEON", "PHOS HI", "CANDY", "PAPER"):
            line = spec[spec.index('{"%s"' % name):].split("\n")[1]
            screen = re.findall(r"\{0x([0-9A-F]{6}),", line)
            self.assertEqual(screen[0], screen[1], name)

    def test_render_pads_match_renders_own_code(self):
        """Render's pads in Found OS (render_chords.h) against Render for MPC's plugin: grids, voicings and the player."""
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "found_render"
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "src"),
                            "-I" + str(ROOT / "tests"), str(ROOT / "tests/found_render.cpp"), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=300)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("render ok", result.stdout)

    def test_sequences_own_their_notes(self):
        """Found OS 0.10: an older project's sequences converted as it opens, nothing lost (tests/found_sequences.cpp):
        every note in a sequence at its tick, the song bar by bar, one length a sequence, the file read back the same,
        an older build's reading as columns, and a project too big to convert opened as it was."""
        import importlib.util
        spec = importlib.util.spec_from_file_location("test_melodee", ROOT / "tests/test_melodee.py")
        melodee = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(melodee)
        sys_path = str(ROOT / "tests")
        import sys
        if sys_path not in sys.path:
            sys.path.insert(0, sys_path)
        from sources import source
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "found_sequences"
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "src"),
                            "-I" + str(ROOT / "core/src"), "-I" + str(ROOT / "base/src"), str(ROOT / "tests/found_sequences.cpp"),
                            *[source(s) for s in melodee.SOURCES], "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=120)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("sequences ok", result.stdout)

    def test_render_engine_is_renders_own(self):
        """src/melodee/render: Render for MPC's engine, unchanged (17a3451). Change it in Render, then copy it again."""
        import hashlib
        want = {"engine.h": "56063660b51d28da53df8782142a11477b0ebfe6ecbf54022679006dcfe4d630",
                "engine_data.h": "df81c05c56b8d03b788843b9e496f0ce5c1ecd3fa86527dfdc5dabcd9e1d37ec"}
        for name, digest in want.items():
            got = hashlib.sha256((ROOT / "src/melodee/render" / name).read_bytes()).hexdigest()
            self.assertEqual(got, digest, name + " differs from Render's own")

    def test_generate_matches_generates_own_code(self):
        """Generate's engine in Found OS (generate_groove.h) against Generate for MPC's plugin: grooves, takes and
        densities, Feel, the punch-ins' lists, and the punch-ins 32nd by 32nd and through the plugin's run()."""
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "found_generate"
            # -ffp-contract=off as tools/generate_fixture.c is built, for the hits' times to the last bit (see there)
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1", "-ffp-contract=off", "-Wall", "-Wextra", "-Werror",
                            "-I" + str(ROOT / "src"), "-I" + str(ROOT / "tests"), str(ROOT / "tests/found_generate.cpp"),
                            "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=300)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("generate ok", result.stdout)

    def test_generate_engine_is_generates_own(self):
        """src/melodee/generate: Generate for MPC's statistics, unchanged (f732783). Change them in Generate, then copy them again."""
        import hashlib
        want = {"gen_stats.h": "eda40c7fcfed480af11ba08932f682e1c230b9139b245601a135bcaa6c7d5163"}
        for name, digest in want.items():
            got = hashlib.sha256((ROOT / "src/melodee/generate" / name).read_bytes()).hexdigest()
            self.assertEqual(got, digest, name + " differs from Generate's own")

    @unittest.skipUnless(platform.system() == "Linux" and platform.machine() == "aarch64"
                         and all((ROOT / "build/obj" / o).is_file() for o in ("juce_core.o", "juce_core_CompilationTime.o", "juce_core_zlib.o")),
                         "needs make's aarch64 JUCE objects")
    def test_mpc_pad_note_maps(self):
        """A fitted kit's pad note map read from an .xpm, an .xty and an .xpj kit track onto the kit (Found OS 0.9, the
        core's shell/mpc_program.cpp and mpc_project.cpp; tests/found_pad_notes.cpp), with JUCE as make built it."""
        sources = ["shell/mpc_program.cpp", "shell/mpc_project.cpp", "shell/mpc_wav_slices.cpp", "engine/keygroup.cpp", "engine/sfz.cpp",
                   "engine/engine_info.cpp", "engine/sample_data.cpp", "model/project.cpp", "model/pattern.cpp"]
        objects = ["juce_core.o", "juce_core_CompilationTime.o", "juce_core_zlib.o"]
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "found_pad_notes"
            subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "src"),
                            "-I" + str(ROOT / "core/src"), "-I" + str(ROOT / "base/src"), "-I" + str(ROOT / "build/deps/JUCE/modules"),
                            "-DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1", "-DJUCE_STANDALONE_APPLICATION=1", "-DJUCE_USE_CURL=0",
                            "-DJUCE_WEB_BROWSER=0", "-DNDEBUG", str(ROOT / "tests/found_pad_notes.cpp"),
                            *[str(ROOT / "core/src/melodee" / s) for s in sources], *[str(ROOT / "build/obj" / o) for o in objects],
                            "-ldl", "-pthread", "-lrt", "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=60, env={**os.environ, "TMPDIR": temp})
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("pad notes ok", result.stdout)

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

    def test_generate_layout_through_the_shell(self):
        """Generate on a kit as a hand plays it (Worn PK, 2026-11-28), listening to the engine: K3 LAYOUT, a SAMPLE tap,
        the groove, takes, densities, Feel and Ghosts, the kit's map, the punch-ins and KEEP, PRINT and undo, a take of
        one pass, Freeze refused while live, the project's file (src/melodee/generate_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-generate-check"], capture_output=True, text=True, timeout=180)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_GENERATE_CHECK checks=\d+ failed=0")

    def test_sequences_through_the_shell(self):
        """Found OS 0.10 (Worn PK, 2026-11-29): a sequence owns its notes, through the shell and the engine: a new
        project's home values, a blank sequence, Double and Half Seq and K1 BARS on every track with one undo, a pick
        waiting for the sequence playing to end, its key and tempo on that bar, COPY, Recall (src/melodee/sequence_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-sequence-check"], capture_output=True, text=True, timeout=180)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_SEQUENCE_CHECK checks=\d+ failed=0")

    def test_sequence_screens_previews(self):
        """Found OS 0.10, the screens (the Sequences and Song mockup): the cut pages are gone from the previews (Patterns,
        its sheets, chains, BPM per pattern, CAPTURE, VARY, FOLLOW), and the new ones draw with every string inside its box
        and every control where the rules want it: Sequences, SEQ held, a blank sequence, COPY, a sequence's own key, the
        new project sheet."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        cut = ["patterns", "patternsbank", "patternsbankh", "seqchain", "seqbpm", "patterncopy", "patternsvary",
               "patternsscene", "patternsfollow", "patternsshift", "scenescapture"]
        new = ["scenes", "seqsheet", "seqblank", "seqcopy", "seqcopyheld", "seqownkey", "scenesplaying", "scenesshift", "seqlong",
               "seqclear", "askcopyseq", "newprojectsheet", "newprojectchromatic", "newprojectsharp",
               "newprojectnamesheet", "newprojectlong"]
        with tempfile.TemporaryDirectory() as temp:
            for name in cut:
                done = subprocess.run([str(binary), "--melodee-preview", temp, name], capture_output=True, text=True, timeout=120)
                self.assertNotEqual(done.returncode, 0, name + " is still a preview")
                self.assertIn("Unknown Found OS page", done.stdout + done.stderr, name)
            done = subprocess.run([str(binary), "--melodee-preview", temp, *new], capture_output=True, text=True, timeout=300)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
            self.assertIn("MELODEE_PREVIEW pages=%d text_issues=0 control_breaks=0" % len(new), done.stdout)
        source = (ROOT / "src/melodee/tools.cpp").read_text()
        for name in cut:
            self.assertNotIn('{"%s", ' % name, source)
        self.assertFalse((ROOT / "src/melodee/pages/patterns_page.cpp").exists())

    def test_overview_through_the_shell(self):
        """Found OS 0.10, the Mixer's OVERVIEW (settled by Worn PK, 2026-11-30): the page at power-on, after a project
        opens and after START; the hold + / hold - ladder; the pads picking tracks and flipping the half, PAD BANK, SEQ
        held; the plain knobs changing nothing; B1-B3 to the strips; its cells drawn against pattern_holds. Found OS 0.10.35:
        SHIFT + K1 KEY, K2 SCALE, K3 TEMPO of the sequence in hand, each one undo; COPY of the selected track's part of the
        sequence in hand into the sequence a pad names; ERASE held + pad erasing its part of one (src/melodee/overview_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-overview-check"], capture_output=True, text=True, timeout=180)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_OVERVIEW_CHECK checks=\d+ failed=0")

    def test_overview_previews(self):
        """Found OS 0.10, the OVERVIEW's previews (the mockup's screen 2): tracks 1-8, 9-16, a new project's empty tracks,
        and the longest names it draws, every string inside its box and every control where the rules want it."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        names = ["overview", "overviewhalf", "overviewempty", "overviewlong", "overviewmuted", "overviewcopy", "overviewerase", "overviewshift"]
        with tempfile.TemporaryDirectory() as temp:
            done = subprocess.run([str(binary), "--melodee-preview", temp, *names], capture_output=True, text=True, timeout=300)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
            self.assertIn("MELODEE_PREVIEW pages=%d text_issues=0 control_breaks=0" % len(names), done.stdout)

    def test_song_blocks_through_the_shell(self):
        """Found OS 0.10.10, Stage 3a (the Sequences and Song mockup's screen 6, settled by Worn PK, 2026-11-29): the Song as
        blocks through the shell, listening to the engine: each control and its undo (a pad, INSERT, K1, K2, MOVE, COPY,
        ERASE, LOOP, PAD BANK, EXPORT), the lanes laid out from the blocks, every note heard in its block at its sequence's
        tempo and nothing from a track muted there, the file, an older song read as blocks or opened empty with the
        original kept. Found OS 0.10.21, Stage 3b (settled 2026-12-02 and 2026-12-06): K2 x1 to x10, LOOP held and the
        encoder over several blocks, MUTE held muting a track in the picked block's sequence, punch-in FX kept with their
        block through every edit and the file, older files' song punches converted (src/melodee/song_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-song-check"], capture_output=True, text=True, timeout=300)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_SONG_CHECK checks=\d+ failed=0")

    def test_song_marks_read_on_every_palette(self):
        """Found OS 0.10.21, Stage 3b: Song's punch-in FX amber and its loop blue in every palette Settings offers
        (ui/palettes.h, written by tools/gen_palettes.py MARKS): each reads as a mark on its ground (3:1, WCAG's for
        graphics), the FX tag's label in the better of BG and TEXT reads on the amber (4.5:1), and the LOOP chip's, always
        BG, on the blue; ui/tokens.h picks the FX label the same way. The header is what the script writes."""
        import re
        spec = (ROOT / "src/melodee/ui/palettes.h").read_text()

        def lum(hexv):
            def lin(u):
                u /= 255
                return u / 12.92 if u <= 0.04045 else ((u + 0.055) / 1.055) ** 2.4
            v = int(hexv, 16)
            return 0.2126 * lin(v >> 16 & 255) + 0.7152 * lin(v >> 8 & 255) + 0.0722 * lin(v & 255)

        def ratio(a, b):
            x, y = lum(a), lum(b)
            return (max(x, y) + 0.05) / (min(x, y) + 0.05)
        lines = spec.splitlines()
        seen = 0
        for i, line in enumerate(lines):
            m = re.match(r'\s+\{"([^"]+)", 0x', line)
            if not m:
                continue
            seen += 1
            v = re.findall(r"0x([0-9A-F]{6})", line)
            bg, text = v[0], v[6]
            # Found OS 0.10.24: the line ends with a comma, the opposites on the next line (test_opposites_are_fitted below)
            marks = re.match(r"\s+(true|false), -?\d+, 0x([0-9A-F]{6}), 0x([0-9A-F]{6}),$", lines[i + 4])
            self.assertIsNotNone(marks, m.group(1))
            fx, looping = marks.group(2), marks.group(3)
            self.assertGreaterEqual(ratio(fx, bg), 3.0, m.group(1) + " FX on BG")
            self.assertGreaterEqual(max(ratio(fx, bg), ratio(fx, text)), 4.5, m.group(1) + " FX's label")
            self.assertGreaterEqual(ratio(looping, bg), 4.5, m.group(1) + " LOOP's chip label (BG) on the blue")
        self.assertEqual(seen, 4)
        tokens = (ROOT / "src/melodee/ui/tokens.h").read_text()
        self.assertIn("colour::on_fx = ratio(p.fx, p.bg) >= ratio(p.fx, p.text) ? colour::bg : colour::text;", tokens)
        with tempfile.TemporaryDirectory() as temp:
            import shutil
            copy = Path(temp) / "found"
            (copy / "tools").mkdir(parents=True)
            (copy / "src/melodee/ui").mkdir(parents=True)
            shutil.copy(ROOT / "tools/gen_palettes.py", copy / "tools")
            shutil.copy(ROOT / "src/melodee/ui/shades.h", copy / "src/melodee/ui")
            subprocess.run([sys.executable, str(copy / "tools/gen_palettes.py")], check=True, capture_output=True, timeout=120)
            self.assertEqual((copy / "src/melodee/ui/palettes.h").read_text(), spec, "palettes.h is what tools/gen_palettes.py writes")

    def test_opposites_are_fitted(self):
        """Found OS 0.10.24, Fix (mockups/fix-roll, settled by Worn PK 2026-12-06: "fitted and hatched"): a note out of the
        key on Roll is filled in its track's opposite (ui/palettes.h, written by tools/gen_palettes.py fit_opposite). In
        every palette Settings offers, each of the 16 opposites reads on Roll's rows, PANEL (in the key) and RAISED (out of
        it), at 4.0:1 or more, and stands within 0.15 of its own track color's contrast on each. A plain hue flip fails
        this (CANDY track 13's is 1.44:1), which this test shows too, so it holds the fit, not just the flip."""
        import colorsys
        import re
        spec = (ROOT / "src/melodee/ui/palettes.h").read_text()

        def lum(v):
            def lin(u):
                u /= 255
                return u / 12.92 if u <= 0.04045 else ((u + 0.055) / 1.055) ** 2.4
            return 0.2126 * lin(v >> 16 & 255) + 0.7152 * lin(v >> 8 & 255) + 0.0722 * lin(v & 255)

        def ratio(a, b):
            x, y = lum(a), lum(b)
            return (max(x, y) + 0.05) / (min(x, y) + 0.05)

        def fits(opposite, track, rows):
            return all(ratio(opposite, g) >= 4.0 and abs(ratio(opposite, g) - ratio(track, g)) <= 0.15 for g in rows)
        lines = spec.splitlines()
        seen = {}
        for i, line in enumerate(lines):
            m = re.match(r'\s+\{"([^"]+)", 0x', line)
            if not m:
                continue
            v = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{6})", line)]
            panel, raised = v[1], v[3]
            tracks = [int(x, 16) for x in re.findall(r"\{0x([0-9A-F]{6}),", lines[i + 1])]
            opposite = re.match(r"\s+\{\{((?:0x[0-9A-F]{6}, ){15}0x[0-9A-F]{6})\}\}\},$", lines[i + 5])
            self.assertIsNotNone(opposite, m.group(1) + ": 16 opposites on the line after FX and LOOPING")
            opposites = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{6})", opposite.group(1))]
            self.assertEqual(len(tracks), 16, m.group(1))
            for n, (o, t) in enumerate(zip(opposites, tracks)):
                self.assertTrue(fits(o, t, (panel, raised)), "%s track %d: opposite #%06X (%.2f, %.2f) against its track #%06X (%.2f, %.2f)" % (
                    m.group(1), n + 1, o, ratio(o, panel), ratio(o, raised), t, ratio(t, panel), ratio(t, raised)))
            seen[m.group(1)] = (panel, raised, tracks)
        self.assertEqual(sorted(seen), ["CANDY", "NEON", "PAPER", "PHOS HI"])
        # The plain flip, the hue turned with its HLS lightness kept, fails the same bounds: CANDY track 11 at 1.02:1
        # (Found OS 0.10.32, the Logic template's colors: Synth Bass's indigo flips to a pale lime; with the 11-25 colors
        # it was track 13 at 1.44:1).
        panel, raised, tracks = seen["CANDY"]
        hh, ll, ss = colorsys.rgb_to_hls(*((tracks[10] >> k & 255) / 255 for k in (16, 8, 0)))
        r, g, b = (round(x * 255) for x in colorsys.hls_to_rgb((hh + 0.5) % 1, ll, ss))
        flip = r << 16 | g << 8 | b
        self.assertFalse(fits(flip, tracks[10], (panel, raised)), "CANDY track 11's plain flip #%06X would pass" % flip)
        self.assertLess(min(ratio(flip, panel), ratio(flip, raised)), 1.5)

    def test_chops_stay_in_the_project(self):
        """Found OS 0.10.10 (Worn PK, 2026-12-01: "Sample chops should only exist within the project and not affect the main
        sample"): a WAV chopped before read once, chopped again and saved, its SHA-256 unchanged then and a moment after,
        the chop back from the project, another project seeing the WAV's, an MPC 3 export's copy given the project's; Found OS
        0.10.34: TO PADS from the chopped pad's bank, on through the later banks, then from A01; 0.10.35: Chop's chip and TO
        PADS sheet against where TO PADS lays the slices, Trim Sample's name keeping its tempo and key, and the browser's
        delete of a file only undo holds (src/melodee/chop_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-chop-check"], capture_output=True, text=True, timeout=300)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_CHOP_CHECK checks=\d+ failed=0")
        for name in ("src/melodee/shell/chop_mode.cpp", "src/melodee/shell/lights.cpp", "src/melodee/shell/context.cpp"):
            self.assertNotIn("write_mpc_slices", (ROOT / name).read_text(), name + " writes into a sample's WAV file")

    def test_track_template_swap_and_stems(self):
        """Found OS 0.10.32 (Worn PK, 2026-12-11: "Yes, all three"): a new project's tracks 1 to 14 his Live 3 and Logic
        template, named and empty, their types opening on the one each is for and keeping the name; Clear Track leaving one
        named and empty; a plug-in track swapped to a keygroup from the picker's B3 with its notes, name, layout and strip,
        CANCEL and undo bringing it back; the Export wheel's four, the stems first; 24-bit stems with a peak past full
        scale reported (src/melodee/template_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-template-check"], capture_output=True, text=True, timeout=300)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_TEMPLATE_CHECK checks=\d+ failed=0")

    def test_sample_key(self):
        """Found OS 0.10.33, a sample's key (roadmap item 8; mockups/sample-key, Worn PK 2026-12-12: "All eight fine"): his
        46 named samples and the placeholders read from their names, the press's move by the notes, TUNE's line and SHIFT
        row, SHIFT + B3 on a chop's pads with one undo and its refusals, SHIFT + K1 KEY and SHIFT + K2 BPM, a take's folder
        and number by TIME ZONE, a take's name filled in as the project is saved (and when not), a renamed take found
        again, and the project file's SKEY with an older build's file. Found OS 0.10.34: the press locking the tempo (WARP Seq,
        the pad marked to stretch the Tones way, PMAT), its refusals in order, whole BPM 55 to 182 and ERASE + K2, one-step
        recording, and a take's name following later changes. Found OS 0.10.35: trimmed, extracted and saved samples' names
        keeping their tempo and key, SHIFT + B3 on every page of a kit pad's Stage, leaving Record ending the take, and every
        file Found OS made following a hand's key and tempo (src/melodee/key_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-key-check"], capture_output=True, text=True, timeout=300)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_KEY_CHECK checks=\d+ failed=0")

    def test_fix_on_roll(self):
        """Found OS 0.10.24, Fix's first build (mockups/fix-roll, settled by Worn PK 2026-12-06): finding and fixing one note
        on Roll, through the shell as a hand plays it, listening to the engine (src/melodee/fix_check.cpp): K3 PITCH a step
        in the sequence's key (B3 up is C4, C4 down is A#3 in C minor), SHIFT + K3 a semitone, each turn one undo; marked
        notes stepping in the key on K3 and SHIFT + the encoder, a semitone on SHIFT + K3, a move off 0..127 refused; a
        kit's K3 still CHANCE; CHANCE on ROLL again + SHIFT + K3; the note the wheel lands on and a pitch move heard once;
        a settings file that saved Follow Off opens on Page, Follow kept as roll_follow; the catch mid-pass, at the wrap,
        on a kit, with no notes and at the press's place; the page drawn, B3 in the opposite and hatched, the rows RAISED
        out of the key. And the three previews of it draw clean. Found OS 0.10.25, Fix's second build: a Render chord
        recorded as played (18 ticks late stays 18 ticks late with Rec quantize on, one chord number); a chord as one
        element (the wheel once, Minus / Plus inside, K1 to K3, NUDGE, ERASE and the pull on all of it, each one undo);
        ROLL again's STRUM and DIRECTION re-timing it from where it starts with its velocities kept; CHRD in the file;
        Double Seq and a paste leaving no number on two chords. And its three previews draw clean in every face. Found OS
        0.10.27, Fix's rows: the rows centered on a chord the encoder or a catch lands on, onto each chord that starts off
        them while it plays, onto the notes when the steps in view change; Minus / Plus moving the rows, never the notes;
        12 rows, every semitone, always (the fold was built and taken out the same day, Worn PK), a chord taller than them
        shown from the cursor's note toward its middle; a kit's rows as they were. And rollchordfit draws clean in every
        face. Found OS 0.10.28, Fix's third build: SHIFT on Roll is B1 TAKE, B3 REDO BAR; TAKE's TIGHTEN, EVEN and LENGTH
        heard as they turn, kept by TAKE again as one undo or put back when left (TAKE NOT KEPT), on the marked notes
        alone, a chord moved on its first note, a kit lane's hit inside its lane; REDO BAR armed on the cursor's bar, BARS
        1, 2 or 4 as fit, a bar of count-in (the last bar's from bar 1) then the bars looped, a silent pass erasing
        nothing, the newest pass with notes kept, a kit's pads played alone replaced, STOP keeping it as one undo, REDO
        BAR again or leaving ending it. And its five previews draw clean in every face. Found OS 0.10.29 (Worn PK testing
        0.10.28, step 7): a kit's Roll eight pads at a time, A01 at the bottom up to H16, each row named by its pad, the rows
        following the cursor a pad from the edge and stopping at the ends, minus / plus between A01 and H16; a melody track
        and a 16 Levels lane still 12 rows. And rollkit and rollkitup draw clean in every face."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-fix-check"], capture_output=True, text=True, timeout=300)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_FIX_CHECK checks=\d+ failed=0")
        names = ["rollkeylock", "rollcaught", "rollpitch", "rollmarksedge", "rollchord", "rollchordinside", "rollchordstrum",
                 "rollchordfit", "rolltake", "rolltakekit", "rollredoarmed", "rollredopass", "rollredokit", "rollkit", "rollkitup"]
        with tempfile.TemporaryDirectory() as temp:
            done = subprocess.run([str(binary), "--melodee-preview", temp, *names], capture_output=True, text=True, timeout=300)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
            self.assertIn("MELODEE_PREVIEW pages=%d text_issues=0 control_breaks=0" % len(names), done.stdout)
            # Found OS 0.10.28: TAKE's and REDO BAR's headers, bars and lines fit in every face too
            chords = ["rollchord", "rollchordinside", "rollchordstrum", "rollchordfit", "rolltake", "rolltakekit", "rollredoarmed",
                      "rollredopass", "rollredokit", "rollkit", "rollkitup"]  # Found OS 0.10.29: a kit's pad names too
            for face in range(9):  # Found OS 0.10.25: the chord headers fit in every one of Settings' faces
                done = subprocess.run([str(binary), "--melodee-preview", temp, *chords], capture_output=True, text=True, timeout=300,
                                      env=dict(os.environ, MELODEE_FONT=str(face)))
                self.assertEqual(done.returncode, 0, "face %d: " % face + done.stdout + done.stderr)
                self.assertIn("MELODEE_PREVIEW pages=%d text_issues=0 control_breaks=0" % len(chords), done.stdout, "face %d" % face)

    def test_song_screens_previews(self):
        """Found OS 0.10.10, the Song as blocks (the mockup's screen 6): its previews draw with every string inside its box
        and every control where the rules want it; Melodee's clip-lane previews are gone. Found OS 0.10.21, Stage 3b
        (mockups/song-3b): the FX tag and outline, the loop's chip and bar, MUTE held, a block saved at x15; and Melodee's
        clip-lane page, its jobs, JAMS and jam capture are gone from the source. This REVERSES what 0.10.10's version
        asserted, that the clip-lane page stayed in src/melodee/pages/song_page.cpp reached from nothing (Stage 3a left it
        for 3b to take out)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        cut = ["songzoom", "songclip", "songtempo", "songtempoadd"]
        new = ["song", "songpicked", "songmove", "songplaying", "songshift", "songempty", "songnames", "songnameswide", "songexport",
               "songfx", "songfxpicked", "songfxnames", "songloop", "songloopfx", "songmute", "songrepeatsover"]
        with tempfile.TemporaryDirectory() as temp:
            for name in cut:
                done = subprocess.run([str(binary), "--melodee-preview", temp, name], capture_output=True, text=True, timeout=120)
                self.assertNotEqual(done.returncode, 0, name + " is still a preview")
            done = subprocess.run([str(binary), "--melodee-preview", temp, *new], capture_output=True, text=True, timeout=300)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
            self.assertIn("MELODEE_PREVIEW pages=%d text_issues=0 control_breaks=0" % len(new), done.stdout)
        import re
        sources = {p: p.read_text() for p in (ROOT / "src/melodee").rglob("*.cpp")}
        sources.update({p: p.read_text() for p in (ROOT / "src/melodee").rglob("*.h")})
        sources.update({p: p.read_text() for p in (ROOT / "core/src/melodee").rglob("*.h")})
        sources.update({p: p.read_text() for p in (ROOT / "core/src/melodee").rglob("*.cpp")})
        for gone in ("src/melodee/pages/song_page.cpp", "src/melodee/shell/jam_jobs.cpp", "core/src/melodee/model/jam_log.h"):
            self.assertFalse((ROOT / gone).exists(), gone)
        for word in (r"song_lanes_page", r"\bJamList\b", r"\bJamLog\b", r"\bjam_tick\b", r"\bwrite_jams\b", r"\bread_jams\b", r"\bjam_sheet\b",
                     r"\bsong_zoom\b", r"\bsong_view\b", r"\brecord_launch\b", r"CopyHere::Clip\b", r"Kind::SongZoom\b", r"Kind::Jam(From|To)\b"):
            found = [str(p.relative_to(ROOT)) for p, text in sources.items() if re.search(word, text)]
            self.assertEqual(found, [], word)
        self.assertIn("case PageId::Song: return song_page;", (ROOT / "src/melodee/pages/pages.cpp").read_text())
        self.assertIn("const PageSpec song_page {", (ROOT / "src/melodee/pages/song_blocks_page.cpp").read_text())
        self.assertIn("void draw_song_export(", (ROOT / "src/melodee/pages/song_export_sheet.cpp").read_text())

    def test_kits_through_the_shell(self):
        """Drum and Sample kits (Worn PK, 2026-11-28): the kind in the file and an older project's kits, each kind's
        browser and one push loading a kit whole with its map, the kit's Stage by kind, held SAMPLE sounding a pad, and
        the held punch-ins filling the screen (src/melodee/kit_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-kit-check"], capture_output=True, text=True, timeout=180)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_KIT_CHECK checks=\d+ failed=0")

    def test_pad_fx_through_the_shell(self):
        """Pad FX's TIME and TONE (Worn PK, 2026-11-29): pad pressure never touching a punch-in (pressed hard, then soft,
        K3's amount exactly, nothing sent), the banks and the wheel, settings and kept punches through the file, an older
        project written by Found OS 0.9.1 opening on TIME, one written by 0.9.2 opening with Cassette's WOBBLE at its start and
        its kept Vinyl unplayed, every string fitting (src/melodee/padfx_check.cpp)."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-padfx-check"], capture_output=True, text=True, timeout=300, cwd=str(ROOT))
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        self.assertRegex(done.stdout, r"MELODEE_PADFX_CHECK checks=\d+ failed=0")

    def test_pad_fx_fixture_is_the_mockups_knobs(self):
        """tests/fixtures/pad_fx_knobs.json is the Pad FX mockup's knobs.json, byte for byte (one source: copy it again
        when the mockup changes). Where the mockup's folder is not beside the repo (the build's container), skipped."""
        mockup = ROOT.parent / "mockups/pad-fx/make/knobs.json"
        if not mockup.exists():
            self.skipTest("the mockup's folder is not here")
        self.assertEqual((ROOT / "tests/fixtures/pad_fx_knobs.json").read_bytes(), mockup.read_bytes())

    def test_pad_fx_knobs_match_the_mockup(self):
        """Each of the 24 punch-ins as the app's cards show it (--melodee-padfx-table) against the mockup's knobs.json:
        bank, pad, name; each knob's label, start value and unit, its gauge there, and its range (a range's two ends, or
        a choice knob's every choice in order). Settings fill K1 first, the amount is K3."""
        import json, re
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        done = subprocess.run([str(binary), "--melodee-padfx-table"], capture_output=True, text=True, timeout=60)
        self.assertEqual(done.returncode, 0, done.stderr)
        table = [json.loads(line) for line in done.stdout.splitlines() if line.startswith("{")]
        spec = json.loads((ROOT / "tests/fixtures/pad_fx_knobs.json").read_text())
        wanted = [(bank["name"], punch) for bank in spec["banks"] for punch in bank["punches"]]
        self.assertEqual(len(table), 24)
        self.assertEqual(len(wanted), 24)
        ends = re.compile(r"([-+]?\d[\d./]*D?T?|None)\s*(?:%|Hz|kHz|dB)?\s+(?:down\s+)?to\s+([-+]?\d[\d./]*D?T?)")
        knobs = ranged = 0
        unranged = []
        for got, (bank, want) in zip(table, wanted):
            where = f"{bank} pad {want['pad']} {want['name']}"
            self.assertEqual((got["bank"], got["pad"], got["name"], got["on_pad"]), (bank, want["pad"], want["name"], 1), where)
            labels = [k["label"] if k else None for k in got["knobs"]]
            self.assertTrue(labels[1] is None or labels[0] is not None, where + ": settings fill K1 first")
            self.assertIn(labels[2], ("MIX", "SEND", "WEAR", None), where + ": K3 the amount")
            for n, (g, w) in enumerate(zip(got["knobs"], want["knobs"])):
                if w is None:
                    self.assertIsNone(g, f"{where} K{n + 1}: none in the mockup")
                    continue
                knobs += 1
                what = f"{where} K{n + 1} {w['label']}"
                self.assertIsNotNone(g, what)
                self.assertEqual((g["label"], g["value"], g["unit"]), (w["label"], w["value"], w["unit"]), what)
                self.assertLessEqual(abs(g["fill"] - w["fill"]), 0.01, what + ": the gauge at its start")
                # The range, in the mockup's words: what it starts at is the value's check above; "A beat" is the card's 1 beat.
                words = w["range"].split(", from ")[0].replace("A beat", "1 beat")
                plain = re.sub(r"\([^)]*\)", "", words)
                choices = [c["value"] for c in g["choices"]]
                found = ends.search(plain)
                if found:
                    least, most = (choices[0], choices[-1]) if choices else (g["least"]["value"], g["most"]["value"])
                    self.assertEqual((least, most), (found.group(1), found.group(2)), what + ": its ends")
                    ranged += 1
                elif "more to write" in words: # Trance Gate's PATTERN, Shuffle's ORDER: today's (A) and three more (pick 15, accepted)
                    self.assertEqual(choices, ["A", "B", "C", "D"], what)
                    ranged += 1
                elif choices:
                    at = 0
                    for c in choices:
                        i = words.find(c, at)
                        self.assertGreaterEqual(i, 0, f"{what}: {c} where the mockup lists them ({w['range']})")
                        at = i + len(c)
                    ranged += 1
                else:
                    unranged.append(what)
        self.assertEqual(knobs, 58)  # Found OS 0.9.3: Vinyl's three out, Cassette's WOBBLE and Reverb's three in
        self.assertEqual(ranged, 57)
        self.assertEqual(unranged, ["TONE pad 8 Cassette K3 WEAR"]) # "How worn ... 0% the dry": no range in words, its start checked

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

    def test_boot_intro_shows_the_quiet_house(self):
        """Found OS's boot intro since 1.0.1 (Worn PK, 2027-01-02: "that's the winner! build it out and include in the 1.0.1
        startup screen"): from the first frame Found over OS beside the house, and a gray line to Melodee; the wren lands on
        the roof, Frank's window turns and turns back, then Jackie's; then the credit screen, then the app, in every palette.
        None of Melodee's boot art is in the source (THIRD_PARTY.md, Boot art)."""
        ui = ROOT / "src/melodee/ui"
        # No Melodee art: its files are gone, nothing names its license or its maker, and the
        # intro is drawn, with no picture (a full-screen one, as the night city was, fails the boxes below).
        self.assertFalse((ui / "boot_logo.cpp").exists() or (ui / "boot_backdrop.cpp").exists(), "Melodee's boot art files")
        for path in sorted((ROOT / "src").rglob("*")):
            if path.is_file() and path.suffix in (".cpp", ".h"):
                text = path.read_text(errors="replace")
                for word in ("LicenseRef-Melodee-Logo", "LicenseRef-Melodee-Backdrop", "smallcutekitty", "boot_logo_png", "boot_backdrop_png"):
                    self.assertNotIn(word, text, f"{path.relative_to(ROOT)} names {word}")

        for name in ("boot.cpp", "house_art.h"):
            self.assertNotRegex((ui / name).read_text(), r"[A-Za-z0-9+/]{400}", f"{name}: no picture is packed into the intro: it is drawn")
        self.assertIn('"BUILT ON MELODEE BY KEREM KILI\\xc3\\x87"', (ui / "boot.cpp").read_text(), "the line to Melodee and its author")

        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        spec = (ui / "palettes.h").read_text()
        palettes = {m.group(1): m for m in re.finditer(r'\{"([A-Z ]+)", 0x([0-9A-F]{6}), (?:0x[0-9A-F]{6}, ){5}0x([0-9A-F]{6})', spec)}
        order = re.findall(r'\{"([A-Z ]+)", 0x', spec)
        hexrgb = lambda h: tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
        house, lit, dark = (0xFF, 0x87, 0xB9), (0xFF, 0xF6, 0xC8), (0x0A, 0x08, 0x14)
        hat, gold = (0xA6, 0xE3, 0x6B), (0xFF, 0xC4, 0x25) # Frank's hat, Jackie
        birds = {"NEON": (0x92, 0xAD, 0xFF), "PHOS HI": (0x92, 0xAD, 0xFF), "CANDY": (0x24, 0x5E, 0xB9), "PAPER": (0x31, 0x46, 0x9C)}
        boards = {"NEON": (0xFF, 0x7F, 0x6F), "PHOS HI": (0xFF, 0x7F, 0x6F), "CANDY": (0xBD, 0x22, 0x00), "PAPER": (0xB2, 0x3A, 0x2F)}
        # Left, right, top, bottom, as the drawing was approved.
        first, second, gray = (11, 173, 31, 94), (11, 86, 117, 180), (12, 222, 225, 235)
        bird, board = (207, 252, 22, 52), (158, 190, 136, 212)
        frank, jackie = (200, 245, 76, 117), (255, 301, 124, 165) # the two openings: x from, to, y from, to

        def box(rows, test, top=0, bottom=240, left=0, right=320):
            pts = [(x, y) for y in range(top, bottom) for x in range(left, right) if test(rows[y][x])]
            return (min(x for x, _ in pts), max(x for x, _ in pts), min(y for _, y in pts), max(y for _, y in pts)) if pts else None
        near = lambda a, b: a is not None and all(abs(m - n) <= 2 for m, n in zip(a, b))
        count = lambda rows, c, x0=0, x1=320, y0=0, y1=240: sum(1 for row in rows[y0:y1] for p in row[x0:x1] if p[:3] == c)
        within = lambda rows, c, o: count(rows, c, o[0], o[1], o[2], o[3])

        flight = list(range(100, 1201, 100))
        times = sorted({0, 1300, 1463, 1526, 2000, 2611, 2900, 3063, 3600, 4211, 4900, 5000, 6900, 7400} | set(flight))
        for name in order:
            bg, ink = hexrgb(palettes[name].group(2)), hexrgb(palettes[name].group(3))
            with tempfile.TemporaryDirectory() as temp:
                env = dict(os.environ, MELODEE_PALETTE=str(order.index(name)))
                done = subprocess.run([str(binary), "--melodee-boot", temp, ",".join(map(str, times))], capture_output=True, text=True,
                                      timeout=120, env=env)
                self.assertEqual(done.returncode, 0, done.stderr)
                self.assertIn("intro_ms=7000", done.stdout)
                f = {t: rgba((Path(temp) / f"boot-at-{t}.png").read_bytes())[2] for t in times}
            drawn = lambda p: p[:3] != bg
            # The first frame has it all but the wren, and the words and the house never move.
            still = lambda t: [row[:200] for row in f[t][60:]] + [row[302:] for row in f[t][60:]]
            for t in [t for t in times if t < 5000]:
                self.assertEqual(still(t), still(0), f"{name} {t} ms: the words, the board and the foot stand still")
            self.assertTrue(near(box(f[0], drawn, 0, 105, 0, 180), first) and near(box(f[0], drawn, 105, 200, 0, 150), second),
                            f"{name}: Found over OS {box(f[0], drawn, 0, 105, 0, 180)} {box(f[0], drawn, 105, 200, 0, 150)}")
            self.assertGreater(count(f[0], ink, 0, 180, 0, 200), 300, f"{name}: the word in the palette's text color")
            self.assertEqual({f[0][60][x][:3] for x in range(17, 19)}, {bg}, f"{name}: outline letters, the ground inside them")
            self.assertTrue(near(box(f[0], drawn, 218), gray) and count(f[0], ink, 0, 320, 214) == 0, f"{name}: the line to Melodee, in gray {box(f[0], drawn, 218)}")
            self.assertGreater(count(f[0], house), 5000, f"{name}: the house in Found OS's pink")
            self.assertTrue(near(box(f[0], lambda p: p[:3] == boards[name], 100, 212, 150, 191), board), f"{name}: KB's board {box(f[0], lambda p: p[:3] == boards[name], 100, 212, 150, 191)}")
            self.assertGreater(count(f[0], bg, 168, 182, 155, 190), 60, f"{name}: the drum hit cut into the board")
            self.assertEqual(count(f[0], birds[name]), 0, f"{name}: no wren yet")
            # The wren: in from the right, never on the words, and down on the roof.
            self.assertGreater(box(f[200], lambda p: p[:3] == birds[name])[0], 270, f"{name}: she comes in from the right")
            for t in flight:
                seen = box(f[t], lambda p: p[:3] == birds[name])
                if seen: self.assertTrue(seen[0] > 180 and seen[3] <= 55, f"{name} {t} ms: clear of the words and the windows {seen}")
            for t in (1300, 2000, 4900):
                seen = box(f[t], lambda p: p[:3] == birds[name])
                self.assertTrue(near(seen, bird), f"{name} {t} ms: on the roof {seen}")
            # The windows: each there, turned, and back as it was; never both.
            whole = {"frank": within(f[0], lit, frank), "jackie": within(f[0], lit, jackie)}
            self.assertTrue(whole["frank"] > 1200 and whole["jackie"] > 1200, f"{name}: both windows lit {whole}")
            for t in (1300, 2900, 3600, 4900): self.assertEqual(within(f[t], lit, frank), whole["frank"], f"{name} {t} ms: Frank's window shut")
            for t in (1300, 2000, 2900, 4900): self.assertEqual(within(f[t], lit, jackie), whole["jackie"], f"{name} {t} ms: Jackie's window shut")
            self.assertTrue(within(f[2000], hat, frank) > 200 and within(f[2000], lit, frank) == 0, f"{name} 2 s: Frank")
            self.assertTrue(within(f[3600], gold, jackie) > 200 and within(f[3600], lit, jackie) == 0, f"{name} 3.6 s: Jackie")
            for t, color, opening in ((2000, hat, frank), (3600, gold, jackie)):
                self.assertEqual(count(f[t], color), within(f[t], color, opening), f"{name} {t} ms: cut to the opening")
            for t, shape, opening in ((1463, lit, frank), (2611, hat, frank), (3063, lit, jackie), (4211, gold, jackie)):
                part = within(f[t], shape, opening) # halfway round
                self.assertTrue(0 < part and within(f[t], dark, opening) > 500, f"{name} {t} ms: halfway round, dark behind")
            self.assertEqual(within(f[1526], lit, frank) + within(f[1526], hat, frank), 0, f"{name} 1.526 s: edge on, the opening alone")
            # The credit screen, as it was, with Sample Found's mark; then the app.
            self.assertTrue(near(box(f[5000], lambda p: p[:3] == ink, 0, 99), (18, 279, 31, 79)) and 0 < count(f[5000], house) < 1000,
                            f"{name} 5 s: the credit screen, the mark and Sample Found {box(f[5000], lambda p: p[:3] == ink, 0, 99)}")
            self.assertEqual(f[6900], f[5000], f"{name}: the credit screen holds for two seconds")
            words = box(f[5000], lambda p: p[:3] == ink, 145, 207)
            self.assertTrue(words and words[0] >= 12 and words[1] < 308, f"{name} 5 s: WORN PK's two handles {words}")
            self.assertEqual(count(f[7400], house), 0, f"{name} 7.4 s: the intro has faded out over the app")

        def run(where, *args, **env):
            done = subprocess.run([str(binary), "--melodee-boot", where, *args], capture_output=True, text=True, timeout=120, env=dict(os.environ, **env))
            self.assertEqual(done.returncode, 0, done.stderr)
        # A press at any moment, mid-flight and mid-turn: what shows fades out over the app in 350 ms.
        for at in (0, 600, 1463, 3600, 5500):
            with tempfile.TemporaryDirectory() as temp:
                times = [at, at + 175, at + 350]
                run(temp, ",".join(map(str, times)), MELODEE_BOOT_SKIP=str(at))
                whole, half, gone = [rgba((Path(temp) / f"boot-at-{t}.png").read_bytes())[2] for t in times]
                run(temp, f"{at},9000")
                alone, app = [rgba((Path(temp) / f"boot-at-{t}.png").read_bytes())[2] for t in (at, 9000)]
            self.assertTrue(whole == alone and gone == app, f"a press at {at} ms fades what shows, then the app")
            off = max(abs(2 * h[c] - w[c] - g[c]) for rows in zip(whole, half, gone) for w, h, g in zip(*rows) for c in range(3))
            self.assertLessEqual(off, 6, f"a press at {at} ms: halfway, what showed then over the app, standing still")
        # Every frame is the clock's alone: the whole run, each drawn over the last, matches the same moments drawn on their own.
        with tempfile.TemporaryDirectory() as temp:
            run(temp)
            frames = (10, 20, 30, 36, 44, 60, 78, 95, 110, 127, 140, 160)
            run(temp, ",".join(str(n * 33) for n in frames))
            for n in frames:
                self.assertEqual((Path(temp) / f"boot-{n:03d}.png").read_bytes(), (Path(temp) / f"boot-at-{n * 33}.png").read_bytes(), f"frame {n}, {n * 33} ms")

    def test_franks_drums(self):
        """Found OS 0.10.45 (Worn PK, 2027-01-01: "I want all kits to look the same across all devices. Let's follow what was
        used for the FM-1"): Frank's page draws Kick, Snare, Hats and Ghosts in Frank x FM-1's own colors for that
        ground, exactly. Each bar reads on the page's ground."""
        spec = (ROOT / "src/melodee/ui/palettes.h").read_text()
        rows = [(name, [int(v, 16) for v in re.findall(r"0x([0-9A-F]{6})", row)])
                for row, name in re.findall(r"\{\{((?:0x[0-9A-F]{6}, ){3}0x[0-9A-F]{6})\}\}, // ([A-Z ]+)", spec)]
        bright, dark = [0xFF7F6F, 0x92ADFF, 0xA6E36B, 0x52DDF0], [0xBD2200, 0x245EB9, 0x336D03, 0x066888]
        printed = [0xB23A2F, 0x31469C, 0x4F7D14, 0x1F7A86]
        self.assertEqual(rows, [("NEON", bright), ("PHOS HI", bright), ("CANDY", dark), ("PAPER", printed)])
        def light(c):
            lin = [v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in ((c >> s & 255) / 255 for s in (16, 8, 0))]
            return 0.2126 * lin[0] + 0.7152 * lin[1] + 0.0722 * lin[2]
        binary = ROOT / "build/foundos"
        for palette, (name, drums) in enumerate(rows):
            ground = int(re.search(r'"%s", 0x([0-9A-F]{6})' % name, spec).group(1), 16)
            for c in drums:
                a, b = sorted((light(ground) + 0.05, light(c) + 0.05))
                self.assertGreaterEqual(b / a, 4.0, "#%06X on %s's ground" % (c, name))
            if not binary.exists():
                continue
            with tempfile.TemporaryDirectory() as temp:
                done = subprocess.run([str(binary), "--melodee-preview", temp, "generate"], capture_output=True, text=True, timeout=60,
                                      env=dict(os.environ, MELODEE_PALETTE=str(palette)))
                self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
                pixels = rgba((Path(temp) / "generate.png").read_bytes())[2]
            for n, c in enumerate(drums): # its own lane, 26 px each from y 82, past the labels
                count = sum(1 for y in range(83 + 26 * n, 107 + 26 * n) for x in range(62, 320) if pixels[y][x][:3] == (c >> 16, c >> 8 & 255, c & 255))
                self.assertGreater(count, 20, "%s, drum %d: %d pixels in its color" % (name, n, count))
            # The same four on the kit's own page, where each pad's role is a chip: Hats' three pads, Ghosts' two.
            with tempfile.TemporaryDirectory() as temp:
                done = subprocess.run([str(binary), "--melodee-preview", temp, "generatesample"], capture_output=True, text=True, timeout=60,
                                      env=dict(os.environ, MELODEE_PALETTE=str(palette)))
                self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
                pixels = rgba((Path(temp) / "generatesample.png").read_bytes())[2]
            ink = int(re.search(r'"%s", (?:0x[0-9A-F]{6}, ){6}0x([0-9A-F]{6})' % name, spec).group(1), 16)
            tint = 0.35 if name in ("CANDY", "PAPER") else 0
            for n, c in enumerate(drums[1:], 1): # Kick's is the pad in hand, its chip the ground's
                want = [(c >> s & 255) + tint * ((ink >> s & 255) - (c >> s & 255)) for s in (16, 8, 0)]
                count = sum(1 for row in pixels[44:188] for px in row if all(abs(px[k] - want[k]) <= 1.01 for k in range(3)))
                self.assertGreater(count, 150, "%s, drum %d: %d pixels of its chip" % (name, n, count))

    def test_headphone_correction(self):
        """Found OS 0.10.14, the headphone correction (Worn PK, 2026-12-01 and 2026-12-05; src/melodee/shell/headphone_eq.h):
        AutoEQ's parametric text read strictly, his two HD 6XX files among it, a profile that would add level refused,
        the sound measured against the profile's own sums at 44.1, 48 and 96 kHz, untouched while not heard, the fades,
        FoundOS/Headphones as the page lists it, and every filter the reader takes pushed to its limits, as the effects
        are (CLAUDE.md: no effect may run away) (tests/found_headphones.cpp)."""
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "found_headphones"
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "src"),
                            str(ROOT / "tests/found_headphones.cpp"), "-o", str(binary)], check=True)
            result = subprocess.run([str(binary)], capture_output=True, text=True, timeout=300)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertIn("headphones ok", result.stdout)

    def test_headphones_only_in_the_headphones(self):
        """Found OS 0.10.14: the correction runs on the jacks' block alone, after the engine (exports, stems, resamples and
        the Looper are made before it) and after USB-C has its copy of the mix, and only with headphones in and line out
        empty (line out plays the same signal; with headphones in, the speaker is off). Nothing else runs it."""
        app = (ROOT / "src/melodee/melodee_app.cpp").read_text()
        render = app[app.index("void MelodeeApp::render("):app.index("void MelodeeApp::surface(")]
        self.assertIn("session().plugged(Jack::Headphones) == 1 && session().plugged(Jack::LineOut) != 1", render)
        self.assertLess(render.index("host.render("), render.index("headphone_out.process("))
        self.assertLess(render.index("usb_block = output"), render.index("headphone_out.process("))
        self.assertIn("usb_full || usb_copied ? &usb_block", (ROOT / "src/melodee/melodee_app.h").read_text())
        runs = [str(p.relative_to(ROOT)) for p in sorted((ROOT / "src").rglob("*.*")) + sorted((ROOT / "core/src").rglob("*.*"))
                if p.suffix in (".cpp", ".h") and "headphone_out.process(" in p.read_text(errors="ignore")]
        self.assertEqual(runs, ["src/melodee/melodee_app.cpp"])
        jack = app[app.index("void MelodeeApp::jack("):]
        jack = jack[:jack.index("\n}\n")]
        self.assertIn("input_route.service(hardware, plugged)", jack) # the speaker off with headphones in, as before

    def test_headphones_previews(self):
        """Found OS 0.10.14: the Headphones row on Settings' AUDIO with headphones in, then with line out in too (Off: line out
        in, in amber; the card On or Off), and the short notice as the phones go in, Worn PK's picks from
        mockups/headphones: every string inside its box, every control where the rules want it."""
        binary = ROOT / "build/foundos"
        if not binary.exists():
            self.skipTest("build/foundos not built")
        names = ["settingsheadphones", "settingsheadphoneslineout", "headphonesnotice", "settingsaudio"]
        with tempfile.TemporaryDirectory() as temp:
            done = subprocess.run([str(binary), "--melodee-preview", temp, *names], capture_output=True, text=True, timeout=300)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
            self.assertIn("MELODEE_PREVIEW pages=%d text_issues=0 control_breaks=0" % len(names), done.stdout)

    def test_headphones_on_the_web_page(self):
        """Found OS 0.10.15: the web page's HEADPHONES band and section, under the plug-ins (Worn PK, 2026-12-05: "I want
        to keep add-ins like this grouped together"; his pick A), its script and its routes, in the source and in the
        program built. 0.10.14-test went to the unit with the page's three files put back to 0.10.13's by a copy step
        and every test passing; this holds them."""
        static = ROOT / "src/melodee/web/static"
        page = (static / "device.html").read_text()
        self.assertLess(page.index('id="device"'), page.index('id="headphones-band"'))
        self.assertLess(page.index('id="headphones-band"'), page.index('id="headphones"'))
        for part in ('id="hp-drop"', 'id="hp-load"', 'id="hp-list"', "autoeq.app", "EqualizerAPO ParametricEq"):
            self.assertIn(part, page)
        script = (static / "app.js").read_text()
        for part in ('"/headphones"', '"/headphones?name="', '"/headphones/delete?file="', "hp.start();"):
            self.assertIn(part, script)
        self.assertIn(".hx2{", (static / "app.css").read_text())
        server = (ROOT / "src/melodee/web/web_app.cpp").read_text()
        for path in ('request.path == "/headphones")', 'request.path == "/headphones/delete")'):
            self.assertIn(path, server)
        binary = ROOT / "build/foundos"
        if binary.exists(): # the bundle keeps the page as it is: the program built carries the section and its script
            built = binary.read_bytes()
            for part in (b'id="headphones-band"', b'id="hp-drop"', b'"/headphones/delete?file="'):
                self.assertTrue(part in built, part.decode() + " is not in build/foundos") # not assertIn: it would print the program


if __name__ == "__main__":
    unittest.main()
