// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.9: the Generate layout on a kit (Worn PK, 2026-11-28). The kit's pads still play the kit; beside them the
// engine's live source (core engine/live_source.h) plays the track's groove on the bar, from Generate's own engine
// (src/melodee/generate/generate_groove.h, Generate for MPC's plugin without its host; Sample Found's).
//
// Two sides, as the plugin has them. The MIDI thread owns each Generate track's Groove: update() builds it again when
// the track's settings change (the groove, Feel, the takes and densities; a printed bit is not a sound) and hands the
// lists it filled to the audio side without a lock, three of them turning (the MIDI thread writes the spare one,
// swaps it into the middle, and the audio side swaps the middle with the one it reads only when a new one waits), so
// neither ever writes the one the other reads. The audio side owns each track's Player: run() takes a new list at the
// top of its span, hands the source's pads to it as its pad events, and gives the engine every hit due in the span
// with Generate's own length (GATE_PPQ), through the kit's pad note map. A track's state is made on the MIDI thread
// the first time it is a Generate kit, before the engine is told (LiveOn), and is kept while the source lives: the
// audio side never sees it go.
#pragma once
#include "melodee/engine/live_source.h"
#include "melodee/model/project.h"
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>

namespace melodee {

struct GenerateView; // shell/snapshot.h

class GenerateSource final : public LiveSource {
public:
    GenerateSource();
    ~GenerateSource() override;
    GenerateSource(const GenerateSource&) = delete;
    GenerateSource& operator=(const GenerateSource&) = delete;

    // MIDI thread. The track's groove built for `settings`, made the first time; nothing when it was built for these
    // already (printed bits aside). True when it was built now.
    bool update(unsigned track, const GenerateSettings& settings);
    bool made(unsigned track) const;
    unsigned builds(unsigned track) const; // how often it was built (the checks)
    // The groove as last built, for the screen: its number, its name as Generate writes it, and its hits as they play
    // (the plain list at its Feel, takes, densities and Timing: where each lands in the two bars, its drum and how loud).
    // `tempo` in BPM: Timing is milliseconds, so where it puts a hit on the bar follows the tempo with nothing built again.
    void view(unsigned track, GenerateView& out, double tempo) const;
    // What PRINT writes (MIDI thread): the plain list's hits as last built, `at` in quarter notes within the two bars,
    // each with the note Generate sends for it (A01 = 36 up, Akai's chromatic map) and its velocity. -1 none built.
    struct Hit {
        double at = 0; uint8_t note = 0, velocity = 0;
        bool operator==(const Hit& o) const { return at == o.at && note == o.note && velocity == o.velocity; }
        bool operator!=(const Hit& o) const { return !(*this == o); }
    };
    // `length`: the sequence's, quarter notes (generate::bars_apart(): an odd number of bars holds its own hits alone).
    int hits(unsigned track, Hit* out, unsigned most, double tempo, double length) const;

    // Any thread: where the track's clock was at the end of its last span, within the groove's two bars (quarter
    // notes), -1 while it does not play.
    float clock(unsigned track) const;

    // Audio thread (LiveSource).
    bool run(const LiveSpan& span, LiveOut& out) override;

private:
    struct State;
    std::array<std::unique_ptr<State>, track_count> owned;  // the MIDI thread's
    std::array<std::atomic<State*>, track_count> shared {}; // what the audio side reads: set once, when made
};

// Generate's words and names, for the pages (src/melodee/generate's own): Feel's five stops, the seven densities, a
// take ("Original", "Take 4"), and the drums K1-K3 and held minus turn.
const char* generate_feel_word(unsigned stop);
const char* generate_density_word(unsigned zone);
const char* generate_drum_name(unsigned drum); // KICK, SNARE, HATS, GHOSTS
// The punch-ins on the pads, A01 first, as Generate for MPC 1.3 has them (Worn PK, 2026-11-28): "Hold", "Roll snare";
// nullptr on A04 and A08, which have none (generate::PAD_FX's order).
inline const char* generate_punch_name(unsigned pad) {
    static constexpr const char* names[16] {"Hold", "Drop", "Cut", nullptr, "Half-time", "Repeat 1/4", "Repeat 1/8", nullptr,
                                            "Fill all", "Fill no hats", "Fill hats", "Strip", "Roll snare", "Speed roll", "Roll kick", "Flam"};
    return names[pad % 16];
}
// Found OS 0.9.1: the same punch-ins in two lines, the name and its option, as Generate for MPC 1.3's pads say them (the
// held PAD FX sheet, Worn PK, 2026-11-28: "I'd like it if they took up more screen space"): Hold / Latch ... Flam; an
// option "" where it has none (Half-time, Strip, Flam); nullptr names on A04 and A08, as generate_punch_name().
struct GeneratePunchWords { const char* name; const char* option; };
inline GeneratePunchWords generate_punch_words(unsigned pad) {
    static constexpr GeneratePunchWords words[16] {
        {"Hold", "Latch"}, {"Drop", "Kick out"}, {"Cut", "All out"}, {nullptr, nullptr}, {"Half-time", ""}, {"Repeat", "1/4"},
        {"Repeat", "1/8"}, {nullptr, nullptr}, {"Fill", "Every drum"}, {"Fill", "All but hats"}, {"Fill", "Hats alone"}, {"Strip", ""},
        {"Roll", "Snare 16ths"}, {"Roll", "Speeding up"}, {"Roll", "Kick 16ths"}, {"Flam", ""}};
    return words[pad % 16];
}
// The kit's roles Generate plays (Worn PK, 2026-11-28; Generate for MPC's notes, A01 = 36): the chip on the held SAMPLE
// sheet, the note, and the drum it belongs to (0 kick, 1 snare, 2 hats, 3 ghosts).
struct GenerateRole { const char* chip; uint8_t note, drum; };
constexpr std::array<GenerateRole, 7> generate_roles {{
    {"KICK", 40, 0}, {"SNARE", 41, 1}, {"HAT", 42, 2}, {"OPEN", 43, 2}, {"PEDAL", 38, 2}, {"GHOST K", 36, 3}, {"GHOST S", 44, 3},
}};
// Generate's length for every hit (the plugin's GATE_PPQ), in quarter notes, and its two bars.
constexpr double generate_gate = 0.125;
constexpr double generate_loop = 8;

} // namespace melodee
