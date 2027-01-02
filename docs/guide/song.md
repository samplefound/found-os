# Song

Previous: [Sequencing](sequencing.md) · [Contents](../GUIDE.md) · Next: [Looper](looper.md)

Press **SHIFT** + **Pad 12** to open **Song**. Press it again on Song to close
it. A song is a list of blocks, as in Song mode on the old MPCs. Each block
is a sequence and how many times it plays: a 4-bar sequence played 4 times
is one 16-bar block. The blocks play end to end from bar 1, each at its
sequence's tempo. A sequence's notes are its own, so a change to the
sequence plays in every block of it.

![Song](../images/screens/song.png)

Four blocks are in view. Each shows its sequence's name, **SEQ** and its
number, and its repeats (**×2**). The picked block is filled. Under the
blocks, each track the song uses has a lane: solid where the track plays in
that block, an outline where it is muted there, a line where it has
nothing, and a notch at each repeat. The foot shows the song's bars and
time, and the whole song as a strip, a segment for each block. The header
shows the picked block's bars (**BARS 5-20**), or the loop's.

| Control | Action |
| --- | --- |
| Encoder, **−** / **+** | Pick a block. |
| Pads | Put that pad's sequence on the picked block. On an empty song: the first block. **PAD BANK** for sequences 17 to 128. |
| **K1** (**SEQUENCE**) | The picked block's sequence. |
| **K2** (**REPEATS**) | How many times it plays, **×1** to **×10**. |
| **B1** (**INSERT**) | Add a block after the picked one, of the same sequence, played once. On an empty song: the sequence in hand. |
| **B2** (**MOVE**) | Pick up the block. Turn the encoder to move it, then press **B2** again or push the encoder to put it down. |
| **B3** (**COPY**), **SHIFT** + **ERASE** | Copy the picked block's sequence into the first empty sequence, with its notes, name, tempo, key, color and mutes, and put a block of the copy after it with the same repeats and punch-in FX. The copy's notes are its own. |
| **ERASE** | Take the picked block out. |
| **LOOP** | Loop the picked block. Press it again to turn the loop off. |
| **LOOP** held + encoder | Stretch the loop over more blocks (see [Loop](#loop)). |
| **MUTE** held + pad | Mute or unmute that track in the picked block's sequence (see [Mute in the song](#mute-in-the-song)). |
| **SHIFT** + **B1** (**EXPORT**) | Export the song (see [Export](#export)). |
| **PLAY** | Play the song from the picked block. |
| **SHIFT** + **PLAY** | After the song stopped: carry on from the bar where it stopped. |

Each edit is one undo step; a move is one step from when you pick the block
up to when you put it down. A song holds up to 128 blocks and 999 bars. A
block saved with more than **×10** keeps its repeats until you turn **K2**.

While the song plays, each block plays its sequence's mutes, and the
mixer's own mutes stand aside until you press **STOP**. Picking a sequence
says **Not while the song plays**.

## Loop

Press **LOOP** to loop the picked block. To loop more than one block, hold
**LOOP** and turn the encoder: right takes in the next blocks, left the ones
before. Let go of **LOOP** and the loop stays. The header shows **LOOP** and
the loop's bars in blue, and a thick blue bar runs under the looped blocks.

![A loop over two blocks](../images/screens/songloop.png)

- Pick a block outside the loop and the loop moves to take it in, keeping
  its number of blocks.
- A block you insert inside the loop joins it. A block you erase leaves it.
- Press **LOOP** to turn the loop off.

## Mute in the song

Hold **MUTE** (or tap it to latch it, as on every page): the pads are the 16
tracks. A pad mutes or unmutes that track in the picked block's sequence.
The header says which sequence (**MUTE: TRACKS IN SEQ 4**), and a muted
track's pad is red. **SHIFT** + pad solos the track, as on the mixer.

Mutes belong to the sequence, as on the old MPCs: every block of that
sequence plays the track muted, and the message says so
(**SEQ 4: T3 muted everywhere**). The mixer's
[overview](mixer-and-effects.md#overview) shows a muted track as a ring with
a red slash in that sequence's column. To mute a track in one block only,
copy the block with **B3** (**COPY**) and mute the track in the copy. Each
pad is one undo step.

## Record into the song

With **SEQ RECORD** on while the song plays, the Pad FX punch-ins you play
belong to the block you play them in. Each is timed from the start of its
block, on any of the block's repeats.

![A block with punch-in FX](../images/screens/songfx.png)

- A block with punch-in FX has an amber **FX** tag and an amber outline.
- The FX move with their block: insert, move or erase blocks before it, or
  change an earlier block's repeats or a sequence's length, and they still
  play over the same part of the block.
- **ERASE** takes a block's FX with it. **COPY** copies them onto the new
  block.
- A punch-in you hold past the end of its block plays on until you let go,
  and stays with the block it started in.
- With fewer repeats, FX past the block's end are kept but do not play
  until the block is long enough again.
- The take is one undo step. A song holds up to 128 punch-ins.

For FX that play wherever a sequence plays, record them into the sequence
with Pad FX's **KEEP** (see [Pad FX](mixer-and-effects.md#pad-fx)).

A project saved before Found OS 0.10.21 kept the song's punch-ins at their
bars. When it opens, each goes to the block it falls in. One past the end
of the song is dropped and the message says how many
(**Song: 1 FX dropped, no block**); the file as it was is kept beside it,
as *<name> before 0.10.21*, until its first save.

## Export

Press **SHIFT** + **B1** (**EXPORT**):

- **B2** exports. Turn the encoder first to choose what: **STEMS** (the
  first choice, one 24-bit WAV per track for Logic, see below), a
  **MIXDOWN** (24-bit or 16-bit WAV) or an **MPC 3** project. The key shows
  the choice. Then name the export (see
  [Naming](projects-and-files.md#naming)). An **MPC 3** project also works
  with an empty song: it takes the sequences.
- **B3** (**SEQUENCE**) writes the song into the first empty sequence, end
  to end, up to 128 bars.
- **B1** (**CANCEL**) goes back to the song.

![Export](../images/screens/songexport.png)

Exports go to `FoundOS/Stems/`, `FoundOS/Mixdowns` and `FoundOS/MPC 3` on
the card. A `.mid` file in the browser loads its notes onto the selected
track's part of the sequence in hand.

### Stems for Logic

**STEMS** plays the song once and writes a folder named after the export and
the song's tempo, `FoundOS/Stems/<name>-<tempo>bpm/`, such as
`Paper Boat-90bpm`. The tempo is the first block's.

- One WAV per track that has a sound, named by its number and name:
  `01 Acoustic Drums.wav`, `10 Bass.wav`. In a project made from the track
  template (see [Make a new track](tracks.md#make-a-new-track)) the numbers
  and names are the Logic template's, so the files list in its order. An
  empty track has no WAV, so the numbers skip it.
- A WAV for each send bus the song feeds (**Bus A** and on), from a track, a
  kit's pad or a submix, so a reverb or delay comes as its own stem, and
  `Mix.wav`, the song as it plays.
- A loop playing in the Looper is only in `Mix.wav`. Stop it before you
  export, or put it on a pad first.
- 24-bit, 44.1 kHz, every file from bar 1 to the end of the song's tails,
  all the same length.
- A stem has no headroom past full scale. If one goes past it, the message
  says how many did (*2 stems clipped: turn down*): lower those tracks'
  levels and export again.
- In Logic, drag each WAV onto its track, one at a time. Logic's **Use
  existing tracks**, for several files at once, fills the tracks in order
  from the one you drop on and doesn't read the numbers, so a song that skips
  a track puts its stems on the wrong tracks.

### MPC 3 project

**MPC 3** writes `FoundOS/MPC 3/<name>.xpj` and its `<name>_[ProjectData]`
folder with the samples. MPC One, Live, Key, X and the MPC 3 software open it.

- Each kit track becomes a drum track. Its pads keep their samples, layers,
  trim, loop, tune, level, pan, mute group, envelope, filter and warp.
- A pad playing an instrument (SFZ, MPC keygroup program, EXS, DecentSampler),
  and a sample pad its sequences play at other pitches, becomes a keygroup
  track of its own. Its notes go with it.
- A keygroup track becomes an MPC keygroup track.
- An audio track becomes an MPC audio track. Its take in each sequence
  becomes an audio region in that sequence.
- A plug-in track becomes an audio track of its prints. The export prints
  its part of each sequence with notes first, skipping prints that are up to
  date. The project needs a file for its prints: save it first.
- Each sequence becomes an MPC 3 sequence of the same number. The song
  becomes one sequence, **Song**, in the first free number, and MPC 3 opens
  on it.
- A MIDI track becomes an MPC MIDI track on its channel, with its bank and
  program. Pick its output port on the MPC.
- A track sent to a submix plays into the same submix in MPC 3. Each
  submix a track plays into keeps its level, pan, mute and solo.
- Effects, sends, the mixer's strips (trim, EQ, compressor, width), a
  submix's name, muted buses, the song's tempo changes and samples that are
  not WAV files are left out. The message after the export says what was
  (*mixer settings left out* for the mixer).
