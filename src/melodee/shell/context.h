// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/engine/command.h"
#include "melodee/model/sound_file.h"
#include "melodee/engine/effect_info.h"
#include "melodee/engine/engine_info.h"
#include "melodee/model/pad_params.h"
#include "melodee/model/project.h"
#include "melodee/model/project_file.h"
#include "melodee/model/generators.h"
#include "melodee/plugin/plugin_screen.h"
#include "melodee/shell/auto_sample.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/capture_ring.h"
#include "melodee/shell/history.h"
#include "melodee/shell/note_preview.h"
#include "melodee/shell/page_stack.h"
#include "melodee/shell/undo_scope.h"
#include "melodee/shell/ui_state.h"
#include "melodee/shell/usage_log.h"
#include <array>
#include <atomic>
#include <bitset>
#include <vector>
#include <memory>
#include <cstdint>
#include <functional>
#include <string>

// What a page's controls may do, on the MIDI thread: change the project and
// the UI state, and send the matching Commands to the audio thread. Each
// method keeps the model and the audio mirror in step.
namespace melodee {

class EngineHost;
class PluginRack;
class PrintEngine;
class AudioTracks;
struct PluginFile;
class SampleLibrary;
struct FrameView;
class ProjectStore;
class InputRoute;
struct CardLink;
struct LoadedSample;
class RenderPads; // Found OS: the Render layout (shell/render_pads.h)
class GenerateSource; // Found OS 0.9: the Generate layout (shell/generate_source.h)
namespace render { struct Settings; struct Grid; struct PadChord; }

class Context {
public:
    Context(Project& project, PatternBank& patterns, UiState& ui, EngineHost& host)
        : project(project), patterns(patterns), ui(ui), host(host) { edits.gate = &Context::edit_gate; edits.gate_owner = this; edits.clock = &now; }
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;
    Project& project;
    PatternBank& patterns;
    UiState& ui;
    // Seq Record into the song (song_tick()): the punch being written (its sixteenth, -1 none), and the block it started in
    // (Found OS 0.10.21: it is kept with that block, punch_block_bar its first bar; -1 none).
    int recording_punch = -1;
    SongPunch punch_take {};
    int punch_block = -1;
    unsigned punch_block_bar = 0;
    void begin_punch(unsigned kind, uint8_t target, uint8_t depth);
    void end_punch();
    unsigned song_sixteenth() const;                   // where the song is, in sixteenths
    // While Seq Record is on: the edit the take becomes in the history when it goes off.
    std::unique_ptr<Edit> take_edit;
    // Notes the take wrote that are still held: their length is what was played.
    struct Held { int32_t key = -1; uint8_t track = 0, pattern = 0; uint32_t tick = 0, since = 0; };
    // Found OS: room for Render's chords, up to six notes on each of sixteen pads (it held 16).
    std::array<Held, 128> held_notes {};
    int take_track = -1, take_pattern = -1;
    bool in_take(unsigned t, unsigned p) const { return take_edit && take_track == int(t) && take_pattern == int(p); } // Seq Record on this pattern
    // Free length (shell/free_length.h): the take growing its pattern a bar at a time (track -1: none); whether the
    // audio thread counts it from its own bar yet, where it was last seen, and whether it reached 128 bars.
    struct FreeTake { int track = -1, pattern = -1; bool rebased = false, full = false; uint32_t seen = 0; };
    FreeTake free_take;
    void start_free(unsigned t, unsigned p, bool song); // a take on an empty Free pattern begins
    void end_free();                                    // and ends: the pattern's length, as played
    void free_tick();                                   // often: it grows; K1's card
    void set_free();                                    // K1 below 1 bar: Free again
    void stop_growing(unsigned t, unsigned p);          // a length set by hand ends the growing
    bool played_song = false; // the last Play was the song's
    EngineHost& host;
    uint32_t now = 0; // ms, set for each control
    // CLOCK_MONOTONIC ns the control or MIDI message being handled came in (its receive stamp; 0: none, a timer's
    // or a remote press): its notes play a block after that frame (EngineHost::send_at) and Seq Record places
    // them where they were heard.
    uint64_t hit_ns = 0;

    Track& track() { return project.tracks[ui.track % track_count]; }
    Pattern& pattern() { return patterns.at[ui.track % track_count][track().pattern % pattern_count]; }

    void send(const Command& command);
    // Pages
    void open(PageId page);
    void back();
    void select_track(unsigned track);
    // Stage (pages/stage_page.cpp): PRESET's sound turned to `at` (its place in sound_list()), loading once the
    // turning has stopped stage_preset_ms; stage_tick() loads it then. Push on an empty track: it becomes what
    // the page in view says (SYNTH, KIT, MIDI).
    void preset_turn(int at);
    void plugin_preset_turn(int delta); // Stage PRESETS on a PLUGIN track: the next preset, loaded as preset_turn's
    void stage_tick(uint32_t at); // often (ms); UINT32_MAX loads a waiting sound now
    void stage_new();
    // Sound
    void play_pad(unsigned pad, uint8_t velocity, bool down); // the selected track, through its layout
    void stop_trim_pad(); // Found OS 0.10.42: TRIM's point in focus moved; what the pad in hand plays stops
    void note(unsigned track, int key, int velocity);         // velocity 0: off
    void set_param(unsigned track, int id, int value);
    void load_sound(unsigned track, EngineKind kind, unsigned sound);
    void audition(int sound);                                 // -1: back to the loaded sound
    void apply(const Binding& binding, int value);            // a pot's new value
    void set_route(unsigned route, const ModRoute& value);   // the selected track's mod matrix
    void pressure(unsigned pad, uint8_t value);             // poly aftertouch from a held pad
    // Punch: a pad of the Punch page (hold to punch), Push with it held to
    // lock it on (Push again unlocks).
    // Pad FX (parity phase 7b, shell/pad_fx.cpp): four at once, B1 latch. Found OS 0.9.2: TIME and TONE, each punch-in
    // its own K1-K3; pad pressure never touches one (Worn PK, 2026-11-29).
    void punch_pad(unsigned pad, bool down);
    void latch_punch();                                     // B1 (or Push): the punch last pressed latched, or let go
    void punch_release(bool latched_too = false);           // let go of every punch a pad holds (and the latched ones)
    bool punch_pressure(unsigned pad, uint8_t value) const; // the pad is a held punch-in's: its pressure goes nowhere
    void set_punch_target(unsigned target);                 // 0 the master, 1 the selected track (everything lets go)
    void step_punch_bank(int way);                          // GENERATE (a Generate kit), TIME, TONE
    void toggle_punch_quantize();                           // Shift + B3: punch-ins on the next 16th while playing, or at once
    void set_pad_fx_param(unsigned slot, unsigned param, int value); // punch-in `slot` (0..23)'s K1-K3
    void punch_wheel(int way);                              // the wheel: another punch-in's cards, none played
    void sync_live();                                       // the newest four engaged punches into the live slots
    // pad-fx C (round 2): the punches heard as spans (ui.spans), each from where it starts (the next 16th, quantized) to
    // where it let go, with the settings it played with last; B3 KEEP lays the last pass's into the selected
    // track's pattern, where they fell (one undo), and Erase + KEEP, once B3 says so, takes the kept ones out.
    void open_span(int kind, uint8_t depth, uint32_t grid = 0); // grid: ticks it starts on (0: the next 16th, as set)
    void close_span(int kind);
    void keep_punches();
    void erase_punches();
    void erase_kept_punch(unsigned pad); // Erase + pad: that pad's punch out of the pattern wherever it is kept (one undo)
    uint8_t punch_target_now() const;
    void flex_pad(unsigned pad);                            // Flex Beat: pad 1 Empty, 2-16 its effects
    void set_flex(unsigned what, int value);                // as Command::FlexBeat's index: 1 mode, 2 mix, 3 quantize
    void change_setting(unsigned row, int way);             // one step along a Settings row, kept on the card
    void set_look(unsigned row, unsigned value);            // Settings' Palette or Font row to one value, kept on the card
    void set_setting(unsigned row, unsigned value);         // K1 on a Settings row: its value as a list (a row that reopens the audio
                                                            // device or the camera waits for the knob to rest, record_tick)
    void toggle_favourite();                                // the sound under the Sounds cursor, else the loaded one
    // The Name sheet: what is named, its first text and how long it may be.
    void open_name(NameTarget target, const std::string& initial, unsigned limit, bool capitals);
    void finish_name();                                     // Done: the name goes where it was asked for
    void cancel_name() { ui.name.target = NameTarget::None; }
    void name_project(bool as_new);                         // Save (no file yet) or Save as new: a name first
    void rename_project(const std::string& path, const std::string& name); // Rename on the file sheet
    void name_marker(unsigned bar);                         // Shift + Push on a marker
    void save_sound();                                      // Shift + Sample Select away from Sounds, synth tracks
    // Found OS 0.10.43: Shift + Sample Select on a plug-in track: its sound as a U- preset (plugin/user_presets.h).
    // save_plugin_preset() opens the Name sheet; save_preset_named() saves, asking first over a name in use;
    // preset_ask_answered() the question's answer (B3 REPLACE, else the name back on the sheet); presets_saved_tick()
    // each save's outcome as a notice, its row kept with the project.
    void save_plugin_preset();
    void save_preset_named(const std::string& name);
    void preset_ask_answered(bool replace);
    void presets_saved_tick();
    std::string preset_pending;                             // the name asked about (Ask::ReplacePreset)
    // Found OS 0.10.44: CARTS on a plug-in track's Stage (plugin/carts.h, shell/plugin_jobs.cpp). carts_arrive() as
    // the page opens: the cart loaded last's folder and row, the files read again; carts_seen() calls it once each time
    // CARTS is come to, however (each tick, and before the keys below); cart_turn() the encoder; cart_push() opens a
    // folder or loads a cart (a frozen track asks first); carts_up() SHIFT + push, up a folder (false at the top: Back).
    void carts_arrive();
    void carts_seen();
    void cart_turn(int delta);
    void cart_push();
    bool carts_up();
    uint8_t preset_pending_entry = no_plugin;
    void save_sample();                                     // Shift + Sample Select on a kit: the Name sheet for Save Sample
    void save_bank();                                       // Shift + Sample Select on Samples: the Name sheet for Save Bank
    std::string name_path;                                  // Rename: the file being renamed
    unsigned name_bar = 0;                                  // Marker: its bar
    // Sounds of one's own on the card, copied in by the shell; the k-th of an engine's.
    std::vector<UserSound> user_sounds;
    const UserSound* user_sound(EngineKind engine, unsigned k) const;
    unsigned user_sound_count(EngineKind engine) const;
    // Seq Record while the song plays: the punch being written ends when it stops (Found OS 0.10.21: the punches go to
    // the blocks they start in; Melodee's launches written as clips went with its clip-lane page).
    void song_tick();                                       // MIDI thread, often: follows the song's bar
    void send_song(const Song& song); // a song to the audio thread (sync_song sends the project's)
    // Shift's second jobs.
    void double_length();     // Shift + Pad 3 (Double Seq): the sequence in hand twice as long on every track, its notes twice (Settings' Empty: the new bars empty); one undo
    void half_length();       // Shift + Pad 2 (Half Seq): the first half only, on every track; one undo
    void half_speed();        // Shift + Pad 6: every note twice as far apart (what falls past the end goes)
    void double_speed();      // Shift + Pad 7: every note half as far apart
    void time_correct();      // Time Correct's B3: the chosen notes onto Q, swung and shifted; one undo
    void toggle_reverse();    // Shift + Loop: the last pad's reverse
    // Sample Mode jobs on the last pad hit (parity phase 4, shell/sample_mode.cpp).
    void toggle_loop();       // Loop
    void toggle_note_on();    // Shift + Chop: Note On (Gate) or One shot
    void toggle_loop_lock();  // Shift + B1 on Trim: the loop point back on the start, or free
    void normalize();         // Shift + B2 on Trim: the region's loudest point to 0 dB, one undo
    void keep_chop();         // Chop's slices as its sample's chop, the project's own (Found OS 0.10.10: never into the WAV): before its region changes or a save
    unsigned free_unused_samples(); // roadmap P3, as the project is saved: slots nothing uses any more freed; how many
    std::array<bool, sample_slots> samples_held(bool with_undo) const; // Found OS 0.10.35: the slots held (pads, files being made, Chop; and undo)
    bool restore_chop();      // the sample's chop (the project's own: its WAV's slices as first read, or changed here), whatever the pad's region; false: none
    void layer_load();        // Shift + B1 on Layers (roadmap P3): Samples, its Push onto the layer in hand
    void layer_clear();       // Shift + B2 on Layers: the layer in hand (2-4) taken off the pad
    void load_layer(const std::string& path, const std::string& name); // Push on Samples opened by layer_load()
    void toggle_warp_mode();  // Shift + Pad 15: Warp by Time stretch or Pitch (the kit's Follow how)
    void set_recording(bool on); // a take begins; when it ends it goes into the history
    void seq_record();           // Seq Record: stopped, arm (Play starts the take); playing, record at once; recording, stop recording
    void sync_punches();
    // Mix
    void set_mute(unsigned track, bool on);
    void set_solo(unsigned track, bool on);
    // The mixer's channels by strip number (shell/mixer_channels.h): a track's, a submix's or (mute only) a bus's.
    void set_channel_mute(unsigned strip, bool on);
    void set_channel_solo(unsigned strip, bool on);
    // The mixer's channel in hand's effect chain page (Shift + Knob FX there; Push on its FX block's plus with
    // `picker`: the picker open on the chain's free slot). The input's: Input Config, it has no chain.
    void open_mixer_chain(bool picker);
    // The effect picker closed (an effect added, a plug-in picked or backed out of): from the mixer's plus, the mixer.
    void picker_done();
    void stage_fx_back(); // Found OS 0.8.6: the TRACK FX page Stage's FX opened, back to that
    // Steps
    void set_step(unsigned track, unsigned step, const Step& value);
    // The pattern's notes changed in the model: the audio thread gets a copy to play.
    void sync_pattern(unsigned track, unsigned pattern);
    void free_retired();           // pattern copies the audio thread is done with
    // Motion: a pot move while recording and playing (`lane` as in
    // bindings.h: a parameter, or a kit pad's value on one pad); Erase + pot
    // on Motion, once B3 says so (one undo).
    void record_motion(int lane, int value);
    void record_pad_motion(PadParam which, int value);
    void clear_lane(int lane);
    // Roadmap P1: Motion is each pattern's own. A pot turned with a step (Steps) or a note (Roll, a pad held on it)
    // held writes a lock there: `lane` holds `value` from `tick` for `hold` ticks. Recorded moves reach the audio
    // thread at most every motion_sync_ms (a pattern copy each), flush_motion() sending the last when it is due.
    void write_lock(int lane, uint32_t tick, uint16_t hold, int value);
    // Erase + pot on a lock card (Binding::Kind::Lock): that lane's lock on the held step or note (or the caret's step
    // on LOCK) out, its notes kept, in the same undo step as a turn. False when it held none ("No lock on ..." when
    // `say_none`).
    bool clear_lock(const Binding& b, bool say_none);
    void sync_motion(unsigned track, unsigned pattern);
    void flush_motion();
    void take_arp_notes(); // Seq Record: the arp's (Note Repeat's) notes as they played, into their patterns
    // A feel value (roadmap P1, Binding::Kind FeelStrength .. GrooveAmount) of the selected track's pattern playing,
    // heard at once: the audio thread gets its notes as they now play (shell/feel_jobs.cpp).
    void set_feel(Binding::Kind kind, int value);
    // Generators (roadmap P1, shell/generator_jobs.cpp): Steps' EUCLID row on the last pad's lane. (VARY is cut, Found
    // OS 0.10: Worn PK, 2026-11-29, "Cut VARY, keep Recall".)
    void set_euclid(Binding::Kind kind, int value);
    // A track's playback speed (roadmap P1, model/pattern.h speeds): its patterns sent again, scaled (shell/feel_jobs.cpp).
    void set_speed(unsigned track, int speed);
    static constexpr uint32_t motion_sync_ms = 40;
    int motion_waiting = -1;  // track << 8 | pattern whose recorded motion the audio thread has not had yet
    uint32_t motion_synced = 0;
    // Undo and redo (Shift + Minus / Plus): pad deletes and copies, takes,
    // and pattern edits made through edit_pattern() go into the one history.
    History edits;
    Edit begin_edit(const char* what, unsigned t, int p, bool song); // what may change, as it is now
    void commit_edit(Edit&& edit);                                    // as it is after; kept if anything changed
    void apply_edit(const Edit& edit, bool after);
    void swap_plugin(Edit& edit, bool after); // a plug-in replaced, undone or done again (shell/plugin_jobs.cpp)
    void restore_song(const Song& value);
    void restore_motion(const TrackMotion& value); // a track's patterns' motion as it was (an effect moved or removed)
    TrackMotion track_motion(unsigned track) const;
    void undo();
    void redo();
    // Parity phase 10 (shell/undo_scope.cpp): a pot's turns are one step per control, closed by another control, any
    // press, or gesture_quiet_ms still; a press on a page is one step of what the page edits (PageEdit).
    struct Gesture { std::unique_ptr<Edit> edit; UndoScope scope; uint32_t key = 0, last = 0; };
    Gesture gesture;
    void touch_gesture(const Binding& binding);  // before a pot changes a value
    void touch_scope(const UndoScope& scope, uint32_t key); // the same for a control with no card (the fader's nudge)
    void close_gesture();                         // the open gesture kept, if it changed anything
    // Roll R0: a pad held on Roll, Steps or Step Edit is one step of the pattern from press to release; the
    // wheel, pots, fader and buttons used meanwhile on the same pattern are part of it. Undo while it is
    // held keeps it first, so the note just written is what goes.
    struct Hold { std::unique_ptr<Edit> edit; UndoScope scope; unsigned pad = 0, pushes = 0; };
    Hold hold;
    void open_hold(unsigned pad);                 // before a pad's press
    void close_hold(unsigned pad);                // after its release: kept, if it changed anything
    bool held(const UndoScope& scope) const { return hold.edit && hold.scope == scope; }
    std::unique_ptr<Edit> scope_edit(const UndoScope& scope, const std::string& what); // what may change, as it is now
    bool finish_scope(Edit& edit);                // as it is after; false when nothing changed
    void restore_mix(const MixState& value);
    void restore_sound(unsigned track, const SoundState& value);
    void restore_master(const MasterState& value);
    void restore_chain(unsigned chain, const Chain& value);
    void restore_chop(const ChopState& value);
    void notice(const std::string& text);                    // a word over the header for a moment
    void delete_pad(unsigned kit);                           // Erase + pad on a kit, stopped: the pad empty
    void close_pad_gap(unsigned kit);                        // Erase + an empty pad, stopped: the pads after it down one, through its bank and the next
    void erase_pad_notes(unsigned kit);                      // recording, stopped: its notes out of the pattern, one edit
    // Erase + pad on a kit while playing, as on the MPC: the pad's notes go as the playhead passes them, only while
    // both are held (shell/erase_copy.cpp). Every pad held at once, and the whole hold, is one undo (or part of a take).
    struct LiveErase { std::unique_ptr<Edit> edit; std::array<int16_t, 16> keys {}; uint16_t pads = 0; uint8_t track = 0, pattern = 0; int from = -1; bool found = false; };
    LiveErase live_erase;
    void live_erase_press(unsigned pad, unsigned kit);
    void live_erase_release(unsigned pad);
    void live_erase_tick(); // each frame: the notes passed since the last one
    void live_erase_end();
    void copy_pad(unsigned from, unsigned to);               // Shift + Erase, pad, pad: sound and effects
    void restore_pattern(unsigned track, unsigned pattern, const Pattern& value);
    void restore_pad(unsigned track, unsigned kit, const PadState& value);
    void send_trims(unsigned track, unsigned kit); // round 3 "instrument C": the pad's zone trims, afresh
    // Runs `change` on a pattern of a track (and its motion) and keeps it as one edit, if it changed anything.
    // During a take on that same pattern it is part of the take instead: one undo for both.
    template <class Change> void edit_pattern(unsigned t, unsigned p, const char* what, Change&& change) {
        if (in_take(t, p)) { change(); return; }
        Edit edit = begin_edit(what, t, int(p), false);
        change();
        commit_edit(std::move(edit));
    }
    // Found OS 0.10, a sequence owns its notes (model/sequence_columns.h; shell/scene_jobs.cpp, shell/chain_jobs.cpp):
    // sequence n is pattern n on every track. launch() puts one track on a pattern (next bar while playing), for
    // launch_scene() alone, which puts every track on pattern n, its tempo, mutes, key and scale taking over on the bar
    // it does (stopped: at once); quiet: no notice.
    void launch(unsigned track, unsigned pattern);
    void launch_scene(unsigned scene, bool quiet = false);
    // A pad on Sequences or with SEQ held (a program change, the menu's, Remote's): stopped, sequence n is in hand at
    // once; playing, it waits for the sequence playing to end (ui.seq_next), a newer pick in its place, and picking the
    // one playing again takes the wait back (Found OS's call). A blank one is made first (4 bars at the home tempo,
    // key and scale). Not while the song plays.
    void pick_sequence(unsigned n);
    void sequence_tick(); // MIDI thread, often: a pick waiting, launched in the last bar of the one playing; the live values on the bar it takes over
    int16_t scene_waiting = -1; // the pick waiting for the sequence playing to end
    // A launch sent while playing: its tempo, key and scale go live on the bar it takes over (`at`), `was` playing till then.
    struct SceneTakeover { int16_t scene = -1, was = 0; uint32_t at = 0; } takeover {};
    void take_live(unsigned scene); // the live tempo, key and scale: sequence `scene`'s
    // Every track's pattern n as one: `seq_ticks(n)` its length (the longest, should one differ); sequence_to() sets
    // it on every track (longer: empty bars at the end, what lay hidden past the old end cut first; shorter: what lies
    // past the new end cut), no undo of its own; even_sequence() gives every empty pattern n the length of those that
    // hold something (none do: track `from`'s), after an edit restored some of them.
    uint32_t seq_ticks(unsigned n) const;
    void sequence_to(unsigned n, uint32_t ticks, bool free = false);
    void even_sequence(unsigned n, unsigned from);
    // A pattern made for track t's place in sequence n (a copy, a MIDI file, Chop's pattern): written out to the
    // sequence's length, a longer one lengthening the sequence on every track (no note is cut); with `cut`, cut at its
    // end instead. Its edit is the caller's.
    void place_pattern(unsigned t, unsigned n, Pattern made, bool cut = false);
    void set_scene_tempo(unsigned scene, int tenths); // its own tempo (the one in hand's: the live one too)
    // Found OS 0.10.4, START (shell/scene_jobs.cpp): Shift + K1 turned to a bar of sequence `scene`; start_tick() moves
    // it to the top once the turning stops; start_from() makes bar `bar` (from 1) the top of sequence n on every track,
    // one undo step (false, with a notice, where it can't: playing, Free, an audio take).
    void start_turn(unsigned scene, int bar);
    void start_tick();
    bool start_from(unsigned n, unsigned bar);
    void set_scene_colour(unsigned scene, int colour); // 0 none, 1-16 a track colour (issue 19)
    void name_scene(unsigned scene);                  // the Name sheet
    void name_track(unsigned t);                      // the Name sheet: a name of its own, kept when its sound changes
    void clear_scene(unsigned scene);                 // Erase + pad: every track's notes in it, its name, tempo, key and color; one undo (asked first when it holds notes)
    void clear_scene_now(unsigned scene);
    // Shift + Erase, then a pad (on Sequences or with SEQ held): the sequence in hand copied into sequence `to`, every
    // track's pattern, its name, tempo, key, scale, color and mutes; an empty one at once, one in use asked first; one undo.
    void copy_scene(unsigned from, unsigned to);
    void copy_scene_now(unsigned from, unsigned to);
    void copy_scene_into(unsigned from, unsigned to, Edit& edit); // the copy, its parts kept in `edit` (not pushed)
    // Found OS 0.10.5, Copy Tracks (Sequences' SHIFT + B2, UiState::track_copy): open_track_copy() opens the sheet on
    // the sequence in hand and the next; copy_tracks() copies the lit tracks FROM into INTO (B3 COPY), one undo, and
    // closes it. False (a notice says why) when nothing was copied.
    void open_track_copy();
    bool copy_tracks();
    void keep_mute(unsigned track, bool on); // a mute by hand, kept in the sequence in hand (not while the song plays)
    void follow_tick(); // MIDI thread, often: the bank in view follows the sequence playing
    uint8_t name_scene_at = 0;
    uint8_t name_track_at = 0;
    // The key and scale (SAMPLE held, K1 KEY and K2 SCALE): the live ones and the sequence in hand's own (the same as the
    // project's: the project's again). The project's own (home) tempo, key and scale (the Tempo page's SHIFT + K1 to
    // K3; HomeWhat), for sequences made later; a sequence on the project's key follows its key and scale.
    void set_key(int root, int scale);
    enum class HomeWhat : uint8_t { Root, Scale, Tempo };
    void set_home(HomeWhat what, int value);
    // Roadmap P5 (shell/scene_jobs.cpp): the song's tempo lane, a point at `bar` (0 tenths: none there), its shape.
    void set_song_tempo(unsigned bar, int tenths);
    void set_song_tempo_shape(unsigned bar, bool ramp);
    void clear_pattern(unsigned track, unsigned pattern);
    // A pattern onto another of `track`; from_track, when given, is where it comes from (place_pattern(): at the
    // target sequence's length).
    void copy_pattern(unsigned track, unsigned from, unsigned to, int from_track = -1);
    // K1 BARS: the sequence in hand on every track (whole bars). Longer adds empty bars; shorter cuts the bars past
    // the new end on every track as one undo (a turn's cuts one), with a notice naming them ("Bars 5-8 cut").
    void set_length(uint32_t ticks);
    void set_division(Division division);
    void set_signature(unsigned index);                      // the project's; patterns of whole bars keep their bar count
    void locate(int way);                                    // the wheel on Patterns: by a beat (Shift: by Q)
    unsigned tempo_now() const; // the live tempo; roadmap P5: the song's lane where it plays
    // Plug-ins (shell/plugin_jobs.cpp, docs/MELODEE.md): the rack (set by the app); the picker opened for the selected
    // PLUGIN track's instrument or for a chain's slot; Push on a plug-in there; a card's value; the rack kept in step
    // with the project and the panel of the plug-in in view refreshed (often, from the shell's tick).
    PluginRack* plugins = nullptr;
    void open_plugin_picker(UiState::PluginTarget target, unsigned chain = 0, unsigned slot = 0);
    void choose_plugin(const PluginFile& file);
    void set_plugin_param(int32_t id, int value);
    void open_plugin_presets(unsigned entry); // PRESETS for that plug-in; B1 there comes back here
    void toggle_plugin_transport(unsigned entry); // TRANSPORT on or off for that plug-in (PluginRef::transport)
    void choose_plugin_program(int index);    // that program, by its place in the plug-in's list (Stage's wheel)
    void pick_plugin_program(unsigned entry, int program); // a program by its number in the plug-in (a companion's pick)
    void companion_requests(); // what companion screens asked for, made here (plugin/companion_screen.h)
    void push_plugin_preset();                // PRESETS' Push: into the folder under the cursor, or load the preset
    void back_plugin_presets();               // PRESETS' B1: out of the folder in view, else back where it came from
    void plugins_tick(uint32_t now);
    int plugin_in_focus() const; // the entry the page in view shows, -1 none
    bool plugin_screen_input(ScreenKey key, int value); // an input handed to the plug-in screen in view (shell/screen_view.h); false: none
    bool plugin_screen_key(ScreenKey key); // MUTE or ERASE tapped: to the plug-in's own page when it takes the key; false: Melodee's job
    void split_shared_plugins(); // a copy's second user of an entry gets one of its own
    uint32_t plugin_panel_at = 0;
    // Found OS 0.10.44: CARTS's reread asked as it was come to (the rack's carts_reads() then), and its cursor to be
    // placed again once that lands, unless the wheel or a push has moved it first.
    unsigned carts_read_asked = 0;
    bool carts_place_due = false;
    unsigned plugin_view_seen = ~0u;
    unsigned plugin_card_seen = 0; // the web page's changes to the card the picker has listed again for
    bool plugin_came_back = true; // false after going up (or a web page change), until the cursor lands on the row asked for
    // Prints (freeze plan F2a, shell/print_jobs.cpp): the engine (set by the app), the project's prints (PRNT, saved
    // and loaded with it), patterns of one track to print (a bit each; none: the one it plays), and their results
    // taken in, often, from the shell's tick.
    PrintEngine* printer = nullptr;
    PrintTable prints;
    // Freeze plan F3, audio tracks (shell/audio_jobs.cpp): the thread that maps their takes and writes new ones (made
    // once the app's print engine is set: none in the host tests), what each track's pack was made from, which were
    // let go by the audio thread (a track load, another project), the take armed or recording (-1 none) and whether the
    // audio thread has said it is (so its end can be told), the tracks whose takes it keeps quiet, the takes' overviews.
    std::shared_ptr<AudioTracks> audio_tracks;
    std::array<std::vector<std::pair<uint8_t, AudioRegion>>, track_count> audio_sent;
    std::array<uint32_t, track_count> audio_serial {};
    uint32_t audio_stale = 0xffff;
    std::string audio_sent_path;
    int audio_take_track = -1;
    bool audio_began = false;
    bool audio_prune = false; // a project just opened: its folder's takes no pattern plays go (once it has a file)
    // An imported MPC project's takes (shell/project_store.h LoadedProject::audio_from): where they wait until its first
    // save copies them beside it. takes_folder(): where this project's takes are ("" none yet: save first).
    std::string audio_staging_from;
    std::string takes_folder() const;
    uint32_t audio_quiet_sent = 0;
    std::shared_ptr<const TakePeaks> audio_peaks; // a new map on each change, shared with the screen
    void add_peaks(TakePeaks&& more);
    void sync_audio(); // each audio track's pack made again where its patterns' takes changed
    void audio_tick(); // packs made sent, packs done freed, takes recorded put in their patterns
    // Seq Record on an audio track: a take of one pass of its pattern, from where the pattern next comes round; false
    // (and a notice) when it cannot be. end_audio(): it ends now and is kept, or (not begun) is let go.
    bool record_audio(unsigned track);
    void end_audio(bool keep);
    void set_region_value(const Binding& b, int value); // Stage's CLIP and FADES cards on the pattern's take
    struct PrintAsk {
        uint8_t track = 0;
        std::array<uint64_t, (pattern_count + 63) / 64> patterns {};
        bool all = false; // every pattern of the track with notes
        PrintTap tap = PrintTap::PostFx;
        PrintTail tail = PrintTail::Loop;
        enum Mode : uint8_t { Print, Freeze, Unfreeze, AutoSample } mode = Print; // freeze plan F2b: the same ask freezes the track
        AutoSampleSettings sampling; // AutoSample: `melodee-autosample`
        bool check = false;          // AutoSample: the check alone, its findings in `melodee-print status`
        bool probe_first = false;    // AutoSample: the check, then sampled as it heard (as the sheet does)
        bool deep = false; // freeze plan F2d: a deep freeze (every pattern with notes, Post FX)
    };
    void print(const PrintAsk& ask);
    void print_tick();
    // The auto sampler (shell/auto_sample.h): a plug-in track sampled a key at a time into Samples/Keygroups/<name>/,
    // then played by a new KEYGROUP track. `autosample_track`: the track being sampled, -1 none.
    std::string autosample_name(unsigned track) const;
    void autosample(unsigned track, const AutoSampleSettings& settings, bool probe_first = false);
    bool autosample_check(unsigned track, const AutoSampleSettings& settings); // the check alone (AutoFindings); false: not started
    void autosample_tick();
    void autosample_landed(const AutoSampleResult& result);
    int first_empty_track() const; // -1: none
    int8_t autosample_track = -1;
    // A MIDI track's instrument outside (engine/external_notes.h): the job under way is one; the input whose sound
    // the input's ring and meter are given while the sheet is on a MIDI track or its job runs (-1: Input Config's own).
    bool autosample_outside = false, autosample_playing_told = false;
    int8_t autosample_source = -1;
    // The AUTO SAMPLE sheet: Sample Record again on a plug-in track's PRINT. B3 (or Push) SAMPLE starts it, B1 or
    // Sample Record calls it off, B2 the next row of cards.
    void open_auto_sheet();
    void auto_sheet_go();
    void auto_sheet_cancel();
    void auto_sheet_row(int way);
    void auto_sheet_set(Binding::Kind kind, int value);
    AutoSampleSettings auto_last {}; // the settings sampled with last, for the next sheet
    // Freeze plan F2b (shell/print_jobs.cpp): a track frozen plays its prints instead of its engine and chain (the
    // patterns asked; none: every pattern with notes). What is missing or changed is printed first; the track plays
    // live until every print is ready, then switches on a bar line. Unfreezing is at once and keeps the prints.
    // Each freeze asked has a serial: the prints of one a later ask replaced are dropped. `freeze_waiting`: a bit a
    // track whose prints wait for the print engine. refreeze(): the track's prints checked and played again (after
    // the audio thread took the track anew: a copy, an undo, a move).
    void freeze(const PrintAsk& ask);
    void unfreeze(unsigned track);
    void refreeze(unsigned track);
    bool frozen(unsigned track) const { return prints.freeze[track % track_count].frozen(); }
    std::array<uint32_t, track_count> freeze_serial {};
    uint32_t freeze_waiting = 0;
    // Freeze plan F2d: a deep freeze also lets go of the track's plug-in and its chain's plug-ins (PluginRack::sync's
    // `asleep`): its pads play nothing and only its prints sound. `deep_hold`: deep-frozen tracks whose plug-ins stay
    // until their prints play and the engine sleeps (`deep_sent`: when their pack went, ms). Unfreezing one thaws it:
    // `thawing` tracks reload their plug-ins with the state they were let go with, the prints playing meanwhile, and go
    // live once every one is open (thaw_tick()). plugins_asleep(): the tracks whose plug-ins are let go now.
    bool deep(unsigned track) const { return prints.freeze[track % track_count].state == FreezeState::Deep; }
    uint32_t deep_hold = 0, thawing = 0;
    std::array<uint32_t, track_count> deep_sent {}, thaw_since {}, thaw_ready {};
    uint32_t thaw_took = 0; // ms, the last thaw's
    // For `melodee-freeze status` (any thread): the deep-frozen tracks, the thawing ones, the last thaw's ms.
    std::atomic<uint32_t> deep_now {0}, thawing_now {0}, thaw_took_now {0};
    uint32_t plugins_asleep() const;
    void thaw_tick();
    void go_live(unsigned track); // the freeze dropped at once (unfreeze() of a track not deep, or a thaw done)
    // Freeze plan F2c (shell/print_sheet.cpp). The PRINT sheet: opened by Sample Record on a PLUGIN or MIDI track (B3
    // PRINT on a kit's Record), its pads the patterns of the bank in view (a tap lights or leaves one out, B2 ALL), B3
    // FREEZE prints and freezes them, B1 CANCEL closes it or calls the prints off with nothing changed.
    void open_print_sheet();
    void print_sheet_pad(unsigned pad);
    void print_sheet_all();
    void print_sheet_go(bool deep_freeze = false); // freeze plan F2d: Shift + B3 DEEP FREEZE
    void deep_freeze(unsigned track);              // Shift + B3 on a frozen track's Stage
    void print_sheet_cancel();
    void print_sheet_unfreeze(); // Shift + B1 UNFREEZE, or B3 with no pattern lit on a frozen track
    // Seq held + Sample Record: while Seq stays down each pattern pad freezes or thaws its pattern; on its release the
    // track is frozen as they stand (prints made first), or unfrozen when none is left.
    void seq_print_start();
    void seq_print_pad(unsigned pad);
    void seq_print_end();
    // An edit of what a frozen track's prints are made of (its sound, kit pads, chain at Post FX, a frozen pattern):
    // print_covers() says so; frozen_edit() also asks "Unfreeze track N?" (B3 UNFREEZE) and the edit must not
    // happen. Every edit kept in the history passes edit_gate(): one that changed such a thing is put back and asks.
    bool print_covers(const UndoScope& scope) const;
    bool frozen_edit(const UndoScope& scope);
    bool frozen_edit(unsigned track); // anything of the track (recording)
    bool edit_covers(const Edit& edit) const;
    unsigned edit_track(const Edit& edit) const; // the frozen track an edit_covers() edit touches (an undo or redo asks too)
    static bool edit_gate(void* context, Edit& edit);
    void ask_unfreeze(unsigned track);
    // Each track's choices at its last freeze (picks, tap, tail; kept through an unfreeze for the next PRINT sheet), and
    // its share of a block as it played live then (0: not known), for what freezing saved.
    std::array<TrackFreeze, track_count> freeze_last {};
    std::array<float, track_count> live_load {};
    TrackFreeze print_was {}; // the track's freeze before B3 FREEZE, for B1 to put back
    // Each frozen track's prints in small (PrintPeaks, shell/print_engine.h), by pattern, as their freeze was made.
    std::array<std::vector<std::pair<uint8_t, std::array<uint8_t, 96>>>, track_count> print_peaks {};
    // Sampler tracks
    SampleLibrary* library = nullptr; // set by the app; the service thread reads the files
    // Projects on the card
    ProjectStore* store = nullptr;
    UsageLog usage;           // Settings' doors K2 (shell/usage_log.h): off until turned on
    void flush_usage();       // its lines to the card now (the project store's thread writes them)
    CardLink* card = nullptr;          // SD card access (shell/card_access.h): set by the shell
    void card_access();                // Project's SD card access row: lend the card, open its page
    std::string project_path;         // the file this project came from or went to; empty when new
    // Found OS 0.10: an older file opened (converted, model/sequence_columns.h): copied byte for byte beside it
    // before the first save over it (ProjectStore::keep_original); empty when there is none to keep.
    // Found OS 0.10.10: a file whose song did not read as blocks is kept the same way, named for the build it is from
    // ("<name> before 0.10.10"); `keep_original_as` the name's end, " before 0.10" for an older file's.
    std::string keep_original;
    std::string keep_original_as = " before 0.10";
    std::string project_folder;       // the Project page's folder, relative to the root
    // The browsers keep their place: each drive's folder and row (Samples by Drive; Project 0 the card, 1 internal),
    // so B2 there and back, or leaving and coming back, lands where it was.
    struct BrowserPlace { std::string folder; uint16_t row = 0; bool set = false; };
    // The sample browser's places: where it was left for each kind of track it is opened for (a Drum kit, a keygroup,
    // an audio track, anything else, a Sample kit: Found OS 0.9.1, each lists its own files, BrowseFilter) on each
    // drive, and the drive; one never browsed for starts at the card's top.
    static constexpr unsigned browse_kinds = 5;
    std::array<std::array<BrowserPlace, 2>, browse_kinds> files_places {};
    std::array<uint8_t, browse_kinds> files_drives {};
    int files_kind = -1;             // whose place the browser shows; -1 none yet
    unsigned browse_kind() const;    // the selected track's
    void browse_for_track();         // Samples opened: the selected track's kind's place, and what it lists
    std::array<BrowserPlace, 2> project_places {};
    int files_row_wanted = -1;        // Samples: the row to land on once the folder asked for lists
    std::string project_row_path;     // Project: the entry to land on once the folder lists (the open project, at first)
    std::string delete_path;          // Erase in a browser (shell/delete_jobs.h): what the question on screen would delete
    unsigned removals_seen = 0;       // the library's deletions the plug-in picker has listed again for
    bool project_list_opened = false; // the list has been opened since start
    bool dirty = false;               // changed since it was saved or loaded
    uint32_t sent = 0;                // commands sent to the audio thread so far (the usage log: did a press do anything)
    uint32_t pad_stops = 0;           // Found OS 0.10.42: PadStop commands sent (what the checks read)
    uint32_t auditions = 0;           // Found OS 0.10.41: Audition commands sent, and the last (what the checks read)
    Command last_audition {};
    // Moves whenever a kit (a track's pads, their chains, its zone trims) or a pattern may have changed: with every
    // control and MIDI message that reaches the shell (Shell::surface() and its like), and where a change is told to
    // the audio thread (send()'s edits, sync_pattern(), sync_motion(), a track sent whole, a project switched to),
    // which is how changes that arrive asynchronously land (a sample loaded, an arp's notes recorded). The screen
    // copies the kits and rebuilds the pattern sketches only when it has moved (Shell::snapshot()). MIDI thread,
    // under the shell's lock.
    uint64_t heavy_serial = 1;
    bool import_unsaved = false;      // an MPC project just opened, with no file of its own: saved by hand (SAVE AS), never in the background
    void save_project_to(const std::string& path);
    bool autosave(); // background save (shell/autosave.h): false with no card
    void save_project();              // to its file, or a new one
    void new_project(bool kit = false); // every track empty (kit: track 1 an empty kit); the home tempo, key and scale the last new project's (Settings)
    // Parity phase 10 (shell/project_jobs.cpp): New project asks first (B3 / B1); Load Kit.
    void ask_new_project();                   // the question, with what happens to unsaved changes
    void start_new_project(bool kit = false); // its B3: saved first if it has a file, then a new one with no tracks, on the Mixer's OVERVIEW (B2 KIT: the factory kit on track 1)
    // Found OS 0.10: the new project sheet (pages/new_project_page.cpp), after the question's B3 (kit: its B2 KIT), on the
    // last answers (Settings); its B3 START: a new project at this home tempo (tenths), key and scale, every sequence
    // starting on them; the answers kept in Settings, where the next sheet starts.
    // Found OS 0.10.7 (Worn PK, 2026-12-01: "On New project"): the sheet's name, the next free Project N until its B2
    // NAME gives another; a name on the card already shows as the one it saves as ("Night Drive 2"), nothing replaced.
    void open_new_project_sheet(bool kit);
    void name_new_project();                                 // B2 NAME: the Name sheet, on the sheet's name
    std::string new_project_name(const std::string& wanted) const; // the name a new project saves as
    void start_new_project_at(bool kit, unsigned tempo, unsigned root, unsigned scale, const std::string& name = {});
    std::string lesson_return;                // a lesson runs (shell/lesson_jobs.h): the file of the project open before it, "" none
    // A project's kit, or an MPC drum program (Push on one in a Drum track's browser), onto the selected track once
    // loaded, whole: every pad, its pad note map, its colors and sends, one undo. Found OS 0.9.1: Melodee's LOAD KIT
    // sheet, which put banks of a kit into banks of the track, is cut (Worn PK, 2026-11-28: "If I select an XPM, I
    // don't want there to be any additional selections").
    void load_kit_file(const std::string& path, const std::string& name);
    void load_kit(const Project& from, const std::string& name);          // that kit onto the selected track, one undo
    std::string kit_from;                     // the file Load Kit waits for
    // Kit bank files (shell/project_jobs.cpp, model/project_file.h): Push on one in the Samples browser
    // loads it into the selected kit's bank in view, once the service thread has read it.
    void load_bank_file(const std::string& path, const std::string& name);
    void load_bank(const BankFile& bank, const std::string& name); // into the bank in view, one undo
    std::string bank_from;                    // the file Load Bank waits for
    // Switches the whole app to `project`: the audio thread gets a copy, samples reload.
    // `plugin_states`: what its file kept of each plug-in (none: each opens at its defaults).
    // `prints`: what its file kept of its prints (none: none).
    void switch_to(const Project& project, const PatternBank& patterns, const std::string& path,
                   const std::array<std::vector<uint8_t>, max_plugins>* plugin_states = nullptr, const PrintTable* prints = nullptr);
    // The device's rate changed (Settings' SAMPLE RATE): the same project again, so the audio thread works out every
    // engine and effect anew at it. It stops playback. False when the queue was full (try again).
    bool reformat();
    // A whole project to the audio thread (switch_to, reformat). Where the host parks (EngineHost::park), the audio
    // thread fades out and goes still while reload_tick() builds the project here, so however big it is no block runs
    // late; a pack still waiting for the park gives way to a newer one. Otherwise a Reload, built on the audio thread.
    bool send_reload(ProjectPack* pack, bool keep_loops);
    // Each pass of the MIDI thread's loop: the parked build once the audio thread is still, and the Loading sheet
    // until the project's samples are in; then the heap the last project left is given back.
    void reload_tick();
    struct Reloading {
        ProjectPack* pack = nullptr;
        bool keep_loops = false;
        uint32_t serial = 0, since = 0; // the park's, and when it was asked for (ms)
        uint64_t blocks = 0;            // the audio thread's blocks then: none since means it is not running
    };
    Reloading reloading;
    uint32_t load_us = 0; // the last parked build's time, for status
    // The sheet goes when everything is in, or when nothing has come in for loading_most_ms (a file that will not
    // read must not hold the controls).
    static constexpr uint32_t park_patience_ms = 3000, park_stalled_ms = 250, loading_most_ms = 20000;
    std::bitset<sample_slots> loading_instruments; // the project's sample slots that hold an instrument, a bit each (switch_to)
    uint32_t loading_moved = 0;       // when something last came in (ms)
    unsigned samples_to_load = sample_slots; // next sample slot to (re)load after a switch
    std::vector<uint16_t> slots_waiting;     // slots sample_slot() named while the library's queue was full: asked for again each pass
    // Roadmap P4 (docs/MIDI_TRACKS.md M4-M5): SysEx files read for MIDI tracks, waiting for MidiIo to send them; the
    // input each MIDI track was last told it plays, and when (sent again a second on, a track reload forgets it).
    struct SysexOut { uint8_t track = 0; std::vector<uint8_t> bytes; };
    std::vector<SysexOut> sysex_queue;
    std::array<int8_t, track_count> midi_audio_sent {};
    uint32_t midi_audio_at = 0;
    PadSound& pad() { return track().pads[track().last_pad % sampler_pads]; }
    void send_pad(unsigned track, unsigned pad);
    int sample_slot(const std::string& path, const std::string& name); // the project's slot for a file, asking for it to load
    void rechop();                                                     // Chop's slices from its type and amount
    Slices type_chop(bool* capped = nullptr) const;                    // what the type and amount cut now (no hand cuts)
    void chop_tap(unsigned pad, uint8_t velocity);                     // Chop: a pad (audition, or Manual's taps)
    // Issue 24, slice hits (model/slice_hits.h). Chop's pads while Seq Record runs: the slice played through its pad and
    // written as the pad's note with the slice's number; let go, as long as it was held. False: not recording (or no
    // pad of the track holds Chop's sample), the pad auditions as ever.
    bool slice_hit(unsigned pad, unsigned slice, uint8_t velocity);
    void slice_release(unsigned pad);
    std::array<int32_t, 16> chop_held {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}; // each pad's slice hit, held
    int chop_kit_pad() const;                                          // the kit pad slice hits on Chop's sample play (-1 none)
    const Slices& live_chop(unsigned sample) const;                      // a sample's chop as slice hits play it: Chop's own while it holds it
    SlotTable<Slices> chops_sent;                                      // each sample's chop as the audio thread holds it
    void sync_chops();                                                 // the chops that changed since, to the audio thread
    // 3b: a change of Chop's slices from slice `first` on (another type or amount, Split, Merge, Erase) that slice hits
    // on those slices would hear asks first (Ask::Rechop), once a visit to Chop; else it is made at once.
    void chop_change(unsigned first, std::function<void()> change);
    std::function<void()> chop_pending;                                // the change the question waits to make
    void chop_tick(uint32_t ms);                                       // Chop: a take played out ends; a moved cut heard once
    void chop_jump(int delta);                                         // Chop: SHIFT + wheel, the cut onto the next hit
    void chop_erase(unsigned slice);                                   // Chop: Erase + pad, Erase: the slice joins its neighbour
    void chop_clear();                                                 // Chop: Erase + Chop, every cut out
    std::unique_ptr<Edit> chop_take_edit;                              // Chop's take in progress: one undo step
    void open_take();                                                  // before a take begins (pad 1, the red after one)
    void end_take(uint32_t ms = 0);                                    // the take kept as one step; stopped short, the red stays
    uint32_t zero_cut(uint32_t frame) const;                           // Chop: a cut on a zero crossing, with Zero Snap on
    void snap_slices();                                                // Chop: every cut of the slices onto one
    // The wheel on a card (shell/fine_edit.cpp): a handle of Trim or Chop by a 1024th of the view on screen, a frame
    // zoomed all the way in, onto the next zero crossing that way with Zero Snap on; any other card a step.
    void fine_edit(const Binding& binding, int delta);
    void trim_moved(const FrameView& was); // a Trim or Chop handle moved: the view zoomed in keeps it in sight
    void chop_moved(const FrameView& was);
    bool exact_cut = false;                // the wheel's cut is where it goes (not pulled back by zero_cut)
    void chop_to_pads(SlicePlay play, bool pattern, uint8_t group = 0); // the slices onto pads, from the first free one (the chopped pad gone first, Found OS 0.10.23), as `play` lays them; `pattern`: a pattern of them too; `group`: their mute group (0: as `play` picks)
    void follow_tempos(); // Follow on: each pad's own tempo, from its length as whole bars
    bool host_recording() const;                                       // a take is armed, cued or running
    // Input Config and Sample Record (parity phase 6, shell/sample_record.cpp).
    InputRoute* input = nullptr;                          // set by the app: the hardware behind the source
    void set_input_source(InputSource source, unsigned track = 0); // K1 on Input Config and Record (track: InputSource::Track)
    void set_input_tap(bool post);                        // Shift + K1 there: a track before or after its effects
    // Record with Melodee's own sound as the source (a track, the mix): from the pad tapped until the take ends, the
    // pads play the instrument instead of cutting the take (a track source: that track; Resample: the kit itself).
    bool record_keys() const;
    void record_key(unsigned pad, uint8_t velocity, bool down);
    bool record_key_held(unsigned pad) const { return (record_key_pads >> (pad % 16)) & 1u; }
    void record_octave(int way);                          // Minus / Plus meanwhile: the source track's pads an octave
    void cycle_monitor();                                 // B1: Off -> Auto -> On
    void toggle_rec_fx();                                 // B2 on Input Config: Rec Input FX
    void input_changed();                                 // a setting moved: the engine hears it, the card keeps it (soon)
    void record_pad(unsigned kit);                        // a pad on Record: record onto it; during a take, cut it there
    void record_press();                                  // Push on Record: arm onto the next empty pad, start now, stop
    void record_button();                                 // Sample Record on Record: a take ends; back to the pad's page
    void record_open();                                   // Found OS 0.10.34: Sample Record opening Record, the last pad armed when empty
    void audio_recall();                                  // Shift + Sample Record: the ring's last 25 s onto the next empty pad
    void record_tick(uint32_t at);                        // often (ms): monitor and route wishes, settings kept, renders followed
    bool input_free(InputSource source);                  // false, with a notice, while a loop or MIDI track has its ADC side
    uint32_t settings_save_at = 0;                        // ms; 0 nothing waiting
    uint32_t settings_wait_at = 0;                        // ms: K1 last moved ui.settings_wait_row's value
    uint32_t rec_armed_at = 0;                            // ms
    bool rec_left = false;                                // Found OS 0.10.35: Record was left with a take there, its stop sent (record_tick())
    bool monitor_sent = false, monitor_known = false;
    int taken_sent = -1;                                  // InputTaken as last sent; -1 not yet
    int loop_monitor_sent = -1;
    int gain_sent = 0;
    uint16_t record_key_pads = 0;                         // pads playing through record_key()
    // Renders of the mix (parity phase 6, shell/render.cpp): Resample (Shift + Pad 11, then a pad) and the song's mixdown.
    void resample();                                      // Shift + Pad 11: wait for the pad (again: not)
    void resample_pad(unsigned kit);                      // the pad: the pattern rendered onto it
    void resample_song(unsigned kit);                     // roadmap P3: Resample on Song, the song rendered onto the pad
    void mixdown(const std::string& name);                // Song's export, Audio mixdown, after the Name sheet
    // Song's export, an MPC 3 project or an Ableton Live Set (`live`), after the Name sheet (shell/song_export.cpp).
    void export_project(const std::string& name, bool live);
    std::vector<uint8_t> export_bytes(unsigned& left);    // the project to export, slice hits laid on free pads (issue 24)
    // Both wait for their plug-in tracks' prints: `export_pending` a bit a track still to print (one job a track, as
    // the print engine takes them), `export_printing` the track whose job runs (-1 none), then export_tick() hands
    // the project, its prints in, to the export once the last result is in.
    std::string export_name;
    uint32_t export_pending = 0;
    int export_printing = -1;
    bool export_waiting = false, export_live = false;
    void export_tick();
    void render_tick(uint32_t at);                        // a render ended: transport back as it was
    bool render_started = false;
    uint32_t render_since = 0;
    // Pad stems (shell/render.cpp): STEMS writes each kit pad the song plays apart too, in a folder of its kit's. The
    // pads past what one pass of the song can write wait for later passes: `stem_pass` of `stem_passes` (0: no stems).
    struct PadStem { uint8_t track = 0, pad = 0; std::array<char, 72> path {}; };
    std::vector<PadStem> stem_pads;
    unsigned stem_pads_taken = 0, stem_pass = 0, stem_passes = 0;
    std::string stem_name;
    void song_pad_stems();
    unsigned stems_a_pass() const; // the stems one pass of the song writes, the mix counted
    bool next_stem_pass(uint32_t now);
    // Song -> new pattern (parity phase 6, shell/song_export.cpp): the song's clips as one long pattern on every track, one undo.
    void song_to_pattern();
    void song_export_soft(int key);                       // the export sheet's B1 Cancel, B2 Audio mixdown, B3 New pattern
    // Sample files (parity phase 5, shell/sample_files.cpp): files made from
    // a pad's audio on the service thread, and the browser's loads.
    void trim_sample();                                  // Shift + Pad 13: the last pad's region as a file of its own, one undo
    void extract_slice();                                // Chop, Shift + B1: the slice as a file, onto the next empty pad
    void save_sample_as(const std::string& name);        // Save Sample's Name sheet, Done: the region as Samples/<name>.wav
    void load_file(const std::string& path, const std::string& name, bool next_empty); // the browser's Push, Shift + pad
    void files_landed();                                 // the library changed: made files onto their pads
    int next_empty_pad(unsigned after) const;            // the kit's next pad without a sample after `after`, -1 none
    // The browser (Samples): the file under the cursor heard when B3 is on;
    // a new listing puts the cursor on the folder it came out of; a preview
    // that has arrived plays, and stops away from the page and when its file
    // goes onto a pad.
    void preview_cursor();
    void stop_preview();
    void browser_tick();
    std::string files_folder_seen;
    unsigned previews_seen = 0;
    int previewing = -1; // the track a preview plays on, -1 none
    // Settings > SEQ > Note preview (shell/note_preview.h): `events` of the selected track's pattern heard once, the
    // earliest of them (a chord), each as long as the sequencer holds it; `settle`: once the wheel has rested. What
    // still sounds of the last preview ends first. Nothing while the setting is off.
    void preview_notes(const std::vector<Event>& events, bool settle = false);
    void note_preview_tick(); // each UI tick: a preview waiting for the wheel plays, a sounding one ends on time
    void note_preview_end();  // what a preview still sounds ends now
    NotePreview note_preview;
    // land: 0 Extract (the next empty pad after `pad`), or Trim (`trim`); 1 onto `pad` itself (Recall,
    // Resample; one undo); 2 the take of Sample Record onto `pad`, with the pads cut from it (ui.rec_chop_*).
    struct PendingFile { int16_t slot = -1; uint8_t track = 0; int16_t pad = -1; bool trim = false; PadSound sound {}; uint8_t land = 0; };
    std::array<PendingFile, 8> pending_files {};
    // A sample slot held for a file the service thread makes, landing as `land` says; -1 when slots or the list are full.
    int hold_file(const std::string& name, unsigned track, int pad, uint8_t land);
    void drop_file(int slot);                            // a held slot nothing came for: free again
    void take_landed(unsigned track, unsigned kit, unsigned slot, const LoadedSample& loaded); // Sample Record's take onto its pads
    // Knob FX and the master compressor (parity phase 7, shell/knob_fx.cpp).
    void knob_fx_button();                                // Knob FX: the mode on (its page) or off
    void knob_fx_load(unsigned entry);                    // Push on the list: the entry's effect at its initial values
    void knob_fx_param(unsigned param, int value);        // K1-K3 (Shift: the second row) while the mode is on; knob_morph: the fader
    void knob_fx_edit(unsigned setting);                  // B1 A, B2 B (Knob FX C): the pots change that one, heard at it
    void knob_fx_pad(unsigned pad);                       // a pad on the page: a kit pad of the bank in view, or a track, on / off
    void knob_fx_all();                                   // Shift + B2: all on, or all off when all were on
    void knob_fx_bypass();                                // B3
    bool knob_fx_kit();                                   // its pads are kit pads (the selected track is a kit)
    void send_knob_state();                               // heard or not, and Rec Input FX
    void send_knob_targets();
    void set_compressor(unsigned what, int value);        // as Command::Compressor's index: on, Color, attack, release, amount, boost, Sidechain, key, key pad (-1 whole)
    // Effects: chain numbers as in model/project.h (tracks, buses, master).
    void set_effect(unsigned chain, unsigned slot, EffectKind kind); // kind None removes it
    void set_effect_param(unsigned chain, unsigned slot, unsigned param, int value);
    void set_effect_key(unsigned chain, unsigned slot, unsigned key); // roadmap P4: what keys a Compressor or Gate (fx_key_*)
    void toggle_bypass(unsigned chain, unsigned slot);
    void move_effect(unsigned chain, unsigned slot, int way);
    void copy_effect(unsigned chain, unsigned slot); // again in the slot after it (Shift + Erase)
    void sync_chain(unsigned chain); // after moving or removing: the whole chain again
    void send_fx(Command::Type type, unsigned chain, unsigned slot, unsigned param, int16_t value);
    void clear_fx_motion(unsigned chain);
    void set_return(unsigned bus, int level);
    // Song: after any change to project.song, send it to the audio thread.
    void sync_song();
    // Found OS 0.10.10, Stage 3a: the Song as blocks (shell/song_jobs.cpp, model/song_blocks.h; the Sequences and Song
    // mockup's screen 6, settled by Worn PK, 2026-11-29). lay_song(): the lanes laid out from the blocks, sent to the
    // audio thread when they changed; false when the blocks no longer fit (nothing changed). Every edit, undo, redo and
    // Play lays them out; blocks_tick() does too when a sequence changes under them (its length, tempo, name, mutes,
    // notes), and gives the mixer its mutes back when the song stops (song_mixer_mutes()).
    bool lay_song();
    void blocks_tick();
    uint32_t blocks_laid_at = 0;
    // While the song plays its clips carry each block's mutes, so the mixer's own (the sequence in hand's) step aside:
    // off as Play starts the song, the sequence in hand's again once it stops. Kept in no sequence; the project is not
    // marked changed by it. song_muting: 0 not, 1 set as Play was sent (waiting to hear the song play), 2 heard playing.
    void song_mixer_mutes(bool song);
    uint8_t song_muting = 0;
    uint32_t song_muted_at = 0;
    // The block picked (ui.song_block, held inside the song) and ui.song_cursor its first bar, where Play starts; a
    // loop slides with the pick, keeping its number of blocks (Found OS 0.10.21; 0.10.10's one-block loop followed it).
    void pick_block(int index);
    void pick_back_on_loop(); // after an undo or redo
    // The edits: each lays the song out and is refused, put back with a notice, where it would no longer fit. A press
    // on Song is one undo step of the song (PageEdit), a turn of K1 or K2 one (a gesture); MOVE and COPY keep their own.
    void set_block_sequence(unsigned n); // K1 or a pad: the picked block's sequence; an empty song: its first block
    void set_block_repeats(int repeats); // K2
    void insert_block();                 // B1 INSERT: after the picked one, its sequence, once; picked
    void move_block();                   // B2 MOVE: the picked block picked up, or put down
    void move_block_by(int way);         // the encoder while it is carried: among the blocks, a block a detent
    void put_block_down();               // B2 again, Push, or leaving the page: one undo step for the whole move
    void copy_block();                   // B3 COPY (or SHIFT + ERASE): its sequence copied whole into the first empty one, a block of it after
    void erase_block();                  // ERASE: the picked block out
    void toggle_block_loop();            // LOOP: the picked block's bars loop, or no longer
    void stretch_block_loop(int way);    // Found OS 0.10.21: LOOP held and the encoder turned, the loop over the next or previous blocks
    void mute_block_track(unsigned t);   // Found OS 0.10.21: MUTE held, pad t: track t muted or not in the picked block's sequence
    // Found OS 0.10.21: sequence n's mutes as an undo keeps them (shell/scene_jobs.cpp), and the mixer's following them
    // where n is the sequence in hand and the song is not playing (the mixer's mutes are the sequence in hand's).
    SceneState scene_state_of(unsigned n) const;
    void scene_mutes_to_mixer(unsigned n);
    std::unique_ptr<Song> song_carried;  // MOVE: the song as it was when the block was picked up
    // The lanes reach the audio thread at most every song_send_ms while a knob turns (a turn of K1 moves every clip after
    // the block): what is left waits for blocks_tick(), or for Play.
    void send_song_soon();
    void flush_song(); // laid out now and sent now (Play, a mixdown or export, the song as a pattern)
    bool song_unsent = false;
    uint32_t song_sent_at = 0;
    bool song_cut = false; // blocks_tick() found the blocks past what the song holds (said once)
    // Roadmap P5, always-on capture (shell/capture_jobs.cpp, shell/capture_ring.h): every note played on any track
    // (pads, keys, MIDI in), Record on or not, the last minutes of it; the transport's runs counted by capture_tick().
    std::unique_ptr<CaptureRing> capture_ring = std::make_unique<CaptureRing>();
    uint16_t capture_run = 0;    // the run the transport is in (0 stopped): a new one at Play, Locate, a loop's jump
    uint32_t capture_ticks = 0;  // where it was when capture_tick() last looked
    uint32_t capture_run_next = 0;
    void keep_played(unsigned track, int key, int velocity, bool down);
    void capture_tick();
    void set_arp(bool on) { set_arp(ui.track, on); }
    void set_arp(unsigned track, bool on); // that track's arp (Stage ARP, Shift + K2)
    void set_repeat(bool on) { set_repeat(ui.track, on); }
    void set_repeat(unsigned track, bool on); // that track's Note Repeat (let go after the track changed)
    // The Looper (shell/looper_jobs.cpp): refusals already said, and whether a loop records (the metronome's Rec).
    std::array<unsigned, loop_tracks> loop_errors {};
    bool loop_click = false;
    void set_click(unsigned mode); // the metronome: 0 off, 1 on, 2 only while Seq Record
    void send_click();
    void send_repeat_velocity();
    void send_mute_kind(); // Settings > SEQ > Mute (issue 27): Audio or Notes, to the audio thread
    // Recall (Shift + Seq Record; round 2, capture C; roadmap P5): the last bars every track played (the phrase, or as
    // many bars as Settings keeps), onto each track that played in the sequence in hand, added to what is there as if
    // recorded (Found OS 0.10); one undo. Nothing played: a notice, and nothing changes.
    void capture();
    // Transport
    void play(bool external = false);          // external: MIDI clock in's Start (no count-in; the clock leads)
    void play_continue(bool external = false); // Shift + Play: on from where it stopped; external: MIDI Continue, from Song Position
    void fill(bool on);                        // Play held while playing (roadmap P1): FILL trig conditions play while it is down
    // `cut`: STOP pressed twice quickly (Found OS 0.10.17, shell/shell.cpp): every sound cut (sound_off()). Else, stopped
    // already, every note let go (All Notes Off), their tails ringing on.
    void stop(bool cut = false);
    void tap_tempo();
    void set_tempo(int tenths);

    // The keys each pad started (a chord has up to four), so a release ends them, and the track they
    // went to: the selected track may change while the pad is down (Pad Bank + pad, Tracks).
    std::array<std::array<int32_t, notes_per_step>, 16> pad_keys = [] {
        std::array<std::array<int32_t, notes_per_step>, 16> keys {};
        for (auto& pad : keys) pad.fill(-1);
        return keys;
    }();
    std::array<uint8_t, 16> pad_track {};
    // Found OS: the Render layout (shell/render_pads.h, shell/render_jobs.cpp). Its notes are never in pad_keys: a pad
    // is Render's player's from its press to its release (a bit each in render_held, on the track in pad_track), and a
    // strum's later notes go out from render_pump(). The state is this thread's, made on first use.
    std::shared_ptr<RenderPads> render_state;
    uint16_t render_held = 0;   // pads whose press went to Render's player
    // Found OS 0.10.38, chord tones (shell/chord_tones.h, chord_tones_follow() in shell/roll_fix.cpp): where each Render
    // track was in its pattern at the last look, its tick + 1 (0: not playing then), and which pattern.
    std::array<int32_t, track_count> tones_at {};
    std::array<uint16_t, track_count> tones_pattern {};
    uint16_t render_writes = 0; // tracks whose last Render press could be recorded (a Record take's source track's cannot)
    RenderPads& render_pads_now(); // render_state, made now if it is not yet
    uint64_t render_pump(uint64_t now_ns); // MIDI out's pass: the notes due go out; when the next is due, UINT64_MAX none
    void render_off(int track);            // every Render note of `track` (-1: every track) stops now, waiting ones too
    void render_warm();                    // the selected track's chords made now if they wait to be (before its next press)
    // For the Render page: a track's settings as Render has them (the project's key and scale in), its sixteen chords,
    // and its controls by Render's rules; each change makes the chords again. The controls call these through apply()
    // (Binding::Kind::Render*), which keeps each change for undo; called alone they keep none.
    render::Settings render_settings(unsigned track) const;
    const render::Grid& render_grid(unsigned track);
    void render_set_genre(unsigned track, int genre);   // Size and Bass follow until each is set by hand
    void render_set_size(unsigned track, int size);
    void render_set_bass(unsigned track, int bass);
    void render_set_deviation(unsigned track, int dev);
    void render_set_humanize(unsigned track, int hum);
    void render_set_strum(unsigned track, int strum);
    void render_set_direction(unsigned track, int dir);
    void render_set_voicing(unsigned track, unsigned pad, int steps);
    void render_set_version(unsigned track, unsigned pad, int code); // Found OS 0.10.31: 0 the chord as dealt
    // Found OS 0.10.31, Render versions (Worn PK, 2026-12-08): on the Chords page with a pad held, B1 SUS, B2 COLOR and B3
    // FLIP (`key` 0..2) step the held pad (render_version_pad()) to its next version in that family, after the last back
    // as dealt, one undo each, and play it at once while the pad stays down. False (the key's own job) with none held.
    bool render_version_key(int key);
    void render_deal(unsigned track, int way);                   // all four rows, each `way` takes on (round by its takes)
    void render_deal_row(unsigned track, unsigned pad, int way); // the row pad `pad` is on
    void render_deal_rows(unsigned track, unsigned rows, int way); // `rows`: a bit a row, the top row bit 0
    // The wheel on Keys in Render (pages/keys_page.cpp): Minus held Deviation, Plus held Humanize; a pad held deals the
    // rows of the pads held; else all four rows deal. Through apply(), each a step of undo.
    void render_wheel(int delta);
    // The pads held on Render's player of the selected track, a bit each (pad 1 bit 0).
    uint16_t render_held_here() const;
    // Found OS 0.9, the Generate layout on a kit (shell/generate_source.h, shell/generate_jobs.cpp). The engine's live
    // source, made by the shell and set on the engine host before audio runs (none in a print host). What the engine
    // was last told of each track (Generate plays it, its printed patterns, its kit's pad note map): generate_tick()
    // builds each Generate track's groove when its settings change and tells the engine whatever differs now (a
    // layout turned, a kit or a project loaded, PRINT, a take, B1 GROOVE, an undo), so nothing has to remember to.
    std::shared_ptr<GenerateSource> generate_state;
    uint16_t generate_live_sent = 0;
    std::array<std::bitset<pattern_count>, track_count> generate_printed_sent {};
    std::array<PadNotes, track_count> generate_notes_sent = [] { std::array<PadNotes, track_count> a {}; a.fill(chromatic_pad_notes()); return a; }();
    std::array<uint8_t, 16> generate_pad_track {}; // the track each punch-in pad's press went to (UiState::generate_held)
    void generate_tick();       // MIDI thread, often (and after any change of Generate's): as above
    void generate_loaded();     // a project switched to: the engine took its tracks whole
    void generate_set(const Binding& b, int value); // apply()'s Generate kinds; a new groove starts its drums clean
    void generate_jolt();                           // Plus held, B3 JOLT: another groove at random (one undo)
    double generate_tempo() const;                  // the tempo Timing is heard at, in BPM
    void generate_wheel(int delta);                 // GENERATE's wheel: the Groove (Plus held: Feel; Minus: the Ghosts take)
    bool generate_live_here() const;                // the selected track's pattern plays Generate live (not printed)
    void generate_print();                          // GENERATE's B3 PRINT: the groove as notes, the pattern printed (one undo)
    void generate_live();                           // B1 GROOVE: Generate on or off in the sequence in hand (one undo), its notes stay
    void generate_punch(unsigned pad, bool down);   // a punch-in pad on the selected track (Pad FX held, or its GENERATE bank)
    bool generate_punch_release(unsigned pad);      // a pad let go whose press went to a punch-in: it lets go there; else false
    // Record on a Generate track (Worn PK, 2026-11-28: deliberate): SEQ RECORD on a live pattern arms a take of one
    // pass from the pattern's next top (EngineHost's LiveTake), again lets it go; false where it is not Generate's
    // (a printed pattern records as ever). generate_takes(): what a take caught, written as one undo step when it ends
    // whole (the pattern printed then), dropped when it is cut short. generate_take_off(): it is let go now.
    bool generate_record();
    void generate_takes();
    void generate_take_off();
    struct GenerateTake {
        int track = -1, pattern = -1;
        bool began = false, lengthened = false; // its pass has begun; a Free pattern given Generate's two bars for it
        std::vector<Event> hits;
        std::unique_ptr<Edit> edit;              // the pattern and settings as they were when it was armed
    };
    GenerateTake generate_take;
    void generate_take_end(bool whole);
    void key(int key, int velocity, bool down, int cutoff = -1); // cutoff: a 16 Levels Filter pad's, to the arp
    // Ends whatever `pad` still sounds, on the track it played. Every pad release comes here, whichever
    // page or layer took it (the shell), so a page change while a pad is down never leaves a note on.
    void release_pad(unsigned pad);

    // MIDI in (parity phase 9, shell/midi_io.cpp): a note on track `t` as its pads would play it, but straight (no chord,
    // layout or response curve) and never sent out again; on the selected track it records as a pad does under Seq Record.
    void midi_key(unsigned t, int note, int velocity, bool down);
    void midi_release_all();                                // the input went away: every note it holds ends
    std::array<std::bitset<128>, track_count> midi_held {};  // keys MIDI in holds, by track
    // Whether a note is held on track `t`: a key MIDI in holds there, or a pad (they play the selected track).
    bool holds_notes(unsigned t) const {
        return midi_held[t % track_count].any() || (t % track_count == ui.track % track_count && held_pads()) || render_holds(t);
    }
    uint16_t fader_bent = 0; // tracks whose pitch bend the fader moved: shell/fader.cpp brings each back to the middle
    std::array<std::array<int32_t, 128>, track_count> midi_played {}; // what each of them plays
    bool midi_every_key(const Track& tr) const;              // 16 Levels on a kit pad: the whole keyboard is that pad
    // An instrument loaded onto a pad: its envelope and velocity go onto the pad once read.
    struct LandingPad { uint8_t track = 0; uint8_t pad = 0; uint16_t slot = 0; };
    std::vector<LandingPad> landing_pads;
    void land_instruments();
    bool refuse_instrument(const char* job);                 // true, and says so, when the last pad holds one
    // Stage's ZONES (round 3 "instrument C"): a press of kit pad `kit` of the selected track, `semitones` from its
    // note, at `velocity`: when the pad holds an instrument, the zone it reaches is the zone in hand.
    void follow_zone(unsigned kit, int semitones, int velocity);
    bool from_midi = false;                                 // note() is playing what came in: not echoed out
    uint16_t midi_echo = 0;                                 // roadmap P4 (M3): but echoed on these MIDI tracks' own ports
    void change_midi(unsigned row, int way);                // one step along a MIDI Config row (shell/midi_config_rows.h)
    void set_midi(unsigned row, unsigned value);            // K1 on a MIDI Config row: its value as a list
    void reset_settings();                                  // MIDI Config's Reset Factory Settings, after B3
    // MIDI Panic (MIDI Config's row, `melodee-midi panic`): every note here ends, and MIDI out sends All Sound Off,
    // All Notes Off and pitch bend centre on every channel of every port (shell/midi_io.cpp, counting these).
    void midi_panic();
    unsigned midi_panics = 0;
    // Found OS 0.10.16: STOP pressed twice, every sound cut (Command::Type::SoundOff and MIDI out's panic, no notice).
    void sound_off();
    unsigned sound_offs = 0;

private:
    void double_notes();
    void scale_notes(bool slower);
    unsigned held_pads() const { unsigned n = 0; for (auto& pad : pad_keys) n += pad[0] >= 0; return n; }
    bool render_holds(unsigned t) const { // a pad down on Render's player of track `t`
        for (unsigned p = 0; p < 16; ++p) if ((render_held >> p & 1) && pad_track[p] % track_count == t % track_count) return true;
        return false;
    }
    std::array<uint32_t, 4> taps {};
    unsigned tap_count = 0;
    // cutoff: 16 Levels Filter's, kept with the note (roadmap P3). Found OS 0.10.25: `press` a Render press's number
    // (render_out(), 0 for any other note) and `notes` how many its chord has: written where it was heard, Rec quantize
    // or not (Worn PK, 2026-12-06), and a chord of two or more given one chord number in the pattern it goes into
    // (press_chords), its notes all within a beat of its first (shell/roll_chord.h chord_reach).
    void record(int key, int velocity, int cutoff = -1, uint32_t press = 0, unsigned notes = 0);
    void record_release(int key);
    struct PressChord { uint32_t press = 0, first = 0; uint8_t track = 0; uint16_t pattern = 0, chord = 0; };
    std::array<PressChord, 16> press_chords {}; // the presses recorded lately, the oldest given up first
    unsigned press_chords_next = 0;
    // Found OS: Render's notes (shell/render_jobs.cpp).
    uint64_t render_now() const;          // the control's stamp, or now: the player's clock (CLOCK_MONOTONIC ns)
    void render_press(unsigned pad, uint8_t velocity);
    void render_release(unsigned pad);
    void render_out();                    // the notes Render's player made, sent and recorded as any pad's
    // While render_out() sends a chord: the patterns its notes are recorded into get one copy for the audio thread
    // when it is done, not one a note (sync_pattern()).
    bool sync_held = false;
    int sync_waiting = -1;                // track << 8 | pattern
};

} // namespace melodee
