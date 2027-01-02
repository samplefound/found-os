# Mixer and effects

Previous: [Looper](looper.md) · [Contents](../GUIDE.md) · Next: [MIDI and sync](midi-and-sync.md)

## Signal flow

Each track plays through its effect chain (six slots), then its **strip**:
trim, a nine-band EQ, a compressor and width. Then its level and pan. A
track goes to the master or to one of eight **submixes**, and sends to the
four buses (A–D).

A submix has the same parts as a track: a chain, a strip, level, pan, mute,
solo and four sends. It plays to the master. Each bus has its own chain, a
strip and a return level. The master has a strip, its chain (six slots), the
master compressor and **MAIN VOLUME**.

A kit pad can have its own chain of four effects before the track's chain,
and its own sends to the four buses (see [Pad sends](#pad-sends)).

The input you monitor goes through its own strip and joins the mix before
the master chain. Its Rec Input FX are heard while you monitor.

### Level meters

The meter lights right of the screen show the mix, left and right, before
**MAIN VOLUME**. On Record and Input Config, and while a take waits or
runs, they show the input instead. They light as on the stock MPC Sample:

| Light, from the bottom | Lights above |
| --- | --- |
| 1, green | −24.1 dBFS |
| 2, green | −12.1 dBFS |
| 3, green | −6.1 dBFS |
| 4, yellow | −3.1 dBFS |
| 5, red | −0.1 dBFS |

A level shows at once and falls back by 60 dB a second.

## The mixer

Press **SHIFT** + **SEQ**, or **PAD FX** and **KNOB FX** together, from
any page, to open the mixer. **SHIFT** + **SEQ** again goes back to the page
you came from. (The panel prints STEP EDIT under **SEQ**: in Found OS this
one **SHIFT** job differs from its print.) It is also pad 9 (**MIXER**) on
the Menu's **GO**.

The mixer always opens on its **OVERVIEW**. Found OS opens on it too: when
it starts, when you open a project and after a new project's **START**.

### Overview

![The mixer's overview](../images/screens/overview.png)

The overview shows eight tracks down the left and sequences 1 to 8 across.
Each row is a track: its number in its color, its type and its name. The
type is the icon of the [new track cards](tracks.md#make-a-new-track):
Drum, Sample, Keygroup, Plugin or Audio. A name you gave the track shows
your name. An empty track says **Empty**. The header shows the tracks in
view (**TRACKS 1-8** or **TRACKS 9-16**) and the project's name.

Each column is a sequence. Its number is dim until the sequence is made.
A filled square in the track's color: the track has something in that
sequence (notes, an audio take, Motion or kept punches). A ring: it has
nothing there. A ring in the track's color with a dot in it: a Frank kit
plays live in that sequence (see
[Frank](kits-and-sampling.md#turn-it-on)). A ring in the track's color
with a red slash: the track is muted in that sequence (see
[Mute in the song](song.md#mute-in-the-song)). A sequence never made has no squares. The sequence in hand
is on a band, its number bold. The selected track's row is outlined.

| Control | Does |
| --- | --- |
| Pads | Select a track. No sound. A track of the other eight shows those eight. An empty track opens its [new track cards](tracks.md#make-a-new-track); once it is made, you come back here. |
| **PAD BANK** | Tracks 1-8 or 9-16. |
| **−** / **+** | The sequence before or after the one in hand, as with **SEQ** held. While a sequence plays, the one picked takes over when it ends. **SHIFT** + **−** / **+**: undo, redo. |
| Encoder | Turn: select the next track. Push: open the selected track, the page **SAMPLE** opens, where the pads play it. On an empty track: its [new track cards](tracks.md#make-a-new-track). |
| **SHIFT** + encoder push | Name the selected track. |
| **B1**, **B2**, **B3** | Open the strips on **SENDS**, **EQ** or **COMP**. |
| Hold **+** | The strips. |
| **K1**–**K3** | Nothing. |
| **SHIFT** + **K1** (**KEY**), **K2** (**SCALE**), **K3** (**TEMPO**) | The key, scale and tempo of the sequence in hand, as on **Sequences** and with **SAMPLE** held on a keygroup track. Set a key or scale back to the project's and the sequence follows the project's again. The cards show while you hold **SHIFT**. Each turn is one undo step. |
| Fader | The level of the selected track. |
| **SEQ** held + pad | Pick a sequence, as on any page. |
| **SHIFT** + **ERASE** (**COPY**) | Copy the selected track's part of the sequence in hand. The pads are then the sequences (1 to 16, as with **SEQ** held). Press a pad to copy the track into that sequence: its notes there are replaced, repeated or cut to that sequence's length, with its Motion, kept punches and Frank. Each copy is one undo step; the notice names the track and both sequences (**TRACK 1: SEQ 2 TO SEQ 3**). It stays ready for another. **COPY** again, **ERASE** or another page ends it. |
| **ERASE** held + pad | The pads are the sequences. A pad erases the selected track's notes, Motion, kept punches and take in that sequence (**TRACK 1 ERASED IN SEQ 3**). Its sound stays. No question; one undo step. |
| **PAD BANK** held + **ERASE** + pad | Clear that track: its sound and notes everywhere (asks first). |

![COPY on the overview](../images/screens/overviewcopy.png)

While **COPY** is ready, the header says what it copies (**COPY TRACK 6 ·
SEQ 3**). The pad of the sequence in hand is white, a sequence the copy
would replace something in is red, and one it lands in clean shows the
track's color. While **ERASE** is held, the header says **ERASE TRACK 6**
and the sequences the track has something in are red.

Copy several tracks at once, or pick the sequences with knobs, with Copy
Tracks on **Sequences** (see [Copy tracks](sequencing.md#copy-tracks)).

![SHIFT on the overview](../images/screens/overviewshift.png)

### Strips and cards

![The mixer](../images/screens/mixer.png)

The strips show every channel of the row side by side, each with its
number, a stereo meter, its fader and **M** or **S** when on. The selected
channel's strip is lit.

Hold **+** to open the selected channel's card. Hold **−** to go back: from
the card to the strips, from the strips to the overview (from the second
row too).

![The card](../images/screens/mixercard.png)

The card is in the middle. Its neighbors are narrow strips left and right.
The card shows the channel's name, **M** and **S**, its meter, its fader,
its pan and one block: the one **B1**–**B3** light. On the strips,
**K1**–**K3** still set the lit block.

| Key | Block | **K1**–**K3** |
| --- | --- | --- |
| **B1** | **SENDS**: the four sends, with each bus's first effect. | Send A, B, C. **SHIFT**: pan, output, send D. |
| **B1** again | **FX**: the channel's effect chain. | The lit effect's values. **SHIFT**: its second row. |
| **B2** | **EQ**: the nine bands as a curve. **B2** again: the next three bands. | The three bands in hand. |
| **B3** | **COMP**: the compressor's curve and its gain reduction. | Amount, ratio, speed. **SHIFT**: key, mix, gain. |

Each key's dots show which page of it is in view. The block you pick stays
when you pick another channel.

### Controls

| Control | Does |
| --- | --- |
| Pads | Select a channel. No sound. An empty track opens its [new track cards](tracks.md#make-a-new-track). |
| Encoder | Turn: select the next channel. |
| Encoder push | EQ or COMP: on or off. FX: edit the lit effect on its FX page; on the **+**, the effect picker. |
| **SHIFT** + encoder push | Name the selected track (see [Naming](projects-and-files.md#naming)). |
| **−** / **+** | Move through the lit block: SENDS and COMP their first and second row, EQ its three groups, FX its effects and the **+**. Acts when you let go. |
| Hold **+** | The card. |
| Hold **−** | The strips; on the strips, the overview. |
| **SHIFT** + **−** / **+** | Undo / redo, as on every page. |
| Fader | The level of the selected channel. |
| **PAD BANK** | The tracks, or the submixes, buses, input and master (see [Submixes, buses, input and master](#submixes-buses-input-and-master)). |
| **MUTE** | As printed. Held or latched: a pad mutes its channel, **SHIFT** + pad solos it. **SHIFT** + **MUTE**: unmute all. On FX, a tap turns the lit effect off or on. |
| **ERASE** + pad | Clear that track (asks first). |
| **ERASE** | On FX: remove the lit effect. **SHIFT** + **ERASE** copies it. |
| **SHIFT** + **KNOB FX** | The selected channel's full effect page. **B1** (**MIXER**) comes back. |

A pad lights in its channel's color, as bright as its level. The
selected channel's pad is lit full; a muted one is red.

In Basic, the mixer shows **SENDS** with send A only, and **SHIFT** +
**K1** pan. There are no EQ, COMP, FX or submixes (see
[Basic and Full](settings.md#basic-and-full)).

### SENDS

Each column is one bus: the send's amount, a bar, the bus letter and the
bus's first effect. **K1**–**K3** set sends A, B and C. Press **+** for the
second row: **K1** pan, **K2** output, **K3** send D. **−** goes back.
Holding **SHIFT** shows the other row while it is held.

**OUTPUT** sends a track to the master or to submix 1–8. A track that goes
to a submix shows the submix's number in its color on its card.

![A track that plays into submix 2](../images/screens/mixerrouted.png)

### FX

Press **B1** again for the channel's effect chain in the card. The lit
effect is the one **K1**–**K3** set; **−** / **+** move to the next effect
and to the **+**.

![FX in the mixer](../images/screens/mixerfx.png)

- Push the encoder on an effect to edit it on its FX page (every row, and a
  plug-in's own screen). **B1** (**MIXER**) comes back.
- Push the encoder on the **+** to open the effect picker. Once you add an
  effect or a plug-in, or press **B1** (**BACK**), you come back to the
  mixer.
- Tap **MUTE** to turn the lit effect off or on. An effect that is off is
  dim.
- Tap **ERASE** to remove the lit effect. **SHIFT** + **ERASE** copies it.

### EQ

Nine fixed bands, an octave apart: 63, 125, 250 and 500 Hz, and 1, 2, 4, 8
and 16 kHz, each ±12 dB. **K1**–**K3** set three bands at a time:

| Press | **K1**–**K3** |
| --- | --- |
| **B2** | 63, 125, 250 Hz (**EQ LOW**) |
| **B2** again, or **+** | 500 Hz, 1 kHz, 2 kHz (**EQ MID**) |
| **B2** again, or **+** | 4, 8, 16 kHz (**EQ HIGH**) |

![EQ](../images/screens/mixereq.png)

The curve shows the nine bands; the three in hand are shaded and drawn in
the knobs' colors. Behind the curve, in gray, is what the channel plays
now. Push the encoder to turn the EQ off or on; its values are kept. A band
at 0 dB uses no processing.

### COMP

**K1** amount: where the compressor starts, in dB below full scale (OFF at
0). **K2** ratio, 1.5:1 to 20:1. **K3** speed: **FAST**, **MED**, **SLOW**
or **AUTO**. The second row: **K1** key (the channel itself, a track, a bus
or a submix), **K2** mix (dry against compressed), **K3** gain after it.

![COMP](../images/screens/mixercomp.png)

The picture shows the curve with the sound's dot on it, and the gain
reduction over the last seconds. Push the encoder to turn the compressor
off or on.

### Submixes, buses, input and master

Press **PAD BANK** for the second row: the eight submixes on pads 1–8, the
buses A–D on pads 9–12, the input on pad 15 and the master on pad 16. Press
**PAD BANK** again for the tracks. Hold **PAD BANK** and press a pad to
select a track and see the tracks again.

![A submix](../images/screens/mixersub.png)

| Channel | Fader | **B1** | **B3** |
| --- | --- | --- | --- |
| Submix | Its level | **SENDS**, again **FX** | **COMP** |
| Bus | Its return | **FX** | **COMP** |
| Input | Input Config's gain | **INPUT** | **COMP** |
| Master | Its trim | **FX** | The master compressor |

Every channel has **EQ** on **B2**. Submixes have colors of their own;
buses have the Looper's.

![A bus](../images/screens/mixerfxbus.png)

On the input, **INPUT** shows what it plays after its strip, with the peak
in dB. **K1** trim, **K2** monitor (**OFF**, **AUTO**, **ON**, as on Input
Config), **K3** record: **DRY** (takes record the input before its strip)
or **WET** (after it).

![The input](../images/screens/mixerinput.png)

On the master, **B3** is the master compressor (**SHIFT** + **Pad 5**,
see [Compressor](#compressor)), with the same values: **K1** attack, **K2**
release, **K3** amount, **SHIFT** + **K3** In Boost. Push the encoder to
turn it on or off.

![The master](../images/screens/mixermaster.png)

In mute mode on this row, a pad mutes its submix or bus, and **SHIFT** +
pad solos a submix. A submix's solo solos the tracks that go to it.

### Record mixer moves

With **SEQ RECORD** on, the selected track's level, pan, sends and strip
(trim, width, the nine bands and the compressor's values) are recorded as
Motion lanes in the sequence. Edit or erase them on the Motion page. Submix,
bus, input and master moves are not recorded.

## Pad sends

On a kit, each pad has its own send to each of the four buses. Several pads
can share one effect on a bus. The effect runs once, however many pads send
to it. Each pad's own effect chain still works as before.

A pad's send is taken after its own chain, its volume and its pan, before
the kit track's chain. It then follows the kit track's level, pan, mute and
solo: turn the kit down and its reverb goes down with it.

Set them on the kit's Stage: press **SAMPLE**, then **B3** until **SENDS**
is lit.

![SENDS on a kit](../images/screens/stagekitsends.png)

| Control | Does |
|---|---|
| Hit a pad | Selects the pad. |
| **K1** | The selected pad's send to the bus shown. |
| **K2** | Selects the bus, A–D. |
| **K3** | The bus return. |

A pad lights as bright as its send to the bus shown. A pad that sends
nothing stays dark. The selected pad is white.

The kit track's own sends are on the mixer's **SENDS**. They send the whole
kit after its chain. A pad send sends one pad before that chain. Both reach
the same bus and add up.

### Example: one reverb for snare and hat, kick dry

1. Put the reverb on bus A. Press **PAD FX** and **KNOB FX** together, press
   **PAD BANK**, then pad 9 (bus A). Push the encoder on **+** and choose a
   reverb.
2. Press **SAMPLE** on the kit track for Stage. Press **B3** until
   **SENDS** is lit.
3. Hit the snare pad. Turn **K1** to 30 %.
4. Hit the hat pad. Turn **K1** to 15 %.
5. Leave the kick at 0 %. On the mixer, check the kit's send A is 0 %, or
   the whole kit, kick included, goes to the bus.

### Record send moves

With **SEQ RECORD** on, turning a pad's send writes a lane of that pad in the
sequence, as the pad's volume and pan do. Edit or erase it on the
Motion page.

### Freeze

A frozen kit keeps its pad sends. The prints hold them, and the frozen
kit plays them to the buses at its level, pan and mute. See
[Freeze a track](tracks.md#freeze-a-track).

### MPC programs

Loading an MPC drum program (`.xpm` or `.xty`) as a kit brings its pads'
Send 1–4 as their sends to buses A–D, and the program's own Send 1–4 as
the kit track's sends. Stock MPC Sample projects (`.xpj`) bring no sends.

## Pad outputs

On a kit, each pad can play into a submix instead of the kit, as on MPC 3.
On the kit's Stage **SENDS** page, hit the pad, hold **SHIFT** and turn
**K2** (**OUTPUT**): **KIT** (the default) or **SUB 1** to **SUB 8**. The
page shows the submix under the pad's name, in the submix's color.

![A pad sent to submix 3](../images/screens/stagekitsendssub.png)

- The pad goes to the submix after its own effects, volume and pan, at the
  kit track's level, pan and mute, where its pad sends are taken. The kit
  track's effects and strip are not on it.
- Soloing the submix keeps the kit heard.
- **STEMS** writes the pad in the kit's WAV, as it is before the submix: the
  submix's own effects, level and mute aren't on it. `Mix.wav` has them. An
  **MPC 3** export sends the pad to the same submix in MPC 3.
- A kit with pads sent to submixes cannot be frozen: set them to **KIT**
  first.

## Effect chains

Each track, submix and bus, and the master, has an effect chain. In the
mixer press **B1** again for the selected channel's chain in the card (see
[FX](#fx)), or **SHIFT** + **KNOB FX** for its full FX page. **SHIFT** +
**KNOB FX** opens the selected track's chain from any other page.

On the FX page, **B1** (**MIXER**) goes back to the mixer on that channel.
**B3** (**FX**) goes to the next chain: the track's, a bus's (the one last
in view), the master's and, on a kit, the last pad's own chain (four slots). The header
names the chain in view, and the dots under **FX** show where you are. A
submix's chain is not in that cycle: **B1** goes back to the mixer, **B2**
names the submix (**S2**) and **B3** does nothing.

![A track's effect chain](../images/screens/rack.png)

![A submix's effect chain](../images/screens/fxsub.png)

![A pad's effect chain](../images/screens/padfx.png)

- Turn the encoder to select a slot.
- Push the encoder on the **+** to open the effect picker. Choose a family,
  then an effect.
- Push the encoder on an effect to open its sheet: change, presets, bypass,
  move and remove as cards, with bypass picked. Turn the encoder to pick one
  and push it. **B1** closes it. A plug-in effect's sheet also has
  **TRANSPORT**: whether the plug-in hears **PLAY** and **STOP** (see
  [Plug-in effects](plug-ins.md#plug-in-effects)).
- **ERASE** pressed alone removes the selected effect. **SHIFT** +
  **ERASE** copies it, placed after itself.
- **K1**–**K3** set the effect's values. **−** / **+** show its second row.

![The effect picker](../images/screens/fxpick.png)

Found OS has 41 effects in six families:

| Family | Effects |
| --- | --- |
| Space | Room, Reverb, Plate, Shimmer, Spring |
| Time | Echo, Tape echo, Ping pong, Looper, Diff delay, Sample delay |
| Motion | Chorus, Flanger, Phaser, Pedal chorus, Pedal phaser, Auto-pan, Tremolo, Ensemble, Multi-chorus |
| Dirt | Drive, Tape, Crush, Spit, Fuzz, Amp sim, Tube drive, Soft clipper, Vintage, Vinyl, Tape emulator |
| Tone | EQ, Filter, Formant, Width, Auto-wah |
| Dynamics | Compressor, Gate, Transient, Limiter, Pumper |

The seventh family, **Plug-ins**, loads a plug-in effect (VST3, LV2, CLAP or VST2).
A pad's own chain takes no plug-ins. For amp captures beside the **Amp
sim**, add the Neural Amp Modeler plug-in (see
[Neural Amp Modeler](plug-ins.md#neural-amp-modeler)).

- **Sidechain**: the last row of a Compressor or Gate has **KEY**. Set it to
  a track or bus, and that sound controls the effect. For example, duck a
  bass under the kick.
- **Tempo sync**: the delays have a **SYNC** setting. Set a note value (1/32
  to 1/1, with triplets and dotted) and the delay time follows the tempo.

![A keyed compressor on a track](../images/screens/rackkey.png)

## Knob FX

Press **KNOB FX** to turn on Knob FX mode. **K1**–**K3** control one
performance effect on any page until you press **KNOB FX** again.

![Knob FX](../images/screens/knobfx.png)

- Turn the encoder or press **−** / **+** to choose the effect: the MPC's 28,
  then Found OS's 15. Push the encoder to load it.
- **B1** (**A**) and **B2** (**B**) hold two settings of the knobs. The
  fader moves the effect from A to B.
- Press pads to send kit pads (on a kit) or tracks through the effect.
  **SHIFT** + **B2** selects all. **B3** bypasses the effect.

## Pad FX

Press **PAD FX**. Hold pads to play punch-ins: up to four at once. Over the
pads, the screen draws the bar the sequence is in: a row for each punch-in,
where it sounds.

![Pad FX](../images/screens/punch.png)

- Two banks of 12 punch-ins, **TIME** and **TONE**, on pads 1 to 12, a row
  of pads for each kind of job. Pads 13 to 16 stay dark. Press **PAD BANK**
  or **−** / **+** to change the bank; the header names it. A new project
  opens on **TIME**. On a Frank kit, the **Frank** bank comes first
  (see [Frank](kits-and-sampling.md#punch-ins)).
- Each punch-in has its own **K1**–**K3**, shown in the tables below. The
  cards are the punch-in you pressed last: turn them while you hold it to
  hear the change, or after you let go to set up its next press. Turn the
  encoder to show another punch-in's cards without playing it. A length
  (Stutter's **SIZE**, Reverse's and Tape stop's **LENGTH**, Echo's and
  Delay's **TIME**, Delay's **CHARACTER**) is taken when you press the pad.
- **K3** is always the amount: **MIX** on most, **SEND** on Echo, Delay and
  Reverb (how much of the sound goes in; the dry stays whole), **WEAR** on
  Cassette. Tape stop has none. How hard you strike or press a pad changes nothing: the
  amount is only what **K3** says. (**Pad pressure** in Settings is for the
  synths.)
- The project keeps every punch-in's settings.
- **B1** (**LATCH**) keeps the last punch-in on.
- **B2** switches between the master and the selected track.
- **B3** (**KEEP**) records the punch-ins of the last pass into the sequence,
  each with the settings it played with. They play back with it and end where
  the sequence ends. **ERASE** + pad removes a pad's kept
  punch-ins.
  **ERASE** + **B3** removes them all (asks first). Punch-ins kept on a track
  go with it when you move the track (see
  [Select a track](tracks.md#select-a-track)).
- **SHIFT** + **B3** (**QUANTIZE**) turns quantize on or off. On (the
  default), a punch-in pressed while the sequence plays starts on the next
  16th note. Off, it starts at once, and the header shows a magnet with
  **OFF**. When you let go, Echo, Delay and Reverb ring on and die away by
  themselves, at least 10 dB a second; the others stop at once.
- A project from before these banks opens on **TIME**, every punch-in at
  its starting settings. Punches it kept of effects no longer on the banks
  stay in the project but don't play.

![Pad FX with quantize off](../images/screens/punchfree.png)

**TIME**: repeats, rhythm, bends and the clean throw.

| Pad | Punch-in | K1 | K2 | K3 |
|---|---|---|---|---|
| 1 | Loop 1/4 | | | MIX |
| 2 | Loop 1/8 | | | MIX |
| 3 | Loop 1/16 | | | MIX |
| 4 | Stutter | SIZE: 1/16, 1/32, 1/64 | GAP: silence after each repeat | MIX |
| 5 | Trance Gate | PATTERN: A to D | | MIX |
| 6 | Shuffle | ORDER: A to D | | MIX |
| 7 | Reverse | LENGTH: 1/8, 1/4 or 1/2 bar | | MIX |
| 8 | Spin | TURN: 1/4 to 1/64 | | MIX |
| 9 | Tape stop | LENGTH: a beat, 1 bar or 2 bars | | |
| 10 | Pitch down | HOW FAR: 1 to 12 semitones | OVER: at once, 1, 2 or 4 bars | MIX |
| 11 | Pitch up | HOW FAR: 1 to 12 semitones | OVER: at once, 1, 2 or 4 bars | MIX |
| 12 | Echo | TIME: 1/8, 1/8D, 1/4 | REPEATS: 0 to 90% | SEND |

**TONE**: filters, dirt, movement and space.

| Pad | Punch-in | K1 | K2 | K3 |
|---|---|---|---|---|
| 1 | Sweep down | SWEEP: a beat, 1 bar or 2 bars | RESO: Soft, Peaky, Screaming | MIX |
| 2 | Sweep up | SWEEP: a beat, 1 bar or 2 bars | RESO: Soft, Peaky, Screaming | MIX |
| 3 | Low | CUTOFF: 100 Hz to 2 kHz | RESO: Soft, Peaky, Screaming | MIX |
| 4 | Phone | BAND: 500 Hz to 3 kHz | | MIX |
| 5 | Drive | DRIVE: 0 to +24 dB | TYPE: Soft, Tube | MIX |
| 6 | LoFi | BITS: 2 to 24 | RATE: 44.1 kHz down to 1.1 kHz | MIX |
| 7 | Bitcrush | GRIT: Light, Medium, Heavy | | MIX |
| 8 | Cassette | WARBLE: Tape, Seasick, Flutter | WOBBLE: how far it swings, 0 to 100% | WEAR |
| 9 | Chorus | SPEED: 0.4 to 3.2 Hz | WIDTH | MIX |
| 10 | Phaser | SPEED: 2 bars to 1/64 | WIDTH | MIX |
| 11 | Reverb | DECAY: 0.5 to 6 s | TONE: Dark, Warm, Bright | SEND |
| 12 | Delay | TIME: 1/1 to 1/64T | CHARACTER: Tape, Dub, Ping-pong, Lo-fi | SEND |

Cassette's **WOBBLE** at 33% swings as far as the FM-1's Cassette, at 100%
three times as far; at 0% it doesn't warble, but **WEAR**'s saturation and
dull top stay.

**SHIFT** + **PAD FX** opens **Flex Beat**: pad 1 is Empty, pads
2–16 are 15 time effects on the master. **K1** One Shot or Loop, **K3** mix,
**B3** quantize.

![Flex Beat](../images/screens/flexbeat.png)

## Compressor

Press **SHIFT** + **Pad 5** for the master compressor. It is also the
master's **B3** in the mixer.

![Compressor](../images/screens/compressor.png)

- **K1** attack, **K2** release, **K3** amount. **SHIFT** + **K3** In Boost.
- **B1** Sidechain, **B2** Color, **B3** Bypass.
- With Sidechain on, the pads select the track that triggers the
  compressor. On a kit, push the encoder to select a single pad (for example
  the kick).

The picture shows one bar: the gain reduction across it and the trigger
hits along the bottom.

## Fader

The fader controls the last knob you turned on the selected track: an
engine parameter, an effect, a pad value, the level, pan or a send. Some
pages give it their own job: the selected channel's level on the mixer, A
to B on Knob FX, the amount on the Compressor and the mix on Flex Beat.

Press **SHIFT** + **Pad 9** to open the **Fader** page. It shows the value
the fader follows, its name and the fader. Press **SHIFT** + **Pad 9** again
to close it.

![The Fader page](../images/screens/fader.png)

- **K1**–**K3** are the track's favorite values. Turn one, or any knob on
  any page, and the fader takes it.
- **B2** (**PIN**) keeps the fader on its current target.
- **B3** (**FADER**) turns the fader on or off.
- Turn the encoder to choose a fader target. On a kit track: Pad Volume,
  Pad Pan, Pad Tune, Pad Attack, Pad Decay, Pad Cutoff, Kit Volume. On
  every track: Mod Wheel, Track Level, Track Pan, Send A, Send B, Send C,
  Send D. On a plug-in, keygroup or MIDI track: Pitch Bend, after Mod Wheel.

On Pitch Bend, the wide middle of the fader is no bend. When you let go of
your notes and leave the fader still for a second, the bend springs back to
the middle; bring the fader back through the middle to bend again. The
plug-in must respond to pitch bend (Melodee Poly, PD and Chip do).

The fader light shows the value. With **SEQ RECORD** on, the fader records
Motion.

---

Previous: [Looper](looper.md) · [Contents](../GUIDE.md) · Next: [MIDI and sync](midi-and-sync.md)
