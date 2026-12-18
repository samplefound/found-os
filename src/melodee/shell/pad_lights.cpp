// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// The pads' lights, a function a context (shell/pad_lights.h). Each says what
// a press does there, in the grammar of shell/pad_light.h: the track's colour
// for its own pads (a kit pad's own colour when it has one), white for the panel's jobs and the one in your hand, red
// for a loss or a recording; Faint, Dim, Mid and Full for how much; a blink
// for a wait, a flare for a sound, a pulse for the count.
#include "melodee/shell/pad_lights.h"
#include "melodee/shell/erase_copy.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/shell/features.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/pad_fx_info.h"
#include "melodee/engine/voice_tap.h"
#include "melodee/model/pad_params.h"
#include "melodee/model/scales.h"
#include "melodee/shell/lesson.h"
#include "melodee/shell/looper_jobs.h"
#include "melodee/shell/menu.h"
#include "melodee/shell/mute_mode.h"
#include "melodee/shell/mixer_channels.h"
#include "melodee/shell/render_pads.h"
#include "melodee/shell/generate_source.h"
#include "melodee/shell/roll.h"
#include "melodee/shell/sequences.h"
#include "melodee/shell/track_copy.h"
#include "melodee/shell/shift_pad_jobs.h"
#include "melodee/shell/stage_map.h"
#include "melodee/shell/mix_hub.h"
#include "melodee/shell/step_edit.h"
#include "melodee/shell/step_lane.h"
#include "melodee/model/slice_banks.h"
#include "melodee/shell/zoom_view.h"
#include <algorithm>
#include <cmath>

namespace melodee {
using namespace pad_light;

namespace {

const Track& selected(const PadScene& s) { return s.project.tracks[s.ui.track % track_count]; }
unsigned selected_index(const PadScene& s) { return s.ui.track % track_count; }
// The pattern the pages edit (Context::pattern()).
const Pattern& shown(const PadScene& s) { return s.patterns.at[selected_index(s)][selected(s).pattern % pattern_count]; }
// The selected kit's pad `kit` muted as heard now: a mute lane playing may have moved it (issue 32).
bool muted_now(const PadScene& s, unsigned kit) {
    unsigned t = selected_index(s);
    int position = s.host.playing() ? s.host.position_of(t) : -1;
    return pad_muted_now(selected(s), s.patterns.at[t][s.host.pattern_of(t) % pattern_count], position, kit);
}
unsigned kit_of(const Track& t, unsigned pad) { return t.bank % sampler_banks * 16 + pad % 16; }
bool held(const PadScene& s, unsigned pad) { return s.ui.held_pads & (1u << pad); }
// Notes go into the pattern now: Seq Record, past its count-in.
bool writing(const PadScene& s) { return s.ui.recording && s.host.playing() && !s.host.count_in(); }
// A track's meter, 0 at -48 dB up to 1 at 0 dB, as the Tracks page draws it.
float meter(const PadScene& s, unsigned t) {
    float m = s.host.meter(t);
    return m > 0 ? std::clamp((20 * std::log10(m) + 48) / 48, 0.0f, 1.0f) : 0;
}
// 16 Levels plays the pads (Context::play_pad()).
bool levels_on(const Track& t) {
    return t.levels || (t.engine != EngineKind::Sampler && t.layout == PadLayout::Levels);
}
bool any_solo(const Project& p) {
    for (const auto& t : p.tracks) if (t.used() && t.mix.solo) return true;
    return false;
}
// The keys holding notes in a pattern.
std::array<bool, 192> keys_in(const Pattern& p) {
    std::array<bool, 192> out {};
    for (const auto& e : p.events) if (e.tick < p.length) if (e.key < 192) out[e.key] = true;
    return out;
}

// What sounds now, pad by pad: a voice's envelope (a kit), or the pattern at
// the playhead (plug-in and MIDI tracks have no voice taps); and a pad let
// go, fading (Settings > LIGHTS > Pad fade).
struct Heard {
    std::array<float, 16> level {};
    std::array<float, 16> levels {}; // under 16 Levels: what each level's pad sounds (levels_sound())
    std::array<float, 16> hand {};
};
float levels_sound(const PadScene& s, unsigned pad);
// A pattern's note at `pos`: its velocity while held, fading over a sixteenth after (round the loop).
float note_now(const Event& e, uint32_t pos, uint32_t length) {
    uint32_t since = pos >= e.tick ? pos - e.tick : pos + length - e.tick;
    uint32_t gate = std::max<uint32_t>(e.length, 1);
    float v = e.velocity / 127.0f;
    if (since < gate) return v;
    uint32_t after = since - gate;
    return after < sixteenth_ticks ? v * (1 - float(after) / sixteenth_ticks) : 0;
}
Heard heard_now(const PadScene& s) {
    Heard out;
    const auto& t = selected(s);
    unsigned at = selected_index(s);
    if (t.engine == EngineKind::Sampler) {
        unsigned first = t.bank % sampler_banks * 16;
        if (s.taps.track == at)
            for (unsigned n = 0; n < s.taps.count && n < TrackTaps::voices; ++n) {
                const auto& v = s.taps.voice[n];
                if (v.pad < int(first) || v.pad >= int(first + 16) || (v.flags & tap::Choked)) continue;
                auto& level = out.level[unsigned(v.pad) - first];
                level = std::max(level, v.level);
            }
    } else if (t.used() && s.host.playing() && s.host.position_of(at) >= 0) {
        const auto& p = s.patterns.at[at][s.host.pattern_of(at) % pattern_count];
        if (p.length) {
            std::array<int, 16> keys {};
            for (unsigned pad = 0; pad < 16; ++pad) keys[pad] = render_pads(t) ? -1 : pad_key(s.project, t, pad); // Found OS: a Render pad has no one key
            uint32_t pos = uint32_t(s.host.position_of(at)) % p.length;
            for (const auto& e : p.events) {
                if (e.tick >= p.length) break;
                float v = note_now(e, pos, p.length);
                if (v <= 0) continue;
                for (unsigned pad = 0; pad < 16; ++pad)
                    if (keys[pad] == int(e.key)) out.level[pad] = std::max(out.level[pad], v);
            }
        }
    }
    const float fade = float(std::max<uint32_t>(s.ui.settings.fade_ms(), 1)); // Settings > LIGHTS > Pad fade
    if (levels_on(t)) for (unsigned pad = 0; pad < 16; ++pad) out.levels[pad] = levels_sound(s, pad);
    if (s.glow) { // a sound falls no faster than a pad let go fades
        int owner = int(at) * 256 + int(t.bank) * 2 + int(levels_on(t));
        auto& g = *s.glow;
        float keep = g.owner == owner && s.now >= g.at ? std::exp(-float(s.now - g.at) / fade) : 0.0f;
        auto fade = [&](std::array<float, 16>& now, std::array<float, 16>& kept) {
            for (unsigned pad = 0; pad < 16; ++pad) {
                float faded = kept[pad] * keep;
                now[pad] = std::max(now[pad], faded > 0.002f ? faded : 0.0f);
                kept[pad] = now[pad];
            }
        };
        fade(out.level, g.level);
        fade(out.levels, g.levels);
        g.at = s.now; g.owner = owner;
    }
    if (s.let_go)
        for (unsigned pad = 0; pad < 16; ++pad) {
            uint32_t up = (*s.let_go)[pad];
            if (!up || held(s, pad) || s.now + 1 < up) continue;
            uint32_t since = s.now + 1 - up;
            if (since < 4 * fade) out.hand[pad] = std::exp(-float(since) / fade);
        }
    return out;
}
// A held pad in Found OS: its own color at full, not white (Worn PK, 2026-11-25, on the unit: "yes, track color");
// a pad with no color of its own (an empty pad, a note out of the key) takes the selected track's.
Look in_hand(const PadScene& s, const Look& base) {
    return screen_color(base.hue) ? of(base.colour, base.hue, full) : track(selected_index(s), full);
}
// A sound's peak: a colored pad's own color at full, a white one (a note out of the key) white at full.
Look peak_of(const Look& base) { return screen_color(base.hue) ? of(base.colour, base.hue, full) : white(full); }

// A pad that plays: held, in its color (red while it writes into the pattern); else its look, flaring as it sounds.
Look playing(const PadScene& s, const Heard& snd, const Look& base, unsigned pad) {
    if (held(s, pad)) return writing(s) ? red(full) : in_hand(s, base);
    if (writing(s)) return red_flare(flare(base, snd.level[pad]), snd.hand[pad]); // a hit just written
    return flare(base, std::max(snd.level[pad], snd.hand[pad]));
}
// Count-In: every pad pulses white on its beats, the bar's first brighter.
Look counting(const PadScene& s, const Look& look) {
    unsigned beat = s.host.count_in();
    if (!beat || !s.count_beat_at || s.now < s.count_beat_at) return look;
    auto sig = s.project.time_signature();
    float bpm = std::max(s.host.tempo_now() / 10.0f, 20.0f);
    float beat_ms = 60000.0f / bpm * 4.0f / float(std::max<unsigned>(sig.unit, 1));
    float since = float(s.now - s.count_beat_at) / beat_ms;
    if (since >= 1) return look;
    bool first = (beat - 1) % std::max<unsigned>(sig.beats, 1) == 0;
    float level = (first ? mid : faint) * std::pow(1 - since, 3.0f);
    return level > 0.01f ? brighter(look, white(level)) : look;
}

// ---- the track's own pads: a kit, a synth or MIDI track, 16 Levels
// Kit pad `kit` in its own colour (Stage's COLOUR, an MPC kit's), else the track's; Hue::Track either way.
Look kit_hue(const PadScene& s, unsigned kit, float level) {
    uint32_t own = selected(s).pads[kit % sampler_pads].colour;
    return own ? of(own, Hue::Track, level) : track(selected_index(s), level);
}
Look kit_base(const PadScene& s, unsigned pad) {
    const auto& t = selected(s);
    unsigned kit = kit_of(t, pad);
    bool used = t.pads[kit].used();
    if (used && muted_now(s, kit)) return red(faint); // a muted pad says so on every page
    if (kit == t.last_pad) return kit_hue(s, kit, full); // the pad selected, empty too: what the pages edit and load into
    return used ? kit_hue(s, kit, dim) : Look {};
}
// Where `key` sits in the track's key, 0 its root: the project's root moved by the track's transpose, as its Scale pads
// are (Found OS: an instrument has none, model/scales.h pad_transpose()).
unsigned key_degree(const Project& project, const Track& t, int key) {
    return unsigned(((key - int(project.root) - pad_transpose(t)) % 12 + 12) % 12);
}
bool in_key(const Project& project, unsigned degree) { return (scales()[project.scale % scales().size()].mask >> degree) & 1; }
// A pad's note by its place in the key (Keys and 16 Levels alike): the key's roots in track `at`'s colour, its other
// notes white, out of the key white Faint.
Look note_look(const Project& project, unsigned at, unsigned degree) {
    if (!degree) return track(at, mid);
    return white(in_key(project, degree) ? dim : faint);
}
Look keys_base(const PadScene& s, unsigned pad) {
    const auto& t = selected(s);
    if (!t.used()) return {};
    int key = pad_note(s.project, t, pad).key;
    if (drum_pads(t)) { // Drums pads: lit as a kit's, the drum hit last Full; a pad the plug-in has no voice on, dark
        if (s.ui.drum_voices.any() && !s.ui.drum_voices.at(key)) return {};
        return track(selected_index(s), key == int(t.last_note) ? full : dim);
    }
    // Found OS, Render: every pad a chord, Dim in the track's color, the last pad played Mid (K1 VOICING's); held, Full
    // (in_hand), red while it writes.
    if (render_pads(t)) return track(selected_index(s), pad == render_last_pad(s.ui.chord_pad) ? mid : dim);
    if (key < 0) return {}; // Found OS: an instrument's pad past MIDI 127, silent and dark (model/scales.h pad_note())
    // Found OS 0.10.38 (shell/chord_tones.h): the last Render chord heard, its notes in that track's color at Mid, a root
    // among them too; the rest as before.
    if (chord_tones_shown(s.project, s.ui.chord_tones, s.ui.settings.chord_tones, t) && chord_tone(s.ui.chord_tones, key))
        return track(unsigned(s.ui.chord_tones.track), mid);
    return note_look(s.project, selected_index(s), key_degree(s.project, t, key));
}
// 16 Levels: what each pad plays of the one sound, from the lowest pad's to the highest's.
Look levels_base(const PadScene& s, unsigned pad) {
    const auto& t = selected(s);
    if (!t.used()) return {};
    unsigned at = selected_index(s);
    auto kind = LevelsKind(t.levels_kind % unsigned(LevelsKind::Count));
    if (!t.levels || (kind == LevelsKind::Filter && t.engine != EngineKind::Sampler)) kind = LevelsKind::Velocity;
    auto lv = levels_of(s.project, t, pad);
    if (kind == LevelsKind::Zones && levels_instrument(s.project, t)) return lv.none ? Look {} : track(at, full); // a pad a key, the rest dark
    if (kind == LevelsKind::Zones) kind = LevelsKind::Scale; // its pad no instrument: played as Scale
    if (kind == LevelsKind::Tune || kind == LevelsKind::Scale) { // notes: the key's roots in the track's colour, its other notes white
        // Scale goes up the key from its root on pad 1. Tune: a synth's pad plays its last note moved; a kit's sample
        // stands for the key's root as recorded.
        unsigned degree = kind == LevelsKind::Scale ? unsigned(level_scale_step(s.project, pad) % 12)
                        : t.engine == EngineKind::Sampler ? unsigned((lv.semitones % 12 + 12) % 12)
                                                          : key_degree(s.project, t, std::clamp(int(t.last_note) + lv.semitones, 0, 127));
        return note_look(s.project, at, degree);
    }
    int low = lv.shown, high = lv.shown; // Velocity, Filter: soft to loud, closed to open
    for (unsigned n = 0; n < 16; ++n) { int v = levels_of(s.project, t, n).shown; low = std::min(low, v); high = std::max(high, v); }
    return track(at, high > low ? between(faint, full, float(lv.shown - low) / float(high - low)) : dim);
}
// 16 Levels on a kit: how strongly the one pad's voice sounds.
float levels_voice(const PadScene& s) {
    const auto& t = selected(s);
    if (t.engine != EngineKind::Sampler || s.taps.track != selected_index(s)) return 0;
    float level = 0;
    for (unsigned n = 0; n < s.taps.count && n < TrackTaps::voices; ++n)
        if (s.taps.voice[n].pad == int(t.levels_pad) && !(s.taps.voice[n].flags & tap::Choked)) level = std::max(level, s.taps.voice[n].level);
    return level;
}
// 16 Levels while the track plays: the pattern's notes at the playhead on the pad that plays each, as it was written
// (its pitch, cutoff or velocity). Every level sounds the one kit pad's voice, so the voice cannot say which.
float levels_pattern(const PadScene& s, unsigned pad) {
    const auto& t = selected(s);
    unsigned at = selected_index(s);
    if (!s.host.playing() || s.host.position_of(at) < 0) return 0;
    const auto& p = s.patterns.at[at][s.host.pattern_of(at) % pattern_count];
    if (!p.length) return 0;
    const bool kit = t.engine == EngineKind::Sampler;
    auto kind = LevelsKind(t.levels_kind % unsigned(LevelsKind::Count));
    if (!t.levels || drum_pads(t) || (kind == LevelsKind::Filter && !kit)) kind = LevelsKind::Velocity;
    if (kind == LevelsKind::Zones && !levels_instrument(s.project, t)) kind = LevelsKind::Scale;
    auto lv = levels_of(s.project, t, pad);
    if (lv.none) return 0;
    int key, pitch = -128, velocity = -1, cutoff = -1; // what an event written from this pad holds (-128, -1: any)
    if (kit) {
        key = int(sampler_first_note + t.levels_pad % sampler_pads);
        if (kind == LevelsKind::Velocity) velocity = lv.velocity;
        else if (kind == LevelsKind::Filter) cutoff = lv.cutoff + 1;
        else pitch = lv.semitones;
    } else if (!t.levels) { // a synth's Levels layout: its last note, the pad's velocity
        key = t.last_note; velocity = level_velocity(pad);
    } else {
        key = lv.key >= 0 ? lv.key : std::clamp(int(t.last_note) + lv.semitones, 0, 127);
        if (lv.velocity) velocity = lv.velocity;
    }
    uint32_t pos = uint32_t(s.host.position_of(at)) % p.length;
    float level = 0;
    for (const auto& e : p.events) {
        if (e.tick >= p.length) break;
        if (int(e.key) != key || (pitch > -128 && e.pitch != pitch)) continue;
        if (velocity >= 0 && e.velocity != velocity) continue;
        if (cutoff >= 0 && e.cutoff != cutoff) continue;
        level = std::max(level, note_now(e, pos, p.length));
    }
    return level;
}
// What a level's pad sounds: the sequence, each note on its own pad; stopped, the pad hit last as its voice fades.
float levels_sound(const PadScene& s, unsigned pad) {
    if (s.host.playing()) return levels_pattern(s, pad);
    return int(pad) == s.ui.levels_hit ? levels_voice(s) : 0;
}
Look levels_look(const PadScene& s, const Heard& snd, unsigned pad) {
    Look base = levels_base(s, pad);
    if (held(s, pad)) return writing(s) ? red(full) : in_hand(s, base);
    float sound = std::max(snd.hand[pad], snd.levels[pad]);
    if (sound <= 0) return base;
    return writing(s) ? red_flare(base, sound) : blend(base, peak_of(base), sound);
}
Look play_look(const PadScene& s, const Heard& snd, unsigned pad) {
    const auto& t = selected(s);
    if (levels_on(t)) return counting(s, levels_look(s, snd, pad));
    Look base = t.engine == EngineKind::Sampler ? kit_base(s, pad) : keys_base(s, pad);
    return counting(s, playing(s, snd, base, pad));
}

// Stage's SENDS on a kit (and the MIX hub's SENDS on its pads): each pad as bright as its own send into the bus in view, a dry pad dark, the last pad hit
// white (the one K2 sets); held and hit pads flare as on any page.
bool sends_lit(const PadScene& s) {
    const auto& t = selected(s);
    if (t.engine != EngineKind::Sampler || levels_on(t)) return false;
    return s.ui.page == PageId::Stage && stage_page_now(s.ui, t, stage_skip(s.project, s.ui, t)).kind == StageKind::Sends;
}
Look sends_look(const PadScene& s, const Heard& snd, unsigned pad) {
    const auto& t = selected(s);
    unsigned kit = kit_of(t, pad), bus = s.ui.sends_bus % bus_count;
    const auto& p = t.pads[kit];
    Look base;
    if (p.used() && muted_now(s, kit)) base = red(faint);
    else if (kit == t.last_pad) base = white(full);
    else if (p.used() && p.sends[bus]) base = kit_hue(s, kit, between(faint, full, p.sends[bus] / 100.0f));
    return counting(s, playing(s, snd, base, pad));
}

// ---- pads as the sixteen tracks
// A track's next pattern waits for the bar.
bool queued(const PadScene& s, unsigned t) { return s.host.playing() && s.project.tracks[t].pattern != s.host.pattern_of(t); }
Look tracks_look(const PadScene& s, unsigned pad) {
    const auto& ui = s.ui;
    const auto& t = s.project.tracks[pad];
    if (ui.copying == UiState::Copying::Tracks && ui.copy_from >= 0) { // where the copy goes, or the move
        if (ui.copy_from == int(pad)) return white(full);
        if (ui.moving) return track(pad, t.used() ? dim : faint); // a track there trades places: nothing lost, no red
        return t.used() ? red(faint) : track(pad, faint);
    }
    if (ui.erase) return track_clearable(t, s.patterns.at[pad]) ? red(faint) : Look {}; // Erase held: the tracks Erase + pad would clear
    if (!t.used()) return {};
    if (t.mix.mute) return red(faint);
    if (queued(s, pad)) return blink(s.now, blink_ms) ? track(pad, full) : track(pad, faint);
    if (pad == selected_index(s)) return track(pad, full);
    if (any_solo(s.project) && !t.mix.solo) return track(pad, faint); // silenced by a solo
    float m = meter(s, pad);
    return t.mix.solo ? white(between(dim, mid, m)) : track(pad, between(dim, mid, m));
}
// Found OS 0.10.5, Copy Tracks (pages/scenes_page.cpp): a pad its track, full where lit, dim where it has notes in
// FROM, faint where it has none, dark with no sound; as the sheet draws them.
Look track_copy_look(const PadScene& s, unsigned pad) {
    const auto& t = s.project.tracks[pad % track_count];
    if (!t.used()) return {};
    if (s.ui.track_copy.picked >> (pad % track_count) & 1u) return track(pad, full);
    return track(pad, s.patterns.at[pad % track_count][s.ui.track_copy.from % pattern_count].empty() ? faint : dim);
}
// ---- the mixer's second row (shell/mixer_channels.h): a pad a submix, bus, the input or the master, in its colour
// (submixes their own, buses the Looper's, the input ice, the master white) as bright as its meter; the one in hand
// full; muted red. In mute mode the ones that mute only, as Mute + pad leaves them.
Look other_hue(unsigned n, float level) {
    switch (channel_kind(n)) {
    case ChannelKind::Submix: return pad_light::sub(channel_sub(n), level);
    case ChannelKind::Bus: return pad_light::loop(channel_bus(n), level);
    case ChannelKind::Input: return of(0xBFE3FF, Hue::White, level);
    default: return white(level);
    }
}
float other_meter(const PadScene& s, unsigned n) {
    const auto m = s.host.strip_meter(n);
    const float peak = std::max(m.left, m.right);
    return peak > 0 ? std::clamp((20 * std::log10(peak) + 48) / 48, 0.0f, 1.0f) : 0;
}
bool other_muted(const Project& p, unsigned n) {
    const auto k = channel_kind(n);
    return k == ChannelKind::Submix ? p.subs[channel_sub(n)].mix.mute : k == ChannelKind::Bus && p.buses[channel_bus(n)].mute;
}
bool other_soloed(const Project& p, unsigned n) { return channel_kind(n) == ChannelKind::Submix && p.subs[channel_sub(n)].mix.solo; }
Look mixer_look(const PadScene& s, unsigned pad, bool muting) {
    if (s.ui.mixer_bank == 0) return tracks_look(s, pad);
    const int at = pad_other(s.ui, pad);
    if (at < 0) return {};
    const unsigned n = unsigned(at);
    const float m = other_meter(s, n);
    if (muting) {
        if (!channel_mutes(channel_kind(n))) return {};
        return other_muted(s.project, n) ? red(dim) : other_soloed(s.project, n) ? white(between(mid, full, m)) : other_hue(n, between(mid, full, m));
    }
    if (other_muted(s.project, n)) return red(faint);
    if (n == mixer_strip(s.ui)) return other_hue(n, full);
    if (other_soloed(s.project, n)) return white(between(dim, mid, m));
    return other_hue(n, between(dim, mid, m));
}
// ---- SCENES (roadmap P5): a pad a sequence (model/scene_links.h). The one in hand bright, blinking while its launch
// waits for the bar; the rest as many tracks as play notes there, a sequence keeping only silence faint, one keeping
// nothing dark (unless it has a name, tempo or colour); Erase held: the sequences there are to clear. A sequence with a
// colour (issue 19) lights in it, else white.
// Found OS 0.10: a sequence is pattern n on every track (model/sequence_columns.h). The one playing Full, the one
// waiting to take over blinking, the rest by how many tracks hold notes in them (none, but made: Faint); Erase red where
// there is something to clear; a copy waiting for its pad: the one in hand white, the pads it would replace red.
Look scenes_look(const PadScene& s, unsigned pad) {
    unsigned n = s.ui.pad_pattern(pad), with = 0; // the bank in view's
    const unsigned hue = s.project.scenes[n].colour;
    auto lit = [hue](float level) { return hue ? track(hue - 1, level) : white(level); };
    for (unsigned t = 0; t < track_count; ++t) with += pattern_holds(s.patterns.at[t][n]);
    const bool kept = with || !s.project.scenes[n].plain();
    const unsigned playing = s.ui.seq_next >= 0 ? unsigned(s.ui.seq_now) % pattern_count : s.project.scene % pattern_count;
    if (s.ui.erase) return kept ? red(dim) : Look {};
    if (s.ui.copying == UiState::Copying::Scenes) { // Shift + Erase: where the sequence in hand goes
        if (n == s.project.scene % pattern_count) return white(full);
        return kept ? red(faint) : lit(faint); // replaced, or landing clean
    }
    if (s.ui.seq_next == int(n)) return (s.now / 150) % 2 ? lit(mid) : lit(faint); // NEXT: it waits for the one playing to end
    if (n == playing && kept) return lit(full);
    if (!kept) return Look {};
    if (!with) return lit(faint);
    return with == 1 ? lit(faint) : with < 4 ? lit(dim) : lit(mid);
}

// Found OS 0.10.35, the Overview with COPY armed or ERASE held: a pad a sequence of the bank in view, for the selected
// track's part of it. ERASE: red where it holds something to erase, dark where not. COPY: the one in hand white, red
// where the copy would replace something, the track's color where it lands clean.
Look overview_seq_look(const PadScene& s, unsigned pad) {
    const unsigned n = s.ui.pad_pattern(pad), t = s.ui.track % track_count;
    const bool holds = overview_part_holds(s.project, s.patterns, t, n);
    if (s.ui.erase && s.ui.copying != UiState::Copying::TrackSeq) return pattern_holds(s.patterns.at[t][n]) ? red(dim) : Look {};
    if (n == s.project.scene % pattern_count) return white(full);
    return holds ? red(faint) : track(t, faint);
}

// ---- SONG, Found OS 0.10.10 (the mockup's screen 6): a pad a sequence of the bank in view, as on Sequences. The
// picked block's sequence Full, the others in the song Mid, the rest by how many tracks hold notes in them (none, but
// made: Faint); a sequence with a color lights in it, else white.
Look song_look(const PadScene& s, unsigned pad) {
    const auto& song = s.project.song;
    const unsigned n = s.ui.pad_pattern(pad), hue = s.project.scenes[n].colour;
    auto lit = [hue](float level) { return hue ? track(hue - 1, level) : white(level); };
    if (song.block_count) {
        const unsigned b = std::min<unsigned>(s.ui.song_block, song.block_count - 1u);
        if (song.blocks[b].sequence % pattern_count == n) return lit(full);
        for (unsigned k = 0; k < song.block_count; ++k)
            if (song.blocks[k].sequence % pattern_count == n) return lit(mid);
    }
    unsigned with = 0;
    for (unsigned t = 0; t < track_count; ++t) with += pattern_holds(s.patterns.at[t][n]);
    if (!with && s.project.scenes[n].plain()) return Look {};
    return with < 4 ? lit(faint) : lit(dim);
}

// ---- the Looper's grid (docs/LOOPER.md): a column a loop, pad 1 bottom left
Look loop_look(const PadScene& s, unsigned pad, bool muting) {
    using S = Looper::State;
    const auto& lp = s.host.looper();
    unsigned loop = pad % 4, row = pad / 4 % 4;
    if (!lp.enabled_now()) return {};
    auto v = lp.view(loop);
    const auto& m = s.project.loop_mix[loop];
    if (muting) return m.mute ? red(dim) : m.solo ? white(mid) : pad_light::loop(loop, mid); // each column its loop track
    bool on = blink(s.now, 200), audio = v.length > 0;
    switch (row) {
    case 3: // record / overdub / play
        if (v.state == S::Recording) return red(full);
        if (v.state == S::Armed) return on ? red(full) : red(faint);
        if (v.state == S::Overdub) return orange(full);
        if (v.fitting) return pad_light::loop(loop, on ? full : faint);
        return pad_light::loop(loop, audio ? dim : faint);
    case 2: { // play or stop on the next boundary
        if (!audio) return {};
        if (v.pending != Looper::Pending::None) return pad_light::loop(loop, on ? full : faint);
        if (v.state == S::Playing || v.state == S::Overdub) {
            double tick = std::max(lp.beat_tick(), 0.0);
            unsigned bar = s.project.bar_ticks(), beat = s.project.beat_ticks();
            bool rolling = s.host.playing();
            if (rolling && std::fmod(tick, double(bar)) < beat / 4.0) return white(full); // the bar
            return pad_light::loop(loop, rolling && std::fmod(tick, double(beat)) < beat / 4.0 ? full : mid);
        }
        return pad_light::loop(loop, faint);
    }
    case 1: // undo, then redo
        return v.undo == looper::Undo::Undo ? white(mid) : v.undo == looper::Undo::Redo ? white(faint) : Look {};
    default: // hold to clear: fills red
        if (!audio && v.state == S::Empty) return {};
        if (s.ui.loop_clear == int(loop)) return red(between(faint, full, float(s.now - s.ui.loop_clear_at) / loop_clear_ms));
        return red(faint);
    }
}

// ---- steps, notes and patterns
Look seq_look(const PadScene& s, unsigned pad) {
    const auto& ui = s.ui;
    unsigned at = selected_index(s), n = ui.pad_pattern(pad); // the pattern under the pad, in the bank in view
    const auto& t = s.project.tracks[at];
    bool notes = !s.patterns.at[at][n].empty();
    bool rolling = s.host.playing(), live = s.host.pattern_of(at) == n && !(s.host.stopped_tracks() >> at & 1);
    bool on = !t.off && (rolling ? live : t.pattern == n);
    if (ui.copying == UiState::Copying::Patterns) {
        if (ui.copy_from < 0) return notes ? track(at, dim) : Look {}; // the pattern to copy
        if (ui.copy_track == at && ui.copy_from == int(n)) return white(full);
        return notes ? red(faint) : track(at, faint);                // where: replaced, or landing clean
    }
    if (ui.erase) return !notes ? Look {} : on ? red(mid) : red(dim);   // clears, asked first
    if (ui.shift || (ui.seq_held && !ui.seq_print)) return scenes_look(s, pad); // Found OS 0.10: Seq held, the pads are sequences
    if (ui.seq_print) // freeze plan F2c, Seq held + Sample Record: frozen ones white, the rest as they are
        return !notes ? Look {} : ui.seq_frozen_at(n) ? white(on ? full : mid) : track(at, on ? full : dim);
    if (ui.pattern_held == int(n)) return white(full); // tap another to copy it there
    if (s.freeze && (*s.freeze)[at].frozen() && (*s.freeze)[at].plays(n) && notes) return white(on ? full : dim); // a frozen pattern
    if (on) return track(at, full);
    if (rolling && t.pattern == n) return blink(s.now, blink_ms) ? track(at, full) : track(at, faint); // waits for the bar
    return notes ? track(at, dim) : Look {};
}
// Freeze plan F2c, the PRINT sheet: the patterns lit get printed (the track's colour), the rest with notes faint; while
// printing, those done white, the one printing blinking white.
Look print_look(const PadScene& s, unsigned pad) {
    const auto& sheet = s.ui.print_sheet;
    unsigned t = sheet.track % track_count, n = s.ui.pad_pattern(pad);
    if (s.patterns.at[t][n].empty()) return {};
    bool lit = sheet.picked(n);
    if (!sheet.printing) return lit ? track(t, full) : track(t, faint);
    if (!lit) return {};
    if ((s.printed[n / 64] >> (n % 64)) & 1) return white(full);
    if (s.printing == int(n)) return blink(s.now, blink_ms) ? white(mid) : track(t, dim);
    return track(t, dim);
}
Look velocity_look(unsigned t, unsigned velocity) {
    return !velocity ? track(t, faint) : track(t, velocity >= 120 ? full : velocity >= 90 ? mid : dim);
}
Look steps_look(const PadScene& s, unsigned pad) {
    const auto& ui = s.ui;
    const auto& p = shown(s);
    unsigned step = unsigned(ui.steps_bar) * bar_steps + pad;
    int lane = steps_lane(selected(s));
    uint32_t loop = lane >= 0 ? p.lane_length(unsigned(lane)) : p.length; // a kit lane of its own length (roadmap P1)
    if (step >= p.steps() && step < spare_end(s.project, p)) return track(selected_index(s), faint); // a spare step: set, it makes the pattern longer
    if (step >= p.steps() || step * p.q() >= loop) return {}; // past the pattern's (or the lane's) end
    if (int(step) == ui.held_step) return white(full);
    int position = s.host.position_of(selected_index(s));
    uint64_t elapsed = uint64_t(s.host.pass_of(selected_index(s))) * std::max<uint32_t>(p.length, 1) + uint32_t(std::max(position, 0));
    if (s.host.playing() && position >= 0 && elapsed % std::max<uint32_t>(loop, 1) / p.q() == step) return writing(s) ? red(mid) : white(mid);
    return velocity_look(selected_index(s), step_velocity(p, step, steps_lane(selected(s))));
}
// Step Edit's PLAY pads: the caret's step (its notes by velocity, the selected one white), each pad flaring as it
// sounds and white held; under 16 Levels the levels' pads, as on the track's own page.
Look step_edit_look(const PadScene& s, const Heard& snd, unsigned pad) {
    const auto& t = selected(s);
    if (levels_on(t)) return counting(s, levels_look(s, snd, pad));
    const auto& p = shown(s);
    int key = pad_key(s.project, t, pad);
    if (key < 0) return {};
    Look base;
    int chosen = selected_event(p, s.ui);
    unsigned velocity = step_velocity(p, edit_caret(s.ui, p), key); // a spare step holds nothing
    if (chosen >= 0 && p.events[size_t(chosen)].key == key) base = white(full);
    else if (velocity) base = velocity_look(selected_index(s), velocity);
    else if (t.engine != EngineKind::Sampler || t.pads[unsigned(key - int(sampler_first_note)) % sampler_pads].used()) base = track(selected_index(s), faint);
    return counting(s, playing(s, snd, base, pad));
}
// Roll: the row in focus, the rows of the cursor's step and, under 16 Levels on a kit, every row the pattern uses
// (its rows are the levels pad's pitches: shell/roll.h roll_lane()), as the page draws them.
struct RollAt {
    int focus = -1, lane = -1;
    std::array<bool, 192> here {}, used {};
};
RollAt roll_at(const PadScene& s) {
    const auto& p = shown(s);
    RollAt out;
    out.lane = roll_lane(selected(s));
    int focus = roll_focus(p, s.ui, out.lane);
    if (focus >= 0) out.focus = roll_row(p.events[size_t(focus)], out.lane);
    unsigned step = roll_cursor(p, s.ui);
    uint32_t start = step * p.q(), end = std::min<uint32_t>(start + p.q(), p.length);
    for (size_t n = 0; n < p.events.size() && p.events[n].tick < p.length; ++n) {
        int row = roll_row(p.events[n], out.lane);
        if (row < 0 || row >= 192) continue;
        out.used[size_t(row)] = true;
        if (p.events[n].tick >= start && p.events[n].tick < end) out.here[size_t(row)] = true;
    }
    return out;
}
Look roll_look(const PadScene& s, const Heard& snd, const RollAt& at, const std::array<bool, 192>& keys, unsigned pad) {
    const auto& t = selected(s);
    if (at.lane >= 0 && levels_of(s.project, t, pad).none) return {}; // Zones: past the last key
    int key = at.lane >= 0 ? std::clamp(60 + levels_of(s.project, t, pad).semitones, 0, 127) : pad_key(s.project, t, pad); // the pad's row
    if (key < 0 || !t.used()) return {};
    if (key == at.focus) return white(full);
    const auto& rows = at.lane >= 0 ? at.used : keys;
    Look base = track(selected_index(s), at.here[unsigned(key) % 192] ? full : rows[unsigned(key) % 192] ? dim : faint);
    return playing(s, snd, base, pad);
}
Look time_correct_look(const PadScene& s, const std::array<bool, 192>& keys, unsigned pad) {
    int key = pad_key(s.project, selected(s), pad);
    if (key < 0) return {};
    bool notes = keys[unsigned(key) % 192];
    if (s.ui.tc_all) return notes ? track(selected_index(s), full) : Look {}; // every note moves
    if (s.ui.tc_key(unsigned(key))) return track(selected_index(s), full);
    return notes ? track(selected_index(s), dim) : Look {};
}
// Motion on a kit: the pads with recorded motion in this pattern.
std::array<bool, 192> pads_moving(const PadScene& s) {
    std::array<bool, 192> out {};
    for (const auto& m : shown(s).motion)
        if (is_pad_lane(m.param)) out[m.pad % 192] = true;
    return out;
}
Look motion_look(const PadScene& s, const Heard& snd, const std::array<bool, 192>& moving, unsigned pad) {
    const auto& t = selected(s);
    if (t.engine != EngineKind::Sampler || levels_on(t)) return play_look(s, snd, pad);
    unsigned kit = kit_of(t, pad);
    Look base = kit_base(s, pad);
    if (base.hue == Hue::Track && kit != t.last_pad && moving[kit % 192]) base = kit_hue(s, kit, mid);
    return counting(s, playing(s, snd, base, pad));
}

// ---- slices, takes and files
// Chop: whether Manual's take still plays, and the slice whose bank the pads show (shell/zoom_view.h).
bool chop_taking(const PadScene& s) { return chop_take_playing(s.project, s.ui, s.now); }
unsigned chop_view(const PadScene& s) { return chop_bank_slice(s.project, s.ui, s.now); }
// Chop: how strongly each slice of the bank in view sounds (the audition voice's place in the file), by pad.
std::array<float, 16> slices_sounding(const PadScene& s) {
    std::array<float, 16> out {};
    const auto& t = selected(s);
    if (t.engine != EngineKind::Sampler || s.taps.track != selected_index(s)) return out;
    const auto& sound = t.pads[t.last_pad % sampler_pads];
    uint32_t frames = sound.used() ? s.project.samples[sound.sample % sample_slots].frames : 0;
    const auto& slices = s.ui.slices;
    const unsigned first = pad_slice(chop_view(s), 0), last = std::min(slices.count, first + 16);
    for (unsigned n = 0; n < s.taps.count && n < TrackTaps::voices; ++n) {
        const auto& v = s.taps.voice[n];
        if (v.pad != int(sampler_pads) || (v.flags & tap::Choked)) continue;
        for (unsigned k = first; k < last; ++k)
            if (v.at >= slices.start[k] && v.at < slices.end(k, frames)) out[k - first] = std::max(out[k - first], v.level);
    }
    return out;
}
Look chop_look(const PadScene& s, const std::array<float, 16>& sounding, unsigned pad) {
    const auto& ui = s.ui;
    unsigned at = selected_index(s), count = ui.slices.count;
    if (chop_armed(ui)) return pad == 0 ? (blink(s.now, flash_ms) ? red(full) : red(faint)) : Look {}; // pad 1 starts the take
    if (chop_taking(s)) { // the take: its slices so far (the newest bright), and the next one's pad blinking red
        const unsigned slice = pad_slice(chop_view(s), pad);
        if (red_slice(slice, count, max_slices)) return blink(s.now, flash_ms) ? red(full) : red(faint);
        return slice < count ? flare(track(at, slice + 1 == count ? full : dim), sounding[pad % 16]) : Look {};
    }
    const unsigned slice = pad_slice(chop_view(s), pad); // the pad's slice in the bank in view (Pad Bank)
    if (!ui.erase && chop_red_shown(s.project, ui, s.now) && red_slice(slice, count, max_slices)) // after a take: tap to play on
        return blink(s.now, flash_ms) ? red(full) : red(faint);
    if (ui.erase) return slice < count && count > 1 ? red(faint) : Look {}; // takes the slice out (pad 1's joins the next)
    if (held(s, pad)) return track(at, full); // Found OS: held in the track's color, not white
    if (slice >= count) return {};
    return flare(track(at, slice == ui.chop_slice ? full : dim), sounding[pad % 16]);
}
Look record_look(const PadScene& s, unsigned pad) {
    using S = TakeRecorder::State;
    const auto& ui = s.ui;
    const auto& t = selected(s);
    if (t.engine != EngineKind::Sampler) return {}; // the pads record onto a kit only
    unsigned kit = kit_of(t, pad);
    bool here = ui.rec_track == ui.track;
    auto state = s.host.recorder().state();
    if (here && ui.rec_pad == int(kit)) return state == S::Recording || blink(s.now, flash_ms) ? red(full) : red(faint);
    for (unsigned n = 0; n < ui.rec_chops && here; ++n)
        if (ui.rec_chop_pad[n] == kit) return white(mid); // cut: takes the next part
    if (here && state == S::Recording) return white(faint); // tap to cut here
    return t.pads[kit].used() ? kit_hue(s, kit, dim) : track(selected_index(s), faint);
}
Look resample_look(const PadScene& s, unsigned pad) {
    const auto& t = selected(s);
    if (t.engine != EngineKind::Sampler) return {};
    if (t.pads[kit_of(t, pad)].used()) return kit_hue(s, kit_of(t, pad), dim);
    float pulse = 0.5f + 0.5f * std::sin(float(s.now % 1000) / 1000.0f * 6.2831853f); // empty: pick one
    return track(selected_index(s), between(faint, dim, pulse));
}
// A take of Melodee's own sound: the instrument's pads, the take's pad red.
Look record_keys_look(const PadScene& s, unsigned pad) {
    const auto& ui = s.ui;
    const auto& in = ui.settings.input;
    bool kit_source = in.source != InputSource::Track;
    unsigned from = kit_source ? selected_index(s) : in.track % track_count;
    if (held(s, pad)) return track(from, full); // Found OS: held in the track's color, not white
    if (kit_source) {
        const auto& t = selected(s);
        unsigned kit = kit_of(t, pad);
        if (ui.rec_pad == int(kit)) return red(full);
        return track(from, t.pads[kit].used() ? dim : faint);
    }
    const auto& source = s.project.tracks[from];
    if (levels_on(source) || !source.used() || drum_pads(source)) return track(from, dim); // its levels: the one note; its drums
    int key = pad_note(s.project, source, pad).key; // its keys, as on its own pages
    if (key < 0) return {}; // Found OS: past MIDI 127
    return note_look(s.project, from, key_degree(s.project, source, key));
}

// ---- effects
Look compressor_look(const PadScene& s, const Heard& snd, unsigned pad) {
    const auto& c = s.project.compressor;
    if (!c.sidechain) return play_look(s, snd, pad);
    unsigned key = c.key % track_count;
    const auto& keyed = s.project.tracks[key];
    if (s.ui.comp_pads && keyed.engine == EngineKind::Sampler) { // the key kit's pads
        unsigned kit = s.ui.comp_bank % sampler_banks * 16 + pad;
        return c.key_pad == kit ? track(key, full) : keyed.pads[kit].used() ? track(key, faint) : Look {};
    }
    return pad == key ? track(pad, full) : s.project.tracks[pad].used() ? track(pad, faint) : Look {};
}
Look knob_fx_look(const PadScene& s, unsigned pad) {
    const auto& k = s.project.knob_fx;
    const auto& t = selected(s);
    unsigned at = selected_index(s);
    if (t.engine == EngineKind::Sampler) {
        unsigned kit = kit_of(t, pad);
        return k.pad_on(at, kit) ? track(at, full) : t.pads[kit].used() ? track(at, dim) : Look {};
    }
    return k.track_on(pad) ? track(pad, full) : s.project.tracks[pad].used() ? track(pad, dim) : Look {};
}
// Found OS 0.9, Generate's punch-ins (Pad FX held on a Generate kit, or its GENERATE bank): each in the track's color,
// held white; A04 and A08, which have none, dark.
Look generate_punch_look(const PadScene& s, unsigned pad) {
    if (!generate_punch_name(pad)) return {};
    return s.ui.generate_held >> (pad % 16) & 1 ? white(full) : track(selected_index(s), dim);
}
Look punch_look(const PadScene& s, unsigned pad) {
    const auto& ui = s.ui;
    if (ui.punch_generate && generate_pads(selected(s))) return generate_punch_look(s, pad);
    int kind = punch_on_pad(s.project.pad_fx_bank, pad);
    if (kind < 0) return {};
    unsigned at = selected_index(s);
    if (ui.erase) { // Erase held (pad-fx C): the pads whose punch the pattern keeps red, as Erase + pad takes them out
        const auto& kept = s.patterns.at[at % track_count][selected(s).pattern % pattern_count].punches;
        bool any = std::any_of(kept.begin(), kept.end(), [&](const PatternPunch& e) { return e.kind == uint8_t(kind); });
        return any ? red(dim) : Look {};
    }
    auto colour = [&](float level) { return s.project.punch_target ? track(at, level) : white(level); }; // white: on the master
    int engaged = ui.engaged_at(kind);
    if (engaged >= 0 && ui.engaged[unsigned(engaged)].pad >= 0) return white(full); // held (Found OS 0.9.2: pressure sets nothing)
    if (ui.punch_sounding(kind)) return colour(full);                                    // latched, sounding
    if (engaged >= 0) return blink(s.now, flash_ms) ? colour(mid) : colour(faint);        // engaged, waiting for a slot
    return colour(dim);
}
Look flex_look(const PadScene& s, unsigned pad) {
    unsigned on = s.host.flex_playing();
    return pad == on ? white(full) : white(pad == 0 ? faint : dim); // pad 1 is Empty
}

// ---- held buttons and open sheets
bool any_notes(const PadScene& s) {
    for (unsigned t = 0; t < track_count; ++t)
        if (s.project.tracks[t].used() && !s.patterns.at[t][s.project.tracks[t].pattern % pattern_count].empty()) return true;
    return false;
}
// Whether a printed Shift + pad job would act, by the checks the job makes first (shell/shift_pads.cpp).
bool shift_can_act(const PadScene& s, unsigned pad) {
    const auto& t = selected(s);
    const auto& p = shown(s);
    bool notes = !p.empty();
    switch (pad) {
    case 1: return notes && std::max<uint32_t>(p.length / 2, 1) != p.length; // Half Seq
    case 2: return notes && p.length * 2 <= s.project.max_length();         // Double Seq
    case 5: case 6: case 13: return notes;                                  // Half Speed, Double Speed, Time Correct
    case 10: return s.ui.resample_pick || ((t.engine == EngineKind::Plugin || t.engine == EngineKind::Midi) && s.ui.page != PageId::Song) // Resample; AUTO SAMPLE on a plug-in or MIDI track
                    || (!s.ui.rendering && t.engine == EngineKind::Sampler && any_notes(s));
    case 12: case 14: { // Trim Sample, Warp: a kit's own sample, not an instrument's
        if (t.engine != EngineKind::Sampler) return false;
        const auto& sound = t.pads[t.last_pad % sampler_pads];
        if (!sound.used()) return pad == 14;
        const auto& ref = s.project.samples[sound.sample % sample_slots];
        if (ref.instrument()) return false;
        if (pad == 14) return true;
        uint32_t frames = ref.frames, end = sound.end && sound.end < frames ? sound.end : frames;
        return frames && !(sound.start == 0 && end >= frames); // something to cut
    }
    default: return true;
    }
}
Look shift_look(const PadScene& s, unsigned pad) {
    unsigned level = shift_pad_level(s.ui, pad); // 0 not built, 1 a job, 2 a toggle that is on
    if (pad == 10 && (s.ui.resample_pick || s.ui.page == PageId::AutoSample)) level = 2;
    if (!level || !shift_can_act(s, pad)) return {};
    return white(level == 2 ? full : dim);
}
Look erase_look(const PadScene& s, const Heard& snd, const std::array<bool, 192>& keys, unsigned pad) {
    const auto& t = selected(s);
    unsigned kit = kit_of(t, pad);
    if (!s.host.playing() && !s.ui.recording) return t.pads[kit].used() ? red(faint) : Look {}; // the pad empties
    if (!keys[(sampler_first_note + kit) % 192]) return {};
    return red_flare(red(dim), snd.level[pad]); // its notes go, each flaring as it plays
}
Look copy_look(const PadScene& s, unsigned pad) {
    const auto& ui = s.ui;
    const auto& t = selected(s);
    unsigned kit = kit_of(t, pad);
    bool used = t.pads[kit].used();
    if (ui.copy_from < 0) return used ? kit_hue(s, kit, dim) : Look {}; // the pad to copy
    if (ui.copy_from == int(kit)) return white(full);
    return used ? red(faint) : track(selected_index(s), faint); // where: replaced, or landing clean
}
// Shift + Erase on a synth's keys, Roll or Step Edit: the keys with notes in the track's colour; then the key
// copied white, where its notes go Faint (red where they replace notes).
Look key_copy_look(const PadScene& s, const std::array<bool, 192>& keys, unsigned pad) {
    if (render_pads(selected(s))) return {}; // Found OS: a Render pad's chord is no one key (erase_copy.h render_no_key())
    int key = pad_key(s.project, selected(s), pad);
    if (key < 0) return {};
    bool notes = keys[unsigned(key) % 192];
    if (s.ui.copy_from < 0) return notes ? track(selected_index(s), dim) : Look {};
    if (s.ui.copy_from == key) return white(full);
    return notes ? red(faint) : track(selected_index(s), faint);
}
// Shift + Erase on Step Edit with the pads on the steps: the steps with notes (on a kit, the lane's); then the step copied white, where it goes Faint.
Look step_copy_look(const PadScene& s, unsigned pad) {
    const auto& p = shown(s);
    unsigned step = unsigned(s.ui.steps_bar) * bar_steps + pad;
    if (step >= p.steps()) return {};
    bool notes = step_velocity(p, step, steps_lane(selected(s))) > 0;
    if (s.ui.copy_from < 0) return notes ? track(selected_index(s), dim) : Look {};
    if (s.ui.copy_from == int(step)) return white(full);
    return notes ? red(faint) : track(selected_index(s), faint);
}
// Erase held where the pads play a synth's keys: the keys with notes Dim red, flaring as they play.
Look key_erase_look(const PadScene& s, const Heard& snd, const std::array<bool, 192>& keys, unsigned pad) {
    if (render_pads(selected(s))) return {}; // Found OS: as key_copy_look()
    int key = pad_key(s.project, selected(s), pad);
    if (key < 0 || !keys[unsigned(key) % 192]) return {};
    return red_flare(red(dim), snd.level[pad]);
}
Look name_look(const PadScene& s, unsigned pad) {
    const auto& n = s.ui.name;
    Look base = pad == 15 ? red(dim) : pad == 14 && n.digits ? white(full) : white(dim); // 16 deletes; 15 the digits
    if (n.last_pad == int(pad) && s.now - n.last_at < NameEntry::retap_ms) // just typed: again for its other letter
        base = blend(base, white(full), 1 - float(s.now - n.last_at) / NameEntry::retap_ms);
    return base;
}
Look sheet_look(const PadScene& s, unsigned pad) {
    using A = UiState::Ask;
    const auto& ui = s.ui;
    if (ui.exit_open) return {};
    if (ui.menu && ui.ask == A::None) { // the MENU (shell/menu.h): GO's places in their four groups, the lit tile full; HERE dark
        if (ui.menu != menu_go_view) return {};
        if (ui.lesson) return pad == 15 ? (blink(s.now, flash_ms) ? white(full) : white(faint)) : Look {}; // a lesson: LEAVE only
        static const unsigned group_track[4] {0, 2, 4, 1}; // sound, sequence, mix, project: as the screen colours them
        if (!menu_tile_shown(ui, pad)) return {}; // a place Basic leaves out
        return track(group_track[menu_places()[pad % 16].group % 4], pad == ui.menu_tile % 16u ? full : mid);
    }
    bool about = false; // the pad the question is about
    switch (ui.ask) {
    case A::ClearPattern: case A::ClearTrack: about = int(pad) == ui.ask_target; break;
    case A::ClearLoop: about = int(pad % 4) == ui.ask_target; break;
    case A::EraseKeyEvents: about = pad_key(s.project, selected(s), pad) == ui.ask_target; break;
    default: break;
    }
    return about ? (blink(s.now, flash_ms) ? red(full) : red(faint)) : Look {};
}

} // namespace

void pad_looks(const PadScene& s, std::array<Look, 16>& out) {
    const auto& ui = s.ui;
    const auto& t = selected(s);
    Heard snd = heard_now(s);
    auto keys = keys_in(shown(s));
    RollAt roll;
    if (ui.page == PageId::Roll) roll = roll_at(s);
    std::array<bool, 192> moving {};
    if (ui.page == PageId::Motion) moving = pads_moving(s);
    std::array<float, 16> slices {};
    if (ui.page == PageId::Chop) slices = slices_sounding(s);
    for (unsigned pad = 0; pad < 16; ++pad) {
        Look look;
        if (ui.lesson && !ui.menu && ui.ask == UiState::Ask::None) { // a lesson (shell/lesson.h): the step's pad blinks, every other is off
            out[pad] = lesson_lights_pad(ui, pad) && blink(s.now, flash_ms) ? white(full) : Look {};
            continue;
        }
        switch (pad_context(ui, t, s.facts, pad)) {
        case PadContext::Sheet: look = sheet_look(s, pad); break;
        case PadContext::Tracks: look = tracks_look(s, pad); break;
        case PadContext::Name: look = name_look(s, pad); break;
        case PadContext::LoopHeld:
        case PadContext::LoopNow: look = loop_look(s, pad, false); break;
        case PadContext::PatternCopy: look = seq_look(s, pad); break;
        case PadContext::SeqLayer: look = sequences_lit(ui) ? scenes_look(s, pad) : seq_look(s, pad); break; // Found OS 0.10: Seq held, the sequences (freezing: the track's patterns)
        case PadContext::RecordKeys: look = record_keys_look(s, pad); break;
        case PadContext::Mute:
            if (ui.page == PageId::Looper) { look = loop_look(s, pad, true); break; }
            if (mute_on_others(ui)) { look = mixer_look(s, pad, true); break; }
            if (mute_on_kit(ui, s.facts.kit_pads)) {
                unsigned kit = kit_of(t, pad);
                if (!t.pads[kit].used()) break;
                look = muted_now(s, kit) ? red(dim) : flare(pad_soloed(t, kit) ? white(mid) : kit_hue(s, kit, mid), snd.level[pad]);
                break;
            }
            if (const auto& tr = s.project.tracks[pad]; tr.used()) {
                float m = meter(s, pad);
                // Found OS 0.10.21: on Song, muted in the picked block's sequence (the mixer's mutes step aside while it plays)
                const int seq = song_mute_sequence(ui, s.project);
                const bool muted = seq >= 0 ? scene_muted(tr, unsigned(seq)) : tr.mix.mute;
                look = muted ? red(dim) : tr.mix.solo ? white(between(mid, full, m))
                     : any_solo(s.project) ? track(pad, faint) : track(pad, between(mid, full, m));
            }
            break;
        case PadContext::SamplePick: look = play_look(s, snd, pad); break; // the pad hit becomes the last pad
        case PadContext::GeneratePunch: look = generate_punch_look(s, pad); break; // Found OS 0.9
        case PadContext::Shift: look = shift_look(s, pad); break;
        case PadContext::ResamplePick: look = resample_look(s, pad); break;
        case PadContext::PadCopy: look = copy_look(s, pad); break;
        case PadContext::PadErase: look = erase_look(s, snd, keys, pad); break;
        case PadContext::KeyCopy: look = key_copy_look(s, keys, pad); break;
        case PadContext::StepCopy: look = step_copy_look(s, pad); break;
        case PadContext::KeyErase: look = key_erase_look(s, snd, keys, pad); break;
        case PadContext::Page:
            switch (ui.page) {
            case PageId::Looper: look = loop_look(s, pad, false); break;
            case PageId::Mixer: look = mixer_look(s, pad, false); break;
            case PageId::Overview: // Found OS 0.10: the sixteen tracks, as the mixer's first row; 0.10.35: COPY or ERASE, the sequences
                look = s.ui.copying == UiState::Copying::TrackSeq || s.ui.erase ? overview_seq_look(s, pad) : tracks_look(s, pad);
                break;
            case PageId::Song: look = song_look(s, pad); break;
            case PageId::Scenes: look = s.ui.track_copy_open() ? track_copy_look(s, pad) : scenes_look(s, pad); break; // roadmap P5
            case PageId::StepEdit: look = s.ui.step_pads ? steps_look(s, pad) : step_edit_look(s, snd, pad); break; // the bar's steps, or the keys
            case PageId::Roll: look = roll_look(s, snd, roll, keys, pad); break;
            case PageId::TimeCorrect: look = time_correct_look(s, keys, pad); break;
            case PageId::Motion: look = motion_look(s, snd, moving, pad); break;
            case PageId::Chop: look = chop_look(s, slices, pad); break;
            case PageId::Record: look = record_look(s, pad); break;
            case PageId::Print: look = print_look(s, pad); break; // freeze plan F2c
            case PageId::Compressor: look = compressor_look(s, snd, pad); break;
            case PageId::KnobFx: look = knob_fx_look(s, pad); break;
            case PageId::Punch: look = punch_look(s, pad); break;
            case PageId::FlexBeat: look = flex_look(s, pad); break;
            default: // the track's own pads (freeze plan F2d: dark on a deep-frozen track, they play nothing)
                if (s.freeze && (*s.freeze)[selected_index(s) % track_count].state == FreezeState::Deep) break;
                look = sends_lit(s) ? sends_look(s, snd, pad) : play_look(s, snd, pad);
                break;
            }
            break;
        }
        // The Pad lights setting, last: white as bright as the colour was, or off.
        if (ui.settings.pad_lights == 1 && look.lit()) {
            float top = std::max<float>(led_colour::white(1).r, 1);
            look.rgb = led_colour::white(std::max({look.rgb.r, look.rgb.g, look.rgb.b}) / top);
            look.colour = 0xFFFFFF; look.hue = Hue::White;
        }
        if (ui.settings.pad_lights == 2) look = {};
        out[pad] = look;
    }
}

} // namespace melodee
