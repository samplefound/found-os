# Found OS's screens in Sample Found's look (0.10.45)

What Worn PK approved on 2027-01-01, from the mockup: the launch screen on two lines of outline letters with a gray
line to Melodee, the rest of the screens in the site's look, a Paper palette, and Frank and Wren for Generate and
Render. Nothing a control does changes.

## What everything should do

**Rows 1 to 4 are history since 1.0.1:** the startup is the quiet house, in `checks/release-1.0.1.md`.

| # | Sequence | Expected | Test |
| --- | --- | --- | --- |
| 1 | Found OS starts | The ground alone, a blinking cursor, then "Found OS" typed in outline letters, Found over OS, a letter every 110 ms | `tests/test_found.py` `test_boot_intro_types_pops_and_credits` (CANDY, NEON, PAPER) |
| 2 | From the first letter | BUILT ON MELODEE BY KEREM KILIÇ along the foot, gray, never as strong as the word | the same |
| 3 | The word is typed | The cursor returns beside OS and pops into Sample Found's mark, the pad pink | the same |
| 4 | 3.7 s on | The credit screen, then the app at 5.9 s. No press is needed and any press skips it as before | the same; the skip is unchanged code |
| 5 | Any page, any of the four palettes | No text cut off, every key and knob shown has its job | `MELODEE_PALETTE=0..3 build/foundos --melodee-preview DIR`: 505 pages, 0 and 0 |
| 6 | Any page, any other font | No more cut text than 0.10.44 had | `MELODEE_FONT=0..8`, the same run |
| 7 | Settings, SCREEN, Palette | Four cards, PAPER last; the page changes as the wheel moves; B1 puts back the one before | previews `settingspalette`, `--melodee-monkey` |
| 8 | A settings file from 0.10.44 | Opens on the palette it had (the numbers 0 to 2 are unchanged) | `tests/melodee.cpp`, settings |
| 9 | A settings file saying PAPER, opened in 0.10.44 | That build has three palettes: it clamps the number and opens on CANDY | read in 0.10.44's source |
| 10 | A project saved in 0.10.44 with a Generate or a Render track | Opens with the same groove and chords; only the names on screen read Frank and Wren | `--melodee-generate-check`, `--melodee-render-check`, `--melodee-project-check` |
| 11 | Anywhere a person reads it | Frank and Wren, in standard lettering. RENDER in Settings, About is the audio load, not Wren | grep of on-screen strings; the previews |
| 11a | Frank's page in each palette, on any track | Kick red, snare blue, hats green, ghosts teal, the FM-1's own numbers for that ground: lanes, names (a darker tint on CANDY and PAPER) and the Take and Density knobs | `test_franks_drums`; previews `generate`, `generateshift`, `generateminus`, `generateplus` |
| 12 | Every gesture on every page | As 0.10.44 | all fifteen `--melodee-...-check` runs, the Python suites |
| 13 | Shift, Pad Bank, Knob FX held; a question; the exit sheet; an empty track; a track loading; no card | The same look, nothing left of the page under it where it should be covered | the previews of each |

## What can't be checked here

The screen itself: how the thin outline and the hairlines read on the MPC Sample's 320 x 240 panel, Paper in daylight,
and the time the boot takes on the unit.

## Faults found

**2027-01-01, a critic that didn't build it, first pass: NOT YET, 13 faults.** All but the two marked were fixed the same day.

1. Frank's KIT page tagged the pads in the track's colors, not his drums'. Fixed, and `test_franks_drums` now looks there too.
2. `release/README.txt` still said Generate and Render. Fixed.
3. Auto Sample: the count under SAMPLES ran into KEYS (older than this build). Fixed: it keeps 4 px clear or is left out.
4. A punch-in in hand and sounding looked misdrawn: its ring sat on the cell's edge. Fixed: 2 px in.
5. core has to be pushed before this repo: it goes first.
6. The groove's name kept its underscore. Fixed on the screen: Neon Snap.
7. The exit sheet's three words were two sizes. Fixed: one size.
8. A page's big titles showed through a question. Fixed: dimmed as far as the song export's.
9. Some pages left the knob strip's place bare under a picture that ends above it, others hatched it. Fixed: hatched.
10. Long knob labels are in mixed case beside capitals. Left: it is how 0.10.44 fits a label too long for its column.
11. SENDS: the letter in hand touched the effect's name. Fixed: 3 px.
12. Dim numbers on empty pads read at 2.2 to 2.5 to 1 on three palettes. Left: the three older palettes' own values, and they mark what is empty.
13. A comment over the wrong function. Fixed.

**The same critic, second pass: NOT YET, four faults, two of them from the fixes above.** All fixed the same day.

1. REDO BAR armed: the hatching ran over its live BARS card. Fixed: hatched once it runs, when no pot has a job.
2. Auto Sample in M Plus Rounded: CARD lost its MB. Fixed: only the count under SAMPLES may be left out.
3. Project with SHIFT held: its hatching stopped in a hard line. Fixed: not dimmed there.
4. `release/README.txt` named Frank and Wren without saying what they do. Fixed.

**The same critic, third pass: SHIP.** One small thing left for later: on Project's list a knob card with no SHIFT job stays
bright while SHIFT is held.

**Found by the last runs, 2027-01-01, both outside the restyle:**

1. A build made on an Intel or AMD computer puts desktop stand-ins for the wrong processor in the plug-in support pack:
   `tools/plugin_support/make_stubs.py` calls `cc`. Caught before the file went anywhere, and built again with `cc`
   pointing at the ARM compiler. `build.sh` builds inside an ARM container, so it never had this.
2. core's `runaway-tests` fails 17 checks on an Intel or AMD computer, all about a sample that is not a number. The plain
   loop in `engine/runaway.h` `block_peak` loses one in the left channel when the right one is good. The MPC Sample runs
   the ARM version of that loop, and there every one of them passes. Not changed here.

## Last run: 2027-01-01, commit 95bfb8b, 0.10.45-test

| What ran | Result |
| --- | --- |
| The Python suites, core's included | all pass |
| `--melodee-preview`, all four palettes | 505 pages each, 0 text issues, 0 control breaks |
| The ARM file under emulation: self-test, `--melodee-monkey`, thirteen `--melodee-...-check` runs | 0 failed |
| The ARM file's previews in PAPER | 505 pages, 0 and 0; the same pages as the desktop build but for the version line and edge pixels a shade or two apart |
| The ARM plug-in pack | 28 of 28 libraries load; the 32-bit bridge starts |
| core's `runaway-tests`, the guards, for ARM under emulation | 0 failed |
| core's `runaway-tests`, every effect at its extremes, a minute each, on an Intel or AMD computer set to round tiny numbers to zero as the Sample does | 7,065 cases, 0 failed |

The file is 40,486,264 bytes, SHA-256 `61979b231c55ca8706ea82658e5406bdfa73387c382064fa3af766d051f1bed0`. Not run on an MPC Sample.
