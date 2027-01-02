# Kits and sampling

Previous: [Tracks](tracks.md) · [Contents](../GUIDE.md) · Next: [Plug-ins](plug-ins.md)

A kit has 128 pads in 8 banks (A–H). Each pad plays a region of a sample, or
a sampled instrument. A project holds as many samples as fit in memory. When
memory is full, a sample longer than 2 seconds plays from the card instead. A
shorter one is not loaded: its pad stays silent and **Memory full** shows on
the screen.

To empty a pad, or to close the gap an empty pad leaves, see
[Erase and copy](basics.md#erase-and-copy).

## Drum and Sample tracks

A kit is a **Drum** track or a **Sample** track. You choose which when you
make the track (see [Make a new track](tracks.md#make-a-new-track)), and the
project keeps it.

- A **Drum** track plays an MPC drum kit. Its browser lists only kits
  (`.xpm` and `.xty` with a pads icon) and folders, and one push on a kit
  loads the whole kit at once (see [Loading a kit](#loading-a-kit)).
- A **Sample** track is for building banks of samples. Its browser lists
  samples, instruments and bank files, but no kits (see
  [Loading samples](#loading-samples)).

A project saved with an older version opens each kit as a Drum track. A kit
on a track named SAMPLE opens as a Sample track.

## Stage on a kit

Press **SAMPLE** to open Stage. On a kit, Stage shows the pages of the last
pad you hit. Hit a pad to edit it, or hold **SAMPLE** and press a pad (see
[The Pads page](#the-pads-page)).

| Key | Drum track | Sample track |
| --- | --- | --- |
| **B1** | **TRIM**, **LAYERS** | **TRIM**, **LAYERS** |
| **B2** | **TUNE**, **AMP ENV**, **FILTER**, **FILT ENV** | **TUNE**, **AMP ENV**, **FILTER**, **FILT ENV** |
| **B3** | **PLAYBACK**, **MIX**, **SENDS**, **FX** | **PLAYBACK**, **FOLLOW**, **MIX**, **SENDS**, **FX** |

Every track uses the keys the same way: **B1** for the sound's source, **B2**
for how it sounds, **B3** for how it plays and where it goes. **B2** has
the same pages as a [keygroup track](instrument-and-midi-tracks.md#keygroup-tracks)'s,
and **FX** is the same page as a keygroup's **FX**. Press the lit key again
to go to its next page. Each track remembers its last page. Press
**SAMPLE** on Stage to go back to **TRIM**. Press **−** / **+** to change
the bank. A new bank, by **−** / **+** or **PAD BANK**, selects its first
pad (**C01** for bank C), so Stage shows that pad until you hit another.

In Basic, a kit pad has the stock app's seven pages and **FX**: **TRIM** on
**B1**, **TUNE**, **AMP ENV**, **FILTER** and **FILT ENV** on **B2**, and
**PLAYBACK**, **MIX** and **FX** on **B3**. **LAYERS**, **SENDS** and
**FOLLOW** are in Full (see [Basic and Full](settings.md#basic-and-full)).

**TRIM**

![TRIM](../images/screens/trim.png)

- **K1**: start. **K2**: end. **K3**: loop point.
- After you turn **K1**–**K3**, turn the encoder to move that point in fine
  steps. Zoomed all the way in, one step is one frame. Turn it fast to
  travel further.
- **SHIFT** + **K1**–**K3**: zoom in at that point.
- **SHIFT** + **B1**: Loop Lock. **SHIFT** + **B2**: Normalize.
- After you turn **K2**, the line under the waveform says **PLAY TO END**
  and a pad plays the last second before the end point, up to it, once.
  Use it to hear where the sample ends while you trim. Turn **K1** or **K3**
  and the pad plays from the start again. Moving between the start, the end
  and the loop point stops whatever the pad is playing.

A stereo sample's waveform shows both sides, left above right, on every
Stage page and on Chop.

**LAYERS**: up to four samples on one pad. A pad with a sampled instrument
has no **LAYERS** page (see [Sampled instruments](#sampled-instruments)).

![LAYERS](../images/screens/stagekitlayers.png)

- **K1**: the layer. **K2** / **K3** (**VEL LOW** / **VEL HIGH**, 1 to 127):
  the lowest and highest velocity that plays it, in **Velocity** mode only;
  in the other modes they are empty.
- **SHIFT** + **K1**: how a hit picks layers: **Velocity** (every layer in
  range plays), **Cycle** (the next layer each hit), **Random**, **Cycle hold**
  or **Random hold**. The hold choices pick like Cycle and Random, but while **NOTE REPEAT** repeats the pad, every repeat plays the
  layer the first one picked until you let go.
- **SHIFT** + **K2** / **K3**: the layer's tune and level.
- **SHIFT** + **B1** (**LOAD**), or push the encoder: load a sample onto
  the layer. On a Drum track the browser then lists samples, not kits.
  **SHIFT** + **B2**
  (**CLEAR**): remove the layer.

**TUNE**: **K1** semitones, **K2** fine tune in cents, **K3** Warp (Off,
50–200 %, or Seq to fit the sample to the tempo). **SHIFT** + **K3** sets
the number of beats in the sample. TUNE also shows the sample's key and
tempo, and moves the sample into the key of your sequence (see
[A sample's key](#a-samples-key)).

**AMP ENV**: **K1** attack, **K2** decay (release in Note On mode), **K3**
velocity sensitivity. At 100 %, a hit at velocity 64 plays 6 dB below a
full hit, and softer hits quieter still. **SHIFT** + **K2** (**DECAY
FROM**: **Start** or **End**) sets whether decay starts from the start or
the end.

**FILTER**: **K1** cutoff, **K2** resonance, **K3** type (Off, Classic,
LPF2, LPF4, HPF2, HPF4, BPF2, BPF4).

**FILT ENV**: **K1** attack, **K2** decay, **K3** depth. **SHIFT** + **K2**
(**DECAY FROM**, **Start** or **End**) is here too: the same setting as on
**AMP ENV**.

**PLAYBACK**: **K1** Mono or Poly, **K2** mute group, **K3** start offset.
**SHIFT** + **K2**: **PAD LINK**, a pad that plays with this one: **Off**, or
any other pad of the kit that holds a sound, in any bank (a kit from an MPC
brings its own). A linked pad's own link plays too, each pad once.
**SHIFT** + **K3** (**XFADE**): the loop's
crossfade, **Off** or 1 to 250 ms. New pads
are Mono: a new hit stops the pad's last one, also in 16 Levels. Set Poly
to play chords. An instrument loaded on an empty pad is Poly.

**FOLLOW** (Sample tracks): the kit follows the project tempo. **K1** on or
off, **K2** the mode (Beats, Tones or Tape), **K3** how pitch follows. A
sample with a tempo of its own (see [A sample's key](#a-samples-key))
follows from that tempo.

![FOLLOW](../images/screens/stagekitfollow.png)

**MIX**: **K1** volume, **K2** kit volume, **K3** pan.

**SENDS**: the last pad's own sends. **K1** sets the pad's send to the bus
shown, **K2** selects bus A–D, **K3** the bus return. The kit track's own
sends are on the [mixer](mixer-and-effects.md#sends). A pad's send is taken
after its
Pad FX, volume and pan, and follows the kit's level, pan and mute. The pads
light as bright as their send to the bus shown; pads that send nothing stay
dark. With Seq Record on, turning a pad's send writes a lane of that pad.
See [Pad sends](mixer-and-effects.md#pad-sends) for an example.

![SENDS on a kit](../images/screens/stagekitsends.png)

**FX**: the kit track's effect chain, as on a keygroup or plug-in track (see
[FX](instrument-and-midi-tracks.md#stage-on-a-plug-in-track)). Turn the
encoder to move between the effects and the **+**; push it on an effect to
edit it, on the **+** to add one. **B1** (**BACK**) comes back to **FX**.
To filter the whole kit, add a **Filter** here. **SHIFT** + **KNOB FX**
opens the same chain as **TRACK FX**.

The pads light in the colors they came with from an MPC kit, and the other
pads in the track's color.

A kit's Stage has no **COLOR**, **CLOUD** or **KIT FILT** page. A project
saved with an older version opens with every pad's Cloud off and the kit
filter open, and on a Drum track with Follow off.

## A sample's key

Found OS reads a sample's key and tempo from its file name. When the name has
no key, **TUNE** shows the keys the sample's chords fit and the tempo it
hears, for your ear to choose from (see [Keys heard](#keys-heard)). Nothing is
set until you press for it. You can also set them by hand on **TUNE**.

![TUNE with a sample's key](../images/screens/stagesamplekey.png)

On **TUNE**, the line above the knobs shows **KEY**, the key and the tempo,
then where they came from: **NAME** or **BY HAND**. When **PITCH** moves the
key, an arrow shows the key the pad plays in now (**G Minor** → **C Minor**).
A sample with no key shows **KEY not set · SHIFT + K1**.

A name gives a key and a tempo like these:

| File name | Key | Tempo |
| --- | --- | --- |
| `Soul Loop-93.00bpm-Gm` | G Minor | 93 BPM |
| `Soul Loop-Bm-137bpm` | B Minor | 137 BPM |
| `Soul Loop_D major-65bpm` | D Major | 65 BPM |
| `Soul Loop-Strings-118.00bpm-Dminor` | D Minor | 118 BPM |
| `Soul Loop-Am` | A Minor | none |

- Found OS splits the name at each `-` and `_`. The tempo is a number
  followed by `bpm` (`93.00bpm`, `137BPM`).
- The key is a note letter (with `#` or `b`), then nothing or `maj`,
  `major` or `M` for major, or `m`, `min` or `minor` for minor. It counts
  when it sits next to the tempo, before or after it. In a name with no
  tempo, it counts when it is the last part and says major or minor.
- A part like `434hz` gives the sample's tuning.

Hold **SHIFT** on **TUNE**:

![SHIFT on TUNE](../images/screens/stagesamplekeyshift.png)

- **SHIFT** + **K1** (**KEY**): the sample's key, **Not set**, then
  **C Major** to **B Major** and **C Minor** to **B Minor**.
- **SHIFT** + **K2** (**BPM**): the sample's tempo in whole BPM, 55 to
  182, one BPM for each step of the knob. After turning **K2**, keep
  **SHIFT** held and turn the encoder to move it one BPM at a time. To set
  it back to **Not set**, hold **ERASE** and **SHIFT** and turn **K2**. A
  tempo read from a file name stays as the name gives it (**114.6**, or
  **240** past the range) until you turn **K2**.
- **SHIFT** + **K3** (**# BEATS**): as before.

A key or tempo you set wins over the file name, and the project keeps it.
Each turn is one undo step.

### Keys heard

A sample with no key shows what Found OS hears in the part the pad plays,
from **TRIM**'s start to its end:

![The keys heard on TUNE](../images/screens/stagesampleheard.png)

- **6/8 C#m**: Found OS found 8 chords, and 6 of them belong to C# Minor. A
  key and its relative minor share their notes (C# Minor and E Major), so
  they count as one; the line names whichever of the two more chords fit.
- **5/8 B**: the next best key.
- **~93 BPM**: the tempo it hears in the sample's beats. With **# BEATS**
  set, the tempo comes from that and has no **~**. A tempo from the file
  name or set by hand shows instead.

The two keys are a short list to try. In tests on eight-bar sections of
songs, one of the two matched the key another key finder named a little
over half the time. Play chords over the sample to decide. A sample with
fewer than two chords, such as a single stab or a drum break, shows
**KEY not set · SHIFT + K1** as before.

Hold **SHIFT** to take one:

![SHIFT with the keys heard](../images/screens/stagesampleheardshift.png)

- **SHIFT** + **B1** sets the sample's key to the first (**C# MINOR**), and
  **SHIFT** + **B2** to the second. Each press is one undo step. The key
  counts as set by hand, so a take's name fills in at the next save. Both
  stay on **B1** and **B2** after you set one, so you can try one and then
  the other. The tempo heard stays on the line (**~93 BPM**) until you set
  **BPM**.
- **SHIFT** + **K2** from **Not set**: the first turn lands on the tempo
  heard. Turn on from there to change it.

**SHIFT** + **B3** moves the sample into the key of the sequence in hand,
and locks it to the tempo. Its label names that key (**TO C MINOR**). It
is dim until the sample has a key and a tempo, and while the kit's
**FOLLOW** is on.

**SHIFT** + **B3** does this on every page of a kit pad's Stage, not only
**TUNE**: **TRIM**, **LAYERS**, **AMP ENV**, **FILTER**, **FILT ENV**,
**PLAYBACK**, **FOLLOW**, **MIX**, **SENDS** and **FX**. Its label shows
there while you hold **SHIFT**. **SHIFT** + **B1** and **B2** stay as they
were: **LOOP LOCK** and **NORMALIZE** on **TRIM**, **LOAD** and **CLEAR**
on **LAYERS**. The key line stays on **TUNE**. On Chop, **SHIFT** + **B3**
is still **MERGE**.

![SHIFT on MIX](../images/screens/stagesamplekeymix.png)

![After SHIFT + B3](../images/screens/stagesamplekeymoved.png)

- **PITCH** moves the sample the fewest semitones (6 down to 5 up) that
  give its notes the most notes in common with the sequence's scale. G
  Minor into C Minor is +5. A minor sample in a major sequence goes to its
  relative minor: G Minor into C Major is +2, to A Minor.
- **FINE** takes off the sample's tuning, when Found OS can measure it in
  the sound or the name gives it. Otherwise **FINE** stays as it is.
- **WARP** goes from Off to **Seq**, so the pad plays at the sequence's
  tempo from the sample's own tempo, its length fitted to the bars. Found
  OS takes the sample's tempo, or half or twice it, whichever is nearest
  the sequence's, so it stretches the least. A Warp that is already on
  stays as it is.
- A pad moved this way always stretches as **Tones** does, whatever the
  kit's **FOLLOW** mode (Beats, Tones or Tape). Turn its **WARP** by hand
  and it goes back to the kit's mode.
- On **Seq**, the line above the knobs shows the tempo it plays at when
  there is room: **93 → 120 BPM**.
- Every pad of the track that plays the sample moves with it, the slices
  of a chop too. The notice counts them: **4 PADS TO C MINOR**. One press
  is one undo step.
- Press it again after the sequence's key changes: it moves from the
  sample's own key, so the result is the same each time.

When **SHIFT** + **B3** can't move the sample, it says why and changes
nothing, checking in this order:

1. No key set: **SET THE KEY FIRST: SHIFT + K1**.
2. No tempo set: **SET THE TEMPO FIRST: SHIFT + K2**.
3. A sequence in Chromatic, the scale with all 12 notes, has no key to
   move into: the label reads **TO KEY**, and the press says **PICK A
   SCALE FOR THE SEQUENCE**. Give the sequence a key and scale first (see
   [A sequence's tempo and key](sequencing.md#a-sequences-tempo-and-key)).
4. The kit's **FOLLOW** is on: **TURN FOLLOW OFF FIRST**. **FOLLOW** keeps
   the whole kit in time by its own mode; the key match keeps each pad it
   moves in time by itself, so use one or the other.

## The Pads page

Hold **SAMPLE** on a kit to see **Pads**: the bank in view, each pad with
its own waveform. While you hold it, press a pad to play it and select it,
so you can tune a kit piece by ear without letting go. Turn **K1** pitch and
**K2** volume of the last pad, and **K3** (**LAYOUT**) to choose **Kit** or
**Frank** (below). **SHIFT** + **K1** is the pad's pan. **B1**–**B3** open
Stage's pages. The project's key and scale are under a held **16 LEVELS**
of the type Scale (see [16 Levels](#16-levels)).

On **Step Edit** and **Roll** the editor stays in view and the header names
the held pad. There, a pad pressed while you hold **SAMPLE** is selected
without playing, as the editor's pad.

![Pads](../images/screens/pads.png)

## Frank

Frank, Sample Found's drummer, plays a groove on a kit, locked to the bar:
two bars of kick, snare, hats and ghost notes, played on the kit's own pads
over and over through the sequence. The pads still play the kit while it
runs, with every kit option (16 Levels, mute groups and the rest).

### Turn it on

Hold **SAMPLE** on a kit and turn **K3** (**LAYOUT**) to **Frank**; **Kit**
turns it off. The first time, the kit gets a groove at random.

Frank plays live only in the sequences you turn it on in. Turning a kit
to Frank turns it on in the sequence in hand; in every other sequence it
is off until you press **B1** (**GROOVE**) there, and a new sequence starts
with it off. So a sequence plays only what you put in it. The
[overview](mixer-and-effects.md#overview) and Sequences mark where it plays
live: a ring in the track's color with a dot in it.

While
**SAMPLE** is held, each pad Frank plays shows its role: **KICK**,
**SNARE**, **HAT**, **OPEN**, **PEDAL**, **GHOST K** and **GHOST S**.

Frank plays each role on the pad its note is on in the kit's pad note map.
A kit fitted for Frank brings its map when it loads. A kit with no map
uses the fixed pads: A05 kick, A06 snare, A07 closed hat, A08 open hat, A03
pedal hat, A01 ghost kick and A09 ghost snare. To change the sound of a role,
put another sample on its pad. A role whose pad has no sample stays silent.

### The Frank page

Press **SAMPLE** on a Frank kit to open **Frank**, from any page. It
shows the groove's number and name, and its two bars as four lanes, **KICK**,
**SNARE**, **HATS** and **GHOSTS**, each hit as tall as it is loud. The header
shows the **Feel**.

| Control | Job |
| --- | --- |
| Encoder | **Groove**, 1 to 100. A new groove starts with each **Take** Original and each **Density** As played. **Feel** and **Timing** stay. |
| **K1**, **K2**, **K3** | The Kick, Snare and Hats **Take**: Original, or Take 1 to 20, each a new part for that drum. |
| **SHIFT** + **K1**, **K2**, **K3** | Their **Density**, Sparsest to Busiest. |
| **+** held + encoder | **Feel**: Mechanical, Rigid, Loose, Sloppy or Drunk. |
| **+** held + **K2** | **Timing**, −40 to +40 ms: every drum except the kick, early or late by the same time at any tempo. |
| **+** held + **B3** (**JOLT**) | Another groove at random, never the one playing. |
| **−** held + encoder | The Ghosts **Take**. |
| **B1** (**GROOVE**) | This page. Turns Frank on or off in the sequence in hand; its notes stay. **SHIFT** + **−** undoes it. |
| **B2** (**KIT**) | The kit's own Stage. Press **SAMPLE** to come back. |
| **B3** (**PRINT**) | The groove as notes (below). |

**SHIFT** + **−** undoes a change.

![Frank](../images/screens/generate.png)

While **+** is held, the cards are **FEEL** and **TIMING**, and **B3** is
**JOLT**.

![FEEL and TIMING, with + held](../images/screens/generateplus.png)

**Timing** keeps each hit inside its own bar, so a hit on a bar's first beat
is never early. With the sequence's swing up, swing moves Frank's hits again
after **Timing** has, so they land a little off the milliseconds shown. With
**Timing** early, press **Flam** a little sooner, or its first snare plays
without the grace note.

### Punch-ins

Hold **PAD FX** on a Frank kit and, while you hold it, the pads are
Frank's punch-ins. The screen shows only them, as large as the pads, each
with its name and what it does, as Frank × MPC names them:

| Pad | Punch-in | Pad | Punch-in |
| --- | --- | --- | --- |
| A01 | Hold / Latch | A09 | Fill / Every drum |
| A02 | Drop / Kick out | A10 | Fill / All but hats |
| A03 | Cut / All out | A11 | Fill / Hats alone |
| A05 | Half-time | A12 | Strip |
| A06 | Repeat / 1/4 | A13 | Roll / Snare 16ths |
| A07 | Repeat / 1/8 | A14 | Roll / Speeding up |
| | | A15 | Roll / Kick 16ths |
| | | A16 | Flam |

A punch-in starts on the 16th note after you press its pad and stops on the
16th note after you let go. A punch-in you hold is lit. Press one while
**Hold** (A01) is down and it stays on until you press it again; tap
**Hold** alone to let them all go. A04 and A08 have none and stay dark.

Tap **PAD FX** to open Pad FX on its **Frank** bank, the same punch-ins
under the bar of the sequence; **PAD BANK** steps on to the other banks.
Play punch-ins there, then press **B3** (**KEEP**) to keep them in the
sequence: they play with it while Frank plays live there. **ERASE** + a
punch-in's pad takes its kept punches out, and **ERASE** + **KEEP** takes
them all out after asking.

### PRINT and Record

**PRINT** (**B3** on Frank) writes the groove as it plays now as notes over
the whole sequence, each on its kit pad. Frank then goes quiet in that
sequence, and the page says **PRINTED**. A sequence with no length yet gets
Frank's two bars. **B1** (**GROOVE**) makes it live again; its notes stay.
Where Frank is off and the sequence holds none of its notes, the page says
**OFF**, and **PRINT** writes nothing until **B1** turns it on.

To keep the punch-ins you play as notes, record instead. Where Frank plays
live, **SEQ RECORD** arms a take, even while playing, and the header shows
**REC 1-4** (the sequence's bars). The take starts at the top of the sequence,
after the count-in when it is on, records exactly one pass of
what Frank plays, punch-ins and all, and stops by itself; meanwhile the
header shows the bar, **REC 2/4**. Then the sequence is printed. **SEQ RECORD**
again, or **STOP**, calls a take off and keeps nothing. Where Frank is
printed, **SEQ RECORD** records as on any kit.

A track can't be frozen while Frank plays live in the sequence in hand:
**PRINT** it first.

## Loading a kit

On a Drum track, press **SAMPLE SELECT** to open the browser. It lists only
MPC drum kits (`.xpm`, or `.xty` from MPC 3, each with a pads icon) and
folders, and **STARRED** and **RECENT** show only kits too. Push the encoder
on a kit to load it whole, at once: every pad, the kit's pad note map (so a
kit fitted for Frank keeps its roles), its pad colors and sends, and the
pad each pad plays with it on the MPC (its simult, as **PAD LINK**: a Drum Kit
Vault kit's pads each play B01's noise layer too). The kit replaces every pad
of the track as one undo; the track's part of every sequence and its mixer
strip stay. Nothing else is asked.

What an MPC kit holds that Found OS doesn't play stays behind: the kit's own
effects (set yours on **SHIFT** + **KNOB FX**), and its pads' mute targets
(its mute groups do come across), LFOs, pitch envelopes, amp hold,
randomness and velocity to filter, start, pitch or attack.

From **SAMPLE SELECT** a Drum track loads no bank files and no single
samples. **LAYERS**' **LOAD** still loads a sample onto a pad's layer, and
**SAMPLE RECORD** still records onto its pads (see
[Record a sample](#record-a-sample)). A kit loaded onto a Sample track (from
**Load kit** on the Project page) makes it a Drum track.

## Loading samples

On a Sample track, press **SAMPLE SELECT** to open the sample browser. Press
it again to close it. It lists samples, instruments, bank files, MIDI files,
MPC expansions and folders, but no kits. The header shows the pad a file
loads onto (→ A09), the last pad you hit.

The browser opens at the top of the card the first time. After that it opens
where you left it. Drum tracks, Sample tracks, keygroups, audio tracks and
the rest each keep their own folder.

![The sample browser](../images/screens/samples.png)

| Control | Action |
| --- | --- |
| Encoder, **−** / **+** | Move through the list. |
| **K1** (**JUMP**) | Jump through the list. |
| Encoder push | Open a folder, or load the file onto the last pad you hit. The pad keeps its settings. |
| **B1** | Go back out of a folder. At the top, **CANCEL** closes the browser. |
| **B2** | Switch between the card (**CARD**) and the MPC's factory samples (**INTERNAL**). The key names the other drive. Each drive keeps its folder and row. The internal drive is read only. |
| **B3** | **PREVIEW**: play each file when you move to it. Found OS keeps this setting when you restart. |
| **SHIFT** + **B3** | **STAR**: star the file under the cursor, or take its star off. The key's light shows whether it is starred. |
| **SHIFT** + pad | Load the file onto the next empty pad. |
| **ERASE** | Delete the file or folder under the cursor from the card. Found OS asks first: **B3 DELETE**, **B1 CANCEL**. In **STARRED** or **RECENT**: take the file off that list. The file stays on the card. |

In a folder, kits (on a Drum track) or instruments come first, then
folders, then samples.

The first two rows of `FoundOS/Samples`, and of the card's top folder, are
**STARRED** and **RECENT**. Each shows how many files it holds. Push opens
one like a folder; **B1** goes back.

- **STARRED**: the files you starred, by name. A starred file shows a star
  in every folder.
- **RECENT**: the last 16 files you loaded from the browser, newest first.

Each row shows the folder its file is in. A file deleted or moved on the
card is left out. Found OS keeps the two lists in `FoundOS/Starred.txt` and
`FoundOS/Recent.txt`. Push on a MIDI file (a note icon, **MIDI**) puts its
notes in the track's part of the sequence in hand, in place of the notes
there.

**ERASE** deletes for good; undo does not bring a file back.

- A folder goes with everything in it.
- An MPC 3 track file (`.xty`) or program goes with its own data folder, so
  an auto sampled keygroup goes whole. To delete one, press **ERASE** on its
  folder in `FoundOS/Samples/Keygroups`, or on its `.xty` inside.
- A file the open project uses is not deleted (**In use by this project**):
  one on a pad or a layer, a take still being written, or the sample open on
  Chop. Take it off its pad or track first, or open another project.
- A file that is on no pad any more, but that undo could still put back on
  one, asks first with the cost named: **Only undo holds it: undo is
  cleared.** **DELETE** clears the undo history, then deletes the file.
  **CANCEL** keeps both.

![Delete a file only undo holds](../images/screens/samplesdeleteundo.png)
- Only files on the card can be deleted, and not the folders at the top of
  the card or anything in the `FoundOS` folder outside `FoundOS/Samples`.
  Plug-ins are deleted in the plug-in picker, projects on the Project page.

Put your samples in `FoundOS/Samples` on the card, or anywhere else on it.
Found OS reads WAV (16, 24 or 32-bit), MP3, FLAC, Ogg Vorbis and AIFF files, any sample
rate. A sample can be up to 6 hours long. One longer than 10 seconds plays
from the card, not from memory: a WAV straight from its file, an MP3, FLAC,
Ogg or AIFF from a WAV that Found OS makes of it in `FoundOS/Cache` on the
card. Making that WAV takes a moment the first time the sample loads; later
loads use it again. Your own file is not changed. Without a card, or with no
room on it, a long MP3, FLAC, Ogg or AIFF is read into memory whole. MP3, FLAC, Ogg and AIFF rows show their format at
the right. A row with a pad chip is a sample this kit already plays. Found OS
writes recordings and edits into `FoundOS/Samples` too. Found OS makes no
folders at the top of the card: everything it writes is in `FoundOS`.

Older versions kept samples in a `Samples` folder at the top of the card.
Those still load. To tidy the card, move what is in it into
`FoundOS/Samples`: projects then find their samples in the new place.

To move samples without taking the card out, connect the MPC to a computer
with USB-C and open **http://foundos.local** while Found OS runs. On
**Files**, open a folder, then drop files on the list or press **Upload**.
Press a sample to hear it in the browser, the arrow to download it, the bin
to delete it. **Folder** makes a new folder.

## Sampled instruments

To play an instrument across the keys, make a
[keygroup track](instrument-and-midi-tracks.md#keygroup-tracks) for it. On a
Sample track, the browser loads an instrument onto one pad. Each row has a
keyboard icon and its type at the right.

| Type | Files |
| --- | --- |
| SFZ | `.sfz`, shown as **SFZ** |
| MPC keygroup program | `.xpm` (**XPM**), or `.xty` from MPC 3 (**XTY**) |
| MPC drum program | `.xpm` or `.xty` with a pads icon: listed on a Drum track, where Push loads it as the track's kit (see [Loading a kit](#loading-a-kit)) |
| MPC expansion | `.xpn` with a down arrow: installs into `FoundOS/Samples/Expansions` (from a Sample or keygroup track's browser); its kits then show on a Drum track's |
| Logic EXS24 / Sampler | `.exs` (**EXS**), with its samples in the same folder |
| SoundFont | `.sf2` (**SF2**): opens as a folder of presets |
| DecentSampler | `.dspreset` (**DS**): opens with its controls as its own screen sets them |

![Instruments in the browser](../images/screens/samplesinstruments.png)

An instrument streams from the card. One made of WAV files opens at once:
its files are played as they are. FLAC, Ogg, AIFF and SoundFont samples are
decoded into `FoundOS/Cache` on the card the first time, which can take a
while for a large library. After that the instrument opens at once.

On an instrument pad, Stage's **TRIM** page shows **ZONES**: the
instrument's key and velocity zones over a keyboard. The key you play
selects the zone. **K1** selects a zone, **K2** tunes it and **K3** sets its
level, for this pad only. If the instrument asks for something Found OS does
not play, it is named on this page.

An instrument has its velocity layers in its zones, so an instrument pad has
no **LAYERS** page: **B1** is **ZONES** alone. Loading an instrument onto a
pad removes the pad's layers.

![ZONES on an instrument](../images/screens/triminstrument.png)

To play an instrument in pitch on a kit, use **16 LEVELS** with the type
Scale or Tune (see [16 Levels](#16-levels)). While 16 Levels is on, a MIDI
keyboard plays the instrument at its real pitch.

A project saved before keygroup tracks opens each kit's instrument pad as a
keygroup track of its own, with its notes. A pad of an MPC drum program stays
on its kit.

## Banks

A bank file saves one bank of 16 pads, with their settings and effects.
Bank files are for Sample tracks: a Drum track loads its kit whole.

- To save the bank in view: on a Sample track, open the sample browser and
  press **SHIFT** + **SAMPLE SELECT**. Name the bank. It is saved in
  `FoundOS/Samples/Banks`.
- To load a bank: on a Sample track, select the bank with **PAD BANK**,
  then push the encoder on a bank file (the stacked-layers icon) in the
  browser.

![Bank files in the browser](../images/screens/banks.png)

## Chop

Press **CHOP** to slice the last pad's sample. The pads play the slices: tap
a pad to play its slice and select it. With Seq Record on, the slices you tap
are recorded (see [Recording slices](#recording-slices)). Press **CHOP** again
to go back to **TRIM**. Chop does not work on a sampled instrument.

![Chop](../images/screens/chop.png)

| Control | Action |
| --- | --- |
| **K1** / **K2** | Start / end of the selected slice. |
| **K3** | Chop type: Threshold, Regions, Beats, Manual or Auto. A sample with no slices yet opens on the type you picked last. |
| **SHIFT** + **K3** | The amount for that type: threshold, number of slices or division. On Auto: **SLICES**. |
| Encoder | Move the selected slice's start in fine steps (its end after **K2**). |
| **SHIFT** + encoder | Move that cut to the next or previous hit. |
| **−** / **+** | The slice before / after. |
| **SHIFT** + **K1** / **K2** | Zoom in at the slice's start / end. |
| **PAD BANK** | The next 16 slices on the pads (A: 1–16, B: 17–32, up to H). **SHIFT** + **PAD BANK**: the 16 before. |
| **B1** (**CANCEL**) | Leave without changing the pads. |
| **B3** (**TO PADS**) | Put each slice on its own pad, from the first empty pad of the chopped pad's bank, all in mute group 1 (or the first free group when the track already uses 1), the chopped pad taken off. No notes are written. The MENU's **TO PADS AS** has Poly, Thru, Kit and notes. |
| **SHIFT** + **B1** (**EXTRACT**) | Save the slice as a new file in `FoundOS/Samples/Edits` and put it on the next empty pad. The file is named from the sample's file with the slice after it, its tempo and key kept (`Lantern-120.00bpm-Cm-Slice 3`). **SHIFT** + **ERASE** does the same. |
| **SHIFT** + **B2** (**SPLIT**) | Split the slice in two. |
| **SHIFT** + **B3** (**MERGE**) | Join the slice to the one before. |
| **ERASE** + pad | Take a slice out: it joins the one before (pad 1's joins the one after), and the pads after it move down one. **ERASE** on its own takes out the selected slice. |
| **ERASE** + **CHOP** | Take every cut out. |

Every cut lands on a zero crossing, so slices do not click.

A slice's pad plays it with the chopped pad's tuning and Warp, as it plays
once it is on a pad. A Manual take plays the sample at its own speed.

With more than 16 slices, the pads show the bank of the selected slice. The
bank lights and the header (**BANK B**) show which. Selecting a slice with
**−** / **+** moves the pads to its bank.

### Fixing a cut

1. Tap the slice's pad. It plays once and its start is selected: the wider
   line, with **START** at the bottom left.
2. Turn the encoder to move the start. The screen zooms in on the cut. When
   you stop, you hear the cut once, from just before it into the slice.
3. To jump the cut from hit to hit, hold **SHIFT** and turn the encoder. The
   hits are the small marks along the bottom of the waveform.

![Fixing a cut, zoomed in](../images/screens/chopfine.png)

- To move the slice's end, turn **K2**. The encoder then moves the end
  (**END**) until you select another slice. You hear the slice's last
  second.
- A jump stays between the cuts on either side. With no hit left that way,
  the cut stays where it is.
- The next pad, **−** / **+** or **K1** / **K2** zoom back out. **SHIFT** +
  **K1** / **K2** set a zoom of your own, which stays.

### Chop types

**Threshold chop**: cuts at every hit at least as strong as the threshold
(0–100 %: the higher, the fewer slices). A hit is a change in the sound: a
drum, a hat over a held note, or a chord change at the same loudness. Each
cut lands just before the hit's attack.

**Regions chop**: cuts the region into 2 to 64 equal slices.

**Beats chop**: Found OS finds the sample's own tempo and where its beats
fall when it loads. Beats cuts a slice every division: 1/16, 1/8, 1/4 (one
beat), 1/2, 1 bar, 2 bars or 4 bars (a bar follows the project's time
signature). It counts from the beat nearest the region's start, so a
lead-in before the first beat gets a slice of its own. A free intro or
ending with no steady beat stays one slice. The tempo shows at the top
right. Each cut lands on the hit at that place, if there is one. To cut on
the bar, set the region's start near the bar's first beat. A sample with no
steady beat uses the project's tempo.

**Auto chop**: Found OS works out what the sample is and cuts it to suit.
What it found shows at the top right:

- **DRUMS**: a steady beat led by drums.
- **MUSIC**: a steady beat led by notes or chords.

  Both are cut on the beats Found OS finds in the sample, each cut on the hit
  there: every beat, every 2, 4, 8 or 16 beats, or eighths (each beat, and
  its strongest hit halfway to the next), whichever comes nearest
  **SLICES**. The tempo shows too.
- **SHOTS**: single sounds with silence between them. One slice for each
  sound. Each slice ends where its sound ends, and the silence is left out.
- **HITS**: anything else. A cut on the strongest hits, spread over the
  region, at least 150 ms apart.

**SHIFT** + **K3** sets **SLICES**: 8, 16 (to start), 32 or 64, the number of
slices Auto aims for. SHOTS always makes one slice for each sound. No slice is
shorter than 80 % of an eighth note (150 ms where there is no beat), and Auto
keeps its cuts that far from your hand cuts.

A chop holds at most 128 slices: if a type needs more, the last slice runs to
the end, and Found OS says so.

### Manual chop

Manual cuts where you tap the pads while the sample plays.

![A Manual take](../images/screens/chopmanual.png)

1. Set **K3** to Manual. The cuts the other types made are taken out; your
   hand cuts stay (see [Hand cuts](#hand-cuts)). With no cuts, pad 1 blinks
   red. To start over on a chop with cuts, press **ERASE** + **CHOP**.
2. Tap pad 1. The sample plays and pad 2 blinks red.
3. Tap the red pad on each hit you want to cut at. The red moves on to the
   next pad. After pad 16 the pads switch to bank B and its pad 1 blinks
   red, up to bank H (128 slices).
4. Let the sample play to the end. The take is done and the pads play the
   slices.

- While the take plays, only the red pad cuts. Each cut moves onto the
  strongest hit just before your tap.
- Tap a lit pad to go back: the sample plays again from that slice, and the
  cuts after it are taken out.
- To stop a take before the end, press another button, turn a knob or leave
  Chop. The red stays on the next pad: tap it to play on from the last cut.
- Undo (**SHIFT** + **−**) takes back a whole take.

### Hand cuts

A cut you make or move with **K1**, **K2**, the encoder, **SHIFT** + **B2**
(**SPLIT**) or a Manual take is a hand cut. Hand cuts stay when you change
the chop type, threshold, division or number of slices. They show in the
track's color with a tab on top. A cut you take out with **ERASE** or
**SHIFT** + **B3** (**MERGE**) stays out. Where an automatic cut would
land just next to a hand cut, the hand cut wins and no sliver is left.
**ERASE** + **CHOP** takes out the hand cuts too.

### Slices on pads

Press **B3** (**TO PADS**). Each slice goes on its own pad, from the first
empty pad of the bank of the pad you chopped, and Stage opens on slice 1.
Before you press it, the chip over the selected slice names the pad that
slice goes on (**B01**), and the **TO PADS AS** sheet says where the slices
start (**from B01**):

![Chopped on B01](../images/screens/chopbank.png)


- The pad you chopped is taken off first, so a sample chopped on **A01**
  starts on **A01**, and one chopped on **B01** starts on **B01**, even with
  empty pads left in bank A. The slices go on through the later banks
  (slice 17 of a chop on A01 goes on **B01**), and only when those are full
  go back to the first empty pad from **A01**.
- Every slice is in **mute group 1**, so one stops the one before. If
  another pad on the same track already uses group 1 (a kit's hats, say), the
  slices take the first free group, and the notice says which. A group only
  ever cuts pads on its own track. Change a pad's group on **PLAYBACK**
  (**K2**).
- No notes are written. Play the pads to record them.
- Each slice keeps the chopped pad's tune, Warp and other settings. Set its
  start and end on **TRIM**, its tune on **TUNE** and its effects on **FX**,
  pad by pad.
- Undo (**SHIFT** + **−**) puts the chopped pad back and takes the slices off
  in one step.

The cuts stay with the sample in the project. To chop the whole sample again,
load it onto a pad: Chop opens on the same cuts.

**Other ways to lay them:** hold the encoder for the MENU and pick **TO PADS
AS**. Turn the encoder to **POLY**, **MONO**, **THRU** or **KIT** and push it:

- **POLY**: slices play over each other.
- **MONO**: one slice at a time. The slices share a mute group.
- **THRU**: one slice at a time, and each plays on to the end of the region,
  so a slice's pad carries the loop on from there.
- **KIT**: one pad for each sound. Slices that sound the same (the kicks of a
  break, say) share one pad, which gets the longest of them. Kicks come
  first, then snares, hats and the rest. The hats share a mute group. The
  card shows how many sounds there are.

**B1** (**BACK**) closes the sheet. MONO, THRU and KIT's hats use the chopped
pad's mute group, or the first free one. With Warp on Seq and a number of
beats set, each slice keeps the tempo those beats give the chopped pad, so it
plays at the same speed.

The sheet's **NOTES** card, off until you turn it on (push the encoder on
it), also writes a note for each slice where it falls, so **PLAY** gives you
the loop back on pads you can change. With KIT, each slice's note plays the
pad of its sound. The notes go into the track in the sequence in hand when it
has none there; a longer loop makes the sequence longer on every track. When
the track already has notes in the sequence, no notes are written and the
notice says so. Undo takes back the pads and the notes in one step. If Seq
Record is on, TO PADS turns it off first, so the recording is a step of its
own before it.

### Recording slices

You can record slices into a sequence straight from Chop, as on the stock MPC
Sample. The kit's pads stay as they are: no pad is taken for a slice.

1. Select the pad and press **CHOP**.
2. Press **SEQ RECORD**, then **PLAY**.
3. Tap the slice pads. Each slice plays with the pad's own sound (tune,
   envelope, filter, effects) and is recorded as a note of that pad. A note is
   as long as you hold its pad. **PAD BANK** reaches slices 17–64.
4. Press **SEQ RECORD** again to stop recording.

While Seq Record is off or the transport is stopped, the pads only play the
slices, as before. During a Manual take the pads still cut and nothing is
recorded.

A recorded slice note plays its slice as the chop is now. When you move a cut
with **K1**, **K2** or the encoder, the notes on that slice follow it. On
Step Edit and Roll the note shows its pad and slice, such as **A05 · 5**. A
slice note on a slice the chop no longer has is silent.

Changing the chop type or amount, **SPLIT**, **MERGE**, **ERASE** + pad and
**ERASE** + **CHOP** change which part of the sample a slice number plays.
When recorded slice notes use the slices that would change, Found OS asks
first (**Rechop?**, with how many notes change sound). **B3** (**RECHOP**)
goes ahead; it asks once a visit to Chop. Undo (**SHIFT** + **−**) takes the
change back.

An MPC 3 export puts each slice that is played on a free pad of the kit and
moves its notes there, as TO PADS would. If the kit has no free pad left, the
notes play the whole pad, and Found OS says how many.

### Slices stay in the project

A chop belongs to the project, not to the sample. Found OS saves the slices,
the chop type, its amount and your hand cuts in the project file and never
writes into the sample's WAV file, so the sample stays as it was and another
project using the same file keeps its own chop. The first time a project uses
a WAV file that already has slices (made on an MPC, or by an earlier Found OS
build), those slices become the project's chop. They open as a Manual chop,
with every cut a hand cut. **CHOP** on any pad of a chopped sample shows its
slices, with the pad's slice selected. An MPC 3 export writes the project's
slices into the copies of the samples it makes, so Chop on the MPC finds them.

Each slice has its own start and end, so gaps between slices stay.
**K1** or **K2** moves an edge alone across a gap, and moves both slices
where two slices touch.

## Record a sample

![Record](../images/screens/record.png)

1. Hit an empty pad. Its page offers **SAMPLE SELECT** or **SAMPLE
   RECORD**.
2. Press **SAMPLE RECORD**. **Record** opens with the take ready on that
   pad: the notice says **WAITING, TO A07**. It starts at the threshold, or
   when the sequence comes round if the length is Seq. To start it at
   once, push the encoder.
3. To record onto another pad instead, tap that pad before the take
   starts.
4. Tap other pads during the take to cut it there.
5. To stop, tap the pad again, press **STOP** or push the encoder. To stop
   and open **TRIM**, press **SAMPLE RECORD**.
6. Leaving **Record** for another page ends the take by itself: a take
   still waiting is called off and its pad stays empty, and a take that is
   recording stops and is kept, as **STOP** does. **Input Config** (**B2**)
   counts as **Record**. **SAMPLE RECORD** flashes only while you are on
   **Record**.

When the last pad you hit holds a sound, **SAMPLE RECORD** opens
**Record** and waits: tap the pad to record onto, or push the encoder to
record onto the first empty pad. Nothing is recorded over a sound until
you tap its pad.

On **Record**, **K1** sets the source, **K2** the length (Free, Seq, or
1 to 16 bars) and **K3** the threshold. Set them first: opening **Record**
with **SAMPLE RECORD** on an empty pad gets the take ready at once.

With a card, a take can run up to 6 hours; without one, 60 seconds. With
the length Free, a take also ends by itself after a quiet stretch.

### Where takes go and how to name them

Takes go into `MPC-Sample/Samples/SamplesToChop`, in a folder for the day
(`2026_12_12`). A take is named for the day, its number that day, and two
places for its tempo and key: `261212-1-xxxbpm-yy.wav`. Found OS dates it by
the MPC's clock and **Time zone** in Settings (see
[Settings](settings.md)).

![A new take](../images/screens/stagesampletake.png)

To name a take's tempo and key, either:

- Set them on **TUNE** with **SHIFT** + **K1** and **SHIFT** + **K2**, or
  take a key heard with **SHIFT** + **B1** or **B2**. When
  the project is saved, Found OS renames the file to hold them:
  `261212-1-74bpm-Fm.wav`. Change them later and the name follows:
  `261212-1-74bpm-Fm` set to 75 BPM becomes `261212-1-75bpm-Fm`, and set
  back to **Not set** it becomes `261212-1-xxxbpm-Fm` again. Found OS
  leaves the name as it is when another project uses the file, or when a
  file already has the new name.
- Every file Found OS made follows the same way: a take, a resample, and a
  trimmed, extracted or saved sample (the files in `FoundOS/Samples` and
  its folders). Where its name has no place for the tempo or the key, Found
  OS adds one after the title: `Lantern-120.00bpm--trimmed 2` with
  **C Minor** set becomes `Lantern-120.00bpm-Cm-trimmed 2`, and `Brk-Trimmed`
  with 90 BPM and **A Minor** set becomes `Brk-90bpm-Am-Trimmed`. Your own
  files are never renamed; only their `xxxbpm` and `yy` are filled in, and
  only on the card. Nothing on the MPC's internal drive is renamed.
- Or rename the file on your computer. Keep its first part
  (`261212-1-`) and replace `xxx` and `yy`: `261212-1-74bpm-Fm.wav`. A
  project that used the take finds it again by that first part and reads
  its new name.

![Its key and tempo set by hand](../images/screens/stagesamplenamed.png)

On Record, **B1** (**MONITOR**) sets monitoring, **B2** (**INPUT**) opens
Input Config, and **B3** (**FREEZE**) opens the FREEZE sheet to
[freeze the track](tracks.md#freeze-a-track).

**Input Config** (**SHIFT** + **SAMPLE**, or **B2** on Record) sets the
input. **K1** source: Mic, Rear (L, R or both), USB (L, R or both),
Resample, or any track with a sound. **K2** length, **K3** threshold,
**SHIFT** + **K3** gain. With a track as the source, **SHIFT** + **K1**
records it **Post FX** (with its effect chain) or **Pre FX**.

- **B1** (**MONITOR**): Off, Auto or On. You hear the input as loud as the
  take will play back. Choosing Mic while the speaker plays sets Monitor
  to Off; choosing another source sets it back to what it was. With
  headphones or line out plugged in, Monitor stays as it is. While the
  mic is monitored the speaker goes quiet.
- **B2** (**INPUT FX**): run Knob FX on the input. You hear them while the
  input is monitored, and they are recorded.

The mic and the rear inputs cannot be used at the same time. While a MIDI
track or a Looper loop uses the rear inputs, the source Mic shows **IN USE**,
is silent and does not record. While one uses the mic and none uses the rear
inputs, Rear shows **IN USE** the same way.

![Input Config](../images/screens/inputconfig.png)

To sample a Found OS track, choose **Track** as the source. During the take
the pads play that track.

## Audio Recall and Resample

- **Audio Recall** (**SHIFT** + **SAMPLE RECORD**): the input is always
  recorded into a 25-second buffer. Audio Recall puts the last phrase onto
  the next empty pad.
- **Resample** (**SHIFT** + **Pad 11**, then a pad): records the sequence in
  hand with every track playing onto the pad you press. On the Song page,
  it records the song. The file is named with the sequence's tempo and key
  (`RESAMPLE 3-90bpm-Cm`), so **TUNE** reads them back. A sequence in a
  scale with no major or minor, such as Chromatic, gives `yy` for the key. On a plug-in or MIDI track, **SHIFT** + **Pad 11**
  opens **AUTO SAMPLE** instead (see
  [Auto sample a plug-in](instrument-and-midi-tracks.md#auto-sample-a-plug-in)).
- **Trim Sample** (**SHIFT** + **Pad 13**): save the pad's region as a new
  file in `FoundOS/Samples/Edits` and set the pad to all of it. The new file
  is named from the sample's file with `-Trimmed` after it, its tempo and
  key kept: `Lantern-120.00bpm-Cm` gives `Lantern-120.00bpm-Cm-Trimmed`. A key
  or tempo you set on **TUNE** goes into the name. A long name has its title
  shortened, never its tempo or key.
- **Save Sample** (**SHIFT** + **SAMPLE SELECT**): name the pad's region and
  save it as a WAV file in `FoundOS/Samples`. The name it suggests is the
  sample's file name, with a key or tempo you set in it.

## 16 Levels

Tap **16 LEVELS** to spread the last pad (or a MIDI track's last note)
over all 16 pads. A keygroup or plug-in track has no 16 Levels: the screen
says **16 Levels: kits only**. Tap it again to go back. 16 Levels has no page of its
own: the page in view stays.

Hold **16 LEVELS** to set it up from any page. The cards show **LEVELS**
(the type) and its two ends, **LOW** and **HIGH**.

![Holding 16 LEVELS: Velocity](../images/screens/levels.png)

Turn **K1** while you hold **16 LEVELS**, or press **SHIFT** + **16 LEVELS**,
to choose the type:

- **Velocity**: each pad plays louder, from pad 1 to pad 16.
- **Filter** (kits): each pad opens the filter more.
- **Tune**: each pad plays a semitone higher. The original pitch is on pad 4.
- **Scale**: each pad plays the next note of the project's scale. **K2**
  (**ROOT**) sets the root, **K3** (**SCALE**) the scale.
- **Zones** (a pad holding an instrument): each pad plays one key that has
  a sound in the instrument, lowest on pad 1, so a drum or percussion
  instrument has every hit on a pad. Keys without a sound are skipped.
  With more than 16 keys, hold **16 LEVELS** and press **−** / **+** for the
  next 16. On an instrument with one sound per key, such as a drum kit, 16
  Levels opens in Zones when Scale or Tune was chosen.

While you hold **16 LEVELS**, **B1** (**SCALE**) chooses Scale and turns 16
Levels on, in one press.

For Velocity, Filter and Tune, **K2** (**LOW**) sets pad 1's value and **K3**
(**HIGH**) pad 16's. Hold **16 LEVELS** and press **−** / **+** to change the
octave in Scale and Tune. Letting go after a hold does not turn 16
Levels on or off.

In Scale, a sample that holds one note, such as a bass note, a
sung note or a synth note, plays from that note, so pad 1 plays the root of
the key. A chord stab plays from its chord's root. Found OS finds the note
when the sample is loaded or recorded. A drum or a phrase plays as if it
were a C, as do the samples of projects saved with older versions.

While 16 Levels is on a kit pad, a MIDI keyboard plays that pad on every key.
On a sample that holds one note, each key plays its own note. On other
samples, C3 (key 60) plays the sample as the pad plays it. An instrument
plays at its real pitch.

![Holding 16 LEVELS: Scale](../images/screens/levelsscale.png)

## Loop, reverse and Note On

These act on the last pad from any page:

- **LOOP**: loop the pad on or off.
- **SHIFT** + **LOOP**: reverse the pad.
- **SHIFT** + **CHOP**: switch between Note On (plays while held) and One
  Shot.
- **SHIFT** + **Pad 15** (Warp): Time stretch or Pitch for the kit.

---

Previous: [Tracks](tracks.md) · [Contents](../GUIDE.md) · Next: [Plug-ins](plug-ins.md)
