#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
"""Make a Found OS release zip: one autorun folder and an autorun.sh beside
it, to unzip or copy to the top of the MPC Sample's microSD card. The
README, licenses and source note ride inside it, in autorun/melodee/. The
folder and the app name in its "app" file keep Melodee's name: src/main.cpp
starts only the app named "melodee".

At boot the stock app runs autorun/autorun.sh: firmware 1.3.0.12 by itself
(signed in autorun.check, the firmware's salted digest), firmware 1.4 once
asked, through the autorun.sh at the card's top (base/install/top-autorun.sh;
it needs Developer Mode). It hands autorun/melodee/ to the base's SD boot
scripts (base/install/sd-boot.sh, sd-worker.sh): they check the stock
firmware and the files, copy Found OS into RAM, run its self-test and start
it in place of the stock app, which comes back on exit or any failure.

autorun/melodee/RELEASE.sha256 lists the SHA-256 of every other file, so a
copy can be checked with sha256sum. It isn't signed: Melodee's signature was
for its updater, which Found OS doesn't have (src/melodee/shell/update.h), and
made with a key that is not Sample Found's.

Run ./release.sh VERSION, which builds, strips and then calls this.
"""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import subprocess
import sys
from time import gmtime
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "base"
PACKAGE = "autorun/melodee"
SETUP_LOG = "/run/melodee-sd.log"
SOURCE_URL = "https://github.com/samplefound/found-os"
LIST = f"{PACKAGE}/RELEASE.sha256"
# Firmware 1.4's autorun, at the card's top.
TOP = "autorun.sh"
VERSION = re.compile(r"v\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?")
# Nothing personal or private may ship: home or temp paths, keys, tokens.
FORBIDDEN = (re.compile(rb"/Use" rb"rs/|/ho" rb"me/[a-z]|/private/tmp/|/var/folders/"),
             re.compile(rb"PRIVATE KEY|PuTTY-User-Key"),
             re.compile(rb"(ssh-(ed25519|rsa|dss)|ecdsa-sha2-nistp\d+) AAAA"),
             re.compile(rb"authorized_keys|known_hosts|id_ed25519|id_rsa|id_ecdsa|mpc_sample_client"),
             re.compile(rb"ghp_[A-Za-z0-9]{20}|github_pat_|gho_[A-Za-z0-9]{20}|AKIA[0-9A-Z]{16}|sk-ant-"))


def base_device():
    spec = importlib.util.spec_from_file_location("sample_base_device", BASE / "device.py")
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def autorun_script(version):
    return ("#!/bin/sh\n"
            f"# Found OS {version} for the MPC Sample: starts Found OS from autorun/melodee\n"
            "# once the stock app is up. Delete this autorun folder to uninstall.\n"
            'D=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)\n'
            f'/bin/sh "$D/melodee/sd-boot.sh" "$D/melodee" > {SETUP_LOG} 2>&1 || true\n')


def autorun_manifest():
    script = {"path": "autorun.sh", "askQuestion": False, "message": "Start Found OS?",
              "yesButtonText": "Start", "noButtonText": "Cancel"}
    return json.dumps({"value0": {"scripts": [script], "files": []}}, indent=2) + "\n"


def sums(files, prefix):
    return "".join(hashlib.sha256(data).hexdigest() + "  " + name[len(prefix):] + "\n"
                   for name, data in sorted(files.items()) if name.startswith(prefix) and name.count("/") == prefix.count("/"))


def zip_name(version):
    return f"Found-OS-MPC-Sample-{version}.zip"


def readme(version, commit):
    text = (ROOT / "release/README.txt").read_text()
    return text.replace("{version}", version).replace("{commit}", commit).replace("{source}", SOURCE_URL).encode()


JUCE_LIBRARIES = {
    "zlib": "juce_core/zip/zlib/LICENSE",
    "libpng": "juce_graphics/image_formats/pnglib/LICENSE",
    "jpeglib": "juce_graphics/image_formats/jpglib/README",
    "libwebp": "juce_graphics/image_formats/libwebp/COPYING",
    "HarfBuzz": "juce_graphics/fonts/harfbuzz/COPYING",
    "SheenBidi": "juce_graphics/unicode/sheenbidi/LICENSE",
    "LunaSVG": "juce_graphics/drawables/lunasvg/LICENSE",
    "PlutoVG": "juce_graphics/drawables/lunasvg/plutovg/LICENSE",
    "FLAC": "juce_audio_formats/codecs/flac/Flac Licence.txt",
    "libogg": "juce_audio_formats/codecs/ogg/COPYING",
    "libvorbis": "juce_audio_formats/codecs/vorbis/COPYING",
}


def collect(binary, version, commit):
    """Every file of the zip, as {path in zip: bytes}. Found OS: no stem separator (stem separation is gone)."""
    device = base_device()
    if not binary.is_file():
        raise RuntimeError(f"Missing {binary}; run ./release.sh")
    files = {f"{PACKAGE}/sample-base": binary.read_bytes()}
    for name in ("restore-stock.sh", "sd-boot.sh", "sd-worker.sh"): # no sd-update.sh: Found OS has no updater
        files[f"{PACKAGE}/{name}"] = (BASE / "install" / name).read_bytes()
    files[f"{PACKAGE}/SHA256SUMS"] = sums(files, PACKAGE + "/").encode()
    files[f"{PACKAGE}/app"] = b"melodee\n"
    files[f"{PACKAGE}/VERSION"] = f"{version} {commit}\n".encode()
    script, manifest = autorun_script(version), autorun_manifest()
    files["autorun/autorun.sh"] = script.encode()
    files["autorun/autorun.json"] = manifest.encode()
    files["autorun/autorun.check"] = device.autorun_check(manifest, script).encode()
    # Beside the files sd-worker.sh checks, so the zip unpacks to the one autorun folder.
    files[f"{PACKAGE}/README.txt"] = readme(version, commit)
    licenses = f"{PACKAGE}/licenses"
    files[f"{licenses}/LICENSE-AGPL-3.0.txt"] = (ROOT / "LICENSE").read_bytes()
    files[f"{licenses}/THIRD_PARTY.md"] = (ROOT / "THIRD_PARTY.md").read_bytes()
    for engine, name in (("generate", "Frank"), ("render", "Wren")):
        files[f"{licenses}/{name}-LICENSE.md"] = (ROOT / "src/melodee" / engine / "LICENSE.md").read_bytes()
    # What the base and the core carry, the GPL-2.0 kernel modules in the program among them.
    files[f"{licenses}/found-os-base-THIRD_PARTY.md"] = (BASE / "THIRD_PARTY.md").read_bytes()
    files[f"{licenses}/found-os-core-THIRD_PARTY.md"] = (ROOT / "core/THIRD_PARTY.md").read_bytes()
    files[f"{licenses}/GPL-2.0.txt"] = (BASE / "LICENSES/GPL-2.0.txt").read_bytes()
    files[f"{licenses}/ellic-core-LICENSE.txt"] = (ROOT / "core/LICENSE").read_bytes() # the core/ submodule, MIT
    files[f"{licenses}/Rubik-OFL.txt"] = (ROOT / "build/deps/rubik/OFL.txt").read_bytes()
    for face in sorted((ROOT / "build/deps/fonts").glob("*/OFL.txt")): # Settings > SCREEN > Font (src/melodee/dependencies.py FACES)
        files[f"{licenses}/fonts/{face.parent.name}-OFL.txt"] = face.read_bytes()
    for face in ("oswald", "ibm-plex-mono", "bricolage-grotesque"): # THIRD_PARTY.md, Web page fonts
        files[f"{licenses}/fonts/{face}-OFL.txt"] = (ROOT / "assets/fonts" / face / "OFL.txt").read_bytes()
    files[f"{licenses}/JUCE-LICENSE.md"] = (ROOT / "build/deps/JUCE/LICENSE.md").read_bytes()
    # The libraries inside JUCE that the program is built with, and JUCE's own list of every one's copyright and license.
    files[f"{licenses}/JUCE.spdx.json"] = (ROOT / "build/deps/JUCE/JUCE.spdx.json").read_bytes()
    for name, path in JUCE_LIBRARIES.items():
        files[f"{licenses}/juce/{name}-LICENSE.txt"] = (ROOT / "build/deps/JUCE/modules" / path).read_bytes()
    # Plug-ins (docs/MELODEE.md): the VST3 SDK and LV2 libraries inside JUCE, the CLAP headers, and the armhf runtime inside the binary's support pack.
    files[f"{licenses}/VST3-SDK-LICENSE.txt"] = (ROOT / "build/deps/JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt").read_bytes()
    files[f"{licenses}/CLAP-LICENSE.txt"] = (ROOT / "build/deps/clap/LICENSE").read_bytes()
    lv2_sdk = ROOT / "build/deps/JUCE/modules/juce_audio_processors_headless/format_types/LV2_SDK"
    for lib in ("lilv", "lv2", "serd", "sord", "sratom"):
        files[f"{licenses}/LV2-{lib}-COPYING.txt"] = (lv2_sdk / lib / "COPYING").read_bytes()
    for path in sorted((ROOT / "build/plugin-support/licenses").glob("*")):
        files[f"{licenses}/armhf-runtime/{path.name}"] = path.read_bytes()
    files[TOP] = (BASE / "install/top-autorun.sh").read_bytes()
    assert all(name.startswith("autorun/") or name == TOP for name in files), "the zip is the autorun folder and its top autorun.sh"
    return files


def release_list(files):
    """RELEASE.sha256: the SHA-256 of every other file in the zip, sorted by path."""
    return "".join(hashlib.sha256(files[name]).hexdigest() + "  " + name + "\n"
                   for name in sorted(files) if name != LIST).encode()


def scan(name, data):
    for pattern in FORBIDDEN:
        if pattern.search(data):
            raise RuntimeError(f"{name} contains {pattern.pattern.decode()!r}; refusing to package it")


def write_zip(files, output, timestamp):
    """A reproducible zip: sorted entries, one timestamp, fixed permissions."""
    date = gmtime(max(timestamp, 315532800 + 86400))[:6]  # zip dates start in 1980
    output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name in sorted(files):
            info = zipfile.ZipInfo(name, date)
            info.compress_type = zipfile.ZIP_DEFLATED
            mode = 0o755 if name.endswith(".sh") or name.endswith("/sample-base") else 0o644
            info.external_attr = (0o100000 | mode) << 16
            info.create_system = 3
            archive.writestr(info, files[name])


def git(*args):
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("version", help="release version, such as v0.1.0-alpha.1")
    parser.add_argument("--binary", default=str(ROOT / "build/foundos.release"), help="stripped build to ship")
    parser.add_argument("--allow-dirty", action="store_true", help="package uncommitted changes (not for sending)")
    arguments = parser.parse_args()
    if not VERSION.fullmatch(arguments.version):
        raise SystemExit("Version must look like v0.1.0 or v0.1.0-alpha.1")
    if git("status", "--porcelain") and not arguments.allow_dirty:
        raise SystemExit("Commit first: a release names the commit its source is at")
    commit = git("rev-parse", "--short=12", "HEAD")
    files = collect(Path(arguments.binary), arguments.version, commit)
    for name, data in files.items():
        scan(name, data)
    files[LIST] = release_list(files)
    output = ROOT / "dist" / zip_name(arguments.version)
    write_zip(files, output, int(git("log", "-1", "--format=%ct")))
    digest = hashlib.sha256(output.read_bytes()).hexdigest()
    output.with_name(output.name + ".sha256").write_text(f"{digest}  {output.name}\n")
    print(f"Wrote {output} ({output.stat().st_size // 1024} KiB) at {commit}")
    print(f"SHA256: {digest}")


if __name__ == "__main__":
    try:
        main()
    except (RuntimeError, ValueError, OSError, subprocess.CalledProcessError) as error:
        raise SystemExit(str(error))
