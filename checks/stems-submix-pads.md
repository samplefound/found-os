# Stems: every sound of a track in one of them

Found 2027-01-02 in 1.0.1 by reading the code, then reproduced. Worn PK, 2026-12-29: "Since these are public now, I need to fix issues and push as they arrive." Nobody has reported it.

## What was wrong

A kit's pad can play into a submix instead of the kit (the kit's Stage, SENDS, SHIFT + K2 OUTPUT). Such a pad was in `Mix.wav` and in no stem, and a kit with every pad sent away exported a silent file. STEMS wrote a file for each submix until 0.10.32. They were taken out on purpose ("no per-pad or submix stems", Worn PK, 2026-12-11), and the guide went on saying the pad was in the submix's file.

**A send bus fed only by single pads, a submix, a recorded send move or an LFO had no file.** Its reverb or delay was in `Mix.wav` alone. Only a track's own send counted. The guide's own "one reverb for snare and hat" leaves the kit's send at 0%, and a kit made on an MPC can arrive with sends on its pads, so this one is easier to meet than the submix. The independent check found it.

A pad under Knob FX while the song was exported was missing from its stem the same way.

## What everything should do

| # | Sequence | Expected | Test |
| --- | --- | --- | --- |
| 1 | Two hits, pad 2 on SUB 3, STEMS | `01 Acoustic Drums.wav` and `Mix.wav`, no submix file | `--melodee-template-check` |
| 2 | The same song with pad 2 on KIT | The kit's file is the same, within 1 in 100,000 | the same |
| 3 | The kit heard only through SUB 3 | It is in the kit's file, as loud as in `Mix.wav` | the same |
| 4 | The submix turned down or muted, or with an effect on it | The stem has the pad without them, as a whole track's stem is taken before its submix | `core/tests/core_tests.cpp`, `pads_sent_away_stay_in_the_stem()` |
| 5 | The kit's level, pan and mute | On the pad in the stem, as in the mix | the same |
| 6 | An effect on the kit that makes it late, or another track that does | The pad stays in time with the rest of the kit in the stem | the same |
| 7 | A pad under Knob FX | In the stem, without Knob FX | the same |
| 8 | A render that does take the submix (core only, Found OS never does) | The pad in the submix's stem alone, never twice | the same |
| 9 | `Mix.wav`, and all that is heard | Unchanged: only the export's own rows are touched | the older core tests, unchanged |
| 10 | A whole track sent to a submix | Unchanged: it was always in its own stem | `--melodee-template-check` and the older core tests |
| 11 | A pad's own send on bus A, the kit's at 0 | `17 Bus A.wav`, and it is heard in it | `--melodee-template-check` |
| 12 | A submix with a send, a pad playing into it | The same for its bus. That bus has the submix's effects on it, since the send leaves after them | the same |
| 13 | A send recorded as a move, the track's or a pad's | The same | the same |
| 14 | An LFO or follower on a send | Its bus has a file | the same, `stem_buses()` asked directly |
| 15 | No send; an empty pad's send; a submix nothing plays into; a send move in a sequence the song doesn't play | No bus file | the same |
| 16 | The submix soloed; the pad keying the Sidechain | The kit's stem has the pad | the independent check, in its own copy of the core tests |
| 17 | Live stems (not in Found OS's own build) | Unchanged | the core test |
| 18 | A kit with pads sent away | Freezing it is still refused, and the MPC 3 export still sends them to the same submix | read, not changed here |
| 19 | A loop playing in the Looper during the export | In `Mix.wav` only, as before, with its send's reverb. It isn't a track. The guide says so | read, not changed here |
| 20 | A keygroup's sound with a send of its own, which no page offers but an older file can hold | Its bus has a file | `--melodee-template-check` |

## Broken on purpose

Each of these fails the checks: the 1.0.1 engine (rows 2, 3 and the core test), no line to hold the pad back, no Knob FX, the pad added though its submix is taken, the kit's level and pan left off, the kit's own lateness left out, and the old rule for buses (rows 11 to 13).

Held for the simplified version of Found OS (Worn PK, 2027-01-02), so there is no 1.0.2 for it.

## Last run, 2027-01-02

On found-os 571d4bc with found-os-core at the commit it names, built for the MPC Sample and run in an emulator; the core tests on a PC.

- Every row above with a test passes. `--melodee-template-check` has 78 checks.
- The self test, the other thirteen `--melodee-...-check` runs, the monkey test and the page pictures pass. They ran just before row 20 and the guide's Looper line went in; the template and song checks ran again after.
- The full core test passes.
- The runaway test was stopped unfinished after about 45 minutes, with no failure printed. No effect and no guard changed. Run it whole with the release that carries this.

**Not tested:** an export on a real MPC Sample, and the files in Logic.

## Faults found by the independent check

| # | Fault | State |
| --- | --- | --- |
| 1 | A bus fed only by pads, a submix, a move or an LFO had no file | Fixed, retested |
| 2 | The guide said the submix's effects were only in `Mix.wav`, which isn't so when the submix has a send | Fixed, retested |
| 3 | This file lacked rows for solo, Sidechain, sends, live stems, freezing and MPC 3 | Fixed, retested |
| 4 | A Looper loop is in `Mix.wav` and in no file, and the guide didn't say so | The guide says it. The behavior is left as it was: a loop isn't a track |
| 5 | A keygroup's own pad send was passed over | Fixed, row 20 |

**Left as it is:** a bus can have a silent file, when its only feeder is a pad that is never hit or a muted track. 1.0.1 did the same. A submix eases in over about 3 ms the first time a pad plays into it, in `Mix.wav` too, so the stem's first hit is a little sharper than the mix's.
