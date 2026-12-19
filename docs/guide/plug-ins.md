# Plug-ins

Previous: [Kits and sampling](kits-and-sampling.md) · [Contents](../GUIDE.md) · Next: [Instrument and MIDI tracks](instrument-and-midi-tracks.md)

Found OS hosts VST3, LV2, CLAP and VST2 plug-ins, instruments and effects.

## What runs

Put plug-ins in `FoundOS/Plugins` on the card (the `Plugins` folder inside
the `FoundOS` folder at the top level), in any subfolders. Earlier versions
read a `Plugins` folder at the top level of the card: move its contents into
`FoundOS/Plugins`. Projects saved with an earlier version find their
plug-ins there.

The plug-in picker opens on `FoundOS/Plugins` (the header says
**PLUGINS**), and after that on the folder and row you left it on. Press
**B1** (**BACK**) to go up a folder, as far as the top of the card, to load
a plug-in kept anywhere else on the card. At the top of the card the header
says **CARD** and **B1** reads **CANCEL**.

Found OS loads plug-ins built for the MPC's ARM processor:

- VST3 bundles with a `Contents/aarch64-linux/` build.
- LV2 bundles (`.lv2` folders) built for 64-bit ARM Linux (aarch64).
- CLAP plug-ins (`.clap` files) built for 64-bit ARM Linux (aarch64).
  Surge XT needs its data folder: put `SurgeXTData` (the `resources/data`
  folder of Surge XT's source, for the same version) next to
  `Surge XT.clap`. Without it Surge XT has no presets or wavetables.
- MPC plug-in folders, named `Maker - VST - Name`: the folder of a
  `-mpc-sdk.zip` (Akai's plug-in format, with a `plugin.json`), or an
  [Open MPC](https://open-mpc.github.io) folder (a VST2 `.so` with a
  `plugin-meta.xml`). Found OS opens the 64-bit build when the folder has
  one, else the 32-bit build. The plug-in's data (samples, skins, presets)
  is read from the card. Plug-ins kept in `VST2 Plugins` at the top of the
  card, where MPC Sample 1.4 reads them, load too: press **B1** (**BACK**)
  up to the top of the card and open `VST2 Plugins`.
- VST2 `.so` files for 64-bit ARM (aarch64), or 32-bit ARM (armv7). 32-bit
  plug-ins run in a separate bridge process. If one crashes, only the
  bridge stops.

Most commercial plug-ins have no Linux ARM build. The picker shows plug-ins
that cannot run dimmed, with the reason.

Found OS carries the libraries that plug-ins often need beside their own
files: libsndfile, libsamplerate and FFTW. A plug-in that needs another
library shows **MISSING LIBRARY** when it opens.

The Melodee synths are Open MPC plug-ins:

| Plug-in | Sound |
| --- | --- |
| **Melodee Poly** | Two oscillators with sync and noise, four-pole ladder filter, two envelopes, LFO, poly mod, glide, unison, drift. Eight voices. |
| **Melodee PD** | Phase distortion with eight waveforms, two lines, DCW and DCA envelopes. Eight voices. |
| **Melodee Chip** | Chip voice with ring and sync, pulse width LFO, crush and a multimode filter. Six voices. |

Each has factory presets, pad pressure and its own mod matrix. They are free
downloads: [Melodee Poly](https://github.com/keremimo/mpc-vst-melodee-poly/releases/latest), [Melodee PD](https://github.com/keremimo/mpc-vst-melodee-pd/releases/latest) and
[Melodee Chip](https://github.com/keremimo/mpc-vst-melodee-chip/releases/latest). From each release, download the
`-mpc-sample.zip` and copy it into `FoundOS/Plugins`. The next time the plug-in
picker opens, Found OS unzips it, deletes the zip and lists the plug-in folder
(for example `Ellic Studio - VST - Melodee Poly`). A zip that cannot be
unzipped stays, dimmed, with **Won't unzip** (or **Card full** when the
card has no room for it). Zips in other folders on the
card are left as they are. Other MPC plug-in releases install the same
way: copy their `-mpc-sdk.zip` into `FoundOS/Plugins`.

To install a plug-in without moving the card, connect the MPC to a computer
with USB-C and open **http://foundos.local** (or **http://192.168.155.1**) while Found OS runs. On
**Device**, drop the `-mpc-sample.zip` on **Plug-ins** and press **Install**. Found OS
unzips it into `FoundOS/Plugins` and the MPC's header shows **Plug-in installed**.
An open plug-in picker lists it at once.
To remove one, press the delete button on its row under **Installed**.
Found OS has no updater: copy a new version to the card by hand. The
page's **Quickstart** and **Manual** tabs hold this guide.

## Plug-in instruments

1. Select an empty track with **PAD BANK** + pad. Stage shows the
   track types. In a new project, press an empty track's pad on the mixer's
   overview, where it opens.
2. Turn the encoder to **Plugin** and push it. The plug-in picker opens.
3. Turn the encoder to a plug-in and push to load it.

![The plug-in picker](../images/screens/plugins.png)

The picker tags each plug-in with its format (VST3, LV2, CLAP, VST2, ARMV7) and shows
a keyboard for instruments or sliders for effects. A check marks the plug-in
loaded. A bundle with many plug-ins shows as one row with a count; push to
open it. **K1** jumps through the list.

**ERASE** deletes the plug-in or the folder under the cursor from the card.
Found OS asks first (**B3 DELETE**, **B1 CANCEL**) and undo does not bring it
back. A plug-in the open project uses is not deleted. To remove a plug-in
with its data (Surge XT with its patches), delete its folder.

![A bundle of plug-ins, opened](../images/screens/pluginsbundle.png)

To change a track's plug-in, press **SAMPLE SELECT** on the track. On that
picker, **B3** (**KEYGROUP**) makes the track a keygroup track instead (see
[Swap a plug-in and a keygroup](instrument-and-midi-tracks.md#swap-a-plug-in-and-a-keygroup)).

On Stage's **PRESETS** page, **K1**–**K3** are **FILTER**, **ECHO** and
**SPACE** on every plug-in (see
[Stage on a plug-in track](instrument-and-midi-tracks.md#stage-on-a-plug-in-track)).

**EDIT**: once you pick a plug-in, Stage opens on **EDIT**, the last page
under **B2**. A plug-in that draws its own screen shows it on **PANEL**, the
page before (see [A plug-in's own screen](#a-plug-ins-own-screen)).

![EDIT: a plug-in's parameters](../images/screens/pluginedit.png)

- The page shows the plug-in's parameters in rows of three, each over its
  pot: **K1**, **K2**, **K3**. The row the pots turn is raised, in their
  colors. A pot that has not reached its parameter's value yet shows faint,
  with a white dot where the pot is.
- The plug-in's parameters come in pages, named at the top left; the dots
  at the right show which page is open. The pages are the plug-in's own (an
  Open MPC plug-in's skin tabs, a CLAP plug-in's pages), then its groups of
  parameters.
- Turn the encoder to move to the next row of three. Press **−** / **+** to
  go to the page before or after.
- A page with an envelope (attack, decay, sustain, release) or a filter
  (cutoff and resonance) draws it above the row.
- A page file sets the pages by hand: which parameters, their order, shorter
  names and a picture. Put it in `FoundOS/Plugin Pages/` on the card; some
  plug-ins bring their own, and Found OS has one for Neural Amp Modeler. The
  format is in [Plug-in page files](../PLUGIN_PAGES.md).
- A page file can bring a skin: the maker's own art for the page, with its
  knobs and sliders turning with the values. On the controls **K1**–**K3**
  turn, a white dot shows where a pot sits until it reaches the value.
  Settings > SCREEN > **Plug-in screens** turns skins and plug-ins' own
  screens off for every plug-in.
- **SHIFT** + encoder steps the parameter turned last by one of its own
  values.
- **ERASE** + a pot sets its parameter back to the plug-in's default.
- Hold **SHIFT** on **PRESETS**, **CARTS**, **PANEL** or **EDIT** for the plug-in's
  own keys. **SHIFT** + **B1** (**PLUG-INS**) opens the picker, as **SAMPLE
  SELECT** does. **SHIFT** + **B2** (**PRESETS**) opens the plug-in's
  presets, when it has some. Picking another plug-in in the picker asks
  "Replace Surge XT?" first. The old plug-in's sound and settings go;
  **SHIFT** + **−** (undo) brings it back with its settings. The same
  question comes on an effect slot.
- Every plug-in hears Found OS's Play and Stop, the tempo and the place in
  the song, so its own sequencer plays only while Found OS plays.
  **SHIFT** + **B3** (**TRANSPORT**) sets whether the plug-in hears Play and
  Stop. Its light is on by default. Turn it off for a plug-in with its own sequencer
  or arpeggiator, so that only the track's notes play it. It still follows
  the tempo.

**Presets**: turn the encoder to a preset and push to load it. The page
stays open, so you can play each preset in turn. **K1**–**K3** still set
the three parameters shown on **EDIT**. **B1** goes back. Push the encoder on
Stage's **PRESETS** page, or press **SHIFT** + **B2**, to open the same list.

![Plug-in presets](../images/screens/pluginpresets.png)

A plug-in that keeps its presets in folders (most CLAP plug-ins) lists the
folders first, each with the number of presets in it. Push to open a
folder; **B1** goes back out. A check marks the preset loaded and the
folder it is in. The list opens in the folder of the preset picked last.

![Presets in folders](../images/screens/pluginpresetfolders.png)

LV2 plug-ins list their presets too. An MPC plug-in folder's own preset
files (the `.xpl` files in its `Presets` folder) list after the plug-in's
programs, in a **Presets** folder, or at the top when the plug-in has no
programs of its own. A preset file with the same name as one of the
plug-in's programs is not listed twice. A CLAP plug-in's presets, and an
MPC plug-in's preset files, show a moment
after it loads; until then the page says **LOOKING**. The first time,
Found OS reads every preset file, which takes a while for a plug-in with
thousands. It keeps what it read in `FoundOS/Plugin Data/.cache`, so later
it reads only new or changed files.

The project saves each plug-in's state, so presets and edits come back when
you load the project.

### Your own presets

Save a plug-in track's sound as a preset of your own, and load it in any
project.

1. Set the sound: pick a preset on **PRESETS**, then turn its controls on
   **EDIT**.
2. Press **SHIFT** + **SAMPLE SELECT**. The Name sheet opens as **SAVE
   PRESET** with the plug-in's name. It starts with the name of the preset
   you started from, or the track's name.
3. Type a name and press **B3** (**SAVE**). The screen says "Saved
   U-Jura Brass".

![SAVE PRESET on the Name sheet](../images/screens/presetname.png)

Your presets list first on **PRESETS**, as **U-** and the name, with no
number, in every project that uses the plug-in. Push to load one, as any
preset.

![Your own presets first on PRESETS](../images/screens/pluginpresetsuser.png)

- A preset holds the plug-in's whole sound. The track's name, volume and
  effects are not part of it.
- A name you saved before asks "Replace U-Jura Brass?" first. **B3**
  (**REPLACE**) saves over it, and undo can't bring the old sound back.
  **B1** (**CANCEL**) puts the name back on the Name sheet to change.
  Capitals don't make a new name: "jura brass" saves over Jura Brass, which
  keeps its name.
- Presets live on the card in `FoundOS/Presets`, a folder for each
  plug-in and format (`Ultramaster KR-106 LV2`, `Dexed VST3`), a `.fosp`
  file each. Deleting or reinstalling the plug-in on the Device page leaves
  them. A preset saved from one format of a plug-in loads only in that
  format.
- Found OS can't rename or delete a preset yet. With the card in a
  computer, rename or delete its `.fosp` file; **PRESETS** lists it by its
  file's name the next time it opens.
- On a deep-frozen track (**DEEP FREEZE**) the screen says "Save Preset:
  unfreeze it first", and with no card in, "Save Preset: no card".
- Effect plug-ins in a chain have no Save preset.

![Replace U-Jura Brass?](../images/screens/askpresetreplace.png)

## Drum machine plug-ins

A plug-in track has no **Drums** layout, so a drum machine plug-in plays
as any plug-in does: one note a pad, on Scale or Chromatic. To reach every
voice, set **K3** to Chromatic on **Keys**. With the key on C, pad 1 of
Bank B plays note 36, where the drum rack layout of the MPC and most DAWs
starts, and each pad after it plays the next note.

## Plug-in effects

On an effect chain (see [Effect chains](mixer-and-effects.md#effect-chains)), open the effect
picker and choose the last family, **Plug-ins**. Track, bus, master and
loop chains take plug-ins.

![A plug-in effect on a track chain](../images/screens/rackplugin.png)

Push the encoder on a plug-in effect's slot to open its sheet.
**PRESETS** opens its presets, when it has some. **TRANSPORT** works as
**SHIFT** + **B3** on a plug-in track's Stage. A kit pad's own chain and Knob FX take no
plug-ins.

A plug-in effect that draws its own screen draws under the slots instead (see
[A plug-in's own screen](#a-plug-ins-own-screen)).

![A plug-in effect's sheet](../images/screens/rackpluginsheet.png)

## A plug-in's own screen

Some plug-ins draw their own page on the MPC Sample. Found OS keeps **B1**–**B3**
and draws nothing over the plug-in's knobs: the plug-in shows where a pot sits
until it reaches its value. **K1**–**K3** turn the three parameters it names.

- **On a plug-in track**: on Stage, **B2** goes **PRESETS**, **CARTS** (on
  Dexed), **PANEL** (its page), **EDIT** (Found OS's pages of its parameters). On its page the
  encoder, its push and **−** / **+** are the plug-in's. A page with a list of
  its own (an effect chain inside the plug-in) can take **MUTE** and
  **ERASE** taps too: **MUTE** switches the lit item off or on, **ERASE**
  removes it, and **ERASE** lights while it can. Held with pads, **MUTE**
  still mutes tracks.

![PANEL: a plug-in's own page](../images/screens/stagepluginpanel.png)

- **As an effect**: on a chain the plug-in draws everything under the slots,
  with no cards. Push opens its full page; **B3** or **SHIFT** + push goes
  back. **SHIFT** + **B3** opens the slot's sheet (on any effect).

![A plug-in effect's own strip](../images/screens/rackpluginscreen.png)

![Push: its full page](../images/screens/rackpluginpanel.png)

- Settings > SCREEN > **Plug-in screens** off: Found OS's own pages for every
  plug-in.

Plug-in makers: [Plug-in screens](../PLUGIN_SCREENS.md).

### A screen installed apart from the plug-in

A companion screen gives a VST2 plug-in a page of its own without changing
the plug-in. Copy the screen's folder into `FoundOS/Plugin Screens/` on the
card; the plug-in stays in `FoundOS/Plugins/` as it is.

- It shows on **PANEL** as a plug-in's own screen does, when the plug-in
  has none of its own.
- Found OS checks that the screen is for that plug-in and that every
  parameter it uses is where it expects. When one is not, Found OS shows its
  own pages and says why in `FoundOS/Plugin Screens/problems.txt`.
- A screen that stops working is closed: Found OS's pages come back with a
  notice, and the plug-in plays on.
- Delete the screen's folder to go back to Found OS's pages. Projects never
  need the screen.

Screen makers: [Companion screens](../PLUGIN_COMPANIONS.md).

## Neural Amp Modeler

Found OS's own amp sim is the **Amp sim** effect in the Dirt family. For amp
and pedal captures, the Neural Amp Modeler plug-in can be added on its own.
It plays amp and pedal captures (`.nam` files) with a cab
IR. Its MPC Sample build is a free download:
[Neural Amp Modeler](https://github.com/keremimo/mpc-vst-neural-amp-modeler/releases/latest).
From the release, download `NeuralAmpModeler-<version>-mpc-sample.zip` and
copy it into `FoundOS/Plugins`. The next time the plug-in picker opens,
Found OS unzips it into the `Neural Amp Modeler` folder. Put the files it plays in
`FoundOS/Plugin Data/Neural Amp Modeler`:

- `Models`: `.nam` captures, in folders if you like.
- `IRs`: cab impulse responses (`.wav`).

Found OS makes both folders the first time the plug-in opens. Files added
later show the next time it opens.

Load it as a plug-in effect on a track chain. Its first row is **Model**,
**Cab** and **Output**; turn **K1** or **K2** to pick a file. The second row
is **Bass**, **Middle** and **Treble**. **Slim** sets the size an A2 capture
plays at: 0 (lite) runs in about a sixth of a block on the MPC, full costs
about four times that. Found OS leaves it as you set it. A cab IR longer than
8192 samples is cut there.

The TONE3000 plug-in plays its amp captures at the size its preset or the
saved project gives, lite or full. Full takes about three times the
processor of lite and can crackle. TONE3000 reads its presets from
`.config/TONE3000/Presets` in `FoundOS/Plugin Data`.

## Plugin Data

Plug-ins save their settings and presets in `FoundOS/Plugin Data` on the
card, laid out as a Linux home folder. Most use a hidden `.config` folder
there. On a Mac, press Cmd-Shift-. in Finder to show it.

## Latency and sample rate

Found OS compensates for plug-in latency: tracks, buses and sequenced MIDI
out are delayed to line up with the slowest path. MIDI you play goes out at
once. Settings' **AUDIO** page shows
the compensation (**PDC**). Open MPC plug-ins run at 44.1 kHz. At 48 or 96
kHz Found OS converts their audio, so they play in tune at any rate.

---

Previous: [Kits and sampling](kits-and-sampling.md) · [Contents](../GUIDE.md) · Next: [Instrument and MIDI tracks](instrument-and-midi-tracks.md)
