# Overview

[Contents](../GUIDE.md) · Next: [Coming from the stock MPC Sample](coming-from-the-stock-mpc-sample.md)

Found OS is a groovebox app for the MPC Sample. It runs from the microSD card
in place of the stock app. It changes nothing on the MPC itself.

A Found OS **project** has:

- **16 tracks**, one for each pad. A new project's tracks 1 to 14 are the
  track template, named and empty: it opens on the mixer's
  [overview](mixer-and-effects.md#overview), where a pad gives a track its
  type (see [Make a new track](tracks.md#make-a-new-track)).
  A track is one of these types:
  - **Kit** (SAMPLER): 128 pads in 8 banks (A–H), each pad playing a sample
    or a sampled instrument.
  - **Keygroup** (KEYGROUP): one sampled instrument, or one sample, played
    across the pads and keys.
  - **Plug-in** (PLUGIN): a VST3, LV2, CLAP or VST2 instrument from the card.
  - **MIDI**: notes, CCs and program changes sent to an external instrument.
  - **Audio**: a recording of the input in each sequence.
- **128 sequences**, in 8 banks (A–H) of 16. A sequence holds the notes and
  knob movements (Motion) of all 16 tracks, up to 128 bars long, with one
  length and one tempo for all of them and a key and scale of its own. Pick a
  sequence and every track changes when the one playing ends.
- **A song**: blocks of sequences played end to end, each a sequence and how
  many times it plays, as in Song mode on the old MPCs.
- **A mixer**: a level, pan and four sends per track, four buses (A–D) and
  the master. On a kit, each pad also has its own four sends.
- **Effects**: a six-slot chain on every track, bus and the master. A slot
  holds a built-in effect or a plug-in effect.
- **The Looper**: four audio loops (L1–L4) that follow the tempo.
- **Prints**: a track can be frozen. Its part of each sequence is rendered to
  audio on the card and plays from there, which saves CPU (see
  [Freeze a track](tracks.md#freeze-a-track)).

Around the project:

- **The Menu**: hold the encoder on any page. It lists the page's jobs and
  the 16 places, and opens the lessons (see [The Menu](basics.md#the-menu)).
- **Basic and Full**: Found OS starts on Full, which shows every page in this
  guide. Basic shows the stock app's pages plus tracks, plug-ins, the mixer
  and Song (see [Basic and Full](settings.md#basic-and-full)).
- **Plug-ins** go in `FoundOS/Plugins` on the card. The plug-in picker
  can also load one from any folder on the card (see
  [Plug-ins](plug-ins.md)).
- **The card**: everything Found OS makes is in the `FoundOS` folder, such
  as projects in `FoundOS/Projects` and samples in `FoundOS/Samples`. The
  only other folder Found OS needs at the card's top is `autorun` (see
  [Files on the card](projects-and-files.md#files-on-the-card)).
- **The web page**: connect the MPC to a computer with USB-C and open
  **http://foundos.local** while Found OS runs. Its tabs are **Device**
  (plug-in zips), **Files** (the card's files), **Quickstart**
  and **Manual** (this guide).
- **Updates**: Found OS has no updater; copy a new version to the card by
  hand (see [Updating Found OS](projects-and-files.md#updating-found-os)).

---

[Contents](../GUIDE.md) · Next: [Coming from the stock MPC Sample](coming-from-the-stock-mpc-sample.md)
