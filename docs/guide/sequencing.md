# Sequencing

Previous: [Audio tracks](audio-tracks.md) · [Contents](../GUIDE.md) · Next: [Song](song.md)

## Sequences

A sequence owns its notes, as on the old MPCs. It has one length and one
tempo for all 16 tracks, its own key and scale, its own name and color, and
its own track mutes. No sequence shares notes with another: an edit in one
sequence never changes another. To build on a sequence, copy it and edit the
copy, or start a blank one.

Some screens, and some pictures in this guide, still say pattern or **P3**:
that is a track's part of sequence 3.

Press **SEQ** to open the sequence pages. **B1**–**B3** are **SEQUENCES**,
**ROLL** and **MOTION**. **SEQ** opens the page last open on the selected
track (Sequences until you open another). On one of these pages, **SEQ**
goes to Sequences. Step Edit opens from the Menu (see
[The editors](#the-editors)). **SHIFT** + **SEQ** opens the mixer's
[Overview](mixer-and-effects.md#overview), not Step Edit as the panel
prints.

**Sequences** shows the bank's 16 sequences, laid out as the pads: pad 1
bottom left, pad 13 top left. **PAD BANK** steps the bank, A–H.

![Sequences](../images/screens/scenes.png)

- The sequence playing is filled and ringed in the track's color. Stopped,
  that is the sequence in hand.
- A sequence with notes or a name is tinted, darker the more tracks have
  notes in it. A sequence never made is plain. A sequence with a color of
  its own shows it.
- Beside the pads, **NOW** names the sequence playing, its name, its bars
  and its key: **8 bars · A Minor**. The key is bold when the sequence has
  a key of its own, plain when it is the project's.
- **NEXT** names the sequence picked to play next, with **when SEQ 2 ends**
  in amber. A dash: nothing is waiting.
- The dots under them are the tracks, 1–8 on top, 9–16 under them: solid
  where the track has notes in the sequence, faint where it has none, red
  where it is muted in that sequence, a line for a free track. A ring with a
  dot in it: a Frank kit plays live in that sequence.

**Pick a sequence**: press its pad.

- Stopped, it is in hand at once.
- Playing, it waits for the sequence playing to end, then takes over on
  that bar line. Its pad blinks until then. A newer pick takes the place of
  the one waiting. Pick the sequence playing again to take the wait back.
- The sequence's tempo, key and scale and its track mutes come in with it,
  on the bar it takes over.
- While the song plays, the song plays the tracks: a pick says **Not while
  the song plays**.

**A blank sequence**: press the pad of a sequence never made. It is made as
you pick it: 4 bars, at the project's tempo, key and scale. **NOW** says
**Empty**, and every dot is faint. Press **SEQ RECORD** to record into it.
Once it holds notes, or Frank plays in it, **NOW** says **No name** until you
name it.

![A blank sequence](../images/screens/seqblank.png)

| Control | Action |
| --- | --- |
| Pad | Pick that sequence: it plays when the one playing ends (stopped, at once). |
| **ERASE** + pad | Clear that sequence: every track's notes in it, its name, tempo, key and color (asks first when it holds notes). One undo. Picked again, it is made anew. |
| **ERASE** alone | Clear the sequence in hand the same way. |
| **SHIFT** + **ERASE** | **COPY** the sequence in hand: see [Copy a sequence](#copy-a-sequence). |
| **SHIFT** + **B2** (**COPY TRACKS**) | Copy some of the tracks from one sequence into another: see [Copy tracks](#copy-tracks). |
| **SHIFT** + pad | The printed **SHIFT** jobs (**SHIFT** + **Pad 2** / **Pad 3**: Half and Double Seq). |
| **K1** (**BARS**) | The sequence's length in bars, on every track. Longer adds empty bars at the end. Shorter cuts the bars past the new end on every track, and the notice names them (**Bars 5-8 cut**). One turn is one undo step. On an empty sequence, below 1 bar is **Free** (see [Free length](#free-length)). |
| **K2** (**TEMPO**) | The sequence's own tempo. |
| **SHIFT** + **K1** (**START**) | Make another bar the sequence's first, on every track together (see [Move the start](#move-the-start)). |
| **SHIFT** + **K3** (**SPEED**) | The selected track's playback speed (see [Track speed](tracks.md#track-speed)). **K2** has no **SHIFT** job. |
| Encoder | The tempo of the sequence in hand, by a whole BPM. |
| **SHIFT** + encoder | Its color: none or one of the 16 track colors. Its cell and its pad light in it. While **SHIFT** is held, its color shows in place of its bars. Only until a knob has been turned since power-on: after that, **SHIFT** + encoder fine-tunes that knob's card here, or does nothing if it has none, as on other pages (see [Navigation](basics.md#navigation)). |
| Encoder push | Name the sequence in hand. |
| **PAD BANK** | Bank A–H. The bank LEDs show it. |
| **−** / **+** | Select the previous / next track. |

**K3** has no job here but **SHIFT** + **K3**. While **SHIFT** is held,
**B2** shows **COPY TRACKS**, and **B1** and **B3** are blank. The time
signature is on Step Edit (**SHIFT** + **K3**).

### Move the start

When the part you want to start the loop on is bar 3, make bar 3 the
sequence's bar 1. Stop playback and hold **SHIFT** on Sequences. Turn **K1**
(**START**) all the way left, where it picks up the card at **BAR 1**, then
right to **BAR 3**, and let go. A moment after the knob stops, bar 3 is bar 1
and the bars before it follow at the end, on every track together, so your
parts stay lined up as you played them. The notice says **Bar 3 is bar 1
now**. One move is one undo step. The card then reads **BAR 1** again, dim
with a tick where the knob sits, and nothing moves until you turn **K1** to
its left end once more: **START** always waits for the knob that way,
whatever **Knob takeover** is set to.

**START** works while stopped. It does not move a sequence that holds an
audio take, or a Free one. Notes, Motion and kept punch-ins move with the
bars.

A track mute is kept in the sequence in hand: mute a track (**MUTE** + pad)
and that sequence keeps it muted. From one sequence to the next you can
change which tracks play.

### Copy a sequence

Press **SHIFT** + **ERASE** on Sequences, or with **SEQ** held, then the pad
it goes to. The sequence in hand is copied there: every track's notes, its
name, tempo, key, scale, color and mutes. The copy's notes are its own.

![COPY](../images/screens/seqcopy.png)

- An empty pad gets the copy at once.
- A pad in use asks first: **Copy SEQ 2 to SEQ 3?** What it holds is
  replaced. **B3** (**COPY**) does it.
- **B1** (**CANCEL**) or **ERASE** stops the copy before a pad.
- One undo step.

![Copying over a sequence in use](../images/screens/askcopyseq.png)

### Copy tracks

To bring some tracks from one sequence into another (say the drums and bass
from Verse into Verse 2), press **SHIFT** + **B2** (**COPY TRACKS**) on
Sequences.

![COPY TRACKS](../images/screens/copytracks.png)

- **K1** (**FROM**) is the sequence the tracks come from. It starts on the
  sequence in hand.
- **K2** (**INTO**) is the one they go into. It starts on the next one. Both
  turn through the 16 sequences of the bank the sequence in hand is in.
- The pads are the 16 tracks, pad 1 track 1 at the bottom left. Press a pad
  to light its track, and again to put it out. A track's number is in its
  color where it has notes in **FROM**. A track with no sound can't be lit.
- **B3** (**COPY**) copies the lit tracks. Each one replaces what that track
  had in **INTO**. One undo step.
- **B1** (**CANCEL**) closes it without copying, and so does opening another
  page.

The line above the pads says what **COPY** will do: which tracks replace
which sequence's, and how the two lengths meet.

- **INTO** longer than **FROM**: the notes repeat to fill it (**repeated to
  8 bars**).
- **INTO** shorter: they are cut at its end (**cut at bar 4**).
- **INTO** never made: it is made at **FROM**'s length, on the project's
  tempo, key and scale.
- A lit track with no notes in **FROM** is cleared in **INTO**.

A copied track brings its notes, Motion and kept punch-ins, and whether
Frank plays live in it. So you can copy a Frank track into another
sequence and change its groove there. **INTO** keeps its own mutes, name,
tempo, key and scale, and no note moves to its key.

### A sequence's tempo and key

Every sequence has its own tempo. A new one starts at the project's tempo.
Set it with **K2** on Sequences or with **SEQ** held, with **TAP TEMPO**
(tapped, or held and the encoder turned), or on the [Tempo](#tempo) page. A
sequence's tempo plays when it takes over.

A sequence can have its own key and scale. Hold **SAMPLE** on a keygroup or
plug-in track and turn **K1** (**ROOT**) and **K2** (**SCALE**): the sequence
in hand takes them. When it plays, the pads and Wren play its key and
scale; when another sequence plays, the pads follow that one's. Recorded
notes and samples never move with a key change. Set it back to the
project's key and scale and it follows the project's again.

![A sequence in a key of its own](../images/screens/seqownkey.png)

The project's own tempo, key and scale are asked when you start a project
(see [The Project page](projects-and-files.md#the-project-page)) and set on
the Tempo page with **SHIFT** + **K1**–**K3**. Every sequence made after
that starts on them.

**Older projects** convert as they open: each sequence takes its own copies
of the patterns it used, written out to the length of its longest, so
nothing you made is lost. The notice says **Converted to sequences**. Before
the first save over it, the file as it was is kept beside it as
"*name* before 0.10".

**Gone in Found OS 0.10**: the Patterns page (**B1** again on Sequences),
the pattern sheet under **SEQ** held, pattern chains, follow actions,
**CAPTURE** (**SHIFT** + **B2** on Sequences), **VARY** and BPM per
pattern. Where you would have launched another pattern on one track, copy
the sequence and edit the copy.

## Hold SEQ

Hold **SEQ** on any page. After a moment the screen shows the Sequences
picture over the page, and the pads are the sequences, as on Sequences:

![SEQ held over Roll: Chorus waits for Verse to end](../images/screens/seqsheet.png)

- Press a pad to pick that sequence. It plays when the one playing ends
  (stopped, at once). A sequence never made is made 4 bars at the
  project's tempo, key and scale.
- **ERASE** + pad clears that sequence (asks first when it holds notes).
- **SHIFT** + **ERASE**, then a pad: copy the sequence in hand there. Let go
  of **SEQ** away from Sequences and the copy is off.
- **−** / **+** pick the sequence before / after the one in hand.
- **K1** (**BARS**) and **K2** (**TEMPO**) set the sequence in hand, as on
  Sequences. **SHIFT** + **K1** (**START**) moves its start, and **SHIFT** +
  **K3** (**SPEED**) sets the selected track's playback speed.
- The encoder sets the tempo. Push it to switch between whole BPM and
  tenths.
- **B1**–**B3** open Sequences, Roll and Motion.
- **PAD BANK** steps the bank A–H (**SHIFT**: back).
- **SAMPLE RECORD** freezes or thaws the selected track, a sequence a pad,
  until you let go of **SEQ**. See
  [Freeze a track](tracks.md#freeze-a-track).

Let go of **SEQ** and the page you were on is back.

## Record

1. Select a track and a sequence.
2. Press **SEQ RECORD**. When stopped, this arms recording.
3. Press **PLAY**. Recording starts. When playing, **SEQ RECORD** records at
   once.
4. Press **SEQ RECORD** again to stop recording. Playback continues.

![Recording armed](../images/screens/recarmed.png)

Recording adds to the notes the track already has in the sequence. Each
take is one undo step. Turn a knob while recording to record it as Motion.
On Chop, the slice pads record too (see
[Recording slices](kits-and-sampling.md#recording-slices)).

- **SHIFT** + **Pad 4**: count-in on or off. A pad hit in the last
  sixteenth of the count-in records at the start of the take, as long as
  you held it.
- **SHIFT** + **TAP TEMPO**: metronome Off, On, or Rec (only while
  recording).
- **SHIFT** + **Pad 10**: **Rec Quantize** on or off, as on the stock MPC.
  Notes land on the track's Q (**SHIFT** + **K2** on Step Edit, **K1** on
  [Time Correct](#time-correct)). A chord from Wren's pads is always
  written where you played it, its first note and its strum, Rec Quantize
  on or off. On Roll, **ERASE** + encoder pulls it to the grid afterward
  (see **Chords** under [Roll](#the-editors)).
- Hold **PLAY** while playing: Fill. Notes with a FILL condition play.
- **ERASE** + **SEQ RECORD** on a kit: erase all notes of the selected pad
  (asks first).

### Free length

A blank sequence is 4 bars. To let the first take set the length instead,
turn **K1** below 1 bar: the card shows **Free**. Free is offered while no
track has notes in the sequence.

1. On the empty sequence, turn **K1** to **Free**.
2. Press **SEQ RECORD** and play. The sequence grows a bar at a time. The
   card shows **FREE** and the bars so far.
3. Press **SEQ RECORD** again, or **STOP**. The take ends at the end of the
   bar that is playing, and every track takes that length.

- Pressed in the first eighth note of a bar, the take ends at the bar line
  just passed. What you played after the line moves to the start.
- Turn **K1** to a number of bars, or use Half or Double Seq, to set the
  length yourself.
- A take with nothing recorded leaves the sequence Free. One undo removes
  the take and makes it Free again.
- A sequence grows to 128 bars at most. While the song plays, takes do not
  grow.

**Recall** (**SHIFT** + **SEQ RECORD**): Found OS always keeps the notes you
play, recording or not. Recall puts the last phrase into the sequence in
hand: on each track that played, added to its notes as if it had been
recorded. Played over more than one pass of the sequence, it keeps only your
newest pass, so the passes never land on top of each other: play until a
take feels right, then press Recall. To make the bar you started on the
first bar, see [Move the start](#move-the-start). This is one undo step. A chip in the header shows the sequence it
went into, with how many tracks when more than one: **SEQ 2**, or **SEQ 2 ·
3 TRACKS**. In
[Settings](settings.md) (**SEQ**), **Capture bars** sets how many bars Recall
takes, never more than the sequence's own, and **Capture quantize** how it
places the notes.

![Recall](../images/screens/captured.png)

## The editors

**B2** (**ROLL**) and **B3** (**MOTION**) open the editors. For **Step
Edit**, hold the encoder for the Menu, press **B3** (**GO**) and press pad 7,
on any page. The panel prints STEP EDIT under **SEQ**, but in Found OS
**SHIFT** + **SEQ** opens the mixer's Overview. They edit the selected
track's notes in the sequence in hand.

The header of Roll, Motion and Step Edit names the sequence they edit
(**SEQ 20**). It is amber while another sequence plays. The length card is
**BARS**, the sequence's, and the grid card is **Q**, the track's.

A MIDI keyboard playing the track writes notes on Roll and Step Edit as the
pads do.

**Roll**

Roll is a piano roll. On a kit, each row is a pad, eight at a time (see
**A kit's rows** below).

![Roll](../images/screens/roll.png)

- Turn the encoder to walk through the notes of a step, low to high, then
  on to the next step. On a melody track a chord is one stop (see
  **Chords** below). **−** / **+** walk the notes in the step (on a melody
  track, the notes of a chord), then move the cursor's pitch a semitone
  (on a kit, a pad). The rows follow the cursor. **−** / **+** never move
  a note (see **The rows** below).
- The note under the cursor is white and named in the header. With
  **Note preview** on, each note the encoder lands on is heard once the
  encoder stops, not while the sequence plays.
- A pad writes a note at the cursor, one step long. **PAD BANK** moves the
  pads up an octave (**SHIFT**: down).
- **K1** length and **K2** velocity of the note under the cursor. **K3** is
  **PITCH** on a melody track (see **Key lock** below) and **CHANCE** on a
  kit. **SHIFT** + **K1**: nudge the note early or late.
- Hold a pad on the note under the cursor and turn **K1**–**K3** to lock
  Motion lanes on it. Hold **ERASE** too and turn a knob to clear that
  knob's lock. The note stays.
- **ERASE** pressed alone deletes the note under the cursor. **ERASE** + pad
  deletes every note of that pad's key (asks first).
- Push the encoder for the note sheet: accent, slide, tie and delete as
  cards. Turn the encoder to pick one and push it. **B1** closes it.
- Press **ROLL** again for the note's **TRIG** cards: **K1** ratchet, **K2**
  ramp, **K3** trig condition, as on Step Edit. On a melody track,
  **SHIFT** + **K3** there is the note's **CHANCE**. Press **ROLL** again to
  go back.
- On a kit with 16 Levels on, Roll shows the 16 Levels pad, a row for each
  pitch. The rows are named from the sample's own note when it has one.

**A kit's rows**: on a kit, Roll shows eight pads at a time, **A01** at
the bottom up to **H16** at the top:

![Roll on a kit](../images/screens/rollkit.png)

- Each row is named by its pad, such as **A01** or **B07**. The cursor's
  pad is named in the track's color, as in the header.
- **−** / **+** move the cursor a pad at a time; hold one to keep going.
  They stop at **A01** and **H16**. The encoder walks the hits.
- The rows follow the cursor, the encoder's and **−** / **+**'s alike,
  keeping it a pad from the top or bottom edge. They stop at **A01** and
  **H16**, with the cursor on the bottom or top row.
- Hits on pads above or below the rows are dots on the top or bottom
  edge. The mark on the right edge shows where the eight pads sit.
- With 16 Levels on, Roll shows the 16 Levels pad in 12 rows, as above.

**Key lock**: on a melody track (a keygroup, plug-in or MIDI track), Roll
follows the key and scale of the sequence it edits (in Chromatic, every
note is in the key, and the rows keep the black keys' shade):

![Key lock on Roll](../images/screens/rollkeylock.png)

- Rows out of the key are shaded darker.
- A note out of the key is hatched, in the opposite color of the track's.
  In focus, its ring is in that color too.
- **K3** (**PITCH**) moves the note under the cursor through the key, up
  to seven steps each way from the pitch it had when the cursor landed on
  it. The middle of the knob's card is that pitch. A note out of the key
  moves to the nearest pitch in the key that way. It stops at the lowest
  and highest notes.
- **SHIFT** + **K3** (**SEMITONE**) moves it by semitones, in the key or
  not, up to 12 each way.
- With **Note preview** on, the note is heard at its new pitch once the
  knob stops. Each turn is one undo.
- A note keeps its pitch when the sequence's key changes, so a note left
  out of the new key shows up hatched.
- On a kit nothing changes: its rows are pads.

![K3 PITCH on Roll](../images/screens/rollpitch.png)

**The rows**: on a melody track, Roll moves its rows to show the notes:

![The rows fitted to a chord on Roll](../images/screens/rollchordfit.png)

- When the encoder or a catch lands on a chord, the rows move so the whole
  chord is on screen, in the middle.
- When the steps in view change (the encoder going on past the edge, or
  **Follow** turning the page), the rows move onto their notes if some of
  them are off the rows and they fit in 12 rows.
- While the sequence plays, the rows move onto each chord as it starts, if
  part of it would be off screen. A chord taller than 12 rows shows the 12
  rows that hold the most of its notes (with **Bass** on, its upper notes;
  the bass is a dot on the edge). While the chords fit, the rows hold
  still.
- Between those, **−** / **+** move the rows with the cursor, a row at a
  time. Hold one to keep going.
- **−** / **+** move the rows, never the notes, with notes marked too.
- The rows are always 12, every semitone. A chord taller than that (a
  Wren chord with its bass an octave down) doesn't fit: the rows show
  the note under the cursor and as much of the rest as fits, and dots on
  the top or bottom edge mark the notes past them. Press **+** or **−** to
  step through its notes, and the rows follow.

**Chords**: on a melody track, a chord is one stop for the encoder and one
thing for the controls:

![A chord on Roll](../images/screens/rollchord.png)

- A chord is the notes of one Wren pad press. Notes from a MIDI keyboard,
  Scaler or two pads that start in the same step of the track's Q are a
  chord too. A kit has no chords.
- The encoder lands on a chord once, on its first note. One outline goes
  round its notes and the header reads **CHORD 4** (how many notes). With
  **Note preview** on, the whole chord is heard once.
- **K1** changes every note's length by the same amount. The card shows the
  first note's length.
- **K2** moves the velocities together. The card shows the lowest and the
  highest (**88-104**). It stops when the highest reaches 127 or the
  lowest 1.
- **K3** (**PITCH**) moves every note through the key, each from its own
  pitch, up to seven steps each way. The card shows the lowest note.
  **SHIFT** + **K3** moves them by semitones. If one would go past the
  lowest or highest note, none move.
- **SHIFT** + **K1** nudges the whole chord.
- **ERASE** deletes the whole chord. **ERASE** + encoder pulls its first
  note toward the grid, a quarter of the way for each click, and moves
  every note by as much, so the strum stays as played.
- The note sheet (push the encoder) sets accent, slide or tie on every
  note, or deletes the chord.
- **SHIFT** + encoder marks a chord's notes together.
- Each change is one undo.

**Inside a chord**: press **−** or **+** to step through its notes, low to
high:

![Inside a chord on Roll](../images/screens/rollchordinside.png)

- **+** starts on the lowest note, **−** on the highest. The header names
  the note and counts it (**4 OF 4**). The chord's outline stays, thinner.
- The controls act on that note alone, as on any note.
- Past the highest or the lowest note, **−** / **+** go on as before.
- Turn the encoder to go on from the chord. Back on it, the encoder lands
  on the whole chord again.

**Strum**: on a chord, press **ROLL** again for Wren's **K2** (**STRUM**)
and **K3** (**DIRECTION**):

![STRUM and DIRECTION on Roll](../images/screens/rollchordstrum.png)

- **STRUM**: Off, Tight, Medium, Wide or Roll. **DIRECTION**: Up, Down,
  Outside-in, Inside-out or Random. The chord is timed as Wren times a
  press, at the sequence's tempo, harder notes strumming shorter.
- Both cards read **As played** when the encoder lands on the chord. Turn
  a card back to **As played** to put the chord back as you played it.
- The chord still starts where it started. Every note keeps its velocity
  and where it ends.
- **STRUM** **Off** puts every note on the first note's tick. Turning only
  **DIRECTION** hands out the timing you played in the new order.
- One setting always gives the same timing: Wide, then Roll, then Wide
  again comes back as it was.
- On a single note, **ROLL** again shows the **TRIG** cards, as before.

**Marked notes**: hold **SHIFT** and turn the encoder to mark notes one by
one. Let go of **SHIFT**, and the controls act on all the marked notes:

![Marked notes on Roll](../images/screens/rollmarks.png)

- The encoder moves them a step. **SHIFT** + encoder moves them a row. On
  a melody track a row is a step in the key, from each note's own pitch.
- **−** / **+** move the cursor's row, not the notes; the notes stay
  marked. To move them an octave, turn **K3** seven steps (on a melody
  track) or **SHIFT** + **K3** 12 semitones.
- **K1** sets their length.
- **K3** on a melody track moves them all by the same number of steps in
  the key, up to seven each way, each from its own pitch; the card shows
  the first marked note. **SHIFT** + **K3** moves them by semitones, up to
  12 each way. If one would go past the lowest or highest note, none move.
  On a kit, **K3** sets their chance.
- **K2** moves their velocities together: 60, 85 and 100 turned up by 10
  become 70, 95 and 110. The card shows the lowest and the highest
  (**60-100**). It stops when the highest reaches 127 or the lowest 1.
- **SHIFT** + **K2** (**VEL RAMP**) ramps their velocity from the first to
  the last. At 0 they all take the first note's velocity, so **K2** then
  sets them all to one value.
- **ERASE** + encoder pulls them towards the grid, a quarter of the way
  for each click.
- **ERASE** deletes them. **MUTE** mutes them (drawn hollow); press it again
  to play them.
- **NOTE REPEAT** steps their ratchet: 2, 3, 4, 6, 8, off.
- **SHIFT** + **ERASE** copies them. Move the cursor and push the encoder
  to paste them there.
- Tap **SHIFT** to clear the marks.

The printed buttons act on the marked notes, or else on the note under the
cursor. They work on Step Edit too:

- **CHOP** splits each note in two.
- **SHIFT** + **CHOP** makes the notes legato: each one lasts until the
  next.
- **SHIFT** + **LOOP** reverses them (with none marked, the notes in view).
- **SHIFT** + **NOTE REPEAT** writes the track's arp over each chord as
  notes. Not on kit pads.
- **LOOP** plays only the bars in view over and over (on Roll with notes
  marked, their bars), also on a track at another speed. It stops when you
  press **LOOP** again, leave the editor, or select another track or
  sequence.

**Follow**: with **Follow** set in [Settings](settings.md) (**SEQ**),
Step Edit and Roll move with the playhead while the sequence plays:

- **Off**: the view stays where you left it.
- **Page** (at first): when the playhead leaves the bar in view, the next bar
  comes into view. The caret keeps its place in the bar.
- **Step**: the caret goes to each step as it plays.

While it follows, the encoder does not move the caret. Stop to move it. While
you hold a step or a note, or a sheet is open, the view stays still.

**Catch**: while the sequence plays on Roll, push the encoder to stop on a
note you just heard:

![A note caught on Roll](../images/screens/rollcaught.png)

- It stops, and the cursor goes to the last note the track started before
  the push. The header names it: **CAUGHT B3 AT 2.3.1**. A note of a chord
  brings the whole chord: **CAUGHT CHORD AT 1.1.1**.
- Before the first note of a pass, that is the last note of the pass
  before. On a kit, it is the last hit of any pad.
- With no notes, the header says **NO NOTES TO CATCH**.
- Held, the encoder opens the MENU and the sequence plays on. Stopped, a
  push opens the note sheet as before.

**Note preview**: with **Note preview** on in [Settings](settings.md)
(**SEQ**, on at first), a note you write or move without playing it is heard
once:

- Step Edit in STEPS mode: a step you set with a pad, and a held step after
  you turn the encoder (its new pitch, or on a kit the pad it moved to).
- Roll: each note or chord the encoder lands on (a chord all at once, not
  while the sequence plays), a note or chord moved with **K3** or
  **SHIFT** + **K3**, and the marked notes after you move them up or down
  (**SHIFT** + encoder, **K3** or **SHIFT** + **K3**) or paste them (push
  the encoder).

A move with the encoder is heard when the encoder stops. Pads and MIDI keys
are heard as you play them, with the setting on or off.

**TAKE**: hold **SHIFT** on Roll and the keys read **TAKE**, nothing, **REDO
BAR**. Press **B1** (**TAKE**) to tighten a part you played by hand:

![TAKE on Roll](../images/screens/rolltake.png)

- TAKE shows the selected track's whole sequence. With notes marked, it
  works on the marked notes alone, and they stay marked.
- **K1** (**TIGHTEN**) moves each note part of the way to the nearest step
  of the track's **Q**. **K2** (**EVEN**) moves each velocity part of the
  way to the notes' average. **K3** (**LENGTH**) makes every note longer or
  shorter: 100 % is as played.
- While the sequence plays, you hear the notes where TAKE puts them as you
  turn. The outlines are the notes as you played them.
- The header says **NOT KEPT YET**. Press **TAKE** again (**B1**, with or
  without **SHIFT**) to keep it, as one undo.
- Leave TAKE any other way (another page, track or sequence, or **REDO
  BAR**) and the notes go back as you played them: the header says **TAKE
  NOT KEPT**.
- A chord moves by its first note, so its strum stays as played. On a kit,
  a pad looping on a lane of its own keeps its notes inside the lane.
- TAKE moves the notes themselves, so a later nudge starts from where they
  are. Time Correct stays as it is.

![TAKE on a kit](../images/screens/rolltakekit.png)

**REDO BAR**: hold **SHIFT** on Roll and press **B3** (**REDO BAR**) to play
a bar again:

![REDO BAR armed](../images/screens/rollredoarmed.png)

- It arms on the cursor's bar. **K1** (**BARS**) sets 1, 2 or 4 bars, as many
  as fit before the sequence's end. **BARS** is set while it is armed.
- Press **PLAY**. The bar before plays first, as a count-in (for bar 1, the
  sequence's last bar), then the bars play over and over. Every track of the
  sequence loops with them.
- It records as **SEQ RECORD** does: Rec Quantize puts the notes on the
  grid, and a Wren chord goes in as played.
- A pass replaces the bars only once you play a note in it, so a pass you
  sit out erases nothing. On a melody track the first note of a pass
  replaces every note in the bars. On a kit, only the pads you play in that
  pass are replaced: play the snare again and the kick stays.
- The newest pass with notes is kept. The header counts them (**PASS 2**),
  and what was there before shows hollow.
- **STOP** keeps it. The whole redo is one undo, and REDO BAR stays armed
  for another go.
- Press **REDO BAR** again, or leave Roll, to end it. What you played is
  kept and the sequence plays on.

![A pass on REDO BAR](../images/screens/rollredopass.png)

![REDO BAR on a kit](../images/screens/rollredokit.png)

On TAKE and REDO BAR the encoder, **−** / **+** and the note sheet do
nothing, and the pads only play. **B2** has no job.

**Step Edit**

Open **Step Edit**, the step editor, from the Menu: hold the encoder, press
**B3** (**GO**), then pad 7. (**SHIFT** + **SEQ**, printed STEP EDIT on the
panel, opens the mixer's Overview in Found OS.) It shows the
caret's bar: each step's notes stack by pitch and grow taller with velocity.
Ratchet hits sit side by side. A step can show an accent dot, a tie arc, a
slide sign, a lock square, a condition ring and the playhead tick. The caret's
step is amber. The sequence's bars are blocks at the foot. The panel below
shows the pads held, or the step's notes and the next step. The header shows
**STEP** and **BAR**.

![Step Edit](../images/screens/stepedit.png)

The pads have two modes. **SHIFT** + **B1** (**PADS**) switches between them.
The LED on **PADS** is lit in **STEPS** mode.

PLAY mode (step entry):

- Play a pad or a chord. It is written at the caret. The caret moves on when
  you release the pads.
- **B2** (**REST**) moves on without writing. **B3** (**BACKSPACE**) goes back
  and removes that step.
- The encoder moves the caret through every bar.
- **K1** length, **K2** velocity (Played uses your velocity), **K3** chance
  of what a pad writes.
- **ERASE** + pad erases all of that pad's events (asks first). **ERASE**
  pressed alone deletes the note at the caret.

STEPS mode:

![STEPS mode](../images/screens/stepeditsteps.png)

- The pads are the 16 steps of the caret's bar for one sound. On a kit or
  Drums track this is the last pad you hit; hold **SAMPLE** and press a pad
  to pick another. On a synth it is the last note.
- Press a pad to set or clear a step. The pads light the bar's steps.
- **Hold a step** and turn **K1**–**K3** to lock Motion lanes on it (a
  parameter lock). Turn the encoder to change its pitch; on a kit this moves
  the note to the next pad.
- **Clear a lock**: hold the step, then hold **ERASE** and turn the knob of
  the lock. The step's notes and its other locks stay. **SHIFT** + **−**
  brings the lock back.
- **K1** length, **K2** velocity, **K3** chance of the step. On a kit,
  **SHIFT** + **K1** (**LANE**) sets the pad's lane length. See
  [Lanes of their own length](#lanes-of-their-own-length).
- **ERASE** + pad clears the step. **ERASE** pressed alone clears the
  caret's step.

![A step lock](../images/screens/stepslock.png)

In both modes:

- **B1** steps through the card sets: **NOTE**, **LOCK** (the Motion lanes
  locked on the caret's step; **ERASE** + knob clears one), **TRIG** and, on
  a kit or Drums lane, **EUCLID**.
- **TRIG**: **K1** ratchet (1–8 hits), **K2** ramp, **K3** trig condition
  (Always, n:m, Fill, First, Pre, Nei and their opposites). On a kit,
  **SHIFT** + **K2** sets a pad's pitch ramp.
- **EUCLID**: **K1** hits, **K2** steps, **K3** rotation (**ROTATE**: 0 to
  one less than the steps). **SHIFT** + **K1**
  sets the lane length.
- **SHIFT** + **B2** (**TIE**) ties the caret's notes into the next step.
  Press it again to untie.
- **SHIFT** + **B3** (**INSERT**) puts an empty step at the caret and moves
  the rest later. The last step's notes fall off the end.
- Otherwise **SHIFT** + **K1**–**K3** set the sequence's length (on every
  track), the track's Q and the time signature (**TIME SIG**: 1/4 to 9/4;
  3/8, 5/8, 6/8, 7/8, 9/8, 11/8, 12/8, 13/8 and 15/8; 5/16, 7/16, 9/16,
  11/16, 13/16 and 15/16).
- **−** / **+** change the octave (on a kit, the bank; on a keygroup or
  plug-in track, nothing: **PAD BANK** changes the octave).
- Encoder push or **SEQ** go back to Sequences, Roll or Motion, whichever
  was open last on the track.

![SHIFT held on Step Edit](../images/screens/stepeditshift.png)

**Make the sequence longer**: when the caret is on the last bar, a **+** and
an arrow show at the right edge. The sequence can grow.

1. Turn the encoder past the last step, or press **REST**, or keep writing.
   The caret goes on into a new bar. Its steps are outlines and the header
   shows **NEW BAR**.
2. Write a step there: a pad in PLAY mode, a pad in STEPS mode, or a key
   on a MIDI keyboard. The sequence grows to the end of that bar, on every
   track. The step and the new length are one undo.

- Leave the new bar empty and the sequence stays as it was. Turn on past it
  and the caret goes back to step 1.
- In STEPS mode, the pads past the sequence's end light faint, as empty
  steps do. Press one to grow the sequence.
- A sequence grows to 128 bars at most.

![A new bar on Step Edit](../images/screens/stepeditspare.png)

![The TRIG cards](../images/screens/stepsratchet.png)

![The EUCLID cards](../images/screens/stepseuclid.png)

**Motion**

Motion shows the track's recorded knob movements in the sequence as lanes. To record
Motion, turn a knob while **SEQ RECORD** is on. To clear a lane, hold
**ERASE** and turn its knob (asks first).

On a kit, pad mutes are recorded too. With **SEQ RECORD** on, hold **MUTE**
and press a pad: the mute goes into the sequence on the pad's **MUTE** lane,
on or off, with no steps between. Each pass of the sequence starts with the
mutes as you set them, and **STOP** puts them back. The lane shows on
Motion when its pad was hit last (**A05 MUTE**); turn its knob to mute or
unmute the pad there.

![Motion](../images/screens/motion.png)

**B3** has three pages: **MOTION**, **MOD** and **MACRO**. Press **B3** again
to step through them. The dots under the key show which one is open. **B1**
and **B2** stay **SEQUENCES** and **ROLL** on all three.

- **MOD**: eight modulators. Each is an LFO (synced or free) or an
  envelope follower of a track or bus. It moves up to four parameters
  anywhere in the project.
- **MACRO**: eight macros. Each turns up to eight parameters at
  once, each between its own low and high value.
- **SHIFT** + **B3** (**ADD**) assigns the last knob you turned to the
  modulator or macro in view.
- **−** / **+** select the modulator or macro. Turn the encoder to pick a
  target. Push the encoder or press **ERASE** to remove it.

| Page | **K1** | **K2** | **K3** |
| --- | --- | --- | --- |
| **MOD** | Modulator 1–8 | Rate (a follower: rise) | The target's depth |
| **MOD**, **SHIFT** | Off, LFO or Follow | LFO shape, or the follower's source | Free or Sync (a follower: fall) |
| **MACRO** | Macro 1–8 | Its value | The target's high end |
| **MACRO**, **SHIFT** | | | The target's low end |

![An LFO modulator](../images/screens/modlfo.png)

## Lanes of their own length

On a kit, each pad's lane can loop at a length of its own, shorter than the
sequence. A hi-hat lane of 6 steps in a 16-step sequence goes round on its
own against the other pads.

![A lane of 6 steps](../images/screens/stepslane.png)

1. Open Step Edit: hold the encoder, press **B3** (**GO**), then pad 7.
2. Press **SHIFT** + **B1** (**PADS**) for STEPS mode.
3. Hold **SAMPLE** and press the pad whose lane you want to set.
4. Hold **SHIFT** and turn **K1** (**LANE**) to set the lane's length in
   steps. **All** is the sequence's length.

The steps past the lane's end are dark, and the playhead goes round with the
lane.

| Control | Action |
| --- | --- |
| **SHIFT** + **K1** in STEPS mode | Set the lane's length: 1 step to **All**. |
| **SHIFT** + **K1** on the **EUCLID** cards | The same. |

- The lane starts with the sequence, then loops on its own. Trig conditions
  count the lane's own passes.
- **SEQ RECORD** and Note Repeat write the lane's notes where the lane plays
  them.
- Time Correct and the track's feel keep the lane's notes inside the
  lane.
- Notes past the lane's end are kept but not played.

## Time Correct

Press **SHIFT** + **Pad 14**. Time Correct changes how the selected track's
notes in the sequence play, without moving them.

![Time Correct](../images/screens/timecorrect.png)

- **K1** grid, **K2** strength, **K3** swing.
- **SHIFT** + **K1** humanize, **SHIFT** + **K2** velocity humanize,
  **SHIFT** + **K3** groove amount.
- Press a pad to take the groove from the track's notes in another sequence
  (the pads are the sequences of the bank in view). Press it again to take
  the groove off.
- **B3** (**QUANTIZE**) turns it off and on, to compare.
- **B2** (**ALL**) applies the same settings to the track in its other
  sequences.
- Press **SHIFT** + **Pad 14** again to close it.

## Half and double

| Control | Action |
| --- | --- |
| **SHIFT** + **Pad 2** (Half Seq) | Halve the sequence's length, on every track. What lies in the second half is removed. |
| **SHIFT** + **Pad 3** (Double Seq) | Double the sequence's length, on every track. The new half is a copy of the first, or empty: **Double Seq** in [Settings](settings.md) (**SEQ**). |
| **SHIFT** + **Pad 6** (Half Speed) | The selected track only: each note twice as far from the start and twice as long. The length stays: notes moved past the end are removed. |
| **SHIFT** + **Pad 7** (Double Speed) | The selected track only: each note half as far from the start and half as long. The length stays. |

Motion and kept Pad FX punches go with the notes. Each is one undo step,
Half and Double Seq too, though they change every track.

## Tempo

Tap **TAP TEMPO** to set the tempo of the sequence in hand by tapping. Hold
**TAP TEMPO** and turn the encoder to set it by a whole BPM, as on the stock
app: the **Tempo** page shows while you hold, and goes back when you let go.

Hold **TAP TEMPO** for half a second without turning to open the Tempo page
and keep it open. Hold **TAP TEMPO** again there to close it.

![Tempo](../images/screens/tempo.png)

- The header names the sequence whose tempo the page sets (**SEQ 1**): the
  sequence in hand.
- **K1** its tempo, **K2** swing (the project's), **K3** click level.
- **SHIFT** + **K1** (**PROJ KEY**), **SHIFT** + **K2** (**PROJ SCALE**) and
  **SHIFT** + **K3** (**PROJ TEMPO**) set the project's own key, scale and
  tempo: every sequence made after that starts on them, and a sequence on
  the project's key follows a change of it.
- **B1** halves, **B3** doubles the tempo. **B2** (**CLICK**) sets the
  metronome Off, On or Rec.
- The encoder changes the tempo by 0.1 BPM, **−** / **+** by 1 BPM.
- Push does nothing here: BPM per pattern is gone, as every sequence has a
  tempo of its own.

Each tempo change is one undo step: a turn of **K1** or the encoder, or a
press of **B1**, **B3**, **−** / **+** or **TAP TEMPO**.

---

Previous: [Audio tracks](audio-tracks.md) · [Contents](../GUIDE.md) · Next: [Song](song.md)
