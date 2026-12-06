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

- **B2** exports. Turn the encoder first to choose what: a **MIXDOWN**
  (32-bit float, 24-bit or 16-bit WAV), **STEMS** (one WAV per track and
  bus, one per submix the tracks play into, each kit pad the song plays, and
  the mix), a **MIDI FILE**, an **MPC 3** project or an Ableton
  **LIVE SET**. The key shows the choice. Then name the export (see
  [Naming](projects-and-files.md#naming)). A **MIDI FILE**, an **MPC 3**
  project and a **LIVE SET** also work with an empty song: they take the
  sequences.
- **B3** (**SEQUENCE**) writes the song into the first empty sequence, end
  to end, up to 128 bars.
- **B1** (**CANCEL**) goes back to the song.

![Export](../images/screens/songexport.png)

Exports go to `FoundOS/Mixdowns`, `FoundOS/Stems/<name>/` and
`FoundOS/MIDI` on the card. A `.mid` file in the browser loads its notes
onto the selected track's part of the sequence in hand.

### Stems of kit pads

**STEMS** also writes each kit pad the song plays as a WAV of its own, in a
folder for each kit beside the kit's own WAV: `03 Drums pads/A01 Kick.wav`
is pad A01 of track 3, named after its sample.

- A pad's WAV is the pad after its own effects, volume and pan, at the kit
  track's level, pan and mute, as its pad sends are taken. The kit track's
  effects, filter and mixer strip are not on it: with none on the kit, its
  pads add up to the kit's WAV.
- The kit's own WAV holds all its pads, as before. Use one or the other, not
  both.
- A pad that stays silent in the song gets no WAV. A frozen kit's pads are
  not split.
- When there are more stems than one play of the song can write to the card,
  **STEMS** plays the song again for the rest of the pads. The message says
  which pass runs (*Stems: pass 2 of 3*). Each play has the same hits.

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

### Ableton Live Set

**LIVE SET** writes `FoundOS/Ableton/<name> Project/` with `<name>.als` in
it and a copy of every sample in `Samples/Imported/`. Copy the whole folder
to a computer and open the `.als` in Ableton Live 12.1 or later.

- Each track's part of a sequence becomes a clip in Session View, in the
  scene of the sequence's number: A1 is the first scene, B1 the seventeenth.
  Scenes keep the sequences' names and tempos.
- The song is laid out in Arrangement View. Each block's first bar becomes
  a locator named for its sequence, its loop becomes Live's loop and its
  blocks' tempos become tempo automation.
- Notes play as they do in Found OS: swing, ratchets, the track's speed and
  each lane's own length are written out.
- Each kit track becomes a Drum Rack with a Simpler on each pad. Pads keep
  their sample, trim, level, pan, tune, envelope, one shot or gate, loop,
  reverse, warp and velocity layers. A mute group becomes a choke group.
- A pad its sequences play at other pitches becomes a track of its own with
  a Simpler. A keygroup track becomes a Simpler, or a Sampler for an
  instrument with several zones (Sampler needs Live Standard or Suite).
- A plug-in track becomes a MIDI track of its notes with no instrument,
  plus an audio track of its prints beside it. The export prints its part
  of each sequence with notes first, as for MPC 3: save the project first.
- A MIDI track becomes a MIDI track. Each clip sends its program.
- An audio track's takes become audio clips.
- Each track keeps its level, pan, mute, solo and sends. Buses that tracks
  send to become return tracks.
- Effects, Motion, pad filters, pad sends, the mixer's strips, the
  submixes and muted buses are left out: a track sent to a submix plays to
  the master. The message after the export says *mixer settings left out*
  when the mixer had any of them.

---

Previous: [Sequencing](sequencing.md) · [Contents](../GUIDE.md) · Next: [Looper](looper.md)
