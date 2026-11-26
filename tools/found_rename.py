#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
"""Puts Found OS's name where Melodee's is seen, in C++ and web strings only. Names inside the code (namespaces, file
names, project format, the app's id) stay as they are, so a newer Melodee can still be merged in. Safe to run twice.

  On screen and in messages: Melodee -> Found OS        On the card: Melodee/ -> FoundOS/
  On the network: melodee.local -> foundos.local        The program: build/melodee -> build/foundos

Left alone on purpose: Melodee Poly, PD, Chip and Pixel (Ellic Studio's own plug-ins and font), the X-Melodee web header
(both ends are ours), the name plug-ins are told their host has, and the credit to Melodee itself, which is added.
"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
KEEP_AFTER = re.compile(r"Melodee( Poly| PD| Chip| Pixel|Pixel| synth|, sample-base)")
HOST = {"src/melodee/plugin/clap_instance.cpp", "src/melodee/plugin/vst2_instance.cpp", "src/melodee/plugin/bridge32/vst2_bridge32.cpp"}
SKIP = {"src/melodee/ui/boot_logo.cpp", "src/melodee/ui/boot_backdrop.cpp", "src/melodee/ui/font_data.cpp", "src/melodee/ui/faces.h"}
STRING = re.compile(r'"(?:[^"\\\n]|\\.)*"')
changed = {}


def literal(text):
    body = text[1:-1]
    if body == "Melodee":
        return None  # decided by the line it is on
    if body in ("X-Melodee", "x-melodee"):
        return text
    body = re.sub(r"(^|/|: )Melodee/(?=[A-Za-z])", r"\1FoundOS/", body)  # a path on the card
    body = body.replace("\\xe2\\x80\\xba Melodee \\xe2\\x80\\xba", "\\xe2\\x80\\xba FoundOS \\xe2\\x80\\xba")  # Card > Melodee > Plugins
    body = re.sub(r"/Melodee$", "/FoundOS", body)
    out, at = "", 0
    for m in re.finditer("Melodee", body):
        out += body[at:m.start()] + ("Melodee" if KEEP_AFTER.match(body, m.start()) else "Found OS")
        at = m.end()
    body = out + body[at:]
    return '"' + body + '"'


def line_of(line):
    code = line.split("//")[0] if not re.search(r'"[^"]*//', line) else line
    if "Melodee" not in code or line.lstrip().startswith("#include") or ".incbin" in line:
        return line
    def swap(m):
        new = literal(m.group(0))
        if new is not None:
            return new
        # Exactly "Melodee": a folder when the line builds or tests a path, else a name on screen.
        folder = re.search(r"fs::path|filesystem|filename\(\)|rel ==|within\(", code)
        return '"FoundOS"' if folder else '"Found OS"'
    return STRING.sub(swap, code) + line[len(code):]


def source(path):
    rel = path.relative_to(ROOT).as_posix()
    if rel in SKIP or rel in HOST:
        return
    old = path.read_text(encoding="utf-8")
    new = "".join(line_of(l) for l in old.splitlines(keepends=True))
    if rel.endswith("card_warm.cpp"):
        new = new.replace('named(name, "melodee")', 'named(name, "foundos")')
    if rel.endswith("web/mdns.h"):
        new = new.replace('mdns_name = "melodee.local"', 'mdns_name = "foundos.local"')
    if rel.endswith("settings_page.cpp"):
        new = new.replace('{"BUILT ON", "sample-base, JUCE "', '{"BUILT ON", "Melodee, sample-base, JUCE "')
    if new != old:
        changed[rel] = sum(1 for a, b in zip(old.splitlines(), new.splitlines()) if a != b)
        path.write_text(new, encoding="utf-8")


for base in ("src", "core/src"):
    for p in sorted((ROOT / base).rglob("*")):
        if p.suffix in (".cpp", ".h"):
            source(p)
shell = ROOT / "src/melodee/web/static/shell.html"
t = shell.read_text()
n = re.sub(r'<img src="/logo\.png"[^>]*alt="Melodee">', "Found OS", t)  # the wordmark is Melodee's; the name in type instead
n = re.sub(r"<title>[^<]*Melodee[^<]*</title>", lambda m: m.group(0).replace("Melodee", "Found OS"), n)
if n != t:
    shell.write_text(n); changed["src/melodee/web/static/shell.html"] = 1
wb = ROOT / "tools/web_bundle.py"
t = wb.read_text()
n = t.replace("\u00b7 Melodee\"", "\u00b7 Found OS\"").replace('    files["/logo.png"], _ = logo(4)\n', "")
n = re.sub(r'(shell\(f?"[^"]*)Melodee', r"\1Found OS", n)
if n != t:
    wb.write_text(n); changed["tools/web_bundle.py"] = sum(1 for a, b in zip(t.splitlines(), n.splitlines()) if a != b)
mk = ROOT / "Makefile"
t = mk.read_text(); n = t.replace("TARGET := build/melodee\n", "TARGET := build/foundos\n")
if n != t:
    mk.write_text(n); changed["Makefile"] = 1
# What the tests expect: the card folder, the network name and the program's file name.
for base in ("tests", "core/tests"):
    for p in sorted((ROOT / base).rglob("*")):
        if p.suffix not in (".cpp", ".py") or "__pycache__" in p.parts:
            continue
        t = p.read_text(encoding="utf-8")
        n = re.sub(r"(?<![A-Za-z0-9 -])Melodee/(?=[A-Z])", "FoundOS/", t)
        n = n.replace('"/Melodee"', '"/FoundOS"').replace('/ "Melodee"', '/ "FoundOS"').replace('"Melodee", true, 5', '"FoundOS", true, 5')
        n = n.replace("melodee.local", "foundos.local").replace("Melodee.LOCAL", "FoundOS.LOCAL")
        n = re.sub(r"build/melodee(?![A-Za-z0-9_/-])", "build/foundos", n)
        n = n.replace("not a Melodee project", "not a Found OS project")
        n = n.replace("JSON Melodee can read", "JSON Found OS can read").replace("than this Melodee", "than this Found OS").replace("; this Melodee has", "; this Found OS has")
        n = n.replace("in this Melodee", "in this Found OS").replace("then Melodee restarts", "then Found OS restarts").replace("as Melodee comes", "as Found OS comes")
        if p.name == "test_live_export.py":
            n = n.replace('"Creator"), "Melodee"', '"Creator"), "Found OS"').replace('["Creator"], "Melodee"', '["Creator"], "Found OS"')
        if n != t:
            p.write_text(n, encoding="utf-8")
            changed[p.relative_to(ROOT).as_posix()] = sum(1 for a, b in zip(t.splitlines(), n.splitlines()) if a != b)
for k, v in changed.items():
    print(f"{v:4d}  {k}")
print(sum(changed.values()), "lines in", len(changed), "files")
left = []
for base in ("src", "core/src"):
    for p in sorted((ROOT / base).rglob("*")):
        rel = p.relative_to(ROOT).as_posix()
        if p.suffix in (".cpp", ".h", ".html", ".js") and rel not in SKIP and rel not in HOST:
            for i, l in enumerate(p.read_text(encoding="utf-8").splitlines(), 1):
                for m in STRING.finditer(l.split("//")[0]):
                    if "Melodee" in m.group(0) and not KEEP_AFTER.search(m.group(0)) and "X-Melodee" not in m.group(0):
                        left.append(f"{rel}:{i}: {m.group(0)[:90]}")
print(len(left), "left")
print("\n".join(left[:40]))
