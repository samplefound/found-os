# Found OS 1.0.0, the first public release

Worn PK on 2027-01-01: "I want release publicly", "Release should be v1.0.0", and to Timing and Jolt for Frank, "Yes build them".

## What everything should do

| # | Sequence | Expected | Test |
| --- | --- | --- | --- |
| 1 | The Frank page, hold **+** | The cards are FEEL and TIMING, and B3 reads JOLT | `--melodee-generate-check`; preview `generateplus` |
| 2 | **+** held, K2 | TIMING, -40 to +40 ms; letting go of + steps no pad bank; one undo step | the same |
| 3 | Timing at any setting, any tempo | Every drum but the kick moves by that many ms, held inside the two bars; none lost or doubled, the knob turning or not, and none lost where Play starts part way | `tests/found_generate.cpp`, `timing_cases()`: every third groove, seven settings, four tempos |
| 4 | Timing at 0 | The same hits as before, to the last bit Frank's MPC plugin gives | the same program's 65,060 cases |
| 5 | Timing with a punch-in held | The punch-in plays the same 32nds; Flam's grace stays 25 ms ahead of its snare | the same |
| 6 | PRINT, and a take | The notes are written where they are heard | `--melodee-generate-check` |
| 7 | The tempo changes | Timing stays the same number of ms | the same |
| 8 | **+** held, B3 | Another groove, never the one playing; Takes Original, Densities As played, Feel and Timing kept; one undo step; nothing printed | the same |
| 9 | A project saved before 1.0.0 | Opens with Timing at 0. A project with Timing at 0 is the same file as before | `core/tests/core_tests.cpp` |
| 10 | A project with Timing set, opened in 0.10.45 or older | Opens; Timing is not heard there and is lost when it is saved there | read in the source |
| 11 | `tools/make_release.py v1.0.0` | A zip of `autorun/`, `autorun.sh` and the texts, every file in SHA256SUMS; it refuses changes that aren't committed | `tests/test_release.py` |
| 12 | The zip's start script on a card with no `FoundOS` folder | It checks the firmware and the files, tests the program, starts it, and hands back to Akai's app when it stops or can't start | see the results below |

## Broken on purpose, 2027-01-01

Each of these was put into the code, and the check it names failed, then it was taken out: Timing ignored by the page and PRINT; ignored by the player; moving the kick too; PRINT writing it at the wrong tempo; JOLT landing on the groove playing; JOLT printing instead; K2 with + held stepping the pad bank; early hits worked out too late; a played hit playing again; the first hit lost when Play starts part way (no check caught this one at first, so one was added); a hit skipped as the knob turns; late hits dropped as it turns.

## What can't be checked here

The zip has not been tried on a real MPC Sample: that is the last test before it is published.

## Results, 2027-01-01

- The full test run: 100 tests, none failed, 8 skipped (they need the unit, the Mac or the build image). `--melodee-generate-check` 79 checks, 0 failed. `--melodee-monkey` 12 runs of 3,000 presses, 0 failed.
- The zip, built from `f79c72e` for the Sample's processor: 57 files, all in SHA256SUMS or RELEASE.sha256. The program in it passes its own start test under an emulator.
- The zip unzipped onto a pretend card with no `FoundOS` folder, its real start scripts run with the unit's `systemctl` and firmware file stood in for:

| The card | Expected | Result |
| --- | --- | --- |
| As unzipped | Starts | Started, with the hand-back to Akai's app in place |
| Copied with a Mac, which adds `._` files and `.DS_Store` | Starts | Started |
| One file inside changed | Akai's app stays | "Card files changed; stock left running" |
| The program cut short by a bad copy | Akai's app stays | the same |
| A firmware it doesn't know | Akai's app stays | "Unknown stock firmware; stock left running" |
