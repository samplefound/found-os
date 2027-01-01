# Settings

Previous: [Projects and files](projects-and-files.md) · [Contents](../GUIDE.md) · Next: [Exit and troubleshooting](exit-and-troubleshooting.md)

Press **SHIFT** + **Pad 8**. Turn the encoder to a page and push it (or
press **B3**, **OPEN**) to open it. **B1** goes back.

On a page, turn the encoder to a row. **K1** sets it: its card shows the
row's name and value. **−** / **+** step it one value at a time. **Sample
rate**, **Audio buffer** and the three Screen Mirror rows change once **K1**
stops turning; until then the new value shows in amber. A page with more
rows than the screen holds scrolls: a
bar at the right edge shows where you are, with an arrow at the top or
bottom while more rows are that way. On the first page and on **AUDIO**,
the header shows the sample rate and the buffer (in ms) the audio runs at,
and in amber the audio dropouts since Found OS started.

![Settings](../images/screens/settings.png)

| Page | Settings |
| --- | --- |
| **PADS** | Pad response (soft, medium, hard, full level), pad pressure (for the synths; it never changes a Pad FX punch-in), Repeat velocity (Strike: every repeat as hard as the pad was struck; Pressure: as hard as the pad is held), pad lights (track colors, white, off), **Pad fade** (how fast a pad's light fades after its sound stops: 60, 100, 150 or 250 ms), **Tap Tempo light** (flashes on the beat while playing, on or off), **Chord tones** (the last Wren chord lights its notes on a keygroup or plug-in track's pads, on or off; see [Chord tones](instrument-and-midi-tracks.md#chord-tones)) |
| **SEQ** | **Rec quantize** (on or off, as **SHIFT** + **Pad 10**: recorded notes land on the track's **Q**), **Follow** (Step Edit and Roll while the sequence plays: Off, Page (at first) or Step; see [Sequencing](sequencing.md)), **Note preview** (on or off: a note you write or move on Step Edit or Roll without playing it is heard once; see [Sequencing](sequencing.md)), **Mute** (**Audio**: a muted track or pad is silent at once; **Notes**: it plays no new notes and what it plays rings out; see [Basics](basics.md)), what Double Seq copies, Capture length and grid, **Autosave** (On, or Off: the project is saved only when you save it; see [Projects and files](projects-and-files.md)) |
| **KNOBS** | Knob, Knob FX and fader takeover: Pickup, Scaled or Instant |
| **SCREEN** | **Palette** and **Font** (see below), **Brightness** (20 to 100 %), place bar at the top or bottom, **Plug-in screens** (a plug-in's own screen and page files' art, on or off), Screen mirror (on or off), its resolution and frame rate: the screen as a USB camera for a computer |
| **AUDIO** | **Headphones**: a pair's correction from AutoEQ, in the headphones only (see [Headphones](#headphones)). Sample rate (44.1, 48 or 96 kHz; 44.1 kHz only on MPC firmware 1.4) and audio buffer (256 to 1024 frames). A longer buffer gives fewer crackles on a busy project. A shorter one responds sooner. **USB volume**: what a computer records from the MPC over USB-C (inputs 1 and 2). **Full** (the default) sends the mix at full level whatever **MAIN VOLUME** is set to; **Knob** follows **MAIN VOLUME**, as the jacks do. **USB out**: what a computer records on inputs 3 to 18 after the mix. **Tracks** (the default): tracks 1 to 16, one mono input each. **Submixes**: submixes 1 to 8 in stereo (3 and 4 submix 1, up to 17 and 18 submix 8), each as it goes into the master. Changing it keeps the computer connected. **USB-C in**: **Direct** (the default) plays what a computer sends straight to the jacks, about 3 ms after it arrives, wherever Found OS would play it (a MIDI track's **AUDIO** input on USB with **MONITOR** on, Input Config's monitor, a loop), at the level and pan it would have there but without effects; **Tracks** plays it through those, with their effects, about 8 ms later. **Direct level**: −24 to +6 dB on top (0 dB: as loud as **Tracks**), then **MAIN VOLUME**. Turning it on or off, muting and the volume knob fade it in a few milliseconds. Under the rows: **DSP**, the audio's processor load, with the dropouts in amber, and **PDC**, how long plug-in delay compensation holds the sound back while a plug-in needs it. |
| **SAMPLING** | Audio Recall settings, when a Free take ends on its own, the level that counts as silence (**Silence below**), and **Time zone** (**UTC-12** to **UTC+14**, **UTC** at first): the day a take's folder and name are dated by. The MPC's clock keeps UTC, so set your own zone once, for example **UTC-7** in Arizona. See [Where takes go](kits-and-sampling.md#where-takes-go-and-how-to-name-them). |
| **MIDI** | MIDI Config (see [MIDI and sync](midi-and-sync.md)) |
| **ABOUT** | How the MPC is doing: processor load, audio dropouts, card space, plug-in load. **B3** shows the version and what Found OS is built on. |

![SEQ](../images/screens/settingsseq.png)

![AUDIO](../images/screens/settingsaudio.png)

Settings are the same for every project. A sample rate change stops
playback for about a second while the audio restarts.

Found OS keeps the settings on the card, in `FoundOS/settings`. These
choices made outside Settings are kept there too:

- **Full Level** (**SHIFT** + **Pad 1**), **Count-In** (**SHIFT** + **Pad 4**)
  and **Rec Quantize** (**SHIFT** + **Pad 10**)
- The metronome and its level
- Input Config
- Your starred sounds
- **PREVIEW** in the sample browser, on or off
- The layout picked last in Chop's **TO PADS AS** (**POLY**, **MONO**, **THRU** or **KIT**), and its **NOTES** card
- The Chop type picked last (**K3** on Chop)

## Headphones

Most headphones lift some frequencies and dip others. A correction from
AutoEQ evens a pair out toward a neutral target, so what you hear on them
carries better to other speakers.

1. On a computer, open **autoeq.app** and pick your pair under **Select
   headphones**.
2. Under **Select equalizer app**, pick **EqualizerAPO ParametricEq** and
   leave **Sample rate** at 44100. **Bass boost** and **Treble boost** change
   the file, so set them first. Download its file.
3. Open the web page (see [The web page](projects-and-files.md#the-web-page)),
   drop the file on **Headphones** on the **Device** tab and press **Load**.
4. On the MPC, open **Settings**, **AUDIO**, **Headphones** and turn the
   encoder to your pair.

The correction plays only in the headphones, and only while line out is
empty: the headphones and line out play the same signal, so with a cable in
line out the row reads **Off: line out in**. It never plays on the speaker,
over USB-C, or in an export, a resample or the Looper. Plugging the
headphones in shows **EQ:** and the pair's name for a moment.

A correction turns everything down so its boosts never clip (AutoEQ's
**Preamp**), so turn **MAIN VOLUME** up to where it was. A file that would
make any sound louder than it was is refused when you load it, and so is any
file that isn't AutoEQ's parametric text; the web page says why.

The pairs are kept in `FoundOS/Headphones` on the card. **Headphones** is the
same for every project. A pair whose file is deleted reads **Off** until it
is loaded again.

![Headphones](../images/screens/settingsheadphones.png)

## Basic and Full

On the first Settings page, **K1** (**FEATURES**) switches between **Basic**
and **Full**. Found OS starts on Full and stays there until Basic is
picked.

**Full** shows every page. **Basic** shows the stock app's pages plus
tracks, plug-ins, the mixer and Song. Nothing is deleted or changed by the
switch: what a project holds keeps playing, and Full shows it again.

| Area | Basic leaves out |
| --- | --- |
| The MENU's **GO** | **MOTION** and **LOOPER**. The other places keep their pads. |
| The MENU's **HERE** | **LOOPER** and **FREEZE** |
| **SEQ** | **B3** (**MOTION**, **MOD**, **MACRO**), unless the track's notes in the sequence hold Motion. |
| The mixer | **EQ**, **COMP**, **FX** and the submixes. **SENDS** keeps send A, **SHIFT** + **K1** pan, and the fader the level. |
| A kit pad's **SAMPLE** pages | **LAYERS**, **SENDS** and a Sample track's **FOLLOW**. The stock app's seven pages stay, with the track's FX: Trim, Tune, Amp Env, Filter, Filt Env, Playback, Mix, FX. |
| **LOOP** | The Looper: **LOOP** held and **LOOP** + **16 LEVELS**. A tap of **LOOP** still loops the last pad. |

These still work in Basic by their own keys: every track type, Step Edit's
**TRIG** and **EUCLID** cards, freeze (**SAMPLE RECORD** on a plug-in
track), the auto sampler, stems and MPC export on Song, the buses' effect chains.

## Usage log

On the first Settings page, **K2** (**USAGE LOG**) turns the usage log on
or off. It is off until you turn it on.

With it on, Found OS writes what your hands do to a file in
`FoundOS/Usage` on the card: the pages you open, presses and turns that
did nothing on a page, undo, MENU picks and lesson steps. It writes no
project, sample, plug-in or file names. A new file starts each time
Found OS starts. Send the files to the developer to show where Found OS is
hard to use. `tools/usage_report.py` in the source lists what they hold.

## Palette and Font

In **SCREEN**, press **Push** on **Palette** or **Font** to show the choices
as cards. Turn the **Data** wheel (or press **−**/**+**) to move between
them. The whole screen changes as you go, so you see each one on the page.
Press **Push** or **B3 KEEP** to keep it, or **B1 BACK** to go back to the
one you had.

Palettes: NEON, PHOS HI, CANDY (the default) and PAPER. NEON and PHOS HI are
dark. CANDY is light, on cream, and PAPER is light, in samplefound.com's gray
and ink. Each track keeps its color family in every palette, so track 1 is
always coral; on CANDY and PAPER the colors are darker so they read on the
light screen. Frank's four drums are red, blue, green and teal in every palette,
on any track. The pads keep their own colors.

Fonts: Rubik, Inter Tight, Atkinson, Space Grotesk, IBM Plex (the default),
Manrope and M Plus Rounded, and two pixel fonts: Melodee Pixel and VT323.
Melodee Pixel is drawn only at whole sizes of its grid, so its edges stay
sharp. Names and titles are in Oswald with every font.

![Palette cards](../images/screens/settingspalette.png)

## Screen Mirror

Screen Mirror needs MPC firmware 1.3.0.12. On firmware 1.4 the rows stay,
but the computer sees no camera.

In **SCREEN**, with **Screen mirror** on, a computer connected by USB-C sees the MPC as a
camera named **MPC Sample**. Choose it in any camera app (QuickTime Player,
OBS, a video call) to show the screen. Macs, Windows and Linux computers
and iPads with USB-C take it; iPhones do not take USB cameras.

**Resolution** sets the picture size the computer gets, and **Frame rate**
how many pictures a second (30 or 60). Each size is the screen scaled up by
a whole number, so its pixels stay sharp squares:

| Resolution | Scale | 30 fps | 60 fps |
| --- | --- | --- | --- |
| 320 x 240 | 1 | uncompressed | uncompressed |
| 640 x 480 | 2 | uncompressed | JPEG |
| 1280 x 720 | 3, black bars at the sides | JPEG | JPEG |
| 1280 x 960 | 4 | JPEG | JPEG |

Uncompressed pictures are exact to the pixel; JPEG is used where USB could
not carry them uncompressed. The pictures go out evenly spaced, about two
frames behind the MPC's screen. If the picture looks soft in an app, pick a
larger size: the app then stretches it less.

Under the rows while it is on: **READY** (the computer has the camera), **LIVE** (an app
shows it), **CARD MOUNTED** (the camera pauses while the card is mounted on a computer,
and comes back after). USB audio, MIDI and the network drop for
about a second when you turn it on or off or change the resolution.

The MPC never unplugs the camera while an app shows it. Turning it off or
changing the resolution or frame rate then waits, with **IN USE** under the rows, until
you close the camera in that app. SD card access says **CAMERA IN USE**
and does not start, and a new sample rate reaches the computer once the
camera is closed. If Found OS restarts while an app shows the camera, the
picture stops for a moment and then goes on.

![Screen Mirror in SCREEN](../images/screens/settingsmirror.png)

---

Previous: [Projects and files](projects-and-files.md) · [Contents](../GUIDE.md) · Next: [Exit and troubleshooting](exit-and-troubleshooting.md)
