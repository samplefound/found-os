// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// Roadmap P5's scenes, as Found OS 0.10 has them (Worn PK, 2026-11-29: "A Sequence has the same number of bars for all
// 16 tracks within along with the same tempo"): a sequence owns its notes, sequence n being pattern n on every track
// (model/sequence_columns.h), with a name, a tempo, a key and scale and a color of its own (model/project.h Scene) and
// each track's mute in it (Track::scene_mutes). A pick waits for the sequence playing to end (shell/chain_jobs.cpp);
// launching puts every track on pattern n on the bar it takes over on, its tempo and mutes with it (the audio thread's),
// its key and scale there too (sequence_tick()). A mute set by hand is kept in the sequence in hand (keep_mute()).
// Melodee's links (a sequence keeping another number's pattern), follow actions, CAPTURE, pattern chains and BPM per
// pattern are gone: an older file's are converted as it opens (model/project_file.cpp).
#include "melodee/shell/context.h"
#include "melodee/shell/ask.h"
#include "melodee/shell/sequences.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/engine/engine_host.h"
#include <algorithm>
#include <string>

namespace melodee {
using Type = Command::Type;

namespace {
std::string seq_name(const Project& project, unsigned n) {
    n %= pattern_count;
    const auto& s = project.scenes[n];
    return "SEQ " + std::to_string(n + 1) + (s.name[0] ? std::string(" ") + s.name : std::string());
}
std::string bpm_text(unsigned tenths) {
    return std::to_string(tenths / 10) + (tenths % 10 ? "." + std::to_string(tenths % 10) : std::string()) + " BPM";
}
} // namespace

void Context::launch_scene(unsigned scene, bool quiet) {
    scene %= pattern_count;
    if (host.song_playing()) { // the song plays the tracks: in hand only (its clips' patterns are the song's)
        for (auto& track : project.tracks) track.pattern = uint8_t(scene);
        project.scene = uint8_t(scene);
        ui.lead_pattern = uint8_t(scene);
        return;
    }
    if (sequence_blank(project, patterns, scene)) { // never made: 4 bars at the project's tempo, key and scale
        make_blank(project, patterns, scene);
        for (unsigned t = 0; t < track_count; ++t) sync_pattern(t, scene);
        generate_tick(); // Found OS 0.10.3: Generate off there, the engine told
        dirty = true;
    }
    const bool waits = host.playing() && !host.song_playing();
    const unsigned was = project.scene % pattern_count;
    for (unsigned t = 0; t < track_count; ++t) launch(t, scene); // every track, used or not: the next bar while playing
    send({Type::SceneTempo, 0, 0, 0, int16_t(project.scene_tempo(scene))}); // on the bar the patterns take over on (stopped, at once)
    uint16_t set = 0, muted = 0; // its mutes, on that bar too
    for (unsigned t = 0; t < track_count; ++t) {
        auto& track = project.tracks[t];
        if (!track.used()) continue;
        const bool on = scene_muted(track, scene);
        set = uint16_t(set | 1u << t);
        if (on) muted = uint16_t(muted | 1u << t);
        dirty |= track.mix.mute != on;
        track.mix.mute = on;
    }
    if (set) send({Type::SceneMutes, 0, 0, set, int16_t(muted)});
    project.scene = uint8_t(scene);
    scene_waiting = -1;
    if (waits) { // its tempo, key and scale go live as it takes over, on the next bar line
        const uint32_t bar = std::max(1u, project.bar_ticks());
        takeover = {int16_t(scene), int16_t(was), (host.ticks() + bar - 1) / bar * bar}; // the first line at or after the next tick
    } else {
        takeover = {};
        take_live(scene);
    }
    ui.seq_next = waits ? int16_t(scene) : int16_t(-1);
    ui.seq_now = int16_t(waits ? was : scene);
    if (quiet) return;
    notice(seq_name(project, scene) + ", " + bpm_text(project.scene_tempo(scene)));
}

void Context::take_live(unsigned scene) {
    scene %= pattern_count;
    const unsigned tempo = std::clamp(project.scene_tempo(scene), 300u, 3000u);
    dirty |= project.tempo != tempo || project.root != project.scene_root(scene) || project.scale != project.scene_scale(scene);
    project.tempo = uint16_t(tempo);
    project.root = uint8_t(project.scene_root(scene) % 12); // the pads and Render play it now (recorded notes never move)
    project.scale = uint8_t(project.scene_scale(scene));
}

void Context::pick_sequence(unsigned n) {
    n %= pattern_count;
    if (host.song_playing()) { notice("Not while the song plays"); return; } // the song plays the tracks
    if (sequence_blank(project, patterns, n)) { // made as it is picked, so its 4 bars show while it waits
        make_blank(project, patterns, n);
        for (unsigned t = 0; t < track_count; ++t) sync_pattern(t, n);
        generate_tick(); // Found OS 0.10.3: Generate off there, the engine told
        dirty = true;
    }
    if (!host.playing()) { launch_scene(n); return; } // stopped: in hand at once
    const unsigned next = takeover.scene >= 0 ? unsigned(takeover.scene) : project.scene % pattern_count; // plays next anyway
    if (n == next) { // the one playing picked again: the wait taken back (Found OS's call)
        if (scene_waiting >= 0) { scene_waiting = -1; ui.seq_next = takeover.scene; notice(seq_name(project, n) + " plays on"); }
        return;
    }
    scene_waiting = int16_t(n); // a newer pick in place of one waiting
    ui.seq_next = int16_t(n);
    notice(seq_name(project, n) + " next");
    sequence_tick(); // already in the last bar: launched now, for the bar line
}

// Found OS 0.10.4, START (Worn PK, 2026-11-30: "I like your plan for MIDI capture with Recall. Let's exclude audio from
// Recall for now"): Sequences' Shift + K1, SEQ held's too. The card shows the bar turned to; once the turning has stopped
// start_quiet_ms, that bar is the sequence's top on every track together (notes, Motion, kept punch-ins), one undo
// step, and the pot picks the card up again at BAR 1, so a touch after can't move it twice (a pot keeps its place; the
// card's bar goes back to 1). Every track together, as Double and Half Seq go (settled 2026-11-29). Stopped only:
// moving the top under the playhead would mean moving the player's clock (Claude's call, open to his review). Not on a
// sequence holding an audio take (Claude's reading of "exclude audio"), nor on a Free one.
constexpr uint32_t start_quiet_ms = 400;

void Context::start_turn(unsigned scene, int bar) {
    ui.start_pending = uint8_t(std::clamp(bar, 1, 255));
    ui.start_scene = uint8_t(scene % pattern_count);
    ui.start_due = std::max<uint32_t>(now + start_quiet_ms, 1);
}

void Context::start_tick() {
    if (!ui.start_due || now < ui.start_due) return;
    const unsigned bar = ui.start_pending, scene = ui.start_scene;
    ui.start_due = 0;
    ui.start_pending = 0;
    if (ui.last_pot >= 0) { auto& pot = ui.pots[size_t(ui.last_pot) % ui.pots.size()]; pot.engaged = false; pot.bound = 0; } // picked up again at BAR 1
    if (bar > 1 && scene == project.scene % pattern_count) start_from(scene, bar);
}

bool Context::start_from(unsigned n, unsigned bar) {
    n %= pattern_count;
    if (host.playing()) { notice("START: stop first"); return false; }
    const uint32_t bar_ticks = std::max(1u, project.bar_ticks()), length = seq_ticks(n);
    if (patterns.at[ui.track % track_count][n].is_free() || length < 2 * bar_ticks) { notice("START: not on this sequence"); return false; }
    for (unsigned t = 0; t < track_count; ++t)
        if (patterns.at[t][n].audio.used()) { notice("START: not with an audio take"); return false; }
    const unsigned bars = length / bar_ticks, by = (bar - 1) % bars;
    if (!by) return false;
    close_gesture();
    Edit edit;
    edit.what = "Start at bar " + std::to_string(by + 1);
    edit.track = ui.track;
    edit.column = int16_t(n);
    for (unsigned t = 0; t < track_count; ++t) {
        Pattern turned = patterns.at[t][n];
        if (!rotate_pattern(turned, by * bar_ticks)) continue;
        edit.column_before.push_back({uint8_t(t), patterns.at[t][n]});
        edit.column_after.push_back({uint8_t(t), std::move(turned)});
    }
    if (edit.column_after.empty()) { notice("Nothing to move"); return false; }
    for (const auto& [t, value] : edit.column_after) restore_pattern(t, n, value);
    edits.push(std::move(edit));
    dirty = true;
    notice("Bar " + std::to_string(by + 1) + " is bar 1 now");
    return true;
}

// Its own tempo: the one in hand's is the live tempo too (set_tempo()).
void Context::set_scene_tempo(unsigned scene, int tenths) {
    scene %= pattern_count;
    tenths = std::clamp(tenths, 300, 3000);
    if (scene == project.scene % pattern_count) { set_tempo(tenths); return; }
    auto& s = project.scenes[scene];
    if (s.tempo == tenths) return;
    s.tempo = uint16_t(tenths);
    dirty = true;
}

void Context::set_scene_colour(unsigned scene, int colour) {
    auto& s = project.scenes[scene % pattern_count];
    uint8_t value = uint8_t(std::clamp(colour, 0, 16));
    if (s.colour == value) return;
    s.colour = value;
    dirty = true;
}

void Context::name_scene(unsigned scene) {
    name_scene_at = uint8_t(scene % pattern_count);
    const auto& s = project.scenes[name_scene_at];
    open_name(NameTarget::Scene, s.name[0] ? std::string(s.name) : "SEQ " + std::to_string(name_scene_at + 1), sizeof(Scene::name) - 1, true);
}

void Context::name_track(unsigned t) {
    name_track_at = uint8_t(t % track_count);
    const auto& track = project.tracks[name_track_at];
    if (!track.used()) return;
    open_name(NameTarget::Track, track.name[0] ? std::string(track.name) : "TRACK " + std::to_string(name_track_at + 1), name_length - 1, true);
}

// A sequence's Scene and mutes as they are now, for an undo.
static SceneState scene_state(const Project& project, unsigned scene) {
    SceneState state;
    state.index = uint8_t(scene % pattern_count);
    state.scene = project.scenes[state.index];
    for (unsigned t = 0; t < track_count; ++t)
        if (scene_muted(project.tracks[t], state.index)) state.muted = uint16_t(state.muted | 1u << t);
    return state;
}

SceneState Context::scene_state_of(unsigned n) const { return scene_state(project, n); }

void Context::scene_mutes_to_mixer(unsigned n) {
    n %= pattern_count;
    if (n != project.scene % pattern_count || host.song_playing() || song_muting) return; // the song keeps them aside
    for (unsigned t = 0; t < track_count; ++t) {
        auto& track = project.tracks[t];
        const bool on = scene_muted(track, n);
        if (!track.used() || track.mix.mute == on) continue;
        track.mix.mute = on;
        send({Type::Mute, uint8_t(t), 0, 0, int16_t(on)});
    }
}

// ERASE + pad on Sequences: one holding notes asks first (Found OS's call: it takes every track's notes in it).
void Context::clear_scene(unsigned scene) {
    scene %= pattern_count;
    if (!sequence_used(project, patterns, scene)) { notice(seq_name(project, scene) + " is empty"); return; }
    if (sequence_holds(patterns, scene)) { ask(*this, UiState::Ask::ClearSequence, int(scene)); return; }
    clear_scene_now(scene);
}

// Every track's pattern n emptied (its length stays), its name, tempo, key, color and mutes gone; one undo. Picked
// again it is made anew, 4 bars at the project's tempo.
void Context::clear_scene_now(unsigned scene) {
    scene %= pattern_count;
    if (ui.recording) { notice("Clear: not in a take"); return; }
    close_gesture();
    Edit edit;
    edit.what = "Clear " + seq_name(project, scene);
    edit.track = ui.track;
    edit.column = int16_t(scene);
    edit.scene_before = std::make_unique<SceneState>(scene_state(project, scene));
    const uint32_t length = seq_ticks(scene);
    for (unsigned t = 0; t < track_count; ++t) {
        edit.column_before.push_back({uint8_t(t), patterns.at[t][scene]});
        Pattern empty;
        empty.length = length;
        empty.free = false;
        restore_pattern(t, scene, empty);
        edit.column_after.push_back({uint8_t(t), empty});
        set_scene_muted(project.tracks[t], scene, false);
    }
    project.scenes[scene] = Scene {};
    edit.scene_after = std::make_unique<SceneState>(scene_state(project, scene));
    const std::string what = edit.what;
    edits.push(std::move(edit));
    dirty = true;
    notice(what.substr(6) + " cleared");
}

// Shift + Erase, then a pad: the sequence in hand (`from`) into `to`. One in use asks first.
void Context::copy_scene(unsigned from, unsigned to) {
    from %= pattern_count; to %= pattern_count;
    if (from == to) return;
    if (!sequence_used(project, patterns, from)) { notice(seq_name(project, from) + " is empty"); return; }
    if (sequence_used(project, patterns, to)) { ask(*this, UiState::Ask::CopySequence, int(to)); return; } // Do it copies the one in hand
    copy_scene_now(from, to);
}

// Every track's pattern `from` copied whole into `to` (notes, Motion, punches, its length, everything a pattern
// carries; Generate's printed mark with it), and its name, tempo, key, scale, color and mutes; one undo.
void Context::copy_scene_now(unsigned from, unsigned to) {
    from %= pattern_count; to %= pattern_count;
    if (from == to) return;
    if (ui.recording) { notice("Copy: not in a take"); return; }
    close_gesture();
    const std::string a = seq_name(project, from), b = "SEQ " + std::to_string(to + 1);
    Edit edit;
    edit.what = "Copy " + a + " to " + b;
    copy_scene_into(from, to, edit);
    edits.push(std::move(edit));
    dirty = true;
    notice(a + " to " + b);
}

// The copy itself, into `edit` (its parts before and after), for COPY on Sequences and on Song (Found OS 0.10.10).
void Context::copy_scene_into(unsigned from, unsigned to, Edit& edit) {
    from %= pattern_count; to %= pattern_count;
    edit.track = ui.track;
    edit.column = int16_t(to);
    edit.scene_before = std::make_unique<SceneState>(scene_state(project, to));
    for (unsigned t = 0; t < track_count; ++t) {
        edit.column_before.push_back({uint8_t(t), patterns.at[t][to]});
        edit.column_after.push_back({uint8_t(t), patterns.at[t][from]});
        auto& generate = project.tracks[t].generate;
        if (generate.printed.test(from) != generate.printed.test(to)) {
            edit.generates_before.push_back({uint8_t(t), generate});
            generate.printed.set(to, generate.printed.test(from));
            edit.generates_after.push_back({uint8_t(t), generate});
        }
        set_scene_muted(project.tracks[t], to, scene_muted(project.tracks[t], from));
    }
    for (const auto& [t, value] : edit.column_after) restore_pattern(t, to, value);
    project.scenes[to] = project.scenes[from];
    if (!edit.generates_after.empty()) generate_tick(); // the engine told what is printed
    edit.scene_after = std::make_unique<SceneState>(scene_state(project, to));
}

// Found OS 0.10.5, Copy Tracks (Sequences' SHIFT + B2, where CAPTURE was; the mockup's screen 5, settled by Worn PK,
// 2026-11-29: "All picks are fine"): FROM starts on the sequence in hand, INTO on the next one (the one before, at the
// end of a bank), no track lit.
void Context::open_track_copy() {
    if (ui.copying != UiState::Copying::Off) ui.stop_copying();
    const unsigned hand = project.scene % pattern_count, bank = hand / pattern_pads;
    ui.track_copy = {};
    ui.track_copy.open = true;
    ui.track_copy.bank = uint8_t(bank);
    ui.track_copy.from = uint8_t(hand);
    ui.track_copy.into = uint8_t((hand + 1) / pattern_pads == bank ? hand + 1 : hand - 1);
}

// B3 COPY: each lit track's pattern FROM copied into INTO, in place of what it had there: repeated to fill a longer
// sequence, cut at the end of a shorter one (settled 2026-11-29). A lit track with nothing in FROM is cleared in INTO.
// Generate's on or off in FROM comes with the track (Worn PK, 2026-11-30: "I could copy a Generate track between
// Sequences and use Generate to make slight edits to the main rhythm"); INTO's mutes, name, tempo, key and scale stay
// its own (Worn PK, 2026-11-30: mutes "no", and notes are never moved to INTO's key). INTO never made (blank, or Free
// with nothing in it) is made at FROM's length on the project's tempo, key and scale (Claude's call). One undo.
bool Context::copy_tracks() {
    auto& sheet = ui.track_copy;
    const unsigned from = sheet.from % pattern_count, into = sheet.into % pattern_count;
    uint16_t picked = 0;
    unsigned count = 0, first = 0;
    for (unsigned t = track_count; t-- > 0;)
        if ((sheet.picked >> t & 1u) && project.tracks[t].used()) { picked |= uint16_t(1u << t); ++count; first = t; }
    if (ui.recording) { notice("Copy: not in a take"); return false; }
    if (from == into) { notice("Copy: pick another sequence"); return false; }
    if (!count) { notice("Pick the tracks to copy"); return false; }
    close_gesture();
    const std::string to = "SEQ " + std::to_string(into + 1);
    const std::string what = count == 1 ? "Track " + std::to_string(first + 1) + " to " + to : std::to_string(count) + " tracks to " + to;
    Edit edit;
    edit.what = "Copy " + what;
    edit.track = ui.track;
    edit.column = int16_t(into);
    edit.scene_before = std::make_unique<SceneState>(scene_state(project, into));
    std::array<GenerateSettings, track_count> generate_was;
    for (unsigned t = 0; t < track_count; ++t) {
        edit.column_before.push_back({uint8_t(t), patterns.at[t][into]}); // every track: making INTO sets every length
        generate_was[t] = project.tracks[t].generate;
    }
    const uint32_t bar = std::max(1u, project.bar_ticks());
    const uint32_t from_ticks = whole_bars(seq_ticks(from), bar, project.max_length());
    if (sequence_blank(project, patterns, into)) {
        make_blank(project, patterns, into, from_ticks / bar);
        for (unsigned t = 0; t < track_count; ++t) sync_pattern(t, into);
    } else if (!sequence_holds(patterns, into) && patterns.at[0][into].free) {
        sequence_to(into, from_ticks);
    }
    const uint32_t length = seq_ticks(into);
    for (unsigned t = 0; t < track_count; ++t) {
        if (!(picked >> t & 1u)) continue;
        Pattern p = patterns.at[t][from];
        if (p.length > length) { p.cut(length); p.length = length; p.fit_lanes(); }
        else if (p.length < length) write_out(p, length);
        p.free = false;
        restore_pattern(t, into, p);
        auto& generate = project.tracks[t].generate;
        generate.printed.set(into, generate.printed.test(from));
    }
    for (unsigned t = 0; t < track_count; ++t) {
        edit.column_after.push_back({uint8_t(t), patterns.at[t][into]});
        if (generate_was[t].printed != project.tracks[t].generate.printed) {
            edit.generates_before.push_back({uint8_t(t), generate_was[t]});
            edit.generates_after.push_back({uint8_t(t), project.tracks[t].generate});
        }
    }
    if (!edit.generates_after.empty()) generate_tick(); // the engine told what is printed
    edit.scene_after = std::make_unique<SceneState>(scene_state(project, into));
    edits.push(std::move(edit));
    dirty = true;
    sheet.open = false;
    notice(what);
    return true;
}

void Context::keep_mute(unsigned t, bool on) {
    t %= track_count;
    if (host.song_playing() || !project.tracks[t].used()) return; // the song plays the tracks: nothing is kept
    const unsigned n = project.scene % pattern_count;
    if (scene_muted(project.tracks[t], n) == on) return;
    set_scene_muted(project.tracks[t], n, on);
    dirty = true;
}

// The key and scale where they are set today (SAMPLE held, K1 KEY and K2 SCALE): live, and the sequence in hand's own;
// one the same as the project's follows the project's again. Recorded notes never move with it (Worn PK, 2026-11-29:
// "No, pads and Render only").
void Context::set_key(int root, int scale) {
    root = std::clamp(root, 0, 11);
    scale = std::clamp(scale, 0, 255);
    auto& s = project.scenes[project.scene % pattern_count];
    const uint8_t own_root = root == project.home_root ? scene_home : uint8_t(root);
    const uint8_t own_scale = scale == project.home_scale ? scene_home : uint8_t(scale);
    dirty |= project.root != root || project.scale != scale || s.root != own_root || s.scale != own_scale;
    project.root = uint8_t(root);
    project.scale = uint8_t(scale);
    s.root = own_root;
    s.scale = own_scale;
}

// The project's own tempo, key and scale (the Tempo page's SHIFT + K1 to K3), where every sequence made from now on
// starts; a sequence on the project's key follows its key and scale, the one in hand at once.
void Context::set_home(HomeWhat what, int value) {
    switch (what) {
    case HomeWhat::Root: project.home_root = uint8_t(std::clamp(value, 0, 11)); break;
    case HomeWhat::Scale: project.home_scale = uint8_t(std::clamp(value, 0, 255)); break;
    case HomeWhat::Tempo: project.home_tempo = uint16_t(std::clamp(value, 300, 3000)); break;
    }
    const unsigned n = project.scene % pattern_count;
    if (what != HomeWhat::Tempo) { project.root = uint8_t(project.scene_root(n) % 12); project.scale = uint8_t(project.scene_scale(n)); }
    dirty = true;
}

unsigned Context::tempo_now() const {
    if (!project.song.tempo.empty() && host.song_playing() && host.playing()) return host.tempo_now(); // the lane's, as it plays
    return project.tempo;
}

// Roadmap P5: the song's tempo lane, from Song's Shift + K1 (the tempo at the cursor's bar; under 30 BPM none there)
// and Shift + K2 (stepped to on its bar, or ramped to from the point before); one undo a turn, the song's.
void Context::set_song_tempo(unsigned bar, int tenths) {
    auto& lane = project.song.tempo;
    if (tenths <= 0) { if (!lane.erase(bar)) return; }
    else {
        int at = lane.at_bar(bar);
        bool ramp = at >= 0 && lane.points[size_t(at)].ramp;
        if (at >= 0 && lane.points[size_t(at)].tempo == unsigned(tenths)) return;
        if (!lane.set(bar, unsigned(tenths), ramp)) { notice("Tempo lane full"); return; }
    }
    sync_song();
    dirty = true;
}

void Context::set_song_tempo_shape(unsigned bar, bool ramp) {
    auto& lane = project.song.tempo;
    int at = lane.at_bar(bar);
    if (at < 0 || lane.points[size_t(at)].ramp == ramp) return;
    lane.points[size_t(at)].ramp = ramp;
    sync_song();
    dirty = true;
}

// MIDI thread, often: the bank in view follows the selected track's pattern (playing, else the one that will) when
// that changes.
void Context::follow_tick() {
    unsigned shown = host.playing() ? unsigned(host.pattern_of(ui.track % track_count)) % pattern_count : track().pattern % pattern_count;
    if (int(shown) != ui.bank_seen) { ui.bank_seen = int16_t(shown); ui.pattern_bank = uint8_t(shown / pattern_pads); }
}

} // namespace melodee
