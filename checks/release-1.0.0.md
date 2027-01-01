# Found OS 1.0.0, the first public release

Worn PK on 2027-01-01: "I want release publicly", "Release should be v1.0.0", and to Timing and Jolt for Frank, "Yes build them".

## What everything should do

| # | Sequence | Expected | Test |
| --- | --- | --- | --- |
| 1 | The Frank page, hold **+** | The cards are FEEL and TIMING, and B3 reads JOLT | `--melodee-generate-check`; preview `generateplus` |
| 2 | **+** held, K2 | TIMING, -40 to +40 ms; letting go of + steps no pad bank; one undo step | the same |
| 3 | Timing at any setting, any tempo | Every drum but the kick moves by that many ms, held inside its own bar; none lost or doubled, the knob turning or not, in a sequence of one, three or five bars too, and none lost where Play starts part way | `tests/found_generate.cpp`, `timing_cases()`: every third groove, seven settings, four tempos |
| 4 | Timing at 0 | The same hits as before, to the last bit Frank's MPC plugin gives | the same program's 65,060 cases |
| 5 | Timing with a punch-in held | The punch-in plays the same 32nds, one pressed just ahead of the beat loses no hit and doubles none; Flam's grace stays 25 ms ahead of its snare | the same |
| 6 | PRINT, and a take | The notes are written where they are heard | `--melodee-generate-check` |
| 7 | The tempo changes | Timing stays the same number of ms | the same |
| 8 | **+** held, B3 | Another groove, never the one playing; Takes Original, Densities As played, Feel and Timing kept; one undo step; nothing printed | the same |
| 9 | A project saved before 1.0.0 | Opens with Timing at 0. A project with Timing at 0 is the same file as before | `core/tests/core_tests.cpp` |
| 10 | A project with Timing set, opened in 0.10.45 or older | Opens; Timing is not heard there and is lost when it is saved there | read in the source |
| 11 | `tools/make_release.py v1.0.0` | A zip of `autorun/`, `autorun.sh` and the texts, every file in SHA256SUMS; it refuses changes that aren't committed | `tests/test_release.py` |
| 12 | The zip's start script on a card with no `FoundOS` folder | It checks the firmware and the files, tests the program, starts it, and hands back to Akai's app when it stops or can't start | see the results below |

## Broken on purpose, 2027-01-01

Each of these was put into the code, and the check it names failed, then it was taken out: Timing ignored by the page and PRINT; ignored by the player; moving the kick too; PRINT writing it at the wrong tempo; JOLT landing on the groove playing; JOLT printing instead; K2 with + held stepping the pad bank; early hits worked out too late; a played hit playing again; the first hit lost when Play starts part way (no check caught this one at first, so one was added); a hit skipped as the knob turns; late hits dropped as it turns.

## The harsh critic's first pass, 2027-01-01: NOT YET, 8 faults, all fixed

1. An early TIMING played the next bar's first hit at the end of this one, so a one-bar or three-bar sequence doubled a drum (70 of 100 grooves). Each hit now stays inside its own bar. The FM-1 holds it to the two bars, where its grooves always run both (Claude's call). Two new checks: the player over one, three and five bars, and PRINT over one bar, every groove.
2. The plug-in runtime's license text named the Melodee project, offered source in its name, and listed each package's version twice. It names Found OS and points to each Debian source package once.
3. The licenses of eleven libraries inside JUCE were missing. They are in `licenses/juce/`, with `JUCE.spdx.json`, and a test holds the list.
4. A punch-in pressed 5 to 35 ms ahead of its 16th lost its first hit when TIMING was early. It now plays at the press. New check.
5. The guide says a hit on a bar's first beat is never early, and that swing moves the hits again after TIMING.
6. Developer Mode is a numbered step in the zip's README and the quickstart.
7. samplefound.com said the MPC Sample always asks before it runs the card. That is firmware 1.4.
8. `sd-update.sh` left the zip, since Found OS has no updater, and the README's links go to its own version's pages.

Broken on purpose, each caught: the bar limit put back to two bars (by both checks), the fix for a punch-in pressed ahead taken out, and that fix playing a hit twice.

## The critic's second pass, 2027-01-01: SHIP, with four small faults

1. Roll speeding up (A14): its last hit, on the bar's last 32nd, stayed put while an early TIMING moved the rest. Fixed, with a check that fails without the fix.
2. Older than this release, and left: with FEEL at Rigid or looser, 11 of bar 2's first-beat hits across the 100 grooves fall just ahead of the bar line, so a one-bar sequence plays that hit at its end, TIMING or not.
3. With TIMING early, FLAM pressed just ahead of a snare misses that snare's grace note. The guide says so.
4. The plug-in runtime's license text now names the Debian sources the 32-bit libraries were built from as well.

It also compared TIMING 0 with 0.10.45's engine over 20,000 random runs: 2,095,431 hits, all the same.

## On a real MPC Sample, 2027-01-01: passed

Worn PK installed the zip by hand on the card and passed all seven steps: it starts with the projects there; POWER and B3 bring Akai's app back, and it starts again; the launch screen is clear; PAPER reads at arm's length; Frank's drums have their colors and both he and Wren sound as before; TIMING at -40 and +40 ms; JOLT and its undo.

Not tried: firmware 1.3.0.12 and 1.4.0.7.

## Results, 2027-01-01

- The full test run: 102 tests, none failed, 8 skipped (they need the unit, the Mac or the build image). `--melodee-generate-check` 80 checks, 0 failed. `--melodee-monkey` 12 runs of 3,000 presses, 0 failed.
- The zip, built for the Sample's processor from the commit its VERSION names: 68 files, all in SHA256SUMS or RELEASE.sha256. The program in it passes its own start test under an emulator.
- The zip unzipped onto a pretend card with no `FoundOS` folder, its real start scripts run with the unit's `systemctl` and firmware file stood in for:

| The card | Expected | Result |
| --- | --- | --- |
| As unzipped | Starts | Started, with the hand-back to Akai's app in place |
| Copied with a Mac, which adds `._` files and `.DS_Store` | Starts | Started |
| One file inside changed | Akai's app stays | "Card files changed; stock left running" |
| The program cut short by a bad copy | Akai's app stays | the same |
| A firmware it doesn't know | Akai's app stays | "Unknown stock firmware; stock left running" |
