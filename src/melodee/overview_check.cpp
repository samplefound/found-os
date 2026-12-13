// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-overview-check: Found OS 0.10, the Mixer's OVERVIEW (pages/overview_page.cpp; settled by Worn PK, 2026-11-30),
// through the shell as a hand presses it, onto a real project store in a folder of its own ($MELODEE_PROJECTS). The page
// Found OS opens on: the app before a project is in, the project the card resumes at power-on, a project opened, and a
// new project's START (no track types at once; an empty track's pad opens them, back here once made). The ladder: Plus
// held the strips, again the card; Minus held the strips, again the OVERVIEW, from the second row too; PAD FX + KNOB FX,
// the MENU's MIXER and PAD BANK + B1 TRACKS open the OVERVIEW every time. The pads pick the track and flip the view to
// its half, PAD BANK flips it, SEQ held still picks sequences; the knobs change nothing; B1-B3 open the strips on their
// block. Its cells, drawn, against pattern_holds (model/sequence_columns.h): Motion alone fills one, a blank sequence
// has none; a track muted in a sequence, in that cell alone a ring in its color with a red slash (Found OS 0.10.21). Run by
// tests/test_found.py. Found OS 0.10.35: SHIFT + K1 KEY, K2 SCALE, K3 TEMPO; COPY of the selected track's part of the
// sequence in hand into the sequence a pad names; ERASE held, the pads the sequences to erase its part from.
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/project_file.h"
#include "melodee/model/scene_links.h"
#include "melodee/model/sequence_columns.h"
#include "melodee/pages/common.h"
#include "melodee/pages/page.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/fader_job.h"
#include "melodee/shell/menu.h"
#include "melodee/shell/new_track.h"
#include "melodee/shell/project_kits.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/snapshot.h"
#include "melodee/shell/usage_log.h"
#include "melodee/ui/paint.h"
#include "melodee/ui/tokens.h"
#include "runtime/screen.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;
using B = SurfaceButton;

class OverviewCheck {
public:
    unsigned run() {
        start();
        // A project on the card to resume: a kit on track 1 with a note in SEQ 1, keygroups on tracks 2 and 10; the
        // card's settings name it as the one last open.
        const fs::path resumed = root / "Resume Me.mldp";
        {
            auto project = std::make_unique<Project>();
            auto bank = std::make_unique<PatternBank>();
            starting_project(*project, *bank);
            project->tracks[0].engine = EngineKind::Sampler;
            project->tracks[1].engine = EngineKind::Keygroup;
            project->tracks[9].engine = EngineKind::Keygroup;
            Event e;
            e.tick = 0; e.key = 36; e.velocity = 100;
            bank->at[0][0].add(e);
            const auto bytes = save_project(*project, *bank);
            std::ofstream out(resumed, std::ios::binary);
            out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
            std::ofstream settings(folder / "settings", std::ios::trunc);
            settings << "last=" << resumed.string() << '\n';
        }

        // Power-on: the app's shell (MelodeeApp) starts on the OVERVIEW before anything is read, then the card's project
        // comes in and opens on it too.
        power_on();
        auto& c = shell->context();
        auto& ui = shell->ui();
        expect(ui.page == PageId::Overview, "power-on: the OVERVIEW before the project is in (page " + page() + ")");
        pump();
        settle();
        expect(c.project_path == resumed.string() && c.project.tracks[9].engine == EngineKind::Keygroup, "power-on: the card's last project resumed");
        expect(ui.page == PageId::Overview && ui.overview_half == 0 && ui.track == 0, "power-on: its project on the OVERVIEW, tracks 1-8 (page " + page() + ")");
        expect(!ui.loading, "power-on: loaded");

        // The knobs do nothing: no card, and a sweep of each changes nothing in the project. Found OS 0.10.35 replaces "with
        // Shift or without" (Worn PK, 2026-12-12): with SHIFT held they are KEY, SCALE and TEMPO (below).
        {
            bool idle = true;
            for (const auto& b : page_bindings(c.project, ui, c.pattern(), false)) idle &= !b.bound();
            expect(idle, "the plain knobs: no card on the OVERVIEW");
            const auto before = save_project(c.project, c.patterns);
            const size_t edits = c.edits.size();
            for (auto k : {SurfaceControl::K1, SurfaceControl::K2, SurfaceControl::K3})
                for (int v = 0; v <= 127; v += 9) knob(k, v);
            for (auto k : {SurfaceControl::K1, SurfaceControl::K2, SurfaceControl::K3}) knob(k, 127);
            expect(save_project(c.project, c.patterns) == before && c.edits.size() == edits && ui.page == PageId::Overview,
                   "the knobs turned end to end: the project the same, no edit");
            expect(fader_job(c.project, ui).binding.kind == Binding::Kind::Level, "the fader: the selected track's level, as on the mixer");
            std::array<std::string, 3> keys, knobs;
            drawn(keys, knobs);
            expect(keys[0] == "SENDS" && keys[1] == "EQ" && keys[2] == "COMP", "B1-B3 drawn: SENDS, EQ, COMP (" + keys[0] + " / " + keys[1] + " / " + keys[2] + ")");
            expect(knobs[0].empty() && knobs[1].empty() && knobs[2].empty(), "no knob card drawn");
        }

        // Found OS 0.10.35 (Worn PK, 2026-12-12: "can we add the key, scale, tempo to the overview page as a shift menu so
        // you don't have to always go to a track to make these changes"): SHIFT + K1 KEY, K2 SCALE, K3 TEMPO of the sequence
        // in hand, drawn only while SHIFT is held, each turn one undo; a key set back to the project's follows it again.
        {
            c.pick_sequence(0);
            const auto cards = page_bindings(c.project, ui, c.pattern(), true);
            expect(cards[0].kind == Binding::Kind::Root && cards[0].id == overview_key_id && cards[1].kind == Binding::Kind::Scale
                       && cards[2].kind == Binding::Kind::SceneTempo && cards[2].id == 0,
                   "SHIFT: K1 KEY, K2 SCALE, K3 TEMPO of SEQ 1");
            button(B::Shift, true);
            std::array<std::string, 3> keys, knobs;
            drawn(keys, knobs);
            expect(knobs[0] == "KEY" && knobs[1] == "SCALE" && knobs[2] == "TEMPO", "SHIFT held: KEY, SCALE, TEMPO drawn (" + knobs[0] + " / " + knobs[1] + " / " + knobs[2] + ")");
            const unsigned home = c.project.home_root;
            const size_t edits = c.edits.size();
            turn(0, int(home + 2) % 12);
            rest();
            expect(c.project.scene_root(0) == (home + 2) % 12 && c.project.scenes[0].root == (home + 2) % 12 && c.project.root == (home + 2) % 12
                       && c.edits.size() == edits + 1 && c.edits.last()->what == "Key",
                   "SHIFT + K1: SEQ 1's own key, live, one undo named Key");
            const int bpm = cards[2].at(40); // a whole BPM the knob lands on
            turn(2, bpm);
            rest();
            expect(c.project.scene_tempo(0) == unsigned(bpm) * 10 && c.edits.size() == edits + 2,
                   "SHIFT + K3: SEQ 1's tempo " + std::to_string(bpm) + ", one more undo (" + std::to_string(c.project.scene_tempo(0)) + ")");
            const unsigned scale = c.project.scale, own_scale = c.project.scenes[0].scale; // its own, or the project's it follows
            turn(1, int(scale + 1));
            rest();
            expect(c.project.scenes[0].scale == scale + 1 && c.edits.size() == edits + 3, "SHIFT + K2: its scale, one more undo");
            button(B::Shift, false);
            drawn(keys, knobs);
            expect(knobs[0].empty() && knobs[1].empty() && knobs[2].empty(), "SHIFT let go: no card");
            button(B::Shift, true); tap(B::Minus); tap(B::Minus); button(B::Shift, false);
            expect(c.project.scenes[0].scale == own_scale && c.project.scale == scale && c.project.scene_tempo(0) != unsigned(bpm) * 10,
                   "two undos: the scale, then the tempo, back (scale " + std::to_string(c.project.scenes[0].scale) + " / " + std::to_string(c.project.scale)
                       + " want " + std::to_string(scale) + ", tempo " + std::to_string(c.project.scene_tempo(0)) + ", edits " + std::to_string(c.edits.size()) + ")");
            button(B::Shift, true);
            turn(0, int(home));
            rest();
            button(B::Shift, false);
            expect(c.project.scenes[0].root == scene_home && c.project.root == home, "the key set back to the project's: it follows the project's again");
            while (c.edits.size() > edits) { button(B::Shift, true); tap(B::Minus); button(B::Shift, false); if (!c.edits.size()) break; }
        }

        // Found OS 0.10.35, COPY on the OVERVIEW (Worn PK, 2026-12-12: "it could be as simple as you only copy the track from the
        // selected track and seq and say which seq to add it to from the overview page"): SHIFT + ERASE arms a copy of track
        // 1's part of SEQ 1; the pads are the sequences; a pad copies it there (one undo, the notice naming both), and it
        // stays armed; COPY again, ERASE or another page lets it go.
        {
            c.pick_sequence(0);
            c.select_track(0);
            const auto notes = c.patterns.at[0][0].events;
            button(B::Shift, true); tap(B::Erase); button(B::Shift, false);
            expect(ui.copying == UiState::Copying::TrackSeq && std::string(ui.notice) == "Copy track 1: pick a sequence", "COPY: armed (" + std::string(ui.notice) + ")");
            const size_t edits = c.edits.size();
            tap_pad(2);
            expect(c.patterns.at[0][2].events == notes && std::string(ui.notice) == "Track 1: SEQ 1 to SEQ 3" && c.edits.size() == edits + 1
                       && c.project.scene == 0 && ui.page == PageId::Overview,
                   "pad 3: track 1 copied into SEQ 3, one undo (" + std::string(ui.notice) + ")");
            expect(ui.copying == UiState::Copying::TrackSeq, "still armed for another");
            tap_pad(3);
            expect(c.patterns.at[0][3].events == notes && c.edits.size() == edits + 2, "pad 4: into SEQ 4 too, its own undo");
            tap_pad(0);
            expect(std::string(ui.notice) == "Copy: pick another sequence" && c.edits.size() == edits + 2, "pad 1, the one it comes from: nothing");
            bool others = true;
            for (unsigned t = 1; t < track_count; ++t) others &= !pattern_holds(c.patterns.at[t][2]);
            expect(others, "the other tracks in SEQ 3 untouched");
            button(B::Shift, true); tap(B::Erase); button(B::Shift, false);
            expect(ui.copying == UiState::Copying::Off, "COPY again: let go");
            button(B::Shift, true); tap(B::Minus); button(B::Shift, false);
            expect(!pattern_holds(c.patterns.at[0][3]) && pattern_holds(c.patterns.at[0][2]), "undo: SEQ 4's copy gone, SEQ 3's kept");
            button(B::Shift, true); tap(B::Erase); button(B::Shift, false);
            tap(B::Erase);
            expect(ui.copying == UiState::Copying::Off && pattern_holds(c.patterns.at[0][2]), "armed, ERASE: let go, nothing erased");
            button(B::Shift, true); tap(B::Erase); button(B::Shift, false);
            hold(B::Plus); // the strips
            expect(ui.copying == UiState::Copying::Off, "armed, another page: let go (page " + page() + ")");
            hold(B::Minus);
            expect(ui.page == PageId::Overview, "back on the OVERVIEW");
            c.select_track(1); // a keygroup with nothing in SEQ 1
            button(B::Shift, true); tap(B::Erase); button(B::Shift, false);
            expect(ui.copying == UiState::Copying::Off && std::string(ui.notice) == "Track 2 is empty in SEQ 1", "a track with nothing there: nothing armed (" + std::string(ui.notice) + ")");
            c.select_track(2); // no sound
            button(B::Shift, true); tap(B::Erase); button(B::Shift, false);
            expect(ui.copying == UiState::Copying::Off && std::string(ui.notice) == "Nothing to copy here", "an empty track: nothing to copy");
            c.select_track(0);

            // ERASE held (Worn PK, 2026-12-12: "we should also have the ability to erase a sequence from the selected
            // track"): the pads are the sequences, a pad erases track 1's part of it, its sound kept, no question, one undo.
            // This replaces ERASE + pad asking to clear the pad's track here (PAD BANK held + ERASE + pad still does).
            const size_t before = c.edits.size();
            button(B::Erase, true); tap_pad(2); button(B::Erase, false);
            expect(!pattern_holds(c.patterns.at[0][2]) && c.patterns.at[0][0].events == notes && c.project.tracks[0].used()
                       && ui.ask == UiState::Ask::None && c.edits.size() == before + 1 && std::string(ui.notice) == "Track 1 erased in SEQ 3",
                   "ERASE + pad 3: track 1's notes in SEQ 3 gone, SEQ 1's and its sound kept, no question, one undo (" + std::string(ui.notice) + ")");
            expect(ui.track == 0 && ui.page == PageId::Overview, "the track stays picked");
            button(B::Erase, true); tap_pad(4); button(B::Erase, false);
            expect(std::string(ui.notice) == "Track 1 is empty in SEQ 5" && c.edits.size() == before + 1, "ERASE + pad 5, nothing there: said, no undo");
            button(B::Shift, true); tap(B::Minus); button(B::Shift, false);
            expect(c.patterns.at[0][2].events == notes, "undo: SEQ 3's notes back");
            button(B::Shift, true); tap(B::Minus); button(B::Shift, false);
            expect(!pattern_holds(c.patterns.at[0][2]), "undo again: the copy into SEQ 3 gone too");
            button(B::PadBank, true); button(B::Erase, true); tap_pad(0); button(B::Erase, false); button(B::PadBank, false);
            expect(ui.ask == UiState::Ask::ClearTrack, "PAD BANK held + ERASE + pad: still asks to clear the track");
            tap(B::TopLeft); // CANCEL
            expect(ui.ask == UiState::Ask::None && c.project.tracks[0].used(), "canceled: track 1 kept");
        }

        // The pads pick the track, as the mixer's SELECT: one in the other half flips the view to it; PAD BANK flips it.
        tap_pad(9);
        expect(ui.track == 9 && ui.overview_half == 1 && ui.page == PageId::Overview, "pad 10: track 10 picked, the view on tracks 9-16");
        tap_pad(0);
        expect(ui.track == 0 && ui.overview_half == 0, "pad 1: track 1, the view back on 1-8");
        tap(B::PadBank);
        expect(ui.overview_half == 1 && ui.track == 0 && ui.page == PageId::Overview, "PAD BANK: tracks 9-16, track 1 still picked");
        tap(B::PadBank);
        expect(ui.overview_half == 0, "PAD BANK again: tracks 1-8");
        button(B::PadBank, true); button(B::Plus, true); button(B::Plus, false); button(B::PadBank, false);
        expect(ui.overview_half == 1 && ui.page == PageId::Overview, "PAD BANK held + Plus: tracks 9-16");
        button(B::PadBank, true); tap_pad(1); button(B::PadBank, false);
        expect(ui.track == 1 && ui.overview_half == 0 && ui.page == PageId::Overview, "PAD BANK held + pad 2: track 2, its half");
        tap_pad(0);
        // SEQ held: the pads are still the sequences there.
        button(B::Seq, true); tap_pad(4); button(B::Seq, false);
        expect(c.project.scene == 4 && ui.track == 0 && ui.page == PageId::Overview, "SEQ held + pad 5: SEQ 5 picked (stopped: at once), the track stays");
        c.pick_sequence(0);
        const size_t edits = c.edits.size();

        // The ladder. Plus held: the strips; again: the card. Minus held: the strips; again: the OVERVIEW; again: stays.
        hold(B::Plus);
        expect(ui.page == PageId::Mixer && !ui.mixer_card && ui.mixer_bank == 0, "OVERVIEW, Plus held: the strips, the tracks' row (page " + page() + ")");
        hold(B::Plus);
        expect(ui.page == PageId::Mixer && ui.mixer_card, "the strips, Plus held: the card");
        hold(B::Minus);
        expect(ui.page == PageId::Mixer && !ui.mixer_card, "the card, Minus held: the strips");
        hold(B::Minus);
        expect(ui.page == PageId::Overview, "the strips, Minus held: the OVERVIEW (page " + page() + ")");
        hold(B::Minus);
        expect(ui.page == PageId::Overview, "the OVERVIEW, Minus held: it stays");
        tap(B::Plus); tap(B::Minus);
        expect(ui.page == PageId::Overview && c.edits.size() == edits, "Plus or Minus tapped there: nothing");
        hold(B::Plus); hold(B::Plus); // the card
        tap(B::PadBank);              // the second row: submixes, buses, the input, the master
        expect(ui.mixer_bank == 1 && ui.mixer_card, "the card, PAD BANK: the second row");
        hold(B::Minus);
        expect(ui.page == PageId::Mixer && !ui.mixer_card && ui.mixer_bank == 1, "the second row's card, Minus held: its strips");
        hold(B::Minus);
        expect(ui.page == PageId::Overview && ui.mixer_bank == 0, "the second row's strips, Minus held: the OVERVIEW");
        hold(B::Plus);
        expect(ui.page == PageId::Mixer && ui.mixer_bank == 0 && !ui.mixer_card, "and Plus held: the tracks' strips");

        // The mixer opens on the OVERVIEW every time: PAD FX + KNOB FX, the MENU's MIXER, PAD BANK + B1 TRACKS; on the
        // half that holds the selected track.
        hold(B::Plus); // the card
        c.open(PageId::Stage);
        c.select_track(9);
        button(B::PadFx, true); button(B::KnobFx, true); button(B::KnobFx, false); button(B::PadFx, false);
        expect(ui.page == PageId::Overview && ui.overview_half == 1, "PAD FX + KNOB FX from Stage, the card left open: the OVERVIEW, on 9-16 (page " + page() + ")");
        c.select_track(0);
        c.open(PageId::Stage);
        c.ui.menu = 2; c.ui.menu_tile = 8; // GO, pad 9
        button(B::WheelPush, true); button(B::WheelPush, false);
        expect(ui.page == PageId::Overview && ui.overview_half == 0, "the MENU's MIXER: the OVERVIEW (page " + page() + ")");
        expect(menu_tile_of(PageId::Overview) == 8 && std::string(menu_page_name(PageId::Overview)) == "MIXER", "the MENU names it MIXER, pad 9");
        // Found OS 0.10.34 (Worn PK, 2026-12-12: "Let's remove the Shift+SEQ combo to access step edit and make this the
        // way you access Overview"): SHIFT + SEQ opens the OVERVIEW from any page; again, back where it was opened from.
        // Step Edit stays on the MENU's GO (pad 7). This replaces SHIFT + SEQ opening Step Edit.
        for (const PageId from : {PageId::Stage, PageId::Roll, PageId::Mixer}) {
            c.open(from);
            const PageId was = ui.page;
            button(B::Shift, true); tap(B::Seq); button(B::Shift, false);
            expect(ui.page == PageId::Overview, "SHIFT + SEQ from " + std::string(usage_page_name(was)) + ": the OVERVIEW (page " + page() + ")");
            button(B::Shift, true); tap(B::Seq); button(B::Shift, false);
            expect(from == PageId::Mixer ? ui.page != PageId::Overview : ui.page == was,
                   "SHIFT + SEQ again: back (page " + page() + ")");
        }
        c.open(PageId::Roll);
        button(B::Shift, true); tap(B::Seq); button(B::Shift, false);
        expect(ui.page != PageId::StepEdit, "SHIFT + SEQ never opens Step Edit now");
        expect(menu_tile_of(PageId::StepEdit) == 6, "Step Edit on the MENU's GO, pad 7");
        c.open(PageId::Stage);
        c.open(PageId::Stage);
        button(B::PadBank, true); tap(B::TopLeft); button(B::PadBank, false);
        expect(ui.page == PageId::Overview, "PAD BANK + B1 TRACKS: the OVERVIEW (page " + page() + ")");

        // B1-B3: the strips on their block (Basic: SENDS alone).
        for (int key = 0; key < 3; ++key) {
            ui.mixer_b1 = 1; ui.mixer_block = 2; ui.mixer_card = true;
            tap(key == 0 ? B::TopLeft : key == 1 ? B::TopMiddle : B::TopRight);
            const char* names[] {"SENDS", "EQ", "COMP"};
            expect(ui.page == PageId::Mixer && !ui.mixer_card && ui.mixer_bank == 0 && ui.mixer_block == key && ui.mixer_b1 == 0,
                   std::string("B") + std::to_string(key + 1) + ": the strips on " + names[key] + " (page " + page() + ", block " + std::to_string(ui.mixer_block) + ")");
            hold(B::Minus);
        }
        ui.settings.full_features = false;
        tap(B::TopMiddle);
        expect(ui.page == PageId::Overview, "Basic: B2 does nothing");
        tap(B::TopLeft);
        expect(ui.page == PageId::Mixer && ui.mixer_block == 0, "Basic: B1 the strips on SENDS");
        hold(B::Minus);
        ui.settings.full_features = true;

        // Its cells against pattern_holds: notes in SEQ 1 on track 1; Motion alone (no note) on track 2 in SEQ 2; SEQ 3
        // blank; SEQ 4 a name alone. Drawn: a filled square, a ring, none.
        c.pick_sequence(1);
        {
            MotionPoint m;
            m.tick = 0; m.param = 1; m.value = 20;
            c.patterns.at[1][1].write_motion(m);
            c.sync_pattern(1, 1);
        }
        c.pick_sequence(0);
        c.project.scenes[3].set_name("Bridge");
        expect(pattern_holds(c.patterns.at[1][1]) && c.patterns.at[1][1].empty() && !sequence_used(c.project, c.patterns, 2) &&
                   sequence_used(c.project, c.patterns, 3), "the cells' project: Motion alone holds, SEQ 3 blank, SEQ 4 named");
        {
            auto s = std::make_unique<Snapshot>();
            shell->snapshot(*s, now);
            bool same = true;
            for (unsigned t = 0; t < track_count; ++t)
                for (unsigned n = 0; n < 8; ++n) same &= s->sketches[t][n].holds == pattern_holds(c.patterns.at[t][n]);
            expect(same, "every cell's sketch: pattern_holds");
            juce::Image image = draw(*s);
            const auto bg = ui::colour::bg, line = ui::colour::line, surf = ui::colour::surf;
            expect(near(middle(image, 0, 0), ui::track_colour(0)), "SEQ 1, track 1 (notes): filled in its color");
            expect(near(edge(image, 1, 0), line) && near(middle(image, 1, 0), surf), "SEQ 1, track 2 (nothing): a ring on the band");
            expect(near(middle(image, 1, 1), ui::track_colour(1)), "SEQ 2, track 2 (Motion alone): filled");
            expect(near(edge(image, 0, 1), line) && near(middle(image, 0, 1), bg), "SEQ 2, track 1 (nothing): a ring");
            expect(near(edge(image, 0, 2), bg) && near(middle(image, 0, 2), bg) && near(edge(image, 1, 2), bg), "SEQ 3, blank: no cell");
            expect(near(edge(image, 0, 3), line) && near(edge(image, 1, 3), line), "SEQ 4, a name alone: its column's rings");
            expect(near(edge(image, 2, 0), surf) && near(edge(image, 2, 1), bg), "track 3, empty: no cells");
            // Found OS 0.10.21 (Worn PK, 2026-12-06, the Stage 3b mockup's 2B: "B"): track 1 muted in SEQ 2 (scene_muted), in
            // that cell alone a ring in its color with a red slash; the rest of its row as it was.
            set_scene_muted(c.project.tracks[0], 1, true);
            auto muted = std::make_unique<Snapshot>();
            shell->snapshot(*muted, now);
            juce::Image slashed = draw(*muted);
            expect(near(edge(slashed, 0, 1), ui::track_colour(0)) && near(slash(slashed, 0, 1), ui::colour::rec),
                   "SEQ 2, track 1 muted there: a ring in its color, slashed red");
            bool row = true;
            for (int y = 60; y < 80; ++y)
                for (int x = 0; x < 320; ++x)
                    if (x < cell_x(1) - 7 || x > cell_x(1) + 7) row &= slashed.getPixelAt(x, y) == image.getPixelAt(x, y);
            expect(row, "nothing else on its row changes: its number, icon, name and other cells");
            expect(near(middle(slashed, 1, 1), ui::track_colour(1)) && near(edge(slashed, 0, 3), line), "other tracks' cells and its other cells as they were");
            set_scene_muted(c.project.tracks[0], 1, false);
            auto clear = std::make_unique<Snapshot>();
            shell->snapshot(*clear, now);
            juce::Image unmuted = draw(*clear);
            expect(near(edge(unmuted, 0, 1), line) && near(slash(unmuted, 0, 1), bg), "unmuted: the plain ring again");
        }

        // Opening a project: the OVERVIEW, tracks 1-8, whatever page it was opened from.
        c.open(PageId::Project);
        c.select_track(12);
        store->load(resumed.string());
        pump();
        settle();
        expect(ui.page == PageId::Overview && ui.track == 0 && ui.overview_half == 0 && c.project_path == resumed.string(),
               "a project opened from Project: the OVERVIEW (page " + page() + ")");

        // A new project's START: the OVERVIEW, no track types at once; an empty track's pad opens them, back here once made.
        c.open(PageId::Project);
        c.ask_new_project();
        tap(B::TopRight); // the question's NEW: the sheet
        expect(ui.page == PageId::NewProject, "NEW: the new project sheet (page " + page() + ")");
        tap(B::TopRight); // START
        pump();
        settle();
        expect(ui.page == PageId::Overview && ui.new_for < 0 && c.project_path.empty() && !c.project.tracks[0].used(),
               "START: the new project on the OVERVIEW, no track types at once (page " + page() + ")");
        tap_pad(0);
        expect(ui.page == PageId::Stage && ui.new_for == 0 && ui.new_back == PageId::Overview, "an empty track's pad: its track types, to come back to the OVERVIEW");
        ui.new_pick = uint8_t(NewType::Drum); // the wheel's pick on the cards: Drum, then its Empty kit
        tap(B::WheelPush);
        expect(ui.new_sources, "Drum pushed: where its samples come from");
        ui.new_pick = 1;
        tap(B::WheelPush);
        expect(c.project.tracks[0].drum_kit() && ui.page == PageId::Overview && ui.track == 0,
               "an empty Drum kit made: back on the OVERVIEW (page " + page() + ")");

        // The encoder pushed (Worn PK on the unit, 2026-11-30: "I'd prefer the knob"): into the selected track, the page a
        // SAMPLE tap opens; on an empty track, its track types.
        tap(B::WheelPush);
        expect(ui.page == PageId::Stage && ui.track == 0 && ui.new_for < 0, "the encoder pushed on track 1, a kit: its Stage, as a SAMPLE tap (page " + page() + ")");
        c.open(PageId::Overview);
        c.select_track(1);
        tap(B::WheelPush);
        expect(ui.page == PageId::Stage && ui.new_for == 1, "the encoder pushed on an empty track: its track types (page " + page() + ")");

        // Names as loaded (Worn PK, 2026-11-30: "As loaded"): a kit called DKV 124 shows "DKV 124" on the header's tag,
        // the OVERVIEW, the mixer and the sample lists alike; the app's own names in capitals still read as words.
        expect(shown_name("DKV 124") == "DKV 124" && shown_name("Mars 909 Dirt") == "Mars 909 Dirt" && shown_name("BASS II") == "BASS II",
               "a loaded or typed name shown as written");
        expect(shown_name("KEYS") == "Keys" && shown_name("AUDIO") == "Audio" && name_case("TAPE ECHO") == "Tape Echo",
               "the app's own names: KEYS, AUDIO and an effect's read as words");
        std::snprintf(c.project.tracks[0].name, sizeof(c.project.tracks[0].name), "%s", "DKV 124");
        {
            auto s = std::make_unique<Snapshot>();
            shell->snapshot(*s, now);
            const auto tag = tag_of(*s, 0);
            expect(tag.text == "DKV 124", "the header's tag names track 1 DKV 124, as loaded (" + tag.text.toStdString() + ")");
        }

        // Found OS 0.10.36 (Worn PK, 2026-12-12: "+ and - moves through the sequences"): Minus / Plus tapped pick the
        // sequence before or after, as with SEQ held, the page staying the OVERVIEW; at SEQ 1 Minus says so and stays;
        // SHIFT + Minus / Plus are still undo and redo, never a pick. Last, since a pick makes a sequence never made.
        {
            c.open(PageId::Overview);
            const unsigned was = c.project.scene % pattern_count;
            while (c.project.scene % pattern_count) tap(B::Minus);
            expect(c.project.scene % pattern_count == 0 && ui.page == PageId::Overview, "Minus: back to SEQ 1, on the OVERVIEW");
            tap(B::Minus);
            expect(c.project.scene % pattern_count == 0 && std::string(ui.notice) == "SEQ 1 is the first", "Minus at SEQ 1: it stays, and says so (" + std::string(ui.notice) + ")");
            tap(B::Plus);
            expect(c.project.scene % pattern_count == 1 && ui.page == PageId::Overview, "Plus tapped: SEQ 2, still the OVERVIEW (not the strips)");
            tap(B::Plus);
            expect(c.project.scene % pattern_count == 2, "Plus again: SEQ 3");
            tap(B::Minus);
            expect(c.project.scene % pattern_count == 1, "Minus: SEQ 2");
            button(B::Shift, true); tap(B::Plus); tap(B::Minus); button(B::Shift, false);
            expect(c.project.scene % pattern_count == 1, "SHIFT + Plus / Minus: undo and redo, no pick");
            while (c.project.scene % pattern_count > was) tap(B::Minus);
            while (c.project.scene % pattern_count < was) tap(B::Plus);
        }

        std::printf("MELODEE_OVERVIEW_CHECK checks=%u failed=%u\n", checks, failures);
        std::error_code error;
        fs::remove_all(folder, error);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<ProjectStore> store; // before the shell, which holds it, so the shell goes first
    std::unique_ptr<Platform> platform;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SurfaceLights> lights = std::make_unique<SurfaceLights>();
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    fs::path folder, root;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;

    // A folder of its own: its Projects the store's root, and a platform that finds no card.
    void start() {
        folder = fs::temp_directory_path() / ("found-os-overview-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        root = folder / "Projects";
        fs::create_directories(root, error);
        fs::create_directories(folder / "sys", error);
        fs::create_directories(folder / "proc", error);
        setenv("MELODEE_PROJECTS", root.c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
    }
    // As MelodeeApp starts: the store, the shell on it, the engine, the OVERVIEW before the first frame.
    void power_on() {
        store = std::make_unique<ProjectStore>();
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->load_engine();
        shell->start_on_overview();
    }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 24) std::printf("MELODEE_OVERVIEW_CHECK failed: %s\n", what.c_str());
    }
    std::string page() const { return usage_page_name(shell->ui().page); }
    // The service thread's requests and the MIDI thread's pass, a few times: a load lands.
    void pump() {
        for (int n = 0; n < 40; ++n) {
            store->service(*platform);
            now += 1;
            shell->lights(*lights, now);
        }
    }
    // A project parked for: the engine takes it (blocks while it parks), the Loading sheet goes.
    void settle() {
        auto& c = shell->context();
        for (unsigned n = 0; n < 4000 && (c.ui.loading || c.reloading.pack); ++n) {
            host.render(audio.data(), 128, 0.7f);
            MidiOutEvent e;
            while (host.take_midi(e)) {}
            now += 3;
            c.now = now;
            c.reload_tick();
            shell->lights(*lights, now);
        }
    }
    void button(B b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        now += 50;
        shell->surface(e, now);
        shell->lights(*lights, now);
    }
    void tap(B b) { button(b, true); button(b, false); }
    // Held past the mixer's hold (shell/mixer_channels.h mixer_view_hold_ms), the lights' pass ticking it, then let go.
    void hold(B b) {
        button(b, true);
        now += mixer_view_hold_ms + 50;
        shell->lights(*lights, now);
        button(b, false);
    }
    void pad(unsigned p, bool down) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? 100 : 0;
        now += 20;
        shell->surface(e, now);
    }
    void tap_pad(unsigned p) { pad(p, true); pad(p, false); }
    // Found OS 0.10.35: K1-K3 turned to the position nearest `value`, the pot first reported where the card stands (as the
    // key check does); then still past the gesture's quiet, so it is one undo.
    void turn(unsigned n, int value) {
        auto& c = shell->context();
        const auto b = page_bindings(c.project, shell->ui(), c.pattern(), shell->ui().shift)[n];
        if (!b.bound()) { expect(false, "K" + std::to_string(n + 1) + " has a card"); return; }
        int to = 0;
        for (int p = 0; p <= 127; ++p) if (std::abs(b.at(p) - value) < std::abs(b.at(to) - value)) to = p;
        const int seat = int(b.fraction() * 127 + 0.5f);
        const auto k = n == 0 ? SurfaceControl::K1 : n == 1 ? SurfaceControl::K2 : SurfaceControl::K3;
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(k);
        e.input.value = uint8_t(seat);
        e.syncing = true;
        shell->surface(e, now);
        for (int p = seat; p != to;) { p += to > p ? 1 : -1; knob(k, p); }
    }
    void rest() { now += 2500; shell->lights(*lights, now); shell->context().close_gesture(); }
    void knob(SurfaceControl k, int value) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(k);
        e.input.value = uint8_t(value);
        now += 10;
        shell->surface(e, now);
    }
    // The page as the screen draws it, and the labels the controls audit saw.
    juce::Image draw(const Snapshot& s) {
        juce::Image image(juce::Image::ARGB, screen_width, screen_height, true);
        juce::Graphics g(image);
        ui::use_palette(s.ui.settings.palette);
        ui::use_face(ui::palette().face >= 0 ? unsigned(ui::palette().face) : s.ui.settings.font);
        ui::Paint p(g);
        g.fillAll(ui::colour::bg);
        page_spec(s.ui.page).draw(p, s);
        draw_overlays(p, s);
        return image;
    }
    void drawn(std::array<std::string, 3>& keys, std::array<std::string, 3>& knobs) {
        auto s = std::make_unique<Snapshot>();
        shell->snapshot(*s, now);
        ui::ControlsSeen seen;
        ui::audit_controls(&seen);
        draw(*s);
        ui::audit_controls(nullptr);
        for (size_t k = 0; k < 3; ++k) { keys[k] = seen.keys[k].toStdString(); knobs[k] = seen.knobs[k].toStdString(); }
    }
    // A cell of track t (0-15, tracks 1-8 in view) in sequence n (0-7), as overview_page.cpp places it: its middle, and
    // its left edge (a ring's 1 px line).
    static int cell_x(unsigned n) { return 186 + int(n) * 16 + 8; }
    static int cell_y(unsigned t) { return 60 + int(t % 8) * 22 + 10; }
    static juce::Colour middle(const juce::Image& image, unsigned t, unsigned n) { return image.getPixelAt(cell_x(n), cell_y(t)); }
    static juce::Colour edge(const juce::Image& image, unsigned t, unsigned n) { return image.getPixelAt(cell_x(n) - 5, cell_y(t)); }
    // Found OS 0.10.21: a pixel on a muted cell's slash (bottom left to top right through its middle).
    static juce::Colour slash(const juce::Image& image, unsigned t, unsigned n) { return image.getPixelAt(cell_x(n) - 1, cell_y(t)); }
    static bool near(juce::Colour a, juce::Colour b) {
        return std::abs(int(a.getRed()) - int(b.getRed())) <= 12 && std::abs(int(a.getGreen()) - int(b.getGreen())) <= 12
            && std::abs(int(a.getBlue()) - int(b.getBlue())) <= 12;
    }
};

} // namespace

int overview_check() {
    auto check = std::make_unique<OverviewCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
