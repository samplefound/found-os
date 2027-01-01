#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
"""Melodee's screen palettes (Settings > SCREEN > Palette) into src/melodee/ui/palettes.h.

NIGHT is the design's own (ui/tokens.h, ui/shades.h) and is written as it is. The others are FM-1 Melodee's
(mpc-sample-plugins tools/gen_ui_palettes.py: BG, SURF, TEXT) with every other token worked out from them:

  PANEL, QUIET   between BG and SURF          RAISED  SURF a step towards TEXT
  LINE           BG towards TEXT (dividers)   SEC, MID, DIM  BG towards TEXT, raised until they pass the checks

Each track colour keeps its hue (track 1 stays coral, so the pads, which keep their own colours, still match):
its chroma is scaled by the palette's own amount, then its lightness moved away from BG until it reads as
values and labels do (4.5:1 on BG, SURF and RAISED). REC, AMBER, PLAY and ICE are treated the same way.

Run: python3 tools/gen_palettes.py (writes the header; prints each palette's weakest pair).

Found OS offers only the palettes named in KEEP, in that order (Worn PK's: NEON, PHOS HI and CANDY, 2026-11-25; PAPER, 2027-01-01).

To add a colorway (Worn PK, 2026-11-25: "I want to have the ability to add new colorways in the future"):
  1. Describe it: one row in PALETTES (name, background, surface and text as RGB, how much color the tracks keep,
     and a small lightness shift), or, to set every neutral by hand, a dict like PHOS_HI built with build_phosphor().
  2. Add its name to the END of KEEP. Saved settings keep the palette by its place in the list, so a name put in
     front would move everyone's saved pick to a different palette.
  3. Run this script and read its line: labels (MID) should be 4.6:1 or more and names (SEC) 7:1 or more.
  4. Build (FULL=1 tools/found_build.sh), then run mockups/os-1/make/build.py: the mockups read their palettes
     from src/melodee/ui/palettes.h, so the new colorway shows there too. Then try it on the unit.
"""
from pathlib import Path
import colorsys
import math
import re

ROOT = Path(__file__).resolve().parents[1]


def hexrgb(v):
    return ((v >> 16) & 255, (v >> 8) & 255, v & 255)


def rgbhex(c):
    return (c[0] << 16) | (c[1] << 8) | c[2]


def lin(u):
    u /= 255
    return u / 12.92 if u <= 0.04045 else ((u + 0.055) / 1.055) ** 2.4


def unlin(u):
    u = max(0.0, min(1.0, u))
    return round(255 * (12.92 * u if u <= 0.0031308 else 1.055 * u ** (1 / 2.4) - 0.055))


def luminance(c):
    r, g, b = (lin(x) for x in c)
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b):
    la, lb = luminance(a), luminance(b)
    return (max(la, lb) + 0.05) / (min(la, lb) + 0.05)


def to_oklch(c):
    r, g, b = (lin(x) for x in c)
    l = 0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b
    m = 0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b
    s = 0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b
    l, m, s = (math.copysign(abs(x) ** (1 / 3), x) for x in (l, m, s))
    L = 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s
    A = 1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s
    B = 0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s
    return L, math.hypot(A, B), math.atan2(B, A)


def from_oklch(L, C, h):
    A, B = C * math.cos(h), C * math.sin(h)
    l = (L + 0.3963377774 * A + 0.2158037573 * B) ** 3
    m = (L - 0.1055613458 * A - 0.0638541728 * B) ** 3
    s = (L - 0.0894841775 * A - 1.2914855480 * B) ** 3
    r = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s
    g = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s
    b = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s
    return (r, g, b)


def in_gamut(rgb):
    return all(-1e-4 <= x <= 1 + 1e-4 for x in rgb)


def oklch_rgb(L, C, h):
    """The colour, its chroma lowered until sRGB can show it."""
    while C > 0 and not in_gamut(from_oklch(L, C, h)):
        C -= 0.002
    return tuple(unlin(x) for x in from_oklch(L, max(C, 0), h))


def mix(a, b, t):
    return tuple(round(a[n] + (b[n] - a[n]) * t) for n in range(3))


# NIGHT: the design's own tokens, as ui/tokens.h and ui/shades.h had them before palettes.
NIGHT = dict(bg=0x17141F, panel=0x1D1926, surf=0x221E2C, raised=0x262033, quiet=0x1A1722, line=0x2E2939, text=0xF3EEF8,
             sec=0xC9C2D6, mid=0x9A93A8, dim=0x5A5468, rec=0xFF4848, amber=0xFFC145, play=0x5FD97A, ice=0xBFE3FF)


def night_shades():
    src = (ROOT / "src/melodee/ui/shades.h").read_text()
    def table(name, rows):
        body = src[src.index(name):]
        body = body[:body.index("}};")]
        vals = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{6})", body)]
        return [vals[3 * n:3 * n + 3] for n in range(rows)]
    return table("track_shades", 16), table("loop_shades", 4), table("sub_shades", 8)


# name, BG, SURF, TEXT (FM-1's), chroma scale, lightness shift of the track colours (before the checks)
PALETTES = [
    ("DAY",      (246, 242, 234), (231, 224, 212), (30, 26, 38),    1.00, 0.0),
    ("CONTRAST", (0, 0, 0),       (34, 34, 34),    (255, 255, 255), 1.00, 0.06),
    ("SUNSET",   (34, 16, 34),    (54, 28, 52),    (255, 236, 240), 1.00, 0.0),
    ("OCEAN",    (12, 22, 40),    (24, 40, 64),    (232, 244, 255), 0.90, 0.0),
    ("NEON",     (10, 8, 20),     (28, 24, 46),    (244, 242, 255), 1.35, 0.04),
    ("CANDY",    (255, 244, 219), (247, 230, 197), (44, 24, 48),    1.10, 0.0),  # on cream (was 255 241 246, 247 224 236)
    ("LO-FI",    (32, 28, 26),    (48, 42, 38),    (236, 226, 208), 0.55, -0.02),
]

# LCD: an old sampler's backlit LCD, no colour. Dark ink on a grey-green ground; every track, knob and state in
# the ink (lighter inks for the knob shades), and the screen always in Melodee Pixel (FACE).
LCD = ("LCD", (167, 181, 150), (152, 166, 136), (24, 33, 24))
FACE = {"LCD": 6}  # a palette that sets its own face (ui/faces.h)

# PHOSPHOR: Found OS's own, Worn PK's pick 2026-11-25 ("Brighter Phosphor"): the FM-1's screen with its dim labels
# brighter. Its neutrals are set by hand. Its track colors are treated as every palette's are. OWN_TRACKS: how many of
# shades.h's first track colors it uses as they are. It was 5, his 11-25 five (drums, chords, sample, bass, melody);
# 0 since Found OS 0.10.32, when the tracks took his Logic template's colors (Worn PK, 2026-12-11).
PHOSPHOR = dict(bg=0x082421, panel=0x083021, surf=0x083021, raised=0x0C3F31, quiet=0x082A24, line=0x216952, text=0x73EFB5,
                sec=0x6CD3A6, mid=0x63B094, dim=0x428A73)
OWN_TRACKS = 0

# CANDY's ground is cream, not pink-white: Worn PK, 2026-11-25, "Candy would be cool if the white was more cream."
# The same lightness as before (OKLCH L 0.97, the surface 0.93), at hue 88 and chroma 0.035; Claude's pick of cream.

# KEEP: the palettes Settings offers, in this order. Settled by Worn PK 2026-11-25 on the unit: "let's keep these 3
# options for now and then build them out." The rest are still built and printed below, for comparison only.
# PAPER joined them 2027-01-01 (Worn PK's yes to it in the restyle's mockup), at the end so saved picks don't move.
KEEP = ("NEON", "PHOS HI", "CANDY", "PAPER")

# PAPER: samplefound.com's own, near-black ink on light gray paper, its neutrals set by hand as the mockup had them
# (mpc-dev mockups/found-os-restyle, 2026-12-27). REC, AMBER, PLAY and ICE are CANDY's, which read on it as they are;
# its tracks are fitted to its own grounds as every palette's are.
PAPER = dict(bg=0xECEDE9, panel=0xF2F3EF, surf=0xF8F8F5, raised=0xD4D5CF, quiet=0xE4E5E0, line=0xB8B9B2, text=0x33302A,
             sec=0x504E46, mid=0x66675F, dim=0x9A9B93, rec=0xC4021D, amber=0x7E5A02, play=0x006F2B, ice=0x41647F)
PAPER_CHROMA = 1.10  # as CANDY's
# Frank's four drums, Kick, Snare, Hats and Ghosts: one set of colors in each palette, whatever track Frank is on, the
# FM-1's own for the same ground (Worn PK, 2027-01-01: "I want all kits to look the same across all devices. Let's
# follow what was used for the FM-1"). Set by hand and never refitted, so they stay the same there and here. They come
# from Frank x FM-1's tools/genfont/palettes.py: BRIGHT on the dark two, DARK on CANDY and PRINT on PAPER.
DRUMS = {"NEON": (0xFF7F6F, 0x92ADFF, 0xA6E36B, 0x52DDF0), "PHOS HI": (0xFF7F6F, 0x92ADFF, 0xA6E36B, 0x52DDF0),
         "CANDY": (0xBD2200, 0x245EB9, 0x336D03, 0x066888), "PAPER": (0xB23A2F, 0x31469C, 0x4F7D14, 0x1F7A86)}

# NEON's dividers, a step brighter than the rule gives: the restyle draws hairlines where there were filled boxes, and
# at the rule's 0x262430 they are lost on the unit's panel (mockup, 2026-12-27).
NEON_LINE = 0x454058

# Two higher-contrast trials beside PHOSPHOR, after Worn PK's first run on the unit (2026-11-25): "the green on the
# Sample is more mossy than the mockup. I think I need higher contrast display anyway." Claude's, for him to compare
# on the unit, not picks. Both are on true black, so the panel cannot tint the ground. PHOS HI keeps Phosphor's green
# ink a step brighter; MINT makes the values near-white and keeps the green for labels, to tell the ink from the ground.
PHOS_HI = dict(bg=0x000000, panel=0x0A2219, surf=0x0A2219, raised=0x103828, quiet=0x04130E, line=0x1F6A4E, text=0x9CFFD0,
               sec=0x8EF5C2, mid=0x7EE3B0, dim=0x4A9A78)
MINT = dict(bg=0x000000, panel=0x0A2219, surf=0x0A2219, raised=0x103828, quiet=0x04130E, line=0x1F6A4E, text=0xF2FFF8,
            sec=0xD4F7E5, mid=0x8EF0C0, dim=0x4A9A78)

READ = 4.5       # values, labels, a track's colour: on BG, SURF and RAISED
MARK_READ = 3.0  # Found OS 0.10.21: a mark (an outline, a bar) on BG, as WCAG asks of graphics
TEXT_MIN = 7.0   # SEC (names) on BG
MID_MIN = 4.6    # MID (labels, units) on BG and SURF
DIM_MIN = 2.2    # DIM: inactive, not read


def fit_colour(rgb, grounds, chroma, shift, light):
    """The colour at its own hue, its lightness moved away from the grounds until it reads on each."""
    L, C, h = to_oklch(rgb)
    C *= chroma
    L += -shift if light else shift
    way = -1 if light else 1
    out = oklch_rgb(L, C, h)
    for _ in range(200):
        if all(contrast(out, g) >= READ for g in grounds): break
        L += way * 0.005
        if not 0 <= L <= 1: break
        out = oklch_rgb(L, C, h)
    return out


# Found OS 0.10.21 (Stage 3b, mockups/song-3b): two marks of the Song page's own, apart from every other color. FX, a
# block's punch-in FX (its tag and outline), from the mockup's amber #D48A00; LOOPING, the loop over several blocks (the
# bar under them and the LOOP chip in the header), from its blue #2F6FD1 (both Claude's placeholders, kept until Worn PK
# says otherwise). Each keeps its hue and chroma and moves its lightness away from BG until it reads there as a mark
# (MARK_READ) and the label set on it reads (READ) in one of `inks`: FX's tag takes the better of BG and TEXT (on CANDY
# that is TEXT: the mockup's cream on its amber is 2.6:1), LOOP's chip is the header's, always BG.
MARKS = (("fx", 0xD48A00, ("bg", "text")), ("looping", 0x2F6FD1, ("bg",)))


def fit_mark(rgb, p, inks):
    L, C, h = to_oklch(hexrgb(rgb))
    way = -1 if p["light"] else 1
    out = oklch_rgb(L, C, h)
    for _ in range(400):
        if contrast(out, p["bg"]) >= MARK_READ and max(contrast(out, p[k]) for k in inks) >= READ: break
        L += way * 0.005
        if not 0 <= L <= 1: break
        out = oklch_rgb(L, C, h)
    return out


def mark_ink(p, key, inks):
    return max(inks, key=lambda k: contrast(p[key], p[k]))


# Found OS 0.10.24 (Fix, mockups/fix-roll; Worn PK, 2026-12-06: "the opposite color (via the color wheel) of the track
# color so it stands out", then "fitted and hatched"): a note out of the key on Roll is filled in its track's opposite.
# The hue turned half way round the wheel in HLS with the saturation kept, then the lightness searched until the color
# stands off PANEL as strongly as the track color itself does: darker on a light palette, lighter on a dark one. A plain
# flip keeps HLS lightness, not darkness, and on CANDY leaves track 13's opposite at 1.44:1 on the rows
# (mockups/fix-roll/make/opposite.py, whose fitted() this is).
def fit_opposite(track, panel, light):
    hh, _, s = colorsys.rgb_to_hls(*(x / 255 for x in track))
    hh = (hh + 0.5) % 1
    want = contrast(track, panel)
    def at(l):
        return tuple(round(x * 255) for x in colorsys.hls_to_rgb(hh, l, s))
    lo, hi = 0.0, 1.0
    for _ in range(40):
        l = (lo + hi) / 2
        if (contrast(at(l), panel) < want) == light:  # not strong enough yet: darker on a light ground, lighter on a dark one
            hi = l
        else:
            lo = l
    return at((lo + hi) / 2)


def neutral_at(bg, text, start, ground, need):
    t = start
    c = mix(bg, text, t)
    while any(contrast(c, g) < need for g in ground) and t < 1:
        t += 0.01
        c = mix(bg, text, t)
    return c


def build(name, bg, surf, text, chroma, shift, tracks, loops, subs):
    light = luminance(bg) > 0.4
    p = dict(bg=bg, surf=surf, text=text)
    p["panel"] = mix(bg, surf, 0.45)
    p["quiet"] = mix(bg, surf, 0.2)
    p["raised"] = mix(surf, text, 0.06 if light else 0.05)
    p["line"] = mix(bg, text, 0.16 if light else 0.12)
    p["sec"] = neutral_at(bg, text, 0.80, [bg, p["raised"]], TEXT_MIN)
    p["mid"] = neutral_at(bg, text, 0.60, [bg, surf], MID_MIN)
    p["dim"] = neutral_at(bg, text, 0.30, [bg], DIM_MIN)
    grounds = [bg, surf, p["raised"]]
    for key in ("rec", "amber", "play", "ice"):
        p[key] = fit_colour(hexrgb(NIGHT[key]), grounds, chroma, shift, light)
    p["tracks"] = [[fit_colour(hexrgb(v), grounds, chroma, shift, light) for v in row] for row in tracks]
    p["loops"] = [[fit_colour(hexrgb(v), grounds, chroma, shift, light) for v in row] for row in loops]
    p["subs"] = [[fit_colour(hexrgb(v), grounds, chroma, shift, light) for v in row] for row in subs]
    p["light"] = light
    return p


def build_lcd(name, bg, surf, text):
    p = dict(bg=bg, surf=surf, text=text, light=True)
    p["panel"] = mix(bg, surf, 0.45)
    p["quiet"] = mix(bg, surf, 0.2)
    p["raised"] = mix(surf, text, 0.08)
    p["line"] = mix(bg, text, 0.25)
    p["sec"] = neutral_at(bg, text, 0.85, [bg, p["raised"]], TEXT_MIN)
    p["mid"] = neutral_at(bg, text, 0.70, [bg, surf], MID_MIN)
    p["dim"] = neutral_at(bg, text, 0.40, [bg], DIM_MIN)
    grounds = [bg, surf, p["raised"]]
    shades = [text, neutral_at(bg, text, 0.85, grounds, READ), neutral_at(bg, text, 0.78, grounds, READ)]
    for key in ("rec", "amber", "play", "ice"):
        p[key] = text
    p["tracks"] = [list(shades) for _ in range(16)]
    p["loops"] = [list(shades) for _ in range(4)]
    p["subs"] = [list(shades) for _ in range(8)]
    return p


def build_phosphor(tracks, loops, subs, spec=PHOSPHOR):
    p = {k: hexrgb(v) for k, v in spec.items()}
    grounds = [p["bg"], p["surf"], p["raised"]]
    for key, v in (("rec", 0xEF6152), ("amber", 0xF7C35A), ("play", 0x9CF0C8), ("ice", 0xBFE3FF)):
        p[key] = fit_colour(hexrgb(v), grounds, 1.0, 0.0, False)
    p["tracks"] = [[hexrgb(v) if n < OWN_TRACKS and k == 0 else fit_colour(hexrgb(v), grounds, 1.0, 0.0, False) for k, v in enumerate(row)]
                   for n, row in enumerate(tracks)]
    p["loops"] = [[fit_colour(hexrgb(v), grounds, 1.0, 0.0, False) for v in row] for row in loops]
    p["subs"] = [[fit_colour(hexrgb(v), grounds, 1.0, 0.0, False) for v in row] for row in subs]
    p["light"] = False
    return p


def build_paper(tracks, loops, subs):
    p = {k: hexrgb(v) for k, v in PAPER.items()}
    grounds = [p["bg"], p["surf"], p["raised"]]
    for key, rows in (("tracks", tracks), ("loops", loops), ("subs", subs)):
        p[key] = [[fit_colour(hexrgb(v), grounds, PAPER_CHROMA, 0.0, True) for v in row] for row in rows]
    p["light"] = True
    return p


def weakest(p):
    pairs = [("text", "bg"), ("sec", "bg"), ("mid", "bg"), ("mid", "surf"), ("dim", "bg"), ("rec", "bg"), ("amber", "bg"),
             ("play", "bg"), ("ice", "bg")]
    worst = min(((contrast(p[a], p[b]), f"{a}/{b}") for a, b in pairs))
    tr = min(contrast(c, g) for row in p["tracks"] for c in row for g in (p["bg"], p["surf"], p["raised"]))
    return worst, tr


def main():
    tracks, loops, subs = night_shades()
    night = {k: hexrgb(v) for k, v in NIGHT.items()}
    night["tracks"] = [[hexrgb(v) for v in row] for row in tracks]
    night["loops"] = [[hexrgb(v) for v in row] for row in loops]
    night["subs"] = [[hexrgb(v) for v in row] for row in subs]
    night["light"] = False
    all_ = [("NIGHT", night)] + [(n, build(n, bg, surf, text, c, s, tracks, loops, subs)) for n, bg, surf, text, c, s in PALETTES]
    all_.append(("PHOSPHOR", build_phosphor(tracks, loops, subs)))
    all_.append(("PHOS HI", build_phosphor(tracks, loops, subs, PHOS_HI)))  # before LCD: LCD stays last (tools.cpp, tests)
    dict(all_)["NEON"]["line"] = hexrgb(NEON_LINE)
    all_.append(("PAPER", build_paper(tracks, loops, subs)))
    all_.append(("MINT", build_phosphor(tracks, loops, subs, MINT)))
    all_.append((LCD[0], build_lcd(*LCD)))
    for name, p in all_:
        for key, rgb, inks in MARKS:
            p[key] = p["text"] if name == "LCD" else fit_mark(rgb, p, inks) # LCD: every mark in its ink
        p["opposite"] = [fit_opposite(row[0], p["panel"], p["light"]) for row in p["tracks"]]
        (w, which), tr = weakest(p)
        print(f"{name:9} weakest {which} {w:.2f}  tracks min {tr:.2f}{'' if name in KEEP else '  (not offered)'}")
        if name in KEEP:
            for key, _, inks in MARKS:
                ink = mark_ink(p, key, inks)
                print(f"{'':9} {key} #{rgbhex(p[key]):06X} on BG {contrast(p[key], p['bg']):.2f}, its label in {ink.upper()} "
                      f"{contrast(p[key], p[ink]):.2f}")
            rows = (p["panel"], p["raised"])
            low = min(contrast(o, g) for o in p["opposite"] for g in rows)
            off = max(abs(contrast(o, g) - contrast(t[0], g)) for o, t in zip(p["opposite"], p["tracks"]) for g in rows)
            print(f"{'':9} opposites min {low:.2f} on PANEL and RAISED, at most {off:.2f} off their tracks'")
    built = dict(all_)
    all_ = [(name, built[name]) for name in KEEP]

    keys = ["bg", "panel", "surf", "raised", "quiet", "line", "text", "sec", "mid", "dim", "rec", "amber", "play", "ice"]
    h = lambda c: f"0x{rgbhex(c):06X}"
    lines = ["// SPDX-License-Identifier: AGPL-3.0-only",
             "// Copyright (C) 2026 Kerem Kilic (Ellic Studio)",
             "// Written by tools/gen_palettes.py: change the script, not this file.",
             "#pragma once",
             "#include <array>",
             "#include <cstdint>",
             "",
             "// The screen's palettes (Settings > SCREEN > Palette; ui/tokens.h use_palette()): Worn PK's four, NEON, PHOS HI,",
             "// CANDY on cream and PAPER, the site's (tools/gen_palettes.py KEEP). Each keeps every track's hue and moves its lightness until it",
             "// reads on that palette's grounds (the tracks are Worn PK's Logic template's colors, ui/shades.h).",
             "// The pads keep ui/shades.h: a palette changes the screen only.",
             "namespace melodee::ui {",
             "",
             "struct PaletteSpec {",
             "    const char* name;",
             "    uint32_t " + ", ".join(keys) + ";",
             "    std::array<std::array<uint32_t, 3>, 16> tracks;",
             "    std::array<std::array<uint32_t, 3>, 4> loops;",
             "    std::array<std::array<uint32_t, 3>, 8> subs; // the mixer's submixes",
             "    bool light; // a light ground (CANDY, PAPER)",
             "    int face;   // a face of its own (ui/faces.h), whatever Settings' Font says; -1 none",
             "    // Found OS 0.10.21 (tools/gen_palettes.py MARKS): Song's punch-in FX amber and its loop blue, after the rest so",
             "    // the tools that read this file's first line of each palette (the mockups') still find what they did.",
             "    uint32_t fx, looping;",
             "    // Found OS 0.10.24 (tools/gen_palettes.py fit_opposite): each track color's opposite, a note out of the key on",
             "    // Roll; on a line of its own after FX and LOOPING, so the line before still reads as it did.",
             "    std::array<uint32_t, 16> opposite;",
             "};",
             "",
             f"constexpr std::array<PaletteSpec, {len(all_)}> palettes {{{{"]
    for name, p in all_:
        lines.append(f'    {{"{name}", ' + ", ".join(h(p[k]) for k in keys) + ",")
        lines.append("     {{" + ", ".join("{" + ", ".join(h(c) for c in row) + "}" for row in p["tracks"]) + "}},")
        lines.append("     {{" + ", ".join("{" + ", ".join(h(c) for c in row) + "}" for row in p["loops"]) + "}},")
        lines.append("     {{" + ", ".join("{" + ", ".join(h(c) for c in row) + "}" for row in p["subs"]) + "}},")
        lines.append(f"     {'true' if p['light'] else 'false'}, {FACE.get(name, -1)}, {h(p['fx'])}, {h(p['looping'])},")
        lines.append("     {{" + ", ".join(h(c) for c in p["opposite"]) + "}}},")
    lines += ["}};", "",
              "// Frank's drums in each palette above, Kick, Snare, Hats and Ghosts (tools/gen_palettes.py DRUMS: the FM-1's,",
              "// the same on every Sample Found device whatever track Frank is on; ui/tokens.h drum_shade()).",
              f"constexpr std::array<std::array<uint32_t, 4>, {len(all_)}> palette_drums {{{{"]
    lines += ["    {{" + ", ".join(f"0x{c:06X}" for c in DRUMS[name]) + "}}, // " + name for name, _ in all_]
    lines += ["}};", "", "} // namespace melodee::ui", ""]
    (ROOT / "src/melodee/ui/palettes.h").write_text("\n".join(lines))


if __name__ == "__main__":
    main()
