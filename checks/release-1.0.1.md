# Found OS 1.0.1

Worn PK on 2027-01-01: "get started on the fixes for 1.0.1 now". Fixes, and since 2027-01-02 a new startup screen: of the quiet house, Worn PK wrote "that's the winner! build it out and include in the 1.0.1 startup screen". No new control. A project saved on 1.0.0 opens the same, and one saved on 1.0.1 opens on 1.0.0.

## What was wrong in 1.0.0

1. **A file on the MPC's internal drive could be renamed or changed,** though Found OS says it changes nothing inside the MPC. Two ways in:
   - A project that plays a sample from the internal drive, whose name holds `xxxbpm` or `yy` or that Found OS made, with its key or tempo set on TUNE: saving filled the name in there.
   - A Found OS project (`.mldp`) kept on the internal drive: it opened in place, and its sheet offered Save, Rename, Move and Delete.
2. **The runaway guard.** After a catch, a sound passed through over full scale could stay silent. A sample that isn't a number in the left channel was missed when it fell in a block's last one to three samples. A catch stayed on after the effect, plug-in or punch-in was changed.
3. **NOW on the Sequences page said "Empty"** for a sequence with notes and no name.
4. **An extra hit at the end of a one-bar groove** with Feel at Rigid or looser, in 11 of the 100 grooves.
5. **The READMEs of found-os-core and found-os-base** were still Melodee's own.

## What everything should do

| # | Sequence | Expected | Test |
| --- | --- | --- | --- |
| 1 | Save a project that plays `Loop-xxxbpm-yy.wav` from the internal drive, key and tempo set | The file keeps its name. The project keeps the key and tempo | `--melodee-key-check`, "off the card" |
| 2 | The same with a file Found OS made (a take, a trimmed sample) moved there | The same | the same |
| 3 | The same through a link on the card, or a path with `..`, that ends on the internal drive | The same | the same |
| 4 | The same sample on the card | Filled in as before | the same check's older cases |
| 5 | Files list, INTERNAL, a Found OS project | Its sheet has Load and Load kit only; ERASE and SHIFT + ERASE do nothing | `--melodee-project-check` |
| 6 | Load it | A copy opens from the top of the card's `FoundOS/Projects`, with its loops, prints and recordings. The notice says so. The original is the same to the byte | the same |
| 7 | Load it again | A second copy, "2" after its name; the first copy is not touched | the same |
| 8 | The card full or write protected | "Could not copy to the card", nothing opened, nothing left half copied | the same, not as root |
| 8a | The same at power-on, its project on the internal drive | Said, at every power-on until it can be copied | the same, not as root |
| 8b | A damaged project on the internal drive | "Could not open" and its name; nothing put on the card, however often it is tried | the same |
| 9 | Save, rename, move, delete or open at start asked for a path off the card | "Not on the card: left as it is" | the same |
| 9a | A project on the card renamed or moved to a place off it, which no page offers | The same | the same |
| 10 | Open at start, or the last project, was on the internal drive in 1.0.0 | At power-on its copy opens, once; the next power-on opens that same copy | the same |
| 11 | Load kit from it | The kit loads, nothing is copied | the same |
| 12 | Not a number once in an effect, a hot sound through it after | One block lost, the rest heard, over full scale or not | `core/tests/runaway_tests.cpp`, `guard_watch()` |
| 13 | Not a number anywhere in a block of 1, 3, 7 or 128 | Caught, on either side | the same |
| 14 | A caught effect, plug-in or punch-in replaced, or the punch-in pressed again | Heard at once | the same, `guard_effect()`, `guard_host()`, `guard_punch()` |
| 15 | Every effect at its extremes | None runs away, and the guard never trips on one that doesn't | the same program's stress test, a minute of silence each |
| 16 | A plug-in that runs away for good | Silent within 100 ms, and it stays silent | `guard_host()` |
| 16a | An effect that runs away again after each clear, at 12 or 60 dB a second with nothing going in or a sound up to +6 dBFS, and at 1, 2 and 5 under a sound at full scale | Caught again within 5 minutes, it is held to full scale alone and must stay under it for 2 s, then 4, to 32. Over full scale for under 12 s in all, never after the first 30. The slow ones: nothing over +6 dBFS after 200 s | `guard_watch()` |
| 16b | An infinite sample given to an effect | It counts as silence when working out what may come out | the same |
| 16c | An instrument plug-in after a catch | Held to full scale, as in 1.0.0, since it has no input to measure by | `guard_instrument()` |
| 17 | NOW on a sequence with notes, or held moves, or Frank live, and no name | "No name"; with nothing, "Empty"; with a name, its name | `--melodee-sequence-check` |
| 18 | Frank in a sequence of 1, 3 or 5 bars, every groove, Feel and seven Timings | No hit at the end that belongs to the next bar, none lost | `tests/found_generate.cpp` |
| 19 | Frank in 2, 4 or 8 bars | The same hits as 1.0.0, to the last bit | the same, and its 65,060 cases |
| 20 | PRINT, and a take, of one bar | What is heard is what is written | `--melodee-generate-check` |

### The startup screen

| # | Sequence | Expected | Test |
|---|---|---|---|
| S1 | Found OS starts | The palette's ground, the house with every window lit, KB's board against its left wall, and Found over OS in outline letters beside it | `test_boot_intro_shows_the_quiet_house` in `tests/test_found.py`, in all four palettes |
| S2 | The wren | Comes in from the right, lands on the roof once, and stays as her approved drawing | the same |
| S3 | The windows | The top left turns and shows Frank, and turns back. Then the lower right does the same for Jackie. Never both at once | the same |
| S4 | The line to Melodee | BUILT ON MELODEE BY KEREM KILIÇ along the foot, gray, all the while the house shows | the same |
| S5 | The credit screen | As in 1.0.0, Sample Found's mark on it, for 2 s, then the app fades in | the same |
| S6 | A button or pad pressed at any moment, mid-flight or mid-turn | What shows fades out over the app in 350 ms | the same |
| S7 | Any palette in Settings | Every part reads on that ground. Nothing crosses the words or the screen's edge, the flight included | the same in all four, and every tenth of a second by eye |
| S8 | A slow frame, or several missed | The next frame is where the clock says, and nothing is left behind | the same: twelve moments of a whole run match the same moments drawn alone |
| S9 | The cost | A frame draws well within a thirtieth of a second on the MPC, and no memory grows | `--melodee-boot DIR` prints what drawing took. Emulated, on a cloud machine: 13 ms the slowest frame, against 18 for the app's own page, and 0.2 s the first frame, which loads the fonts. Not measured on an MPC |

The drawing and its timing are Worn PK's pick, delivered with still pictures of every palette and eleven moments. Each
was laid beside the same moment here: the house, the board, the wren, Frank, Jackie and the words match to an edge
pixel. The line to Melodee keeps the lettering it had in 1.0.0, which the pictures drew in another face.

Broken on purpose, each failing the test: Jackie's window turning with Frank's, a head not cut to its opening, the wren
9 px off her place, her color the same in every palette, a press that doesn't hold the frame still, no line to Melodee,
the still part left out after the first frames, the board with no drum hit cut in it, and Sample Found's mark drawn over
the house. The press and the board passed at first, and the test gained a line for each.

## Broken on purpose, 2027-01-02

Each was put into a copy of the code, and the check named failed.

| Taken out | Caught by |
| --- | --- |
| The card test before a sample is renamed | key check, 6 failed |
| The card test before save, rename, move, delete and open at start, and before a project opens in place | project check, 10 failed |
| "No name" | sequence check, 2 failed |
| The engine telling Frank the sequence's length | generate check, a take of one bar, 11 of 11 grooves |
| The first-beat rule | `found_generate`, at every Timing |
| Not a number in a block's last samples | `runaway-tests`, 14 checks |
| A held effect hearing a hot input | `runaway-tests` |
| The fresh start for an effect, a plug-in, a punch-in | `runaway-tests`, one each |
| Counting a runaway that comes back, and an infinite input as silence | `runaway-tests`, 7 checks |
| A held effect listening to its input at all times | nothing at first, so a case was added: a hot block right after a catch in a quiet passage |

## The harsh critic's first pass, 2027-01-02: NOT YET

1. Under a hot input, a loop that ran away again after each clear was let back in, where 1.0.0 had held it. Rows 16a and the guard's own notes. Older than this release, and fixed with it: a slow climb burst to +12 dBFS every few seconds for good.
2. A damaged project on the internal drive left a new copy on the card at each try and said it had opened. Row 8b.
3. At power-on with the card full nothing was said. Row 8a.
4. The store tested where a file came from, never where it went. Row 9a.
5. An infinite sample going in kept the guard open for a second. Row 16b.
6. A new plug-in at a removed one's address kept its hold.
7. The notice that a project opened as a copy gave way to the one about an older file. The copy's now comes first.
8. `licence` and a long line in the two THIRD_PARTY files.

It also compared Frank with 1.0.0 in 2, 4 and 8 bars, punch-ins held: 10,200 cases, none different.

## Left as it is

- Two glitches within 5 minutes on a sound over full scale mute that effect until the sound has stayed under full scale for 2 to 32 seconds. 1.0.0 muted it at the first; with short breaks in the sound it can now be longer.
- A save that fails says "Could not save", and the Project page still reads SAVED until the next change. Older than this release.
- A plug-in is someone else's program and can write where it likes. Found OS gives it no path on the internal drive.
- Flam's grace note, 25 ms ahead of a snare on a bar's first beat, still falls in the bar before in a one-bar take.

## Results, 2027-01-02

| Run, on the final version | Result |
|---|---|
| Chop 46, fix 396, Frank 93, instrument 109, key 321, kit 75, overview 101, Pad FX 63, project 64, Wren 144, sequence 97, song 174, template 43 | 0 failed, on the ARM build by emulation |
| Project check as a user who can't write the card | 66 checks, 0 failed |
| Random moves, 12 seeds of 3,000; every page drawn; the power-on self-test of the release build | passed |
| The startup screen's test, in all four palettes | passed |
| The Python tests, 102 | passed, 8 skipped. The web server's mDNS test fails in the build container, on 1.0.0's code as well, and passes outside it |
| Core tests and the guard's own cases | passed |
| The stress test, every effect at its extremes | 7,065 cases, 0 failed, and the guard never cleared an effect that wasn't running away |
| The harsh critic | NOT YET, then SHIP twice, the second on `5d2cebd`; then SHIP on the zip, with corrections to the release notes and the steps below, taken. On the startup screen: SHIP on `d472bbf`, with THIRD_PARTY.md's account of it to bring up to date, taken |
| **The seven steps below, on an MPC Sample** | passed, Worn PK, 2027-01-02, the startup screen included: "I didn't find any issues during the testing." The zip is `769fc672...`, built from `4894c3a` |

**Not run:** the companion and preset checks, which need plug-ins given to them. The rename on the internal drive was never recreated on an MPC: that fix is proven by the tests here.

## To run on an MPC Sample

1. The 1.0.1 zip over 1.0.0: it starts with the projects there, and ABOUT shows 1.0.1. The house comes up, Wren is seen flying in from the right and lands, Frank's window turns, then Jackie's, then the credits. At a second start, a button or a pad skips it.
2. In a copy of a project whose kit has a pedal hat: a new sequence, 1 bar at 60 BPM. NOW says Empty.
3. Frank on, groove 4, Drunk: no pedal hat just ahead of the one. 1.0.0 played one. NOW says No name.
4. A project that uses reverb or echo sounds as before.
5. A demo from the internal drive, its sample's BPM set on TUNE, saved, and opened after a restart: every sound plays.
6. `autorun` and `autorun.sh` deleted: Akai's app starts with no question, and the same demo plays there.
7. Both put back: Found OS starts with the projects there.
