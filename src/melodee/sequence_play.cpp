// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --sequence-play FILE: a saved project played on the Mac through the shell's own buttons, to see what each track plays
// as sequences are picked (Found OS 0.10). FILE is read, never written. It opens as the app opens a project, then:
// SEQ held + pad 2 (stopped), PLAY, SEQ held + pad 1 while SEQ 2 plays, eight bars, STOP, PLAY, two bars. Each bar
// prints the sequence in hand, the one waiting, and for each track in use the pattern (sequence) it plays and that
// pattern's notes; and the track the pads play. Samples are not loaded (none are on the Mac): it reports what is
// sequenced, not what is heard.
#include "melodee/tools.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scales.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/shell/shell.h"
#include "surface/controls.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

namespace melodee {
namespace {

class SequencePlay {
public:
    int run(const char* path) {
        std::ifstream in(path, std::ios::binary);
        const std::vector<uint8_t> bytes {std::istreambuf_iterator<char>(in), {}};
        auto project = std::make_unique<Project>();
        auto bank = std::make_unique<PatternBank>();
        SequenceOpen opened;
        const std::string problem = bytes.empty() ? "could not read it" : load_project(bytes, *project, *bank, nullptr, nullptr, nullptr, &opened);
        if (!problem.empty()) { std::printf("%s: %s\n", path, problem.c_str()); return 1; }
        shell = std::make_unique<Shell>(host);
        shell->load_engine();
        auto& c = shell->context();
        c.switch_to(*project, *bank, "");
        settle();
        bar_frames = uint32_t(44100.0 * 60.0 / (c.project.tempo / 10.0) * 4);
        std::printf("Opened: SEQ %u in hand, tempo %.1f, pads play track %u\n", c.project.scene % pattern_count + 1,
                    c.project.tempo / 10.0, c.ui.track % track_count + 1);
        for (unsigned t = 0; t < track_count; ++t)
            if (c.project.tracks[t].used())
                std::printf("  track %u \"%s\": SEQ 1 %zu notes, SEQ 2 %zu notes, muted in SEQ 1 %d, in SEQ 2 %d%s\n", t + 1, c.project.tracks[t].name,
                            c.patterns.at[t][0].events.size(), c.patterns.at[t][1].events.size(), scene_muted(c.project.tracks[t], 0), scene_muted(c.project.tracks[t], 1),
                            generate_pads(c.project.tracks[t]) ? (std::string("; a Generate kit, groove ") + std::to_string(c.project.tracks[t].generate.groove + 1) +
                                                                  ", live in SEQ 1 " + (c.project.tracks[t].generate.printed[0] ? "no" : "yes") +
                                                                  ", in SEQ 2 " + (c.project.tracks[t].generate.printed[1] ? "no" : "yes")).c_str() : "");

        c.select_track(2);
        seq_pad(1);
        line("SEQ held + pad 2, stopped");
        button(SurfaceButton::Play);
        for (unsigned b = 0; b < 2; ++b) { blocks_for(bar_frames); line("bar " + std::to_string(b + 1)); }
        seq_pad(0);
        line("SEQ held + pad 1 while SEQ 2 plays");
        for (unsigned b = 2; b < 10; ++b) { blocks_for(bar_frames); line("bar " + std::to_string(b + 1)); }
        button(SurfaceButton::Stop);
        blocks(8);
        line("STOP");
        button(SurfaceButton::Play);
        for (unsigned b = 0; b < 2; ++b) { blocks_for(bar_frames); line("bar " + std::to_string(b + 1) + " after PLAY again"); }
        button(SurfaceButton::Stop);
        blocks(8);
        return 0;
    }

private:
    EngineHost host;
    std::unique_ptr<Shell> shell;
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    uint32_t bar_frames = 0;

    void line(const std::string& when) {
        auto& c = shell->context();
        std::string text = when + ": in hand SEQ " + std::to_string(c.project.scene % pattern_count + 1) + ", NOW " +
                           std::to_string(c.ui.seq_now + 1) + ", NEXT " + (c.ui.seq_next >= 0 ? std::to_string(c.ui.seq_next + 1) : std::string("-")) +
                           (host.playing() ? ", playing" : ", stopped") + "; pads play track " + std::to_string(c.ui.track % track_count + 1) + ";";
        for (unsigned t = 0; t < track_count; ++t) {
            if (!c.project.tracks[t].used()) continue;
            const unsigned p = host.pattern_of(t) % pattern_count;
            text += " T" + std::to_string(t + 1) + " on SEQ " + std::to_string(p + 1) + " (" + std::to_string(c.patterns.at[t][p].events.size()) + " notes" +
                    (c.project.tracks[t].mix.mute ? ", muted" : "") + ")";
        }
        std::printf("%s\n", text.c_str());
    }
    void settle() {
        auto& c = shell->context();
        for (unsigned n = 0; n < 4000 && (c.ui.loading || c.reloading.pack); ++n) blocks(1);
        blocks(4);
    }
    void blocks(unsigned n) {
        for (unsigned k = 0; k < n; ++k) {
            host.render(audio.data(), 128, 0.7f);
            MidiOutEvent e;
            while (host.take_midi(e)) {}
            auto& c = shell->context();
            c.now += 3;
            c.reload_tick();
            c.sequence_tick();
        }
    }
    void blocks_for(uint32_t frames) { blocks((frames + 127) / 128); }
    void press(SurfaceButton b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        shell->context().now += 50;
        shell->surface(e, shell->context().now);
    }
    void button(SurfaceButton b) { press(b, true); press(b, false); blocks(2); }
    void pad(unsigned p, bool down) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? 100 : 0;
        shell->context().now += 20;
        shell->surface(e, shell->context().now);
    }
    void seq_pad(unsigned p) { press(SurfaceButton::Seq, true); pad(p, true); pad(p, false); press(SurfaceButton::Seq, false); blocks(2); }
};

} // namespace

int sequence_play(const char* path) {
    auto play = std::make_unique<SequencePlay>(); // its engine host is large: off the stack
    return play->run(path);
}

} // namespace melodee
