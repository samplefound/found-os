# Found OS quickstart

This guide takes you from the release zip to a saved beat with a kit and a
plug-in instrument. For every page and control, read the
[user guide](GUIDE.md).

1. [Install](#1-install)
2. [Learn the controls](#2-learn-the-controls)
3. [Select a track](#3-select-a-track)
4. [Load samples into a kit](#4-load-samples-into-a-kit)
5. [Edit a pad](#5-edit-a-pad)
6. [Record a beat](#6-record-a-beat)
7. [Add a plug-in instrument](#7-add-a-plug-in-instrument)
8. [Save the project](#8-save-the-project)
9. [Exit Found OS](#9-exit-found-os)

## 1. Install

You need:

- An Akai MPC Sample with firmware **1.3.0.12**, **1.4.0.7** or
  **1.4.0.8**. On any other firmware Found OS does not start and the stock app keeps running.
- On firmware 1.4: **Developer Mode** on, in the stock app's Settings on
  the **DEV ENHANCEMENTS (BETA)** page.
- A microSD card.
- The release zip, `Found-OS-MPC-Sample-<version>.zip`, from
  [the releases page](https://github.com/samplefound/found-os/releases).

The zip holds the `autorun` folder and an `autorun.sh` file. The
`README.txt` and the licenses are in `autorun/melodee/`.

To install Found OS:

1. Back up the card. If it has an `autorun` folder or an `autorun.sh` file
   at its top level, move them somewhere safe. Found OS's replace them.
2. Unzip the release and copy the `autorun` folder and `autorun.sh` to
   the top level of the card. The card now has `autorun.sh`,
   `autorun/autorun.sh` and `autorun/melodee/`. Do not edit or rename
   anything inside them: the MPC does not start an autorun whose files
   have changed.
3. Optional: to use plug-ins, make a folder named `Plugins` inside the
   `FoundOS` folder on the card (`FoundOS/Plugins`) and copy your plug-ins
   into it. A plug-in's release zip can go in as it is: Found OS unzips it
   the next time the plug-in picker opens. See
   [Plug-ins](guide/plug-ins.md) for what runs.
4. On firmware 1.4, turn on **Developer Mode** in the stock app: Settings,
   on the **DEV ENHANCEMENTS (BETA)** page. Then switch the MPC off.
5. Put the card in the MPC and switch it on. The stock app starts first.
   On firmware 1.4 it asks whether to run the card's autorun script: press
   Yes. A few seconds later Found OS starts, with a new project open on the
   mixer's **OVERVIEW**.

Found OS changes nothing on the MPC itself. To stop it from starting, delete
the `autorun` folder and `autorun.sh` from the card. Your projects stay in
the card's `FoundOS` folder.

While Found OS runs, connect the MPC to a computer with USB-C and open
**http://foundos.local** in a browser. The page installs plug-ins, moves
files to and from the card, and holds this quickstart and the user guide.
To update Found OS, delete `autorun` and `autorun.sh` from the card and copy
the new version's in.

## 2. Learn the controls

The printed buttons keep their MPC meaning. The jobs printed under the pads
are **SHIFT** + pad, as on the stock app. The map below numbers each control.
[The panel](guide/basics.md#the-panel), in Basics, says what each one does in
Found OS.

![The MPC Sample's controls in Found OS](images/guide/panel.svg)

Every page uses the same layout. The picture below numbers its parts.
[The screen](guide/basics.md#the-screen), in Basics, says what each one is.

![The parts of a Found OS page](images/guide/screen.svg)

These controls work the same on every page:

| Control | Action |
| --- | --- |
| **B1**, **B2**, **B3** | Select the page or action named under each key. |
| **K1**, **K2**, **K3** | Set the value on the card above each knob. |
| Encoder (turn) | Move through a list, or fine-tune the lit card. |
| Encoder (push) | Open the item under the cursor, or move to the next card. |
| Encoder (hold) | Open the **Menu**: the page's jobs (**HERE**) and the 16 places (**GO**). |
| **SHIFT** + encoder push | Go back one page. |
| **SHIFT** + **−** / **+** | Undo / redo. |

Found OS starts on **Full**, which shows every page. **Basic** shows the
stock app's pages plus tracks, plug-ins, the mixer and Song. To switch, press
**SHIFT** + **Pad 8** (Settings) and turn **K1** (**FEATURES**). See
[Basic and Full](guide/settings.md#basic-and-full).

Found OS has four short lessons. Hold the encoder, press **B3** (**GO**),
then pad 16 (**LEARN**). See [Lessons](guide/basics.md#lessons).

## 3. Select a track

Found OS has 16 tracks, one for each pad. Pad 1 (bottom left) is track 1.

To select a track, hold **PAD BANK** and press a pad. This works on any
page.

A new project opens on the mixer's **OVERVIEW** with the track template:
tracks 1 to 14 are named (Acoustic Drums, Drum Machine, Accent Percussion,
Sample Chops, Piano, Elec Piano, Synth Keys, Synth Pad, Synth Arp, Bass,
Synth Bass, Guitar, Strings, Vox) and empty, their names dim. Tracks 15 and
16 say **Empty**. Press a pad to choose what that track is; its track types
open on the type its name is for
([step 4](#4-load-samples-into-a-kit) makes track 1 a kit). The other tracks
stay empty until you choose what they are (see
[step 7](#7-add-a-plug-in-instrument) and
[Make a new track](guide/tracks.md#make-a-new-track)).

The overview shows eight tracks at a time, each with its type and name, and
which of sequences 1 to 8 it has something in. **PAD BANK** shows the other
eight. Found OS opens on it when it starts, when you open a project and after
a new project's **START**. A pad or the encoder picks a track; push the
encoder to open it (the page **SAMPLE** opens), where the pads play it.
**SHIFT** + **ERASE** copies the selected track's part of the sequence in
hand into the sequence whose pad you press next; hold **ERASE** and press a
sequence's pad to erase the track's part of it. Hold **SHIFT** to set the
sequence's key, scale and tempo with **K1**, **K2** and **K3** (see
[Overview](guide/mixer-and-effects.md#overview)).

![The mixer's overview](images/screens/overview.png)

To mix the tracks, press **SHIFT** + **SEQ**, or **PAD FX** and **KNOB FX**
together, to open the
mixer. It opens on the overview. Hold **+** for the strips: every track is
a strip, the selected one lit. Hold **+** again to see its card (its sends,
EQ or compressor); hold **−** to go back, card to strips to overview. Press
a pad or turn the encoder to pick a track. The fader sets its level; on the
strips and the card, **K1**–**K3** set its sends A–C. Press **B2** for its
EQ and **B3** for its compressor (see
[The mixer](guide/mixer-and-effects.md#the-mixer)).

![The mixer](images/screens/mixer.png)

## 4. Load samples into a kit

Found OS reads WAV (16, 24 or 32-bit), MP3, FLAC, Ogg Vorbis and AIFF files (any sample rate;
a WAV up to 6 hours) from `FoundOS/Samples` on the card, or anywhere else on it. It can
also read the MPC's internal factory samples.

A kit is a **Drum** track or a **Sample** track. A Drum track loads an MPC
drum kit whole; a Sample track loads samples onto its pads, to build banks
of samples.

To load an MPC kit:

1. Select track 1 (hold **PAD BANK**, press pad 1, or press pad 1 on the
   overview). In a new project it shows the track types.
2. Turn the encoder to **Drum** and push it, then push it on **Card**.
   Track 1 is now a Drum track, and the browser opens with the card's MPC
   kits (`.xpm` and `.xty`) and folders. On a Drum track already made, press
   **SAMPLE SELECT** to open the browser.
3. Turn the encoder to move through the list. Push the encoder to open a
   folder. Press **B1** to go back out of a folder.
4. Press **B2** to switch between the card (**CARD**) and the MPC's
   factory samples (**INTERNAL**).
5. Push the encoder on a kit. It loads whole, at once: every pad, with its
   pad note map, colors and sends. **SHIFT** + **−** undoes it.

To load samples onto pads:

1. Select an empty track, turn the encoder to **Sample** and push it. The
   browser opens with the card's samples, and no kits.
2. Press **B3** to turn on **PREVIEW**. Each file plays when you move to it.
   **PREVIEW** stays on until you turn it off.
3. Push the encoder on a file. The first one loads onto pad A01 and Chop
   opens on it (see [Chop](guide/kits-and-sampling.md#chop)).
4. After that, hit the pad you want to load onto, press **SAMPLE SELECT**
   and push the encoder on a file. The file loads onto the last pad you hit.

To load a file onto the next empty pad, hold **SHIFT** and press any pad.

![The sample browser](images/screens/samples.png)

On a Sample track the browser also loads SFZ, MPC keygroup programs and
expansions, EXS24, SoundFont and DecentSampler instruments onto a pad. See
[Sampled instruments](guide/kits-and-sampling.md#sampled-instruments) and
[Loading a kit](guide/kits-and-sampling.md#loading-a-kit).

## 5. Edit a pad

Press **SAMPLE** to open **Stage**. Stage holds the quick pages of the
selected track. On a kit, these are the stock Sample mode pages for the last
pad you hit.

![Stage on a kit: TRIM](images/screens/trim.png)

- **B1** cycles **TRIM** and **LAYERS** (on a sampled instrument: **ZONES**
  alone).
- **B2** cycles **TUNE**, **AMP ENV**, **FILTER** and **FILT ENV**, as on a
  keygroup track.
- **B3** cycles **PLAYBACK**, **MIX**, **SENDS** and **FX** (a Sample track
  has **FOLLOW** after **PLAYBACK**).

Press the lit key again to go to its next page. The dots under a key show
which page of its cycle is open.

In Basic, a kit pad has the stock app's seven pages and **FX**: **TRIM** on
**B1**, **TUNE**, **AMP ENV**, **FILTER** and **FILT ENV** on **B2**, and
**PLAYBACK**, **MIX** and **FX** on **B3**. Full adds the other pages.

On **TRIM**, use **K1** to set the start point, **K2** the end point and
**K3** the loop point. Hold **SHIFT** and turn a knob to zoom in at that
point.

To chop a sample into slices, press **CHOP**. See [Chop](guide/kits-and-sampling.md#chop).

On **TUNE**, the line above the knobs shows the sample's key and tempo, read
from its file name (`Soul Loop-93.00bpm-Gm`). With no key in the name, it
shows the keys the sample's chords fit and the tempo it hears; **SHIFT** +
**B1** or **B2** takes one of the keys. **SHIFT** + **B3**, on any of
the pad's Stage pages, moves the sample into your sequence's key. See
[A sample's key](guide/kits-and-sampling.md#a-samples-key).

## 6. Record a beat

1. Press **SEQ** to open **Sequences**. If Roll or Motion opens instead,
   press **B1** (**SEQUENCES**). The bank's 16 sequences are laid out as the
   pads: pad 1 bottom left. A sequence holds the notes of all 16 tracks,
   with one length and one tempo.
2. Press a pad to pick that sequence. An empty one is made 4 bars at the
   project's tempo. **K1** (**BARS**) sets its length, on every track, and
   **K2** (**TEMPO**) its tempo.
3. While it plays, a pad you press waits for the sequence playing to end,
   then takes over. On any other page, hold **SEQ**: the same picture shows
   over the page, and the pads are the sequences.

   ![Sequences](images/screens/scenes.png)

   To build on a sequence, copy it: **SHIFT** + **ERASE**, then the pad it
   goes to. Edit the copy; the first stays as it was.

4. Press **SEQ RECORD**. The button flashes and the screen shows that
   recording is armed.
5. Press **PLAY**. Recording starts. Play the pads.

   ![SEQ RECORD armed](images/screens/recarmed.png)

6. Press **SEQ RECORD** again to stop recording. Playback continues.
7. Press **STOP** to stop.

Each take is one undo step. Press **SHIFT** + **−** to undo it.

Recording options:

- **SHIFT** + **Pad 4**: turn the one-bar count-in on or off.
- **SHIFT** + **Pad 10**: turn **Rec Quantize** on or off. It is on at
  first: recorded notes land on the track's Q.
- **SHIFT** + **TAP TEMPO**: set the metronome to Off, On or Rec.

To edit the notes, press **B2** (**ROLL**) for the piano roll, or open
**Step Edit** from the Menu (hold the encoder, press **B3** (**GO**), then
pad 7). In Step Edit, press **SHIFT** + **B1** (**PADS**)
for **STEPS** mode: each pad sets or clears a step of the bar. On a kit,
STEPS edits the last pad you hit.

![Step Edit in STEPS mode](images/screens/stepeditsteps.png)

## 7. Add a plug-in instrument

Found OS loads VST3, LV2, CLAP and VST2 instruments built for the MPC's ARM processor,
including the Melodee Poly, Melodee PD and Melodee Chip synths. Put them in
the `FoundOS/Plugins` folder on the card first (see [step 1](#1-install)). The
Melodee synths are free downloads; see [Plug-ins](guide/plug-ins.md).

1. Hold **PAD BANK** and press pad 8 to select track 8, Synth Pad.
2. The track is empty, so Stage opens with the track types, as on the MPC,
   on **Keygroup**, the type Synth Pad is for:
   **Drum** (an empty kit, samples from the card, or a recording),
   **Sample** (one sample, chopped across the pads), **Keygroup** (an
   instrument played across the keys), **Plugin** (a plug-in instrument)
   and **Audio** (a recording of the input).

   ![Stage on an empty track](images/screens/stageemptysynth.png)

3. Turn the encoder to **Plugin** and push it. The plug-in picker opens on
   the `FoundOS/Plugins` folder.
4. Turn the encoder to a plug-in and push the encoder to load it.
   Plug-ins that cannot run on the MPC are dimmed. Once it loads, Found OS
   goes back to the page you were on.

   ![The plug-in picker](images/screens/plugins.png)

5. Press **SAMPLE** to open **Keys**, the pads and their notes, and press
   **B1** for **INFO**: the plug-in's name, its format and its maker. Play
   the pads. To set the key and scale the pads play in, turn **K1** on
   **Keys** for the root, **K2** for the scale and **K3** for the pad
   layout. A pad
   plays one note. Press **PAD BANK** to go up an octave and **SHIFT** +
   **PAD BANK** to go down: Bank A starts on the root in octave 0, and a new
   track starts on Bank C.

   ![Keys](images/screens/keys.png)

6. Press **B2** for **PRESETS**, the first page of **B2**. Turn
   the encoder to step through the plug-in's presets, or push it for the
   whole list. **K1**–**K3** are **FILTER**, **ECHO** and **SPACE** on
   every plug-in.

   ![Stage PRESETS on a plug-in track](images/screens/stagepluginpresets.png)

7. Press **B2** again for **EDIT**, its next page: the plug-in's own parameters
   come on **K1**–**K3**, in rows of three. Turn the encoder to move through
   the rows, and press **−** / **+** for the plug-in's page before or after.

   ![Stage EDIT: a plug-in's parameters](images/screens/stagepluginedit.png)

Record the plug-in track the same way as the kit in
[step 6](#6-record-a-beat).

## 8. Save the project

Found OS saves the project by itself, three seconds after you last used a
control while nothing plays. A new project is saved as **Project 1**,
**Project 2** and so on. To save at once, press **SHIFT** + **Pad 16** to
open **Project**, then **B1** (**SAVE**).

To save it under a name of its own:

1. Press **SHIFT** + **Pad 16** to open **Project**.
2. Hold **SHIFT** and press **B1** (**SAVE AS**). A project with no file
   yet reads **SAVE AS** without **SHIFT**.

![Project: SAVE, OPEN, NEW](images/screens/project.png)

Found OS asks for a name. The pads type like phone
keys: each pad shows the letter it types next. Pad 14 types a space, pad 15
switches to digits and pad 16 deletes. Turn the encoder to move the cursor.
Press **B3** (**SAVE**) or push the encoder to save. Press **B1** to cancel.

![Naming a project](images/screens/nameproject.png)

If the project had a file already, that file stays on the card as it was.
To rename the project without a copy, press **B2** (**OPEN**), push the
encoder on the open project and pick **RENAME**.

Projects are saved in `FoundOS/Projects` on the card. To open another
project, press **B2** (**OPEN**) on the Project page.

## 9. Exit Found OS

Press **POWER** briefly. The Exit screen opens:

- **B1** (**STAY**): go back to Found OS.
- **B2** (**POWER OFF**): save the project and switch the MPC off.
- **B3** (**MPC APP**): save the project and go back to the stock app until
  the next time the MPC is switched on.

![The Exit screen](images/screens/exitcard.png)

To start another project, press **B3** (**NEW**) on **Project**. After its
question, the **NEW PROJECT** sheet asks the project's tempo (**K1**), key
(**K2**) and scale (**K3**), and **B2** (**NAME**) names it; **B3**
(**START**) makes it and opens it on the overview. Every sequence starts on
its tempo, key and scale.

![NEW PROJECT](images/screens/newprojectsheet.png)

When Found OS starts again, it opens the project you had open, on the
overview.

## Next steps

- [Coming from the stock MPC Sample](guide/coming-from-the-stock-mpc-sample.md):
  what is the same and what is different.
- [Sequencing](guide/sequencing.md): sequences, Roll, Step Edit and
  parameter locks.
- [Song](guide/song.md): arrange sequences into a song and export a mixdown
  or an MPC 3 project.
- [Keygroup tracks](guide/instrument-and-midi-tracks.md#keygroup-tracks) and
  the auto sampler, which samples a plug-in or an external instrument.
- [Audio tracks](guide/audio-tracks.md): record the input into a sequence.
- [Chords](guide/instrument-and-midi-tracks.md#chords): Wren's chords on
  a keygroup or plug-in track's pads.
- [Looper](guide/looper.md): press **LOOP** and **16 LEVELS** together (in
  Full).
- [Effects](guide/mixer-and-effects.md): effect chains, Knob FX and Pad FX.
