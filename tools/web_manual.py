#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
# Copyright (C) 2026 Sample Found
"""Makes the Mac copy of the manual (Worn PK, 2026-12-01): the Quickstart and the Manual as the MPC serves them, in a
folder that opens by double-clicking Manual.html or Quickstart.html, in any browser, with no MPC and no server.

It reads the web page the last build made (build/gen/web_bundle.bin, which tools/web_bundle.py writes from the docs)
and that build's version (build/gen/melodee_version), so the copy says what the MPC running that build says. It
changes only what a page opened from a file needs, and nothing of the MPC's own page:
- The header keeps the name, the tabs' rail and Sample Found. The MPC's card, plug-ins and link go, and so do the
  Device and Files tabs, which need the MPC: the header says the version instead and points to foundos.local.
- The page doesn't work out that it's the copy: it's written that way. The script leaves out its last lines, the
  ones that start the device and files pages and ask the MPC for its status every 1.5 s, so nothing is ever asked
  of an MPC; the docs' parts and the notes run as on the MPC.
- Links and images point at the files beside the page, and each page is a .html file (a file has no
  /docs/manual/basics), so a link into a part (chapters/basics.html#the-panel) opens that part.
- The typefaces are written into the style sheet, since a browser can refuse a font from another local file.
Every file in the folder is this tool's: a run replaces them, and moves any it no longer makes to the Trash.

Usage, from found-os, after a build: python3 tools/web_manual.py [FOLDER]   (FOLDER: ~/_MPCdev/manual)
"""
import base64
import datetime
import html
import os
import posixpath
import re
import struct
import sys
import time
import urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BUNDLE = ROOT / "build/gen/web_bundle.bin"
VERSION = ROOT / "build/gen/melodee_version"
INPUTS = [ROOT / "docs/QUICKSTART.md", ROOT / "docs/GUIDE.md", ROOT / "docs/guide", ROOT / "docs/images",
          ROOT / "src/melodee/web/static", ROOT / "tools/web_bundle.py", ROOT / "assets/fonts"]
MPC = "http://foundos.local"
MARK = "Made by tools/web_manual.py"

# app.js's last lines: the device and files pages, the headphones loader (Found OS 0.10.14), and the MPC's status every
# 1.5 s. The copy keeps docs.start().
TAIL = """docs.start();
install.start();
hp.start();
status().then(() => { files.start(); });
setInterval(() => {
  if (sending || asking) return;
  asking = true;
  status().finally(() => { asking = false; });
}, 1500);
"""
TAIL_MAC = """docs.start();
// The Mac copy (tools/web_manual.py) has no MPC: the device and files pages and the status asks are left out.
"""

# The header's middle on the unit, from the card to the link (shell.html), and the copy's in its place.
MIDDLE = re.compile(r'  <div class="rd card r1">.*?<div class="act r1" id="link".*?</div>\n', re.S)
MIDDLE_MAC = ('  <div class="rd mv r1"><span class="lbl">Version</span><span class="val">{version}</span></div>\n'
              '  <a class="rd mpc r1" href="{mpc}/"><span class="lbl">Device and Files</span><span class="val">foundos.local</span></a>\n'
              '  <div class="hz r1"></div>\n')
BRAND = '<a class="brand r1" href="/" aria-label="Found OS, Device">'
BRAND_MAC = '<a class="brand r1" href="/docs/manual" aria-label="Found OS, Manual">'
TABS = re.compile(r'<nav class="tabs" aria-label="Pages">(.*?)</nav>', re.S)
# The copy has two tabs, so they're 01 and 02, on the rail and in the two pages' openers.
TABS_MAC = [("/docs/quickstart", "01", "Quickstart"), ("/docs/manual", "02", "Manual")]
NUMBERS = {"/docs/quickstart": ("03", "01"), "/docs/manual": ("04", "02")}

# The copy's own rules, after the MPC's: the version and the MPC's address where the card and plug-ins were, a
# hatched cell where the MPC's link was, and the hatched cell under it running from the second tab.
CSS_MAC = """
/* ---- the Mac copy (tools/web_manual.py): the version and the MPC's address in the top bar, two tabs ---- */
.top>.mv{grid-column:3}
.top>.mpc{grid-column:4;text-decoration:none;color:inherit}
.top>.mv .val,.top>.mpc .val{text-transform:none;letter-spacing:.02em}
.top>.mpc:hover .val{text-decoration:underline}
.top>.hz{grid-column:5/7;background:var(--hatch)}
.top>.rest{grid-column:3/6}
@media (max-width:900px){
  .top>.mv{grid-row:2!important;grid-column:1!important;height:52px}
  .top>.mpc{grid-row:2!important;grid-column:2/4!important;height:52px;border-right:0}
  .top>.hz{display:none}
}
"""


def bundle(path):
    """The web bundle's files: {path: (type, bytes)}, as web_bundle.py packs them."""
    blob, i, out = path.read_bytes(), 4, {}
    if blob[:4] != b"MLWB":
        sys.exit("%s isn't a web bundle" % path)

    def take():
        nonlocal i
        n = struct.unpack_from("<I", blob, i)[0]
        i += 4
        i += n
        return blob[i - n:i]

    while i < len(blob):
        name, kind, data = take().decode(), take().decode(), take()
        out[name] = (kind, data)
    return out


def where(path):
    """Where a path on the MPC's page lives in the copy (a file in the folder), or the MPC's own address."""
    if path == "/docs/quickstart":
        return "Quickstart.html"
    if path == "/docs/manual":
        return "Manual.html"
    if path.startswith("/docs/manual/"):
        return "chapters/" + path[len("/docs/manual/"):] + ".html"
    if path in ("/app.css", "/app.js") or path.startswith("/img/"):
        return "assets" + path
    if path in ("/", "/files"):
        return MPC + path
    sys.exit("No place in the copy for " + path)


def relink(page, text):
    """Every /path in a page made relative to the page's own file, its part (#...) kept."""
    here = posixpath.dirname(page)

    def one(m):
        target, _, part = m.group(2).partition("#")
        to = where(target)
        if not to.startswith("http"):
            to = urllib.parse.quote(posixpath.relpath(to, here or "."))
        return '%s="%s%s"' % (m.group(1), html.escape(to), "#" + part if part else "")

    return re.sub(r'(href|src)="(/[^"]*)"', one, text)


def page(path, text, version):
    """One of the MPC's docs pages as the copy has it."""
    assert text.count(BRAND) == 1, path
    text = text.replace(BRAND, BRAND_MAC)
    text, n = MIDDLE.subn(MIDDLE_MAC.format(version=html.escape(version), mpc=MPC), text)
    assert n == 1, path
    m = TABS.search(text)
    current = re.search(r'href="([^"]+)" aria-current="page"', m.group(1)).group(1)
    tabs = "".join('<a class="tab" href="%s"%s><b>%s</b> %s</a>' % (href, ' aria-current="page"' if href == current else "", num, name)
                   for href, num, name in TABS_MAC)
    text = text[:m.start(1)] + tabs + text[m.end(1):]
    if path in NUMBERS:
        was, now = NUMBERS[path]
        opener = '<div class="num"><span>%s</span></div>'
        assert text.count(opener % was) == 1, path
        text = text.replace(opener % was, opener % now)
    assert text.count("<span data-version></span>") >= 1, path
    text = text.replace("<span data-version></span>", "<span data-version>%s</span>" % html.escape(version))
    return relink(where(path), text)


def made():
    """The copy's files: {name in the folder: bytes}."""
    if not BUNDLE.exists() or not VERSION.exists():
        sys.exit("No build to make it from: run ./build.sh first (it writes build/gen/web_bundle.bin).")
    version = VERSION.read_text().strip()
    files = bundle(BUNDLE)
    out = {}

    for path, (kind, data) in files.items():
        if path.startswith("/docs/"):
            out[where(path)] = page(path, data.decode(), version).encode()
        elif path.startswith("/img/"):
            out[where(path)] = data

    css = files["/app.css"][1].decode()

    def font(m):
        return "url(data:font/woff2;base64,%s)" % base64.b64encode(files[m.group(1)][1]).decode()

    css, n = re.subn(r"url\((/font/[\w.-]+\.woff2)\)", font, css)
    assert n == 4 and "url(/" not in css, "app.css's fonts changed: check tools/web_manual.py"
    out["assets/app.css"] = (css + CSS_MAC).encode()

    js = files["/app.js"][1].decode()
    if not js.endswith(TAIL):
        sys.exit("app.js's last lines changed: update TAIL in tools/web_manual.py to match them.")
    out["assets/app.js"] = (js[:-len(TAIL)] + TAIL_MAC).encode()

    for name, data in out.items():
        if name.endswith(".html"):
            left = re.findall(r'(?:href|src)="/[^"]*"', data.decode())
            assert not left, (name, left[:3])

    today = datetime.date.today().isoformat()
    out["README.txt"] = (
        "Found OS manual, the copy on this Mac\n\n"
        "Double-click Manual.html or Quickstart.html. It opens in your browser, with no MPC and no cable.\n"
        "The Device and Files pages need the MPC: with Found OS running and the cable in, they're at\n"
        "http://foundos.local\n\n"
        "This copy matches Found OS %s. After a new build, double-click \"Make again.command\" here,\n"
        "or in Terminal:\n\n    cd %s\n    python3 tools/web_manual.py\n\n"
        "%s on %s, from the build in found-os. Every file here is made by it:\n"
        "the next run replaces them, so changes made here don't last.\n" % (version, ROOT, MARK, today)).encode()
    out["Make again.command"] = (
        "#!/bin/sh\n"
        "# Makes this copy of the Found OS manual again, here, from the last build in found-os.\n"
        "here=\"$(cd \"$(dirname \"$0\")\" && pwd)\"\n"
        "cd '%s' || exit 1\n"
        "python3 tools/web_manual.py \"$here\"\n" % str(ROOT).replace("'", "'\\''")).encode()
    return version, out


def stale_inputs():
    """Docs or page files changed since the build: the copy matches the build, not them."""
    when = BUNDLE.stat().st_mtime
    newer = []
    for p in INPUTS:
        for f in ([p] if p.is_file() else p.rglob("*")):
            if f.is_file() and f.stat().st_mtime > when:
                newer.append(f.relative_to(ROOT).as_posix())
    return newer


def main():
    folder = Path(sys.argv[1]).expanduser().resolve() if len(sys.argv) > 1 else ROOT.parent / "manual"
    readme = folder / "README.txt"
    if folder.exists() and any(folder.iterdir()) and not (readme.exists() and MARK in readme.read_text()):
        sys.exit("%s isn't a folder this tool made (no README.txt from it): nothing written." % folder)
    version, out = made()

    for name, data in out.items():
        dest = folder / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data)
    (folder / "Make again.command").chmod(0o755)

    # files from an earlier run that this one didn't make (a chapter renamed): to the Trash, never deleted
    trash = Path.home() / ".Trash"
    gone = []
    for f in sorted(folder.rglob("*")):
        rel = f.relative_to(folder).as_posix()
        if f.is_file() and rel not in out and not f.name.startswith("."):
            stamp, n = time.strftime("%Y-%m-%d %H.%M.%S"), 1
            dest = trash / ("%s %s" % (f.name, stamp))
            while dest.exists():
                n += 1
                dest = trash / ("%s %s %d" % (f.name, stamp, n))
            os.rename(f, dest)
            gone.append(rel)
    for d in sorted((d for d in folder.rglob("*") if d.is_dir()), reverse=True):
        if not any(d.iterdir()):
            d.rmdir()

    pages = sum(1 for n in out if n.endswith(".html"))
    size = sum(len(d) for d in out.values())
    print("Mac copy of the manual, Found OS %s: %d pages, %d files, %.1f MB, in %s" % (version, pages, len(out), size / 1e6, folder))
    print("Open: double-click Manual.html or Quickstart.html")
    if gone:
        print("Moved to the Trash (no longer made): " + ", ".join(gone))
    newer = stale_inputs()
    if newer:
        print("Note: changed since the last build, so not in this copy until the next build: " + ", ".join(newer[:6])
              + (" and %d more" % (len(newer) - 6) if len(newer) > 6 else ""))


if __name__ == "__main__":
    main()
