# Tracks

Previous: [Basics](basics.md) · [Contents](../GUIDE.md) · Next: [Kits and sampling](kits-and-sampling.md)

## Select a track

Hold **PAD BANK** and press a pad. This works on any page. Pad 1 is track 1.
To see the tracks side by side, open the [mixer](mixer-and-effects.md#the-mixer):
its pads select tracks too.

While **PAD BANK** is held the pads are the tracks, and the screen stays on
the page you are on. Only the keys change: **TRACKS**, **MOVE** and
**COPY**. Holding **PAD BANK** never changes the bank; only a tap does.
**K1**–**K3** set the selected track's level, pan and send to bus A while
it is held, on any page.

- Press **B1** (**TRACKS**) to open the mixer on the tracks.
- Press **B2** (**MOVE**), then a track, then a pad to move the track there.
  A track already there swaps places with it. The track takes its sound, its
  part of every sequence and its mixer strip, and everything that refers to
  it: the Song's punch-in FX on it, Looper sources, Knob FX tracks, sidechain
  keys, the Pad FX punches kept in any sequence, and **MOD** and **MACRO**
  lanes.
- Press **B3** (**COPY**) or **SHIFT** + **ERASE**, then a track, then a pad
  to copy the track there.
- During a move or copy the screen shows the tracks. **B1** (**BACK**) steps
  back.
- Press **ERASE** + pad to clear that track (asks first).
- Turn the encoder or press **−** / **+** to change the kit's bank.

![Moving a track](../images/screens/movetrack.png)

## Track speed

A track can play its notes slower or faster: ×½, ×¾, ×1, ×1½ or ×2. Set it
on Sequences, or with **SEQ** held, with **SHIFT** + **K3** (**SPEED**).

## Make a new track

A new project opens on the mixer's
[overview](mixer-and-effects.md#overview) with the track template: tracks 1
to 14 are named for what they hold, in this order, and each is empty until
you give it a type. Tracks 15 and 16 say **Empty**. Press a track's pad
there for its track types.

| Track | Name | Its types open on |
| --- | --- | --- |
| 1 | Acoustic Drums | **Drum** |
| 2 | Drum Machine | **Drum** |
| 3 | Accent Percussion | **Drum** |
| 4 | Sample Chops | **Sample** |
| 5 | Piano | **Keygroup** |
| 6 | Elec Piano | **Keygroup** |
| 7 | Synth Keys | **Keygroup** |
| 8 | Synth Pad | **Keygroup** |
| 9 | Synth Arp | **Keygroup** |
| 10 | Bass | **Keygroup** |
| 11 | Synth Bass | **Keygroup** |
| 12 | Guitar | **Keygroup** |
| 13 | Strings | **Keygroup** |
| 14 | Vox | **Sample** |

![A new project's tracks on the overview](../images/screens/overviewnew.png)

- An empty template track shows its name, dim, on the overview and on the
  header's tag.
- Any type can go on any track: turn the encoder to another card before you
  push it. The track keeps its name whatever loads on it. Once it has a
  type, **SHIFT** + push the encoder on it renames it, as on the mixer.
- Each track has its color, the same on the screen and the pads. Tracks 1 and
  2 share the same red.
- The names and numbers are the ones a song's stems carry (see
  [Stems for Logic](song.md#stems-for-logic)).
- To stop using a track, clear it (**PAD BANK** + **ERASE** + its pad). Its
  notes and sound go and it is empty and named again. No other track moves.
- A project made before Found OS 0.10.32 opens as it was, with no template.

Select an empty track with **PAD BANK** + pad, or press **SAMPLE** on an
empty track. Stage shows the track types as on the MPC: **Drum**,
**Sample**, **Keygroup**, **Plugin** and **Audio**. Turn the encoder to move along the
cards and push it to pick the card in the middle. Making a track is one undo
step.

![An empty track](../images/screens/stageemptytypes.png)

| Type | Push |
| --- | --- |
| **Drum** | Opens the Drum sources (below). |
| **Sample** | Makes a Sample track, a kit named SAMPLE for building banks of samples, such as one sample chopped across the pads. The Samples browser opens, with no kits in it; once the sample is on pad A01, Chop opens on it, on the Manual type. **B1** (**CANCEL**) at the top of Samples leaves the track empty. |
| **Keygroup** | Makes a [keygroup track](instrument-and-midi-tracks.md#keygroup-tracks): one instrument or sample played across the keys. The Samples browser opens for it. **B1** (**CANCEL**) at the top of Samples leaves the track empty. |
| **Plugin** | Makes a plug-in track. The plug-in picker opens. The track stays empty until you pick a plug-in. |
| **Audio** | Makes an [audio track](audio-tracks.md), which records the input, a take in each sequence. Stage opens on its **INPUT**. |

To swap a plug-in track and a keygroup track, see
[Swap a plug-in and a keygroup](instrument-and-midi-tracks.md#swap-a-plug-in-and-a-keygroup).

Drum shows its sources next. Push makes the card in the middle.
**B1** (**BACK**) goes back to the types.

![Drum sources](../images/screens/stageemptykit.png)

| Source | Makes |
| --- | --- |
| **DRUM** Card **KITS** | A Drum track. The browser opens with the card's MPC kits; push on one to load it whole. **B1** (**CANCEL**) at the top of the browser leaves the track empty. |
| **DRUM** Empty | A Drum track with no samples. |
| **DRUM** Input | A Drum track. Sample Record opens to record its first sample. |

A Drum track and a Sample track are both kits; the project keeps which one
a track is (see [Drum and Sample tracks](kits-and-sampling.md#drum-and-sample-tracks)).

Until the track is made, the other buttons wait. **PLAY**, **STOP** and
**TAP TEMPO** still work, and **PAD BANK** + pad selects another track.
To reach Project or Settings, hold the encoder for the
[Menu](basics.md#the-menu), press **B3** (**GO**), then pad 14 (Project)
or pad 15 (Settings).

On the types, **B1** (**CANCEL**) selects the nearest track that is not
empty. When every track is empty, **B1** has no job.

When you pick an empty track with a pad (on the mixer, or with **PAD BANK**
held), Stage opens and, once the track is made, you go back to the page you
picked it on.

## Freeze a track

Freezing renders a track's part of each sequence to audio files (prints) on
the card.
The frozen track plays the prints instead of its sound and its effect
chain. This saves CPU. The pads still play the sound live.

1. Select the track.
2. Press **SAMPLE RECORD** to open the **FREEZE** sheet. On a kit, press
   **SAMPLE RECORD** for Record, then **B3** (**FREEZE**).
3. The pads are the sequences. Lit pads are printed. Tap a pad to leave that
   sequence out or take it back. **B2** (**ALL**) lights every sequence the
   track has notes in. **−** / **+** change the bank of sequences.
4. **K1** (**TAP**): **Post FX** prints the sound with its effect chain;
   **Pre FX** prints the sound alone, and the chain runs live.
5. **K2** (**TAIL**): **Loop** (the end wraps into the start), **Ring** (one
   pass and its tail) or **Cut** (one pass).
6. Press **B3** (**FREEZE**).

![The FREEZE sheet](../images/screens/print.png)

Beside the pads the sheet shows how many sequences are lit, the space the
prints take on the card, and the CPU the freeze saves. While the prints
are made, **B1** (**CANCEL**) calls them off. The track plays live until the
prints are ready, then switches on a bar line.

To freeze the track in single sequences, hold **SEQ** and press **SAMPLE
RECORD**: the header says **FREEZE**, and each sequence's pad freezes or thaws
the track there. The prints are made when you let go of **SEQ**. The track
plays live in the other sequences.

**SHIFT** + **B3** (**DEEP FREEZE**) freezes every sequence the track has
notes in and
also unloads the track's plug-ins to save memory; its pads then play
nothing. It works on the FREEZE sheet and on a frozen track's Stage.

MIDI tracks cannot be frozen yet: their sheet says **MIDI TRACKS** Later.

Level, pan, sends, mute and solo stay live on a frozen track. A kit's pad
sends are printed with it and still reach the buses. Stage and the Menu's
header show a snowflake on a frozen track; Stage shows the print of the
sequence playing. Cards whose values the print holds are dim with a snowflake.

Changing anything a print is made of (the sound, a pad, the chain, the track's
notes in a frozen sequence) asks **Unfreeze track N?** first: **B3**
(**UNFREEZE**) or **B1** (**CANCEL**).

To unfreeze, open the **FREEZE** sheet and press **SHIFT** + **B1**
(**UNFREEZE**), or press **B3** (**UNFREEZE**) with no sequence lit. A
deep-frozen track shows **THAWING** while its plug-ins load again; the
prints play meanwhile. The prints stay on the card. At the next freeze,
only sequences you changed are printed again.

---

Previous: [Basics](basics.md) · [Contents](../GUIDE.md) · Next: [Kits and sampling](kits-and-sampling.md)
