// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// Song's export sheet (parity phase 6; roadmap P4), Melodee's, moved here as it was from its clip-lane Song page
// (pages/song_page.cpp) when Found OS 0.10.21 took that page out (Stage 3b). Found OS's Song (pages/song_blocks_page.cpp)
// opens it on SHIFT + B1: B1 CANCEL, the wheel and B2 what it makes (a mixdown, stems, a MIDI file, an MPC 3 project, a
// Live Set), B3 the song as a new pattern.
#include "melodee/pages/common.h"
#include "melodee/pages/pages.h"
#include "melodee/ui/widgets.h"
#include <iterator>

namespace melodee {

// The export sheet (Found OS 0.10.10: Song's SHIFT + B1, pages/song_blocks_page.cpp, unchanged).
void draw_song_export(ui::Paint& p, const Snapshot& s, const ui::Header& h) {
    using namespace ui;
    const auto& song = s.project.song;
    {
        // Export (B1), as on the MPC: B2 an audio mixdown, B3 a new pattern; a tile under each says what it makes.
        // Roadmap P4: the wheel picks what B2 makes: the mixdown as float, 24 or 16 bits, the stems, a MIDI file, an
        // MPC 3 project or an Ableton Live Set.
        static const char* const b2[] {"MIXDOWN", "MIXDOWN", "MIXDOWN", "STEMS", "MIDI FILE", "MPC 3", "LIVE SET"};
        static_assert(std::size(b2) == export_kinds::count);
        unsigned kind = s.ui.export_kind % export_kinds::count;
        const bool project_file = kind == export_kinds::mpc3 || kind == export_kinds::live; // a project of files: its tracks
        // Found OS 0.10.21: B3 makes the song a new sequence (Context::song_to_pattern), so it says so (it said PATTERN)
        SoftKeys keys {{"CANCEL", b2[kind], "SEQUENCE"}, -1, colour::text, {KeyIcon::Back, KeyIcon::None, KeyIcon::None}};
        const Icon made = kind == export_kinds::live ? Icon::Laptop : kind == export_kinds::mpc3 ? Icon::Mpc
                          : kind == export_kinds::midi ? Icon::Note : kind == export_kinds::stems ? Icon::Layers : Icon::Wav;
        keys.glyphs = {Icon::None, made, Icon::Pattern};
        frame(p, s, keys, h);
        p.dim_zone(zone::picture_y, zone::picture_h, 0.86f);
        p.dim_zone(zone::knobs_y, zone::knobs_h);
        unsigned bars = song.length(), seconds = unsigned(song.tempo.seconds(bars, double(s.project.bar_ticks()) / ticks_per_quarter, std::max(300u, unsigned(s.project.tempo))) + 0.5);
        if (!bars && kind < export_kinds::midi) { // nothing to export yet (a MIDI file and the projects take the patterns)
            icon(p, Icon::Pattern, zone::width / 2.0f - 14, zone::picture_y + 44, 28, colour::amber, 1.4f);
            p.text("EMPTY SONG", 0, zone::picture_y + 80, zone::width, 14, caps_text(colour::amber), juce::Justification::centred);
            return;
        }
        unsigned free = pattern_count; // the first blank sequence, as B3 finds it (Context::song_to_pattern; Found OS 0.10.21)
        for (unsigned n = 0; n < pattern_count && free == pattern_count; ++n) {
            bool used = !s.project.scenes[n].plain();
            for (unsigned t = 0; t < track_count; ++t) used = used || s.sketches[t][n].holds;
            for (unsigned c = 0; c < song.count; ++c) used = used || song.clips[c].pattern == n;
            if (!used) free = n;
        }
        juce::String length = juce::String(seconds / 60) + ":" + juce::String(seconds % 60).paddedLeft('0', 2);
        unsigned stems = 0;
        for (const auto& tr : s.project.tracks) stems += tr.used();
        static const char* const formats[] {"32-BIT FLOAT", "24-BIT DITHER", "16-BIT DITHER", "", "SMF 96 PPQ", "PROJECT", "ABLETON LIVE"};
        juce::String sub = kind == export_kinds::stems ? juce::String(stems) + " STEMS" : juce::String(formats[kind]); // 24-bit (Found OS 0.10.32): "10 STEMS, 24-BIT" is 97 px in the tile's 87
        juce::String value = project_file ? juce::String(stems) + (stems == 1 ? " TRACK" : " TRACKS") : bars ? length : juce::String("P");
        p.nothing(0, zone::picture_y + 129, zone::width, zone::height - zone::picture_y - 129); // no pots here
        key_tiles(p, {KeyTile {}, value_tile(made, value, sub, true), // the wheel picks
                      value_tile(Icon::Pattern, free < pattern_count ? "SEQ " + juce::String(free + 1) : juce::String("FULL"),
                                 juce::String(bars) + (bars == 1 ? " BAR" : " BARS"))});
        return;
    }
}

} // namespace melodee
