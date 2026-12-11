// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS: the Render layout. On a keygroup or synth track (model/scales.h render_pads()) each of the sixteen pads
// plays a whole chord from Render's engine (src/melodee/render/render_chords.h, Render for MPC's plugin without its
// host): the four rows and their takes, a pad's voicing, Genre moving Size and Bass, and Render's player for Strum,
// Direction and Humanize. The key and the scale are the project's; the rest is the track's (Track::render).
//
// It is the MIDI thread's state, kept beside the project and never in it: each track's takes (the slow part, made
// again only when the engine's own settings change), its sixteen chords (made again whenever the track's settings
// or the project's key or scale change, before the press that needs them) and its player. The player's times are
// CLOCK_MONOTONIC nanoseconds, as Context::hit_ns: a strum's later notes wait here, not in the engine (its timed
// commands reach a few blocks at most), and the MIDI thread sends each when it is due (Context::render_pump).
// Every call puts the notes it makes in `out`, for Context to send as any pad's notes go.
#pragma once
#include "melodee/model/project.h"
#include "melodee/model/scales.h"
#include "melodee/render/render_chords.h"
#include <array>
#include <cstdint>
#include <memory>
#include <vector>

namespace melodee {

// Render's scale (ENG_SCALE_NAME's order) for the project's (scales()): the first nine are Render's nine, in Render's
// order. Any other is Major where its third is major (a major third and no minor one) and Natural minor otherwise,
// Chromatic included (both thirds): Claude's call, open to Worn PK's review.
unsigned render_scale(unsigned project_scale);
// Render's settings for `track` of `project`: the track's own, the project's key (Render's tonic: 0 is C) and scale,
// and Octave and Voice-lead at Render's defaults, with no control (Worn PK, 2026-11-26).
render::Settings render_settings_of(const Project& project, const Track& track);
// The pad K1 VOICING turns, the Keys page rings and the pads light Mid: the last pad played (UiState::chord_pad),
// pad 13 (top left, the first the page shows) before any.
inline unsigned render_last_pad(int chord_pad) { return chord_pad >= 0 ? unsigned(chord_pad) % 16 : 12; }
// Found OS 0.10.31, Render versions: the pad B1 SUS, B2 COLOR and B3 FLIP step, of the pads held (`held`, a bit each):
// the last played (`last`, render_last_pad()) while it is held, else the first held; -1 with none held.
inline int render_version_pad(uint16_t held, unsigned last) {
    if (held >> (last % 16) & 1) return int(last % 16);
    for (unsigned p = 0; p < 16; ++p) if (held >> p & 1) return int(p);
    return -1;
}

class RenderPads {
public:
    // A note to start (`on`) or stop, on `track`, at `at` (ns). Found OS 0.10.25: a note started is tied to the press
    // that played it (`press`, a number no other press of this session has) and how many notes that press's chord has
    // (`notes`), so Seq Record keeps a chord's notes together however presses overlap (Context::record).
    struct Note { uint8_t track = 0; bool on = false; uint8_t key = 0, velocity = 0; uint64_t at = 0; uint32_t press = 0; uint8_t notes = 0; };
    static constexpr uint64_t none = UINT64_MAX;    // next_due(): nothing waits
    static constexpr double per_second = 1e9;       // the player's times are nanoseconds

    // The track's sixteen chords, made again first when its settings or the project's key or scale changed.
    const render::Grid& grid(const Project& project, unsigned track);
    bool fresh(const Project& project, unsigned track) const; // made for the settings as they are now
    // The track's chords as last made, never made here (the screen's copy, Shell::snapshot()); null before any.
    const render::Grid* made(unsigned track) const;
    // The different takes row `row` (0 the top row, pads 13-16) has with the track's settings: how far it deals.
    unsigned takes(const Project& project, unsigned track, unsigned row);

    // The player (render_chords.h's): a press plays pad `pad`'s chord, as its Strum, Direction and Humanize have it,
    // the notes due now in `out` at once; a release stops its sounding notes, and its notes still waiting in a strum
    // keep their turn and are held as long as the pad was (Render's rule); due() puts every note due before `until`
    // in `out`; all_off() stops every note of the track now.
    void press(const Project& project, unsigned track, unsigned pad, uint8_t velocity, uint64_t at);
    void release(unsigned track, unsigned pad, uint64_t at);
    void due(uint64_t until);
    void all_off(unsigned track, uint64_t at);
    uint64_t next_due() const; // when due() next has a note for `out`, `none` for never
    bool busy(unsigned track) const;
    std::vector<Note> out;     // the notes the calls above made, in order, for the caller to send and clear
    std::vector<Note> sending; // the caller's: `out` swapped in while it sends, so a note sent can never move it

    // Render's controls, by Render's own rules, each into project.tracks[track].render, the chords made again after:
    // Genre sets Size and Bass to the genre's own until either is set by hand (render::set_genre); a row's take wraps
    // by the takes it has; a voicing goes up to render::voice_range steps either way.
    void set_genre(Project& project, unsigned track, int genre);
    void set_size(Project& project, unsigned track, int size);
    void set_bass(Project& project, unsigned track, int bass);
    void set_deviation(Project& project, unsigned track, int dev);
    void set_humanize(Project& project, unsigned track, int hum);
    void set_strum(Project& project, unsigned track, int strum);
    void set_direction(Project& project, unsigned track, int dir);
    void set_voicing(Project& project, unsigned track, unsigned pad, int steps);
    // Found OS 0.10.31, Render versions (render/versions.h): pad `pad`'s version, 0 the chord as dealt. A deal (a new take
    // on a row, or Genre, Size, Bass or Deviation, which deal every row again) puts the pads it deals back as dealt
    // (Worn PK, 2026-12-08: a new take on its row puts it back to Render's chord).
    void set_version(Project& project, unsigned track, unsigned pad, int code);
    // Pad `pad`, still held, played again as its chord is now, at the velocity it was pressed with: a version stepped
    // while the pad sounds. Nothing when it was let go.
    void replay(const Project& project, unsigned track, unsigned pad, uint64_t at);
    bool held(unsigned track, unsigned pad) const;
    void deal(Project& project, unsigned track, int way);                   // all four rows, `way` takes each
    void deal_row(Project& project, unsigned track, unsigned pad, int way); // the row pad `pad` is on
    void deal_rows(Project& project, unsigned track, unsigned which, int way); // `which`: a bit a row, the top row bit 0

    // How often a track's takes were made and its chords built (the tests: the takes only when the engine's
    // settings changed).
    unsigned fills(unsigned track) const;
    unsigned builds(unsigned track) const;

private:
    struct TrackState {
        render::Takes takes;
        eng_t filled_for {};
        render::Grid grid;
        render::Settings made_for;
        render::Player player {per_second};
        bool filled = false, built = false;
        unsigned fills = 0, builds = 0;
        std::array<uint32_t, 16> pressed {}; // Found OS 0.10.25: each pad's last press, and its chord's notes
        std::array<uint8_t, 16> notes {};
        std::array<uint8_t, 16> velocity {}; // Found OS 0.10.31: each pad's last press, for replay()
    };
    std::array<std::unique_ptr<TrackState>, track_count> tracks; // made on first use: the takes are 32 KB a track
    uint32_t presses = 0;
    TrackState& state(unsigned track);
    // What the player gives `emit` on track `t`, into `out`: a note started tied to its pad's press.
    void put(unsigned t, bool on, uint8_t key, uint8_t velocity, uint64_t at);
    void rows(Project& project, unsigned track, unsigned which, int way); // `which`: a bit a row, top row bit 0
};

} // namespace melodee
