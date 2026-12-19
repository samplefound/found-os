# Instrument and MIDI tracks

Previous: [Plug-ins](plug-ins.md) · [Contents](../GUIDE.md) · Next: [Audio tracks](audio-tracks.md)

## Stage on a plug-in track

A plug-in track's Stage is laid out as a keygroup track's: **INFO** on
**B1**, the sound on **B2**, **ARP** and **FX** on **B3**.

| Key | Pages |
| --- | --- |
| **B1** | **INFO** |
| **B2** | **PRESETS** (or **PLUG-IN**), **CARTS** (a plug-in that takes DX7 carts: Dexed), **PANEL** (a plug-in that draws its own screen), **EDIT** |
| **B3** | **ARP**, **FX** |

**INFO**: the plug-in's name, its format and its maker, when the plug-in
names one. There is nothing to set on it. Push the encoder to pick another
plug-in, as **SAMPLE SELECT** does. A tap of **SAMPLE** opens the pads
([Keys](#keys)) from any page, and **B1** there opens **INFO**.

![INFO on a plug-in track](../images/screens/stagepluginfo.png)

Hold **SHIFT** on a **B2** page for the plug-in's own keys:

| Key | With **SHIFT** |
| --- | --- |
| **B1** | **PLUG-INS**: the plug-in picker |
| **B2** | **PRESETS**: the whole preset list |
| **B3** | **TRANSPORT**: whether the plug-in hears Play and Stop |

**PRESETS**: the plug-in's presets. The name of the one playing is large,
with the ones before and after it in the corners. Turn the encoder to load
the next one; it loads when you stop turning. Push the encoder for the whole
list. A plug-in with no presets shows **PLUG-IN** instead: its name, its
format and how much of each audio block it uses.

**K1**–**K3** are the same three knobs on every plug-in, applied to what it
plays:

- **K1** (**FILTER**): left of the middle a low pass, right of it a high
  pass, off in the middle.
- **K2** (**ECHO**): how much goes into a dotted-eighth echo at the tempo.
- **K3** (**SPACE**): how much goes into a reverb.

The echo's repeats and the reverb's tail ring on when you turn their knob
back. The knobs are saved with the track and record as Motion. **ERASE** +
knob sets one back to off.

![PRESETS](../images/screens/stagepluginpresets.png)

**CARTS**: on Dexed's VST3, its DX7 carts, each 32 voices (Dexed's CLAP
has no **CARTS**). **Factory** holds the DX7's own (ROM1A loads when a Dexed
opens), then **Dexed** and **SynprezFM**, then **User** for carts you add to
the card in `FoundOS/Carts/Dexed/`. A folder you make there shows inside
**User**; a folder inside that one doesn't.

To add carts, use the web page's **Files** tab (see
[The web page](projects-and-files.md#the-web-page)). In `FoundOS`, press
**Folder** and make `Carts`, then `Dexed` inside it, spelled just so. Open
`Dexed` and drop the `.syx` files on the list. **CARTS** reads the card each
time you come to it, so there's nothing to restart. A cart is one `.syx`
file of 32 voices, 4,104 bytes; a file of one voice, or one with a wrong
checksum, isn't listed.

- Turn the encoder to a folder or a cart. Push opens a folder or loads the
  cart. **SHIFT** + push goes back up a folder.
- A check marks the cart that plays and the folder it is in, and **CARTS**
  opens on it.
- A cart's 32 voices then list on **PRESETS**, your **U-** presets still
  first, and its voice 1 plays. Loading a cart cuts what plays and has no
  undo: save a voice you've edited as a **U-** preset first (see
  [Your own presets](plug-ins.md#your-own-presets)).
- A project opened again lists the voices of the cart it was saved with,
  even if that cart's file has moved or gone.
- A file that isn't a whole 32-voice cart is left off the list.
- On a frozen track, a cart asks to unfreeze first, as a preset pick does
  (a deep-frozen one lists no carts until then).
- **K1**–**K3** are **FILTER**, **ECHO** and **SPACE**, as on **PRESETS**.

If a cart doesn't go in, the notice says why, and what played keeps playing
unless it says otherwise:

| Notice | What happened |
|---|---|
| **Cart can't be read** | The file changed or was damaged since **CARTS** listed it. Nothing loaded. |
| **Cart not loaded** | Dexed didn't take the cart within 2 seconds. Nothing loaded: push again. |
| **Cart not taken** | Dexed was sent the cart but doesn't hold it. Check **PRESETS** for what plays. |

![CARTS](../images/screens/stagecarts.png)

![Your own carts in User](../images/screens/stagecartsuser.png)

**PANEL**: the plug-in's own page, when it draws one (see
[A plug-in's own screen](plug-ins.md#a-plug-ins-own-screen)).

**EDIT**: all of the plug-in's parameters. Turn the encoder or press
**−** / **+** to move through them. Picking a plug-in opens this page.

The track's level, pan and sends are on the [mixer](mixer-and-effects.md#the-mixer).

**ARP** (**B3**): **K1** mode (25 of them, below), **K2** rate (1/4 to
1/64T), **K3** octaves (1–4). **SHIFT** + **K1** gate, **SHIFT** + **K2**
turns the arpeggiator on or off, **SHIFT** + **K3** hold. While it is on,
the header says **ARP**. Render's chords play through it too; see
[Chords](#chords). The arpeggiator is separate from
**NOTE REPEAT**: Note Repeat plays every pad held together on each step.

![ARP](../images/screens/stagearp.png)

The modes are MPC 3's, in its order. Each plays the keys you hold, lowest
first, over the octaves **K3** sets (one octave on a kit, whatever **K3**
says):

- **Up**, **Down**: lowest to highest, or highest to lowest.
- **Up Down**, **Down Up**: up and back down, or down and back up, the top
  and bottom notes once each.
- **Up Down Rpt**, **Down Up Rpt** (MPC 3's Up Down Repeat Ends and Down Up
  Repeat Ends): the same, with the top and bottom notes twice in a row.
- **Random**: any held note on each step.
- **Thumb Up**, **Thumb Down**, **Thumb Up Down**, **Thumb Down Up**: the
  lowest note between every other note, the others going up, down, or both.
- **Pinky Up**, **Pinky Down**, **Pinky Up Down**, **Pinky Down Up**: the
  highest note after every other note.
- **Skip Up**, **Skip Down**, **Skip Up Down**, **Skip Down Up**: two notes
  on, one back, so the run moves in skips.
- **Converge**, **Diverge**, **Converge Diverge**, **Diverge Converge**:
  from the outside notes in, from the middle out, or one and then the other.
- **As Played**, **As Played Reverse**: in the order the keys went down, or
  the last one first.

**FX** (**B3**, after **ARP**): the track's effect chain. Turn the encoder
to move between the effects. After the last effect comes the **+**. The
encoder stops at the first effect and at the **+**. The lit effect is the one
**K1**–**K3** set, and the header shows its place, for example **2 / 3**.

![FX](../images/screens/stagefx.png)

- Push the encoder on an effect to edit it on its FX page (every row, and a
  plug-in's own screen). **B1** (**BACK**) comes back to **FX** on the same
  effect.
- Push the encoder on the **+** to open the effect picker and add one at the
  end. Once you add an effect or a plug-in, or press **B1** (**BACK**), you
  come back to **FX**.
- **−** / **+** do not move between the effects.

## Keygroup tracks

A keygroup track plays one instrument across its pads and keys: an SFZ, an
MPC keygroup program, an EXS, a DecentSampler preset, a SoundFont preset, or
a single sample. Its pads play notes, as on a plug-in track.

To make one: select an empty track, turn to **Keygroup** and push the
encoder. Pick the instrument or sample in the browser. **SAMPLE SELECT** on
the track opens the browser again to change it. **B3** (**PREVIEW**) plays
each sample, program or instrument when you move to it, as on a kit.
Found OS keeps the **PREVIEW** setting when you restart.

| Key | Pages |
| --- | --- |
| **B1** | **INFO** |
| **B2** | **TUNE**, **AMP ENV**, **FILTER**, **FILT ENV** |
| **B3** | **ARP**, **FX** |

A keygroup is a finished instrument, so its pages set the whole instrument
at once. There are no pages for its single zones or for how each sample
plays. Zone settings saved in an older project still play.

**INFO**: what the instrument is. There is nothing to set on it.

- Its name, large, then how many velocity **LAYERS** and **FILES** it has.
- **FORMAT**: XPM, SFZ, EXS, DECENTSAMPLER, SF2, or the sample's own
  (WAV, AIF and so on).
- **FOLDER**: the folder it is in.
- **KEYS**: the lowest and highest key it plays, in Akai's note names
  (C3 is note 60).
- **SAMPLED**: where its samples were recorded. When they are evenly
  spaced it says so (**C2 to C5, every second note**); otherwise it gives
  the range and how many notes. A single sample shows the note it plays
  as recorded.

Under them, **INFO** names what is wrong: files that are silent (missing
or unreadable), zones left out, and settings in the file that Found OS does
not play and that would change the sound, such as **FILTER NOT PLAYED**. A
filter that is wide open is not named, since skipping it changes nothing.

Push the encoder on **INFO** to open the browser and load another
instrument, as **SAMPLE SELECT** does. A tap of **SAMPLE** opens the pads
([Keys](#keys)) from any page, and **B1** there opens **INFO**.

![INFO on a keygroup track](../images/screens/keygroupinfo.png)

**TUNE** moves every note. **TUNE**, **AMP ENV**, **FILTER** and
**FILT ENV** show the instrument's keys above their picture, the key a pad
plays lit.

The fader starts on the sound's volume and can take pitch bend. A MIDI
keyboard's pitch wheel and sustain pedal play it too.

In an MPC 3 export a keygroup track is an MPC keygroup track, and an MPC 3
project's keygroup tracks open as keygroup tracks.

### Swap a plug-in and a keygroup

A plug-in track can become a keygroup track, and a keygroup track a plug-in
track, without clearing it. The track keeps its notes in every sequence, its
name, number and color, its mixer strip and effects, its pad layout and its
**Render** and **ARP** settings. Only the sound changes.

- **Plug-in to keygroup:** press **SAMPLE SELECT** on the plug-in track. On
  the plug-in picker, press **B3** (**KEYGROUP**). The Samples browser opens
  for the keygroup's instrument. **B1** (**CANCEL**) at the top of the
  browser, before you load one, puts the plug-in back.
- **Keygroup to plug-in:** press **SAMPLE SELECT** on the keygroup track. In
  the Samples browser, hold **SHIFT** and press **B2** (**PLUG-IN**). Pick a
  plug-in on the picker. **B1** (**CANCEL**) on the picker leaves the
  keygroup as it was.

Each swap is one undo step. Undo brings the old sound back, a plug-in with
its settings.

### A single sample's note

When a sample is loaded or recorded, Found OS finds the note it holds: a bass
note, a sung note, a synth note, or the root of a chord stab. A keygroup
track of that one sample plays it at its own pitch on the key of that note,
between G2 and F#3 (Akai's note names, C3 is note 60). The pads and a MIDI keyboard then play the notes they
name.

1. Make a keygroup track and load a bass note played in E.
2. Play E3 on the pads or a MIDI keyboard. The sample plays as recorded.
3. Play D3. The sample plays a tone lower.

- A drum, a phrase, a noise or a sliding pitch has no note. It plays at its
  own pitch on C3 (note 60).
- An instrument (SFZ, program, EXS, DecentSampler, SoundFont) keeps the
  notes set in its file.
- Samples in projects saved with older versions play on C3 (note 60), as before.
- **TUNE** moves the sample from there.
- An MPC 3 export plays the sample from the same note.

### Auto sample a plug-in

Auto sample plays a plug-in track one key at a time and records each note.
The result is an MPC keygroup program on a new keygroup track, which takes
almost no CPU and opens on MPC One, Live, Key, X, Force and MPC Beats.

1. Select the plug-in track and set the sound you want.
2. Press **SHIFT** + **Pad 11** (Resample). **SHIFT** + **Pad 11** again closes the sheet.
3. Wait for the check (**CHECKING**, a few seconds). It plays a few notes and
   finds out what the plug-in is. While the plug-in is still opening, the
   sheet shows **OPENING** and starts the check when it is ready; **WAITING**
   means a print is under way.
4. Set the cards. **B2** (or the encoder) shows the next row.
5. Press **B3 SAMPLE** (or push the encoder).

| Row | K1 | K2 | K3 |
| --- | --- | --- | --- |
| **KEYS** | **LOW**: lowest note | **HIGH**: highest note | **STEP**: semitones between notes, 1–24 |
| **NOTE** | **LAYERS**: velocity layers, Auto or 1–8 | **HOLD**: how long each key is held (up to 20 s), or Auto | **TAIL**: longest release measured |
| **SOUND** | **TAP**: Pre FX or Post FX | **LOOP**: Auto, On or Off | **LEVEL**: as played, or loudest at −1 dB |

![The AUTO SAMPLE sheet](../images/screens/autosample.png)

Under the keys the sheet shows how many samples it makes, the keys, about
how long sampling takes (**TIME**, once the check has played the plug-in)
and the most it takes on the card (**CARD**).

The pads play the plug-in so you can try the sound first; **−** / **+** move
their octave. While it samples, the marks over the keys light as each note is
done, and the note being recorded is drawn as it plays: the held part, then
the release. **B1 CANCEL** stops it and deletes what was made.

When it is done, the program is in **FoundOS/Samples/Keygroups/<name>/**:

- **<name>.xty**: the track file for MPC 3. Found OS's browser shows this
  one.
- **<name>_[TrackData]**: the samples, and **<name>.xpm**, the program for
  an MPC on version 2 and MPC Beats. To use it there, copy the whole
  **<name>** folder and load the .xpm from inside **<name>_[TrackData]**.
  An .xpm holds 4 velocity layers a keygroup. With more, each of its 4 plays
  the velocities of two (8 layers: layers 2, 4, 6 and 8). The .xty and the
  keygroup track in Found OS have all of them.

The first empty track becomes a keygroup track with the plug-in track's part
of every sequence, its mix and pitch bend. With **TAP** at Pre FX
it also
gets the plug-in track's effects (not plug-in effects); at Post FX the
effects are in the samples. The plug-in track stays as it was. **SHIFT** + **−** undoes the new
track; the files stay on the card.

The check sets these for you; the sheet's chip shows the type:

| Found | What Auto sample does |
| --- | --- |
| **KEYS** | Samples every **STEP** keys, as set. |
| **MONO** | The program plays one note at a time and glides like the plug-in (**GLIDE** shows the time). **Mono, legato**: a key pressed while another is held carries the note on. **Mono, retrigger**: it starts the note again. |
| **SPLIT** | The plug-in has two sounds side by side on the keyboard (a bass under a lead). A line on the keys shows where the upper one starts. Each side is checked on its own and gets its own mono or poly playing, hold, loops, release and velocity response. |
| **DRUMS** | Samples each key that makes a sound, one sample per key. **STEP** is not used. Each drum plays whole however short the tap. |
| **VELOCITY** | How many velocity layers the sound needs: **Tone, 5 layers** where its tone changes with velocity, **Accent at 101** where it jumps (a layer starts there), **Level only** where only its level changes (one layer: the keygroup's Velocity follows it). **LAYERS** at Auto takes that many, up to 8. |
| **TAKES ×3** | Each key is recorded three times and the program plays them in turn. |
| **LOOPS** | The sound keeps sounding while a key is held, so each note loops and plays on for as long as you hold the pad. With **LOOP** at Auto this follows the check; set it to On or Off to choose yourself. |
| **HOLD Auto** | A steady sound is held 2 s. A sound that moves while held (a slow LFO, detuned oscillators) is held 8 s and gets a long loop, so its movement carries on. A sound that fades is held until it has died away. |

On a keygroup track from a **MONO** program, a key pressed while another is
held does what the plug-in did: it carries the note on to the new key
(legato), or starts the note again (retrigger). Let that key go while the
first is still held and the note goes back to the first. A **Slide** step always
carries the note on, on any keygroup track. The glide is saved in the
program, so it also works on an MPC. MPC 3 exports set **Mono Retrig** to
match. An MPC on version 2 has no such setting and always starts the note
again.

- Each key covers the notes halfway to the next sampled key.
- **LOOP** finds a loop in the held part of each note and crossfades it, so
  pads and organs sustain. Sounds that move while held get a loop several
  seconds long. Sounds that fade while held (plucks, a 303) are not looped at
  Auto; put **LOOP** On to hold them.
- When you let a key go, the note fades as the plug-in's did: Auto sample
  measures how fast the plug-in falls and how much of it rings on (echoes,
  reverb), and sets the program's release to match. A sound that rings on
  plays as two keygroups over the same keys, one with the short release and
  one with the long.
- **VEL**, in the row over the cards, shows the check's 16 hits of one key,
  soft to hard, each bar as tall as its tone. The layers alternate full and
  faint; an accent's are amber. Each layer is recorded at its top velocity.
- **LEVEL** starts as played: the keygroup track is as loud as the plug-in
  track at the same settings. At −1 dB every sample is raised by the same
  amount (the loudest to −1 dB), so velocity layers keep their balance.
- The program follows velocity as far as the plug-in did. A plug-in that
  plays every note at one level gives a program that does the same.
- A key where the plug-in makes no sound is left out.
- A sample that is the same on both sides (a mono synth) is saved as a mono
  WAV. It takes half the room on the card and in memory and sounds the same.

Some things samples cannot hold, so the program does not have them:

- What the mod wheel, aftertouch and other controllers do in the plug-in.
- Movement that follows the tempo (an arpeggio, a synced LFO or delay). It
  is recorded at the tempo it was sampled at.
- More than one split. One is found; a plug-in with three sounds side by
  side gets two.
- On an MPC, the mono side of a split cuts its last note but does not glide,
  and a program plays as mono or poly as a whole. In Found OS each side plays
  as the plug-in did, unless the program has more than 4 velocity layers: the
  track then plays the .xty, where the mono side does not glide either.

### Auto sample an external instrument

Auto sample also works on a MIDI track. Found OS plays the instrument over
MIDI and records its sound from an input. This runs in real time: each note
plays for its hold and its release.

1. Connect the instrument: MIDI from the MPC (the MIDI Out jack or USB) and
   its audio to the rear inputs.
2. Select the MIDI track and play the pads to check that the instrument
   answers.
3. Press **SHIFT** + **Pad 11** (Resample).
4. On the **SOUND** row, set **INPUT** (**K1**) to the input the instrument
   is on: Rear, Rear L, Rear R, Mic or USB. It starts at Rear.
5. Play a pad and watch the **IN** meter. Amber is close to clipping: turn
   the instrument down.
6. Set the other cards as for a plug-in and press **B3 SAMPLE**.

![The AUTO SAMPLE sheet on a MIDI track](../images/screens/autosamplemidi.png)

Found OS first listens to the input once with nothing playing, then plays
one short note to measure how long the instrument takes to answer. The check
(**CHECKING**) follows, and the sampling starts straight after it without
listening to the input again. Each sample starts where its sound starts.

- Do not play the instrument while it samples. Pressing **PLAY** stops it.
- **INPUT** is the track's own audio input (the **AUDIO** page in Edit; see
  [Hear the instrument through the track](#hear-the-instrument-through-the-track)),
  so you hear the instrument through the track. Input Config's source is not
  used and does not change; its gain applies.
- **No sound at the input**: check the cables, the MIDI channel and
  **INPUT**.
- **The input is not quiet**: something is sounding or humming at the input
  before the first note.
- **G#3 clips** (the key named): the instrument reached full scale on that
  key, three samples in a row or more. Turn the instrument down and sample
  again. A peak that touches full scale for one or two samples is kept.
- When sampling stops, the reason stays at the top of the sheet in amber,
  with the key it stopped on in amber on the keys, until you press
  **SAMPLE** again.
- The program goes on the first empty track as a keygroup track with the MIDI
  track's part of every sequence and its mix. The MIDI track stays as it was.

## Keys

Tap **SAMPLE** on an instrument track to open **Keys**, from any page and
in any layout. Hold **SAMPLE** to see it only while you hold. The 16 pads
fill the screen. Each pad shows its note and its degree in the scale. Root
notes are in the track's color. **K1** sets the root, **K2** the scale and
**K3** the pad layout. In Render, **Keys** is the [Chords](#chords) page,
and holding **SAMPLE** gives you the root, scale and layout.

![Keys](../images/screens/keys.png)

- **K1**: root. **K2**: scale. **K3**: layout (Scale, Chromatic or Render,
  on a keygroup or plug-in track alike). Render plays chords; see
  [Chords](#chords). A MIDI track has 16 Levels and Drums instead of Render;
  Drums lays its pads out as a kit's.
- **PAD BANK**: up an octave. **SHIFT** + **PAD BANK**: down an octave. Bank
  A starts on the root in octave 0 (A0 for a key of A), and each bank is an
  octave higher, up to Bank H. A new track starts on Bank C. The bank lights
  show the bank. A pad past the highest note is dark.
- A pad plays one note. A keygroup or plug-in track always plays Poly and has
  no 16 Levels or transpose. **−** / **+** do nothing here.
- On a MIDI track, **−** / **+** set the octave and **SHIFT** + **K3**
  transposes the pads −12 to +12 semitones.
- **B1** opens **INFO**. **B2** and **B3** open the track's other Stage
  pages, as on Stage.
- Encoder push: open Edit.

The key and scale belong to the project. The layout belongs to each track.
To play the scale on a MIDI keyboard's white keys, see
[Play the scale on the white keys](midi-and-sync.md#play-the-scale-on-the-white-keys).

### Chord tones

When a project has a Render track, the last Render chord you hear lights its
notes on a keygroup or plug-in track's pads, in Scale or Chromatic, so you
can play a melody over it. It counts whether you play the chord yourself or
the sequence plays it.

![Chord tones on Keys: G7 from track 5](../images/screens/keyschordtones.png)

- The chord's notes light in the Render track's color, in every octave, a
  root among them too. The other pads light as before.
- On **Keys** each of those pads has a stripe in that color, and the header
  names the chord after the bank (**G7**).
- They stay lit until the next chord.
- In Chromatic, a chord note outside the key lights too.
- It only lights the pads: a pad still plays its one note.
- To turn it off: **Settings** > **PADS** > **Chord tones**.

## Chords

Render is the only way to chords. On a keygroup or plug-in track, tap
**SAMPLE** for **Keys** and turn **K3** to **Render**. Each pad then plays
one of Render's chords in the sequence's key, and **Keys** becomes the Chords
page. **PAD BANK** does not change Render's chords.

![The Chords page](../images/screens/keysrender.png)

**The Chords page** shows the pads as Render has them, the top row pads 13
to 16: each chord's name, its numeral in its row, and a stripe in its
family's color (major, minor, sus, dominant, augmented). The last pad
played is outlined and a held pad is filled. The header names the key and
scale Render plays in, and its genre.

- **K1** (**VOICING**): the last pad played, voiced higher or lower, in
  steps either way of the chord as Render made it (**P13 +2**).
- **K2** (**STRUM**): Off, Tight, Medium, Wide or Roll. A harder press
  strums quicker.
- **K3** (**DIRECTION**): the order a strum plays the notes in: Up, Down,
  Outside-in, Inside-out or Random.
- Turn the encoder to deal all four rows a new take. Hold pads and turn it
  to deal only their rows.
- **SHIFT** + **K1** (**GENRE**): Ambient, Gospel, House, Lo-fi / Boom Bap,
  Neo-Soul / R&B, Pop / Rock or Trap. A new genre also sets **SIZE** and
  **BASS** to its own, until you set either by hand.
- **SHIFT** + **K2** (**SIZE**): Triad, 7th or 9th.
- **SHIFT** + **K3** (**BASS**): Off, Root or Chord tone.
- Hold **−** and turn the encoder for **DEVIATION**: Tight, Balanced or
  Loose. Tight deals the genre's signature chords only; Loose brings in
  the most color chords.
- Hold **+** and turn the encoder for **HUMANIZE**: Mechanical, Rigid,
  Loose, Sloppy or Drunk, how far each chord you play wanders in timing
  and velocity. A tap of **−** or **+** alone does nothing here.
- Each change is one undo.

![HUMANIZE, with + held](../images/screens/keysrenderplus.png)

### Versions

Hold a pad and the **B** keys become **SUS**, **COLOR** and **FLIP**, with a
dot under each for every version it has. Press one while you hold the pad
and the pad plays its next version in that family, at once. After the last
one, it plays the chord as Render dealt it again. The lit dot shows which
version is playing. Let go and the pad keeps it, and the **B** keys are the
track's own again.

![Pad 2 held on its second SUS version, Dsus4](../images/screens/keysrenderversion.png)

- **SUS** (**B1**): sus2, sus4, 7sus4 and 9sus4.
- **COLOR** (**B2**): the chord with its own third, plain, with a 6, with an
  added 9th, with a 7th or with a 9th: the four that aren't the chord Render
  dealt. Dm7 gives Dm, Dm6, Dmadd9 and Dm9.
- **FLIP** (**B3**): the other third, plain, 6, 7 and 9. Dm7 gives D, D6, D7
  and D9.

A family never offers the chord Render dealt, so it may have three versions
instead of four. A version is the chord's true shape, so it can hold a note
out of the key: the pad names that note on the right of its second line, in
the track's opposite color (F# for Esus2 in A minor). A pad playing a
version has a folded corner at its top right.

A version keeps the chord's place: the root and the fifth stay where
Render put them, and only the notes that change move, a step or two. **VOICING**,
**STRUM** and **DIRECTION** work on a version as on any chord. Recording
writes its notes as played, and the project saves it. A new take on the
pad's row (the encoder), or a new **GENRE**, **SIZE**, **BASS** or
**DEVIATION**, puts the pads it deals back as Render dealt them. Each step
is one undo.

With **ARP** on (Stage's **ARP** page, **SHIFT** + **K2**), Render's chords
play through the arpeggiator. Hold a pad and the arp plays its chord one
note at a time, in its **MODE** and at its **RATE**. Let go and it stops.
With **HOLD** on, it plays on after you let go, and the next pad you press
replaces the chord. A strummed chord's notes join the arp as they come, so
**As Played** plays them in **DIRECTION**'s order. Recording writes the arp's
notes, not the chord. Turning **ARP** on or off stops whatever is sounding.
With **NOTE REPEAT** on, Render's chords play straight.

A project saved with Melodee's chord options (the Chords or Prog layout, a
track's chord, or 16 Levels' Chords type) opens on Scale, a note a pad.

## MIDI tracks

A MIDI track sends its pads, its recorded notes and its arpeggiator to an
external instrument on its own port and channel.

The track types no longer offer **MIDI**: a MIDI track comes from a project
that already has one.

| Key | Pages |
| --- | --- |
| **B1** | **DEVICE**, **PROGRAM**, **CC** |
| **B2** | **ARP** |
| **B3** | **EDIT**: opens the Edit pages. |

**DEVICE**: **K1** port (the MIDI Out jack, USB-C, all USB devices, or a
USB device by name), **K2** channel. The picture shows the notes going out.

![DEVICE](../images/screens/stagemidi.png)

**PROGRAM**: bank MSB, bank LSB and program number. Found OS sends them
when they change and when the track loads. **Off** sends none.

**EDIT** (**B3**): every page of the MIDI track (see
[Edit pages on a MIDI track](#edit-pages-on-a-midi-track)). Press **SAMPLE**
to go back to Stage.

**CC**: three MIDI CCs on **K1**–**K3**. **SHIFT** + knob sets what the
knob sends: a CC number, a 14-bit CC, pitch bend, channel pressure or an
NRPN. Knob moves record as Motion.

![CC](../images/screens/stagemidicc.png)

**SHIFT** + **Pad 11** samples the instrument into a keygroup program; see
[Auto sample an external instrument](#auto-sample-an-external-instrument). For
how MIDI tracks were designed, see the
[MIDI tracks design notes](../MIDI_TRACKS.md).

### The Sounds page

On a MIDI track, **SAMPLE SELECT** opens **Sounds**: **MIDI OUT** (every
setting of the track as a new MIDI track has it), then the sounds you saved
with **SHIFT** + **SAMPLE SELECT** (Save sound, in `FoundOS/Sounds`). The
loaded one has a check at its right edge.

- **B1** (**ALL**): every sound. **B2** (**FAVORITES**): the starred ones.
  **B3** (**RECENT**): the last eight loaded, newest first. An empty list
  reads **NONE YET**.
- Turn the encoder, or press **−** / **+**, to move. **K1** jumps.
- A pad plays with the sound under the cursor. Push the encoder to load it.
- **SHIFT** + **SAMPLE SELECT** stars the sound under the cursor, or takes
  its star off. Stars are kept on the card.
- **SAMPLE SELECT** again closes the page.

### Edit pages on a MIDI track

Press **B3** (**EDIT**) on Stage. **B1** and **B3** go to the page before
and after. **B2** (**MAP**) lists every page: turn the encoder to one and
push to open it. On a page with two rows of cards, turn the encoder to
change rows.

| Page | K1 | K2 | K3 |
| --- | --- | --- | --- |
| **DEVICE** | **PORT** | **CHANNEL** | **DELAY**: −50 to +50 ms. − sends the recorded notes that much early, for an instrument heard late (one on a computer: about −12 ms); + later. What you play goes out at once, later only by a + delay |
| **PROGRAM** | **BANK MSB** | **BANK LSB** | **PROGRAM**. Second row: the track's own program in the sequence in hand, sent when the sequence starts |
| **SLOTS 1**–**8** | Three knobs a page, 24 in all. Second row: what each sends (CC, 14-bit CC, pitch bend, channel pressure or NRPN). | | |
| **PADS** | **LAYOUT**, as on Keys | **NOTE**: on Drums, the note of the last pad played, with its General MIDI drum name | |
| **EXPRESS** | **BEND** | **PRESSURE**: how pad pressure goes out (Poly, Channel or Off) | |
| **AUDIO** | **INPUT** | **MONITOR** | **LEVEL** |
| **SYSEX** | **FILE**: a `.syx` file in `FoundOS/SysEx` on the card. While it goes out, the card reads **SENDING** and how much has gone (%) | **ON LOAD**: send it when the project loads | Push the encoder to send it now |

The first three slots are the **CC** page's knobs on Stage.

### Hear the instrument through the track

The **AUDIO** page brings the instrument's sound back into Found OS on the
MIDI track. It then plays through the track's level, pan, effects and sends,
as any other track's sound does.

1. Connect the instrument's audio to the rear inputs (or the mic input, or
   USB).
2. Select the MIDI track and press **B3** (**EDIT**) on Stage.
3. Press **B2** (**MAP**), turn to **Audio** and push the encoder.
4. Turn **K1** (**INPUT**) to the input the instrument is on.
5. Play the pads. The instrument plays through the track.

| Control | Action |
| --- | --- |
| **K1** (**INPUT**) | None, Rear L, Rear R, Rear, Mic or USB. |
| **K2** (**MONITOR**) | On: the input plays through the track. Off: the track is silent. |
| **K3** (**LEVEL**) | The input's level in the track. |

USB from a computer plays straight to the jacks while Settings' **USB-C in**
is **Direct** (the default), at the track's **LEVEL**, level and pan but
without its effects, so an instrument on the computer answers the pads
sooner. **MONITOR** still turns it on and off, and muting the track fades it
out. Set **USB-C in** to **Tracks** to hear it through the track's effects.

The MPC takes sound from the mic or the rear inputs, not both at once, and
the rear inputs come first. While another MIDI track or a Looper loop uses
the rear inputs, a track set to **Mic** shows **IN USE** and is silent. Two
MIDI tracks can take Rear L and Rear R. Input Config and audio tracks follow
the same rule.

---

Previous: [Plug-ins](plug-ins.md) · [Contents](../GUIDE.md) · Next: [Audio tracks](audio-tracks.md)
