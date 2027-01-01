# SPDX-License-Identifier: AGPL-3.0-only
"""The release zip's autorun is signed, its files are checked and its boot
hands the melodee folder to the base's SD boot scripts. It is Found OS's: its
name, its start question, its README and its source address, with Melodee
by Kerem Kilic (Ellic Studio) credited as the origin (AGENTS.md, Credit)."""
import hashlib
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import make_release  # noqa: E402


@unittest.skipUnless((ROOT / "build/deps/rubik/OFL.txt").is_file(), "dependencies not fetched")
class ReleaseTests(unittest.TestCase):
    def collect(self):
        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "melodee"
            binary.write_bytes(b"\x7fELF not really")
            return make_release.collect(binary, "v0.1.0-alpha.1", "0123456789ab")

    def test_autorun_is_signed_and_starts_the_melodee_folder(self):
        files = self.collect()
        script, manifest = files["autorun/autorun.sh"].decode(), files["autorun/autorun.json"].decode()
        self.assertEqual(files["autorun/autorun.check"].decode(), make_release.base_device().autorun_check(manifest, script))
        self.assertIn('sd-boot.sh" "$D/melodee"', script)
        self.assertTrue(script.startswith("#!/bin/sh\n"))
        self.assertIn('"message": "Start Found OS?"', manifest)
        self.assertIn("# Found OS v0.1.0-alpha.1 for the MPC Sample", script)
        self.assertNotIn("Melodee", manifest)

    def test_checksums_cover_what_sd_worker_copies(self):
        files = self.collect()
        listed = {}
        for line in files["autorun/melodee/SHA256SUMS"].decode().splitlines():
            digest, name = line.split("  ")
            listed[name] = digest
        self.assertEqual(set(listed), {"sample-base", "restore-stock.sh", "sd-boot.sh", "sd-worker.sh"})
        for name, digest in listed.items():
            self.assertEqual(hashlib.sha256(files["autorun/melodee/" + name]).hexdigest(), digest)
        self.assertEqual(files["autorun/melodee/app"], b"melodee\n")

    def test_every_library_carries_its_license(self):
        files = self.collect()
        base = "autorun/melodee/licenses/"
        for name in ("zlib", "libpng", "jpeglib", "libwebp", "HarfBuzz", "SheenBidi", "LunaSVG", "PlutoVG", "FLAC", "libogg", "libvorbis"):
            text = files[f"{base}juce/{name}-LICENSE.txt"].decode("utf-8", "replace").lower()
            self.assertIn("copyright", text, name)
        self.assertIn(b"zlib", files[base + "JUCE.spdx.json"])
        runtime = files.get(base + "armhf-runtime/README.txt")
        if runtime is not None: # built with the plug-in support pack
            self.assertNotIn(b"Melodee", runtime)
            listed = [line.split()[0] for line in runtime.decode().splitlines() if line.startswith("  ")]
            self.assertEqual(len(listed), len(set(listed)), "each package once, with one version")

    def test_the_readme_s_links_are_the_release_s_own(self):
        text = self.collect()["autorun/melodee/README.txt"].decode()
        self.assertNotIn("/blob/main/", text)
        self.assertIn("/found-os/blob/v0.1.0-alpha.1/docs/GUIDE.md", text)
        self.assertIn("turn on Developer Mode", text[text.index("Install\n----"):text.index("Update\n---")])

    def test_nothing_private_ships(self):
        for name, data in self.collect().items():
            make_release.scan(name, data)
        self.assertIn(b"v0.1.0-alpha.1", self.collect()["autorun/melodee/README.txt"])

    def test_named_and_credited_as_found_os(self):
        self.assertEqual(make_release.zip_name("v0.1.0-alpha.1"), "Found-OS-MPC-Sample-v0.1.0-alpha.1.zip")
        self.assertEqual(make_release.SOURCE_URL, "https://github.com/samplefound/found-os")
        text = self.collect()["autorun/melodee/README.txt"].decode()
        self.assertTrue(text.startswith("Found OS v0.1.0-alpha.1 for the Akai MPC Sample\n"))
        self.assertIn("Source code: https://github.com/samplefound/found-os\n", text)
        self.assertIn("source commit 0123456789ab", text)
        self.assertNotIn("{", text)
        # Melodee is named as the origin and in its files' copyright, never as this app.
        self.assertIn("Found OS started from Melodee (https://github.com/keremimo/melodee-sample)\nby Kerem Kili", text)
        self.assertIn("(Ellic Studio)", text)
        named = [line for line in text.splitlines() if "Melodee" in line]
        self.assertEqual(named, ["A Melodee release zip on the card, or sent from the web page, is never",
                                 "Found OS started from Melodee (https://github.com/keremimo/melodee-sample)",
                                 "and has been changed by Sample Found from there. It is not Melodee, and is",
                                 "- Melodee's files: Kerem Kili\u00e7's copyright, AGPL-3.0-only in src/ and"])

    def test_zip_is_the_autorun_folder_and_the_top_autorun(self):
        files = self.collect()
        self.assertEqual({name.split("/")[0] for name in files}, {"autorun", "autorun.sh"})
        # Firmware 1.4 runs only an autorun.sh at the card's top: it runs the folder's.
        self.assertEqual(files["autorun.sh"], (ROOT / "base/install/top-autorun.sh").read_bytes())
        self.assertIn("autorun/melodee/licenses/LICENSE-AGPL-3.0.txt", files)
        self.assertIn(b"MIT License", files["autorun/melodee/licenses/ellic-core-LICENSE.txt"])

    def test_no_stem_separator_ships(self):
        """Found OS: stem separation is gone (Worn PK, "No stem splitting"): no separating program or model in the zip."""
        files = self.collect()
        self.assertFalse([name for name in files if "/stems/" in name or "spleeter" in name or name.endswith("melodee-stems")])

    def test_release_list_covers_every_file(self):
        """No signature: Found OS has no updater to read one, and the key was Melodee's."""
        files = self.collect()
        listing = make_release.release_list(files).decode().splitlines()
        self.assertEqual([line.split("  ")[1] for line in listing], sorted(files))
        for line in listing:
            digest, name = line.split("  ")
            self.assertEqual(hashlib.sha256(files[name]).hexdigest(), digest)
        self.assertFalse([name for name in files if name.endswith(".sig")])

    def test_licenses_cover_what_the_program_carries(self):
        files, folder = self.collect(), "autorun/melodee/licenses/"
        for name in ("Frank-LICENSE.md", "Wren-LICENSE.md"):
            self.assertIn(b"AGPL-3.0-only", files[folder + name])
        self.assertIn(b"Groove MIDI Dataset", files[folder + "Frank-LICENSE.md"])
        self.assertIn(b"kernel", files[folder + "found-os-base-THIRD_PARTY.md"])
        self.assertIn(b"Version 2, June 1991", files[folder + "GPL-2.0.txt"])
        notes = files[folder + "THIRD_PARTY.md"].decode()
        for gone in ("SpleeterRT", "OpenBLAS", "melodee-stems"):
            self.assertNotIn(gone, notes) # no stem separator ships
        # Every OFL text the notes promise travels with them.
        for face in ("oswald", "ibm-plex-mono", "bricolage-grotesque"):
            self.assertIn(f"{folder}fonts/{face}-OFL.txt", files)


if __name__ == "__main__":
    unittest.main()
