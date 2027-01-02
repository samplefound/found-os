# Projects and files

Previous: [MIDI and sync](midi-and-sync.md) · [Contents](../GUIDE.md) · Next: [Settings](settings.md)

## The Project page

Press **SHIFT** + **Pad 16**.

![Project](../images/screens/project.png)

- **B1** (**SAVE**): save the project to its own file, at once. The tile
  under it says **SAVED** or **UNSAVED**. A project with no file yet reads
  **SAVE AS** and asks for a name first.
- **SHIFT** + **B1** (**SAVE AS**): save the project under a new name. The
  old file stays as it was. While **SHIFT** is held, **B1** reads **SAVE AS**.
- **B2** (**OPEN**): the list of projects.
- **B3** (**NEW**): start a new project (asks first). The question says
  whether the open project is saved first or its changes are lost.
  **B3** (**NEW**) is for a project with the track template's 14 named,
  empty tracks (see [Make a new track](tracks.md#make-a-new-track)): it
  opens on the mixer's overview, where a pad gives a track its type. **B2** (**KIT**) is for one with one of the MPC's factory kits on
  track 1, so the pads play at once. **B1** cancels.

Or turn the encoder to pick one and push it.

Either way, the **NEW PROJECT** sheet comes next: the new project's name,
tempo, key and scale. Every sequence starts on its tempo, key and scale and
can change its own (see
[A sequence's tempo and key](sequencing.md#a-sequences-tempo-and-key)).

![NEW PROJECT](../images/screens/newprojectsheet.png)

- The title is the project's name: the next free **Project 1**, **Project 2**
  and so on, until you give it one. **B2** (**NAME**) opens the Name sheet
  (**NAME NEW PROJECT**): type the name and press **B3** (**KEEP**), or
  **B1** (**CANCEL**) to leave the name as it was. **K1** (**SUGGEST**)
  brings back the free one, or today's date (**26-1215** on December 15,
  2026). A name a project on the card already has shows
  with **2** after it, the name it saves as; nothing on the card is replaced.
- **K1** (**TEMPO**) by a whole BPM, the encoder by 0.1 BPM.
- **K2** (**KEY**) and **K3** (**SCALE**). The keys show two octaves from C:
  the scale's keys solid in the track's color, the white ones named, and every
  black key hatched. Under them, **The pads play** names the scale's notes
  from the root.
- **B3** (**START**) makes the project with that name. **B1** (**CANCEL**)
  goes back, and nothing is made.
- The sheet starts on the last new project's tempo, key and scale. A name is
  not kept for the next one.

The project's own tempo, key and scale stay on the Tempo page's **SHIFT** +
**K1**–**K3**, for sequences made later.

A project from before Found OS 0.10 converts as it opens: each sequence
takes its own copies of the patterns it used, so nothing is lost. The
notice says **Converted to sequences**. The first save over it keeps the
file as it was beside it, as "*name* before 0.10".

### Saving

Found OS saves the project in the background, as the stock app does. Three
seconds after you last used a control it writes the project to its file, as
long as nothing plays, records or prints. A new project gets a file of its
own the first time, under the name its **NEW PROJECT** sheet gave it:
**Project 1**, **Project 2** and so on, unless you typed one there.

- The Project page shows **SAVED**, or **UNSAVED** until the next save.
  **B1** (**SAVE**) saves at once, without waiting.
- While the sequencer plays, nothing is saved in the background. Stop, and
  the save follows.
- An MPC project you open is not saved in the background. Press **B1**
  (**SAVE AS**) to give it a file of its own.
- The Exit screen saves before it powers off or leaves.
- Undo and redo are not saved with the project.
- To keep an earlier state, press **SHIFT** + **B1** (**SAVE AS**) before
  you go on.

To save only when you choose, turn **Autosave** off in
[Settings](settings.md) (**SEQ**). Then:

- Nothing saves in the background. **B1** (**SAVE**) writes the project
  to its file, as it does with **Autosave** on.
- To go back to what was last saved, open the list, push the open project
  and pick **REVERT** (**TO SAVED**). Push it again to confirm.
- **NEW**, **LOAD** of another project and the Exit screen don't save.
  While the project has changes they say **DISCARDS** (**LOAD**: **CHANGES
  LOST**), and **LOAD** asks once more.

The header shows **UNSAVED** in amber while the project has changes.

A sample's chop is saved in the project: the slices, the chop type and the
cuts made by hand. The sample's own file is never changed, and another
project using it keeps a chop of its own.

![The project list](../images/screens/projectlist.png)

In the list:

- Turn the encoder to move. **K1** jumps, **K2** sorts (**SORT**: **Newest**
  first or by **Name**).
- Push the encoder or press **B3** to open a folder. **B1** goes back.
  **SHIFT** + encoder push goes up a folder as **B1** does; at the top,
  where **B1** closes the list, it goes back a page.
  At the top of `FoundOS/Projects`, **B1** goes up to the card's own folders,
  so a project or kit anywhere on the card can be loaded. At the card's top,
  **B1** closes the list.
- **B2** switches between the card and the MPC's internal drive
  (**INTERNAL**). The internal drive holds the stock app's projects, its
  **Autosave**, and the factory **Demos** and **Kits**. It is read only:
  its projects have Load and Load kit. A Found OS project kept there opens as
  a copy at the top of `FoundOS/Projects` on the card, with its loops, prints
  and recordings, and the one on the internal drive stays as it was.
- The list opens on the open project the first time, then where you left
  it. A project not yet saved on the card opens it at the card's top. Each
  drive keeps its own folder and row.
- Push the encoder or press **B3** on a project to open its sheet. Its jobs
  are cards. The open project has Save, Save as new, Rename, Duplicate,
  Move to folder, New folder here, Open at start and Delete. Another
  project has Load and **Load kit** (no sequences) first, which loads its
  first kit onto the selected track.
- Save (or Load) is picked when the sheet opens. Turn the encoder to pick
  another card and push it. **B1** closes the sheet. Delete says **PRESS
  AGAIN**: push once more to delete.
- **ERASE** on a project opens its sheet on Delete. Press **ERASE** again
  to delete it. **SHIFT** + **ERASE** duplicates it.

![A project's sheet](../images/screens/filesheetscroll.png)

While a project loads, a Loading sheet shows its progress. The audio fades
out and back in.

## Naming

The Name sheet opens when you save or rename a project, sample, sound, bank,
marker, sequence or track.

![The Name sheet](../images/screens/nameproject.png)

- The pads type like phone keys. Each pad shows the letter it types next.
  Pad 14 types a space, pad 15 switches to digits, pad 16 deletes.
- Turn the encoder to move the cursor. **K1** chooses a suggested name. For
  a project, that's the name it has or today's date as year-monthday
  (**26-1215**), by Settings' **Time zone**.
- **K2**, or **SHIFT** + encoder, changes the character under the cursor.
- **ERASE** deletes. **SHIFT** + **ERASE** clears the name.
- **B2** switches between capitals and lower case.
- **B3** (**SAVE**) or encoder push saves. **B1** cancels.

## MPC Sample projects

Found OS opens stock MPC Sample projects (`.xpj`), wherever they are on the
card. When the card has the stock app's `MPC-Sample/Projects` folder, the
project list shows it as the **MPC Sample** folder. Press **B2**
(**INTERNAL**) for the projects on the MPC's internal drive, with the
factory demos and kits.

Their sheet has Load and Load kit. Load opens a copy. The stock project is
not changed. **SAVE AS** on the Project page makes a Found OS project
(`.mldp`) that plays the samples from where they are.

- Each Drum track becomes a kit track. Each sequence becomes the sequence of
  the same number, with its tempo. A sequence's name becomes its name on
  **Sequences** (a default name, such as *Sequence 01*, stays blank).
- The song becomes **Song** (see [Song](song.md)):
  - Each step becomes a block: its sequence, played its number of times.
    The blocks follow one another from bar 1.
  - Each block has a marker with its sequence's name, or **SEQ** and its
    number.
  - Each block plays at its sequence's own tempo, so a song set to
    **Ignore Tempo** on the MPC Sample plays each sequence at its own
    tempo here.
  - Found OS has one song. When the project has more than one song with
    steps, the first opens. The message after loading says when something
    was left out.
- MPC 3 projects open the same way. Their Keygroup tracks become keygroup
  tracks, and their Audio tracks become audio tracks (see
  [Audio tracks](audio-tracks.md)).
- Carried over: pad regions, tune, volume, pan, play type, mono, mute
  group, envelope, loop, Warp, filter, and pads with several layers.
- Not carried over: Pad FX, insert effects and sends.

## SD card access

Connect the MPC to a computer to copy files to and from the card, without
taking it out.

1. Connect the MPC to the computer with a USB-C cable.
2. Open the project list (**SHIFT** + **Pad 16**, **B2**) and push the
   encoder on **SD card access** at the top.
3. The card appears on the computer as a drive. Copy your files.
4. Eject the drive on the computer.
5. Press **B1** (**EJECT**). Found OS reads the card again.

![SD card access](../images/screens/cardaccess.png)

While the card is mounted on the computer, the pads still play the selected
track, and **PLAY**, **STOP** and **MAIN VOLUME** still work. The other
controls wait. USB audio and USB MIDI keep working. If you press **B1**
before you eject the drive, the page shows **STILL MOUNTED**. Press **B1**
again and Found OS asks whether to eject anyway.

## Files on the card

| Folder | Contents |
| --- | --- |
| `autorun/` | Found OS itself. Do not change it. |
| `FoundOS/Samples/` | Your samples. Found OS writes `Recorded/` (Audio Recall and Resample), `Edits/`, `Banks/`, `Looper/`, `Expansions/`, `Keygroups/` (auto sampled programs) and `Stems/` (a sample's stems) here. |
| `MPC-Sample/Samples/SamplesToChop/` | Sample Record's takes, in a folder for each day (see [Where takes go](kits-and-sampling.md#where-takes-go-and-how-to-name-them)) |
| `FoundOS/Projects/` | Projects (`.mldp`), and each project's `Loops`, `Prints` and `Audio` folders |
| `FoundOS/Mixdowns/` | Song mixdowns |
| `FoundOS/Stems/` | A song's stems |
| `FoundOS/MPC 3/` | MPC 3 projects exported from Song |
| `FoundOS/Progressions/` | Chord progressions you make |
| `FoundOS/Sounds/` | Sounds you save |
| `FoundOS/Cache/` | Decoded instrument samples, and long MP3, FLAC, Ogg and AIFF samples as WAV. Safe to delete: Found OS makes them again. |
| `FoundOS/Plugins/` | VST3, LV2, CLAP and VST2 plug-ins |
| `FoundOS/Plugin Data/` | Plug-in settings and presets |
| `FoundOS/Presets/` | Your own plug-in presets, the **U-** rows on **PRESETS**, in a folder for each plug-in (see [Your own presets](plug-ins.md#your-own-presets)) |
| `FoundOS/Carts/` | DX7 carts you add, in `FoundOS/Carts/Dexed/` (see **CARTS** in [Stage on a plug-in track](instrument-and-midi-tracks.md#stage-on-a-plug-in-track)) |
| `FoundOS/Crashes/` | Crash reports, one file a crash (see [Troubleshooting](exit-and-troubleshooting.md#troubleshooting)) |
| `FoundOS/SysEx/` | `.syx` files for MIDI tracks |
| `FoundOS/settings` | Found OS's settings |

Found OS makes no other folders at the top of the card. `Samples/` and
`SysEx/` there, where older versions kept them, are still read. Move what
is in `Samples/` into `FoundOS/Samples`, and projects find their samples in
the new place.

## The web page

While Found OS runs, connect the MPC to a computer with USB-C and open
**http://foundos.local** (or **http://192.168.155.1**) in a browser. It has
four tabs:

- **Device**: the version running, the card's free space and the plug-ins
  in `FoundOS/Plugins`. Drop a plug-in's `-mpc-sample.zip` on **Plug-ins**
  and press **Install** (see [What runs](plug-ins.md#what-runs)). Under
  them, **Headphones**: drop a pair's AutoEQ file and press **Load** (see
  [Headphones](settings.md#headphones)).
- **Files**: the folders on the card. Play audio files in the browser,
  download files, upload files (with **Upload** or by dropping them on the
  list), make folders and delete files or folders. The browser asks before
  it deletes. An upload never replaces a file of the same name. The
  `autorun` folder is not shown.
- **Quickstart** and **Manual**: the quickstart and this guide. They work
  without an internet connection.

While the card is on a computer with SD card access, the page can't reach
it: eject it on the computer, then press **B1** (**EJECT**) on the MPC (see
[SD card access](#sd-card-access)). When Found OS stops, the MPC's own web
page comes back.

## Updating Found OS

Found OS has no updater. Delete `autorun` and `autorun.sh` from the card,
then copy the new version's in. Projects are in the `FoundOS` folder, so
leave that one alone. A Melodee release zip on the card, or sent from the web page, is never installed.
