# Coming from the stock MPC Sample

Previous: [Overview](overview.md) · [Contents](../GUIDE.md) · Next: [Basics](basics.md)

Found OS keeps the MPC Sample's printed controls. If you know the stock app,
most of what you do still works. This chapter lists what is the same, what
is different, and how to change your habits.

Found OS starts on **Full**, which shows every page. **Basic** shows the
stock app's pages plus tracks, plug-ins, the mixer and Song (see
[Basic and Full](settings.md#basic-and-full)).

## What stays the same

- The printed button names keep their meaning: **CHOP** chops, **SAMPLE
  RECORD** records a sample, **SAMPLE SELECT** opens the browser, **NOTE
  REPEAT** repeats, **16 LEVELS** spreads a pad over all 16 pads, **MUTE**
  mutes, **LOOP** loops the current pad.
- The printed **SHIFT** jobs work as on the stock app, but one:
  **SHIFT** + **SAMPLE** opens Input Config, **SHIFT** + **ERASE** copies, **SHIFT** + **PAD FX** opens Flex Beat, **SHIFT** +
  **CHOP** sets Note On, **SHIFT** + **LOOP** reverses the pad, **SHIFT** +
  **16 LEVELS** sets the type, **SHIFT** + **TAP TEMPO** sets the metronome,
  **SHIFT** + **PLAY** continues, **SHIFT** + **−** / **+** undo and redo.
  The one that differs: **SHIFT** + **SEQ**, printed STEP EDIT, opens the
  mixer's [Overview](mixer-and-effects.md#overview) (press it again to go
  back). Step Edit is pad 7 on the Menu's **GO**, and Roll writes a note
  at a step too.
- The **SHIFT** + pad jobs printed under the pads work as on the stock app.
  The one change is **Pad 8**: it opens Settings, and MIDI Config is one of
  its pages.
- A kit has 128 pads in 8 banks (A–H). Press **PAD BANK** for the next bank
  and **SHIFT** + **PAD BANK** for the previous one.
- A kit's pad pages are the stock Sample mode pages: Trim, Tune, Amp Env,
  Play (here **PLAYBACK**), Mix, Filter and Filt Env. The knobs do the same
  jobs. On Stage they are grouped as on a keygroup track: Trim on **B1**;
  Tune, Amp Env, Filter and Filt Env on **B2**; Playback, Mix and the
  track's **FX** on **B3**.
- A track's type is kept: a **Drum** track loads MPC kits whole, a
  **Sample** track builds banks of samples (see
  [Drum and Sample tracks](kits-and-sampling.md#drum-and-sample-tracks)). A
  plug-in track and a keygroup track can swap (see
  [Swap a plug-in and a keygroup](instrument-and-midi-tracks.md#swap-a-plug-in-and-a-keygroup)).
- MPC kits keep their pad colors.
- Hold **SAMPLE** and press a pad to play and select that pad, so you can
  tune it by ear while the Pads page is open. On Step Edit and Roll it is
  selected without playing.
- **SEQ RECORD** and **PLAY** record into the sequence. **ERASE** + pad erases
  a pad
  or its notes, as on the stock app. **ERASE** + **SEQ RECORD** erases the
  selected pad's notes, and asks first in the stock app's words.
- **SHIFT** + **Pad 12** opens Song. **SHIFT** + **Pad 16** opens Project.
- Press **STOP** twice quickly (within half a second) to cut every sound,
  as on the Live 3: everything fades out in 10 ms, release and effect tails,
  plug-ins and the Looper's loops included. One press while stopped, or
  **SHIFT** + **STOP**, only lets the notes go, and their tails ring on.
- Hold **TAP TEMPO** and turn the encoder to set the tempo. Held without a
  turn, it opens the Tempo page.
- Push the encoder to move to the next knob card. Found OS adds one thing to
  the encoder: hold it to open the Menu (see [The Menu](basics.md#the-menu)).
- The project saves in the background. On **Project** (**SHIFT** +
  **Pad 16**), **B1** (**SAVE**) saves it at once and **SHIFT** + **B1**
  (**SAVE AS**) saves it under a new name.
- Knob FX, Pad FX, Flex Beat and the master compressor work as on the stock
  app, with the stock effects in the stock order.
- The level meters light at the stock app's levels.

## What is different

| On the stock app | In Found OS |
| --- | --- |
| A project is one kit. | A project has 16 tracks. Each track can be a kit, a sample chopped across the pads, a keygroup, a plug-in instrument or an audio track. A new project has none: it opens on the mixer's overview, where a pad gives a track its type. To start with the MPC's factory kit on track 1, press **B3** (**NEW**) on the Project page, then **B2** (**KIT**). |
| **PAD BANK** held + Pads 1–8 jumps to bank A–H. | **PAD BANK** held + pad selects track 1–16. To jump banks, hold **PAD BANK** and turn the encoder or press **−** / **+**. |
| **SAMPLE** opens Sample mode. | **SAMPLE** opens **Stage**, the selected track's sound pages, from any page. On a kit, Stage has the Sample mode pages. On Stage, **SAMPLE** goes back to **B1**'s first page. Hold **SAMPLE** to see the track's pads: **Pads** on a kit, **Keys** on an instrument. |
| In Sequence mode the pads select sequences. | The same: **SEQ** opens **Sequences**, and a pad picks a sequence, which plays when the one playing ends. **B2** and **B3** open **Roll** and **Motion**. Hold **SEQ** on any page and the pads are the sequences there too. |
| A sequence plays every pad of the kit. | A sequence holds the notes of all 16 tracks, with one length and one tempo, as on the old MPCs. 128 sequences, in banks A–H. Copy one with **SHIFT** + **ERASE** and edit the copy, or start a blank one: an empty pad is 4 bars at the project's tempo. |
| Song mode is a list of sequences. | The same: **Song** is a list of blocks, each a sequence and how many times it plays (**×1** to **×10**). A stock project's song opens as blocks, one a step. |
| Projects are on the internal drive. | Found OS's projects are on the card in `FoundOS/Projects`. On the project list, **B2** (**INTERNAL**) shows the internal drive. Stock projects open as copies (see [MPC Sample projects](projects-and-files.md#mpc-sample-projects)). |
| **SHIFT** + **KNOB FX** (FX Select) picks pad effects. | **SHIFT** + **KNOB FX** opens the effect chains: Track, Bus, Master and, on a kit, Pad. |
| **SHIFT** + **SEQ RECORD** brings the last loop into the sequence. | The same: **SHIFT** + **SEQ RECORD** (Recall) puts the last phrase you played into the sequence in hand, on each track that played, as if recorded. |
| **SAMPLE RECORD** records a sample. | On a kit, the same. On a keygroup, plug-in or MIDI track, **SAMPLE RECORD** opens the **FREEZE** sheet, which freezes the track to audio (see [Freeze a track](tracks.md#freeze-a-track)). On an audio track it opens the track's **INPUT**. |
| No looper. | Press **LOOP** and **16 LEVELS** together to open the **Looper** (in Full). |
| No mixer. | Press **SHIFT** + **SEQ**, or **PAD FX** and **KNOB FX** together, to open the [mixer](mixer-and-effects.md#the-mixer): every track, submix, bus, the input and the master, with sends, effects, EQ and a compressor. |
| Power off with **POWER**. | A short press of **POWER** opens the Exit screen: stay, power off, or go back to the stock app. |

![Stage on a kit: AMP ENV, as in Sample mode](../images/screens/stagekitampenv.png)

## Change your habits

These are the actions stock users look for first.

1. **Pick a track before you play.** The pads play the selected track. Hold
   **PAD BANK** and press a pad to choose one. The header shows the selected
   track on the right.
2. **Make a kit and use it as before.** In a new project, track 1 shows the
   track types: push the encoder on **Drum**, then on a source. **SAMPLE
   SELECT**, **SAMPLE**, **CHOP**, **SAMPLE RECORD** and **16 LEVELS** work on
   the kit as on the stock app.
3. **Tap SEQ to open Sequences, hold it to switch from anywhere.** A tap of
   **SEQ** opens **Sequences** (or Roll or Motion, if one of them was open
   last on the track). Holding **SEQ** shows the same picture over any page,
   and the pads are the sequences. A sequence you pick plays when the one
   playing ends, or at once when stopped.

   ![SEQ held over Roll](../images/screens/seqsheet.png)

4. **Use SHIFT + encoder push to go back.** Found OS's pages open from each
   other. **SHIFT** + push goes back one page. **B1** is BACK or CANCEL on
   every sheet. A page you opened with a **SHIFT** + pad job closes when you
   press that job again.
5. **Open your stock projects.** On the Project page, press **B2** (**OPEN**).
   Press **B2** (**INTERNAL**) for the projects on the internal drive, or
   open the **MPC Sample** folder for stock projects on the card.

---

Previous: [Overview](overview.md) · [Contents](../GUIDE.md) · Next: [Basics](basics.md)
