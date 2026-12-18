// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include <optional>

// Melodee's one-shot host tools, for build checks and design review. None
// opens the MPC's audio, display or control surface.
//   --melodee-preview DIR [PAGE...]  draws pages to DIR/<page>.png at 320 x 240
//                                    and DIR/<page>@2x.png at the boards' 640 x 480.
//                                    Pages: stage keys sounds edit soundmap mod touch mix steps roll
//                                    notesheet motion scenes seqsheet seqblank seqcopy seqownkey
//                                    newprojectsheet overview overviewhalf overviewempty
//                                    overviewlong song songzoom
//                                    songclip songshift length rack sends bus fxpick
//                                    pads samples trim chop levels record
//                                    project filesheet tempo arp chord capture
//                                    pad play envelope filter follow cloud shift exit
//                                    Fails when text is drawn under 11 px, wider than
//                                    its box, or a header's two sides meet.
//   --melodee-sound FILE.wav         plays the starting project for two bars and
//                                    checks it sounds and stays inside full scale
//   --self-test FILE.wav             the same check, under the name device.py and
//                                    the SD boot run before leaving the stock app
//   --melodee-boot DIR               draws the boot animation to DIR/boot-NNN.png, 30 a second
//   --melodee-boot DIR MS,MS...      (Found OS) the boot intro's frames at those milliseconds, DIR/boot-at-MS.png
//   --melodee-bench ROUNDS [PAGE...] times drawing each page, ROUNDS draws apiece
//   --melodee-dsp-bench [KEY=VALUE...] a busy project rendered a block a period at real-time priority, with
//                                    the render workers: block times and CPU (src/melodee/dsp_bench.cpp)
//   --melodee-print-spike MODE [KEY=VALUE...] freeze plan F0: a track rendered by a second engine host
//                                    (equal, speed, plugin, stream; src/melodee/print_spike.cpp)
//   --mpc-import FILE.xpj|.xpm|.xty  reads an MPC Sample project or an MPC program and prints what came across
//   --mpc-install FILE.xpn DIR       installs an MPC expansion into DIR/<its title>
//   --instrument-read FILE           reads an .sfz, .xpm, .xty or .exs as the sample library does
//   --mpc-track PROGRAM.xpm FILE.xty writes MPC 3's track file of a keygroup program in "<name>_[TrackData]" beside it
//                                    and prints its zones, their samples found
//   --melodee-monkey [SEED COUNT MOVES]  random presses, holds and releases of every control
//                                    (src/melodee/monkey.cpp); fails when a layer, a note, a
//                                    held step or pattern outlives the hand that held it
//   --melodee-render-check           Found OS: the Render layout through the shell (src/melodee/render_check.cpp):
//                                    a press, a strum, a release, Seq Record and what stops its notes
//   --melodee-instrument-check       Found OS: one note a pad on a keygroup or plug-in track, PAD BANK's octaves,
//                                    an old project's chords as Scale, the Sample track (src/melodee/instrument_check.cpp)
//   --melodee-project-check          Found OS: the Project page's B1 SAVE and SHIFT + B1 SAVE AS onto a project store
//                                    in a folder of its own, and status's melodee_unsaved (src/melodee/project_check.cpp)
//   --melodee-generate-check         Found OS 0.9: the Generate layout on a kit through the shell, listening to the
//                                    engine: LAYOUT, GENERATE's controls, punch-ins, KEEP, PRINT, a take, Freeze, the file
//                                    (src/melodee/generate_check.cpp)
//   --melodee-sequence-check         Found OS 0.10: a sequence owns its notes, through the shell: a new project's home
//                                    values, a blank sequence, Double and Half Seq and K1 BARS on every track, a pick
//                                    waiting for the end, a sequence's key and tempo, COPY, Recall (src/melodee/sequence_check.cpp)
//   --sequence-convert IN OUT        Found OS 0.10: an older project converted as opening it does, checked (nothing
//                                    lost, each sequence playing what it did, the song the same) and written to
//                                    OUT, a new file; IN is never written (src/melodee/sequence_convert.cpp)
//   --sequence-play FILE             Found OS 0.10: a saved project played through the shell's buttons, SEQ 2 then
//                                    SEQ 1, bar by bar what each track plays (src/melodee/sequence_play.cpp)
//   --melodee-overview-check         Found OS 0.10: the Mixer's OVERVIEW through the shell: the page at power-on, after a
//                                    project opens and after START; the hold + / hold - ladder; the pads, PAD BANK, the
//                                    knobs, B1-B3; its cells against pattern_holds (src/melodee/overview_check.cpp)
//   --melodee-kit-check              Found OS 0.9.1: Drum and Sample kits through the shell: the kind in the file, each
//                                    kind's browser and a kit loaded whole, the kit's Stage, held SAMPLE, the held punch-ins
//                                    (src/melodee/kit_check.cpp)
//   --melodee-padfx-check            Found OS 0.9.2: Pad FX's TIME and TONE through the shell: pad pressure never touching
//                                    a punch-in, the banks, settings and kept punches through the file, an older project,
//                                    every string fitting (src/melodee/padfx_check.cpp); --melodee-padfx-table their knobs
//   --melodee-song-check             Found OS 0.10.10: the Song as blocks through the shell, listening to the engine: each
//                                    control and its undo, the lanes laid out from the blocks, every note heard in its
//                                    block at its tempo, the file, an older song read as blocks or opened empty with the
//                                    original kept (src/melodee/song_check.cpp)
//   --melodee-chop-check             Found OS 0.10.10: chops kept in the project: a WAV chopped before read once, chopped
//                                    again and saved, the WAV's SHA-256 unchanged, the chop back from the project, an MPC 3
//                                    export's copy given it (src/melodee/chop_check.cpp)
//   --melodee-template-check         Found OS 0.10.32: the track template (a new project's 14 named, empty tracks, their
//                                    types, Clear Track), the plug-in and keygroup swap, the Export wheel and 24-bit
//                                    stems (src/melodee/template_check.cpp)
//   --melodee-key-check              Found OS 0.10.33: a sample's key (roadmap item 8): names read, the move rule, TUNE's
//                                    line, SHIFT row, KEY and BPM and press through the shell, takes' folder and number,
//                                    TIME ZONE, names filled in, a renamed take found, the file's SKEY (src/melodee/key_check.cpp)
//   --melodee-fix-check              Found OS 0.10.24: Fix on Roll through the shell: K3 PITCH in the key and SHIFT + K3
//                                    SEMITONE, marked notes, a kit's CHANCE, CHANCE on the TRIG row, notes heard, Follow's
//                                    key, the catch, the page drawn (src/melodee/fix_check.cpp)
//   --melodee-preset-check CARD PLUGIN...  Found OS 0.10.43: a plug-in track's sound saved as a U- preset into
//                                    CARD/FoundOS/Presets and loaded back, through the rack, the engine host and the
//                                    shell, on each plug-in: the file, its state, its row, a name in use, the sound
//                                    as saved, and a U- load under a held chord against a factory one
//                                    (src/melodee/preset_check.cpp; MELODEE_PRESET_PROBE=1: only whether the
//                                    plug-in's own preset pick repeats)
// Returns the exit code, or nothing when argv names neither.
namespace melodee {
std::optional<int> run_tool(int argc, char** argv);
int monkey(unsigned first, unsigned seeds, unsigned moves); // --melodee-monkey: seeds first.., the failures' moves printed
int dsp_bench(int argc, char** argv); // --melodee-dsp-bench
int print_spike(int argc, char** argv); // --melodee-print-spike
int preset_check(int argc, char** argv); // --melodee-preset-check (Found OS 0.10.43, src/melodee/preset_check.cpp)
int render_check(); // --melodee-render-check (Found OS)
int instrument_check(); // --melodee-instrument-check (Found OS)
int project_check(); // --melodee-project-check (Found OS)
int generate_check(); // --melodee-generate-check (Found OS 0.9)
int sequence_check(); // --melodee-sequence-check (Found OS 0.10)
int sequence_convert(const char* in, const char* out); // --sequence-convert IN OUT (Found OS 0.10)
int sequence_play(const char* path); // --sequence-play FILE (Found OS 0.10)
int overview_check(); // --melodee-overview-check (Found OS 0.10)
int song_check(); // --melodee-song-check (Found OS 0.10.10)
int chop_check(); // --melodee-chop-check (Found OS 0.10.10)
int template_check(); // --melodee-template-check (Found OS 0.10.32)
int key_check(); // --melodee-key-check (Found OS 0.10.33)
int fix_check(); // --melodee-fix-check (Found OS 0.10.24)
int kit_check(); // --melodee-kit-check (Found OS 0.9.1)
int padfx_check(); // --melodee-padfx-check (Found OS 0.9.2)
int padfx_table(); // --melodee-padfx-table (Found OS 0.9.2)
}
