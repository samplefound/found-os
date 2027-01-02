# Found OS

Found OS runs on the Akai MPC Sample in place of Akai's app, started from the microSD card. It is built around the old MPC way of working: sixteen tracks, one to a pad, recorded into sequences that a song arranges, with Sample Found's [Frank](https://samplefound.com/frank) drum grooves and [Wren](https://samplefound.com/wren) chords built in.

It began as [Melodee](https://github.com/keremimo/melodee-sample), by Kerem Kiliç. The white boxes mark what Found OS adds, or does in a way of its own, and most of the rest started in Melodee.

<table>
  <tr>
    <td width="50%" valign="top"><img src="docs/images/readme/overview.png" alt="The Overview page: eight named tracks, with a box around the sequences each one plays in"><br><b>Overview.</b> Sixteen tracks down, sequences across, and a filled square wherever one plays.</td>
    <td width="50%" valign="top"><img src="docs/images/readme/frank.png" alt="Frank's page, boxed: groove 51, Plastic Crunch, as four lanes of drums over two bars"><br><b>Frank.</b> A drummer on any kit, with a hundred grooves and other parts for each drum.</td>
  </tr>
  <tr>
    <td width="50%" valign="top"><img src="docs/images/readme/wren.png" alt="Wren's page: box 1 is a chord on each of sixteen pads, box 2 is Sus, Color and Flip"><br><b>Wren.</b> Four progressions at a time, dealt in the key you picked (1). Sus, Color and Flip, for other versions of the chord you hold (2).</td>
    <td width="50%" valign="top"><img src="docs/images/readme/tune.png" alt="The Tune page: box 1 is the two keys heard in a loop, box 2 is the buttons that take one"><br><b>Tune.</b> The two keys it hears in a loop (1). Pick one, then move the loop to the key and tempo of the sequence (2).</td>
  </tr>
</table>

Every move, animated, is on [samplefound.com/found-os](https://samplefound.com/found-os).

Found OS changes nothing inside the MPC. It runs from files on the card, and when it stops, or fails to start, Akai's app comes back.

## Download

Downloads are on the [releases page](https://github.com/samplefound/found-os/releases). Each one is a zip that goes on the card with any computer, and names the commit its source is at.

Found OS is used day to day on one MPC Sample, on firmware 1.4.0.8. Not tested: firmware 1.3.0.12 and 1.4.0.7, and opening projects from much older builds.

## Before you start

- **Not affiliated with, endorsed by or supported by Akai Professional or inMusic.** MPC and MPC Sample are trademarks of inMusic Brands.
- **Back up your card first.**
- **On firmware 1.4, Found OS needs Developer Mode,** which lets a computer on the MPC's USB-C port log in as root with no password. The stock app also has code that can mark the MPC's boot settings as having used Developer Mode. What either means for a warranty is not known.
- **It starts only on the firmware it knows** (below). After an update to any other firmware it doesn't start, and Akai's app runs as before.
- It comes as is, with no warranty, as the license says.

## What it does

- **Sixteen tracks, one to a pad.** A track is a **Drum** kit (MPC drum programs load whole), a **Sample** kit (samples to chop across the pads), a **Keygroup**, a **Plugin** instrument or an **Audio** track. Hold **PAD BANK** and press a pad to pick a track from any page.
- **Sequences, as on the old MPC.** A sequence holds the notes of all sixteen tracks, with one length and one tempo for all of them. Hold **SEQ** and the pads are the sequences: press one and it plays when the sequence playing ends. Copy a sequence to start the next, or start a blank one. A new project asks for its tempo, key and scale, and each sequence can have a key and scale of its own.
- **Instruments play one note a pad.** Keygroup and plug-in tracks are always Poly, and **PAD BANK** steps them an octave at a time. Notes carry Akai's names (C3 is MIDI note 60). The arpeggiator has its own page, and the header shows **ARP** while it is on.
- **Wren's chords.** On a keygroup or plug-in track, Wren's layout puts one of its chords on each pad, in the project's key, from Wren × MPC's own engine, with its genre, strum and humanize on the Chords page. The chords can play through the arpeggiator. Wren is the only way to chords in Found OS.
- **Frank's grooves.** On a kit, Frank's layout plays a two-bar groove of kick, snare, hats and ghost notes on the kit's own pads, locked to the bar, from Frank × MPC's own engine: 100 grooves, Takes and Densities that change one drum's part, and five Feels. Hold **PAD FX** for its punch-ins, and **PRINT** writes the groove as notes.
- **Kits and sampling.** MPC drum programs (`.xpm`, `.xty`) and expansions (`.xpn`), 128 pads in 8 banks, 16 Levels, mute groups, Chop, Sample Record and Warp. Samples load from WAV, MP3, FLAC, Ogg Vorbis and AIFF files.
- **Keygroups** from MPC keygroup programs, Logic EXS24, SFZ, SoundFont and DecentSampler files, streamed from the card.
- **Editing.** Step Edit with per-step locks, ratchets and conditions; Roll, the note editor; Motion for knob and effect moves; Time Correct; and Recall, which keeps what you played without recording.
- **Mixer and effects.** A six-effect chain on every track, four buses and the master, sends from each kit pad, Knob FX, Flex Beat and a master compressor. **Pad FX** has two banks of 12 punch-ins, **TIME** and **TONE**, each with its own three knobs. Pad pressure never changes a punch-in: its knobs do.
- **A guard against runaway effects.** Every built-in effect's feedback dies out, a stress test runs each one at its extremes, and a guard after every effect, plug-ins included, clears one that runs away and names it on the screen.
- **Plug-ins** from `FoundOS/Plugins` on the card: VST3, LV2, CLAP and VST2 instruments and effects built for 64-bit ARM Linux, Open MPC plug-ins, and 32-bit ARM VST2 plug-ins through a bridge. Plug-ins built only for Windows or macOS don't run on the MPC.
- **Exports** of stems (each track, and each bus in use, as its own WAV), of a mixdown, and of an MPC 3 project.
- **Projects save themselves** 3 seconds after the last change while nothing plays, and the Project page shows **SAVED** or **UNSAVED**. A project from an older build converts when it opens, with the original kept beside it.

## What it needs

- An Akai MPC Sample on firmware **1.3.0.12**, **1.4.0.7** or **1.4.0.8**. Found OS has been tested on 1.4.0.8 only; the runtime under it starts on all three.
- On firmware 1.4: **Developer Mode** on, in the stock app's Settings on the **DEV ENHANCEMENTS (BETA)** page.
- A microSD card.

## Install

1. **Back up the card.** If it has a folder named `autorun` or a file named `autorun.sh` at its top level, move them somewhere safe: Found OS's replace them.
2. Download `Found-OS-MPC-Sample-<version>.zip` from the [releases page](https://github.com/samplefound/found-os/releases) and unzip it. It holds the folder `autorun` and the file `autorun.sh`.
3. Copy both to the top level of the card. Don't edit or rename anything inside them.
4. On firmware 1.4, switch **Developer Mode** on.
5. Put the card in the MPC and switch it on. On firmware 1.4, Akai's app asks whether to run the card's autorun script: press Yes. Found OS starts a few seconds later.

**To go back to Akai's app,** press **POWER** briefly, then **B3** (**MPC APP**). To stop Found OS from starting at all, delete `autorun` and `autorun.sh` from the card. Your projects stay in the card's `FoundOS` folder. Developer Mode is a separate setting, so switch it off too if you no longer need it.

The [quickstart](docs/QUICKSTART.md) goes on from there to a first beat.

## Build from source

You need Docker and Python 3.

```bash
git clone --recurse-submodules https://github.com/samplefound/found-os.git
cd found-os
./build.sh
```

`./build.sh` builds `build/foundos` for linux/arm64 in a Docker image, then runs the tests, a sound self-test, a monkey test (random presses on every control) and the page previews.

## Run it on the MPC

```bash
python3 device.py start
```

`device.py` reaches the MPC over SSH: on firmware 1.4, Developer Mode over USB-C. Connecting is covered in [found-os-base's README](https://github.com/samplefound/found-os-base#run-on-the-mpc), under "Run on the MPC". It reads the unit's model first and changes nothing unless it is an MPC Sample. `start` copies Found OS into the MPC's memory and runs it, `install-sd` puts it on the card to start at every power-on (on firmware 1.4 the stock app asks first, and Yes starts it), `uninstall-sd` takes it off the card, and `stock` goes back to Akai's app.

## Documentation

- [Quickstart](docs/QUICKSTART.md): install, a first beat, saving.
- [User guide](docs/GUIDE.md): every page and control.

## Report a problem

Open an [issue](https://github.com/samplefound/found-os/issues) with what you pressed, what you saw and the version (Settings, **ABOUT**, then **B3**). After a crash, add the report from the card's `FoundOS/Crashes` folder.

## Credits

Found OS started from [Melodee](https://github.com/keremimo/melodee-sample) by Kerem Kiliç (Ellic Studio), as it stood on 2026-11-25 (commit `c14eec5`), and has been changed by Sample Found from there. It is not Melodee, and is not made or supported by Ellic Studio. The runtime under it, [found-os-base](https://github.com/samplefound/found-os-base), and its engine and model, [found-os-core](https://github.com/samplefound/found-os-core), are forks of his sample-base and ellic-core.

Frank's groove statistics are adapted from the [Groove MIDI Dataset](https://magenta.tensorflow.org/datasets/groove) by Google LLC, licensed [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/): its 4/4 performances in funk, hip hop and soul, cut into two-bar windows and reduced to per-pad step statistics. No MIDI from the dataset is included. A fourth style is measured from a notebook of written drum patterns, reduced the same way, and no pattern from it is included.

Sources and attribution for everything else, JUCE, the plug-in SDKs and the fonts among them, are in [THIRD_PARTY.md](THIRD_PARTY.md).

## License

Found OS is licensed under the GNU Affero General Public License, version 3 only ([LICENSE](LICENSE)). In plain words: you may use it, change it and share it, and whoever shares a build, changed or not, shares its source under the same license. The license text is what governs.

Each file keeps the license and copyright its header names:

- **Files Sample Found wrote for Found OS:** AGPL-3.0-only, Copyright (C) 2026 Sample Found.
- **Melodee's files:** Kerem Kiliç's copyright, AGPL-3.0-only in `src/` and `base/`, MIT in `core/`.
- **Frank's and Wren's engines,** in `src/melodee/generate/` and `src/melodee/render/`: AGPL-3.0-only, Copyright (C) 2026 Sample Found, in each folder's `LICENSE.md`. They were under the PolyForm Shield License 1.0.0 until 2026-12-14, and the AGPL covers those earlier commits too.
