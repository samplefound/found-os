// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS: the Render layout's chords and player (shell/render_pads.h).
#include "melodee/shell/render_pads.h"
#include <algorithm>
#include <cstring>

static_assert(VER_CODES == melodee::RenderSettings::version_codes, "a pad's version codes, in the project as in Render");

namespace melodee {

unsigned render_scale(unsigned scale) {
    static_assert(ENG_SCALES_N == 9, "Render's nine scales, scales()'s first nine");
    if (scale < ENG_SCALES_N) return scale;
    const unsigned mask = scales()[scale % scales().size()].mask;
    const bool major = (mask >> 4 & 1) && !(mask >> 3 & 1);
    return major ? 0 : 1; // Major, Natural minor
}

render::Settings render_settings_of(const Project& project, const Track& track) {
    const auto& rs = track.render;
    render::Settings s;
    for (unsigned r = 0; r < 4; ++r) s.rows[r] = rs.rows[r];
    s.genre = std::min<int>(rs.genre, 6);
    s.size = std::min<int>(rs.size, 2);
    s.dev = std::min<int>(rs.dev, 2);
    s.bass = std::min<int>(rs.bass, 2);
    s.hum = std::min<int>(rs.hum, 4);
    s.strum = std::min<int>(rs.strum, 4);
    s.dir = std::min<int>(rs.dir, 4);
    s.voicelead = 0;
    s.octave = 1;
    s.scale = int(render_scale(project.scale));
    s.key = int(project.root % 12);
    for (unsigned p = 0; p < 16; ++p) s.voice[p] = std::clamp<int>(rs.voice[p], -render::voice_range, render::voice_range);
    s.size_touched = rs.size_touched;
    s.bass_touched = rs.bass_touched;
    for (unsigned p = 0; p < 16; ++p) s.version[p] = rs.version[p] < VER_CODES ? rs.version[p] : 0;
    return s;
}

namespace {
bool same(const render::Settings& a, const render::Settings& b) {
    return std::equal(a.rows, a.rows + 4, b.rows) && std::equal(a.voice, a.voice + 16, b.voice) && a.genre == b.genre && a.size == b.size
        && a.dev == b.dev && a.bass == b.bass && a.hum == b.hum && a.strum == b.strum && a.dir == b.dir && a.voicelead == b.voicelead
        && a.scale == b.scale && a.key == b.key && a.octave == b.octave && a.size_touched == b.size_touched && a.bass_touched == b.bass_touched
        && std::equal(a.version, a.version + 16, b.version);
}
// The track's own part of `s` back into its settings.
void keep(RenderSettings& rs, const render::Settings& s) {
    rs.genre = uint8_t(s.genre); rs.size = uint8_t(s.size); rs.dev = uint8_t(s.dev); rs.bass = uint8_t(s.bass);
    rs.hum = uint8_t(s.hum); rs.strum = uint8_t(s.strum); rs.dir = uint8_t(s.dir);
    for (unsigned p = 0; p < 16; ++p) rs.voice[p] = int8_t(s.voice[p]);
    rs.size_touched = s.size_touched; rs.bass_touched = s.bass_touched;
    for (unsigned p = 0; p < 16; ++p) rs.version[p] = uint8_t(s.version[p]);
}
// Found OS 0.10.31: after a change to the track's settings, every pad back as dealt when the engine deals anew (Genre,
// Size, Bass, Deviation: the takes are made again, so every row is another row of chords).
void dealt_anew(Project& project, unsigned t, const eng_t& before) {
    const eng_t after = render::engine_settings(render_settings_of(project, project.tracks[t]));
    if (std::memcmp(&before, &after, sizeof before)) project.tracks[t].render.version = {};
}
eng_t engine_now(const Project& project, unsigned t) { return render::engine_settings(render_settings_of(project, project.tracks[t])); }
} // namespace

RenderPads::TrackState& RenderPads::state(unsigned t) {
    auto& at = tracks[t % track_count];
    if (!at) at = std::make_unique<TrackState>();
    return *at;
}

const render::Grid& RenderPads::grid(const Project& project, unsigned t) {
    t %= track_count;
    auto& st = state(t);
    const render::Settings s = render_settings_of(project, project.tracks[t]);
    if (st.built && same(st.made_for, s)) return st.grid;
    const eng_t e = render::engine_settings(s);
    if (!st.filled || std::memcmp(&st.filled_for, &e, sizeof e)) { ++st.fills; st.filled_for = e; st.filled = true; } // as Takes::fill decides
    st.grid = render::build(s, st.takes);
    st.made_for = s;
    st.built = true;
    ++st.builds;
    return st.grid;
}

bool RenderPads::fresh(const Project& project, unsigned t) const {
    t %= track_count;
    const auto& st = tracks[t];
    return st && st->built && same(st->made_for, render_settings_of(project, project.tracks[t]));
}

unsigned RenderPads::takes(const Project& project, unsigned t, unsigned row) {
    grid(project, t);
    return unsigned(std::max(state(t).takes.count[3 - row % 4], 1));
}

void RenderPads::put(unsigned t, bool on, uint8_t key, uint8_t velocity, uint64_t at) {
    const auto& st = *tracks[t];
    const int pad = st.player.from_pad();
    Note n {uint8_t(t), on, key, velocity, at};
    if (on && pad >= 0) { n.press = st.pressed[size_t(pad) % 16]; n.notes = st.notes[size_t(pad) % 16]; }
    out.push_back(n);
}

void RenderPads::press(const Project& project, unsigned t, unsigned pad, uint8_t velocity, uint64_t at) {
    t %= track_count;
    const render::Grid& g = grid(project, t); // the first press after a change plays the chords as they are now
    auto& st = state(t);
    if (!++presses) ++presses; // Found OS 0.10.25: this press's number, never 0 (none)
    st.pressed[pad % 16] = presses;
    st.notes[pad % 16] = g.pad[pad % 16].n;
    st.velocity[pad % 16] = velocity;
    st.player.press(g, int(pad % 16), int(velocity), at, [&](bool on, uint8_t key, uint8_t v, uint64_t when) { put(t, on, key, v, when); });
}

void RenderPads::release(unsigned t, unsigned pad, uint64_t at) {
    t %= track_count;
    if (!tracks[t]) return;
    tracks[t]->player.release(int(pad % 16), at, [&](bool on, uint8_t key, uint8_t v, uint64_t when) { put(t, on, key, v, when); });
}

void RenderPads::due(uint64_t until) {
    for (unsigned t = 0; t < track_count; ++t)
        if (tracks[t]) tracks[t]->player.due(until, [&](bool on, uint8_t key, uint8_t v, uint64_t when) { put(t, on, key, v, when); });
}

void RenderPads::all_off(unsigned t, uint64_t at) {
    t %= track_count;
    if (!tracks[t]) return;
    tracks[t]->player.all_off(at, [&](bool on, uint8_t key, uint8_t v, uint64_t when) { put(t, on, key, v, when); });
}

uint64_t RenderPads::next_due() const {
    uint64_t next = none;
    for (const auto& st : tracks) if (st) next = std::min(next, st->player.next_due());
    return next;
}

bool RenderPads::busy(unsigned t) const { return tracks[t % track_count] && tracks[t % track_count]->player.busy(); }

void RenderPads::set_genre(Project& project, unsigned t, int genre) {
    t %= track_count;
    const eng_t before = engine_now(project, t);
    auto s = render_settings_of(project, project.tracks[t]);
    render::set_genre(s, genre);
    keep(project.tracks[t].render, s);
    dealt_anew(project, t, before);
    grid(project, t);
}
void RenderPads::set_size(Project& project, unsigned t, int size) {
    t %= track_count;
    const eng_t before = engine_now(project, t);
    auto s = render_settings_of(project, project.tracks[t]);
    render::set_size(s, size);
    keep(project.tracks[t].render, s);
    dealt_anew(project, t, before);
    grid(project, t);
}
void RenderPads::set_bass(Project& project, unsigned t, int bass) {
    t %= track_count;
    const eng_t before = engine_now(project, t);
    auto s = render_settings_of(project, project.tracks[t]);
    render::set_bass(s, bass);
    keep(project.tracks[t].render, s);
    dealt_anew(project, t, before);
    grid(project, t);
}
void RenderPads::set_deviation(Project& project, unsigned t, int dev) {
    t %= track_count;
    const eng_t before = engine_now(project, t);
    project.tracks[t].render.dev = uint8_t(std::clamp(dev, 0, 2));
    dealt_anew(project, t, before);
    grid(project, t);
}
void RenderPads::set_humanize(Project& project, unsigned t, int hum) {
    t %= track_count;
    project.tracks[t].render.hum = uint8_t(std::clamp(hum, 0, 4));
    grid(project, t);
}
void RenderPads::set_strum(Project& project, unsigned t, int strum) {
    t %= track_count;
    project.tracks[t].render.strum = uint8_t(std::clamp(strum, 0, 4));
    grid(project, t);
}
void RenderPads::set_direction(Project& project, unsigned t, int dir) {
    t %= track_count;
    project.tracks[t].render.dir = uint8_t(std::clamp(dir, 0, 4));
    grid(project, t);
}
void RenderPads::set_voicing(Project& project, unsigned t, unsigned pad, int steps) {
    t %= track_count;
    project.tracks[t].render.voice[pad % 16] = int8_t(std::clamp(steps, -render::voice_range, render::voice_range));
    grid(project, t);
}
void RenderPads::set_version(Project& project, unsigned t, unsigned pad, int code) {
    t %= track_count;
    project.tracks[t].render.version[pad % 16] = uint8_t(code >= 0 && code < VER_CODES ? code : 0);
    grid(project, t);
}
bool RenderPads::held(unsigned t, unsigned pad) const { return tracks[t % track_count] && tracks[t % track_count]->player.held(int(pad % 16)); }
void RenderPads::replay(const Project& project, unsigned t, unsigned pad, uint64_t at) {
    t %= track_count;
    if (!held(t, pad)) return;
    const uint8_t velocity = state(t).velocity[pad % 16];
    press(project, t, pad, velocity ? velocity : 100, at); // the player stops what the pad sounded first
}

// A row's take, `way` takes on, round by the different rows it has (fewer than twenty when the settings are narrow).
void RenderPads::rows(Project& project, unsigned t, unsigned which, int way) {
    t %= track_count;
    grid(project, t); // its takes as the settings are now
    auto& rs = project.tracks[t].render;
    const auto& takes = state(t).takes;
    for (unsigned r = 0; r < 4; ++r) {
        if (!(which >> r & 1)) continue;
        const int count = std::max(takes.count[3 - r], 1); // Takes counts hardware rows, the bottom row (pads 1-4) first
        rs.rows[r] = uint8_t(((int(rs.rows[r]) % count + way % count) % count + count) % count);
        if (way) for (unsigned k = 0; k < 4; ++k) rs.version[(3 - r) * 4 + k] = 0; // Found OS 0.10.31: a new take, its pads as dealt
    }
    grid(project, t);
}
void RenderPads::deal(Project& project, unsigned t, int way) { rows(project, t, 0xf, way); }
void RenderPads::deal_row(Project& project, unsigned t, unsigned pad, int way) { rows(project, t, 1u << (3 - pad % 16 / 4), way); }
void RenderPads::deal_rows(Project& project, unsigned t, unsigned which, int way) { rows(project, t, which & 0xf, way); }

const render::Grid* RenderPads::made(unsigned t) const {
    const auto& st = tracks[t % track_count];
    return st && st->built ? &st->grid : nullptr;
}

unsigned RenderPads::fills(unsigned t) const { return tracks[t % track_count] ? tracks[t % track_count]->fills : 0; }
unsigned RenderPads::builds(unsigned t) const { return tracks[t % track_count] ? tracks[t % track_count]->builds : 0; }

} // namespace melodee
