// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-render-check: Found OS's Render layout (shell/render_pads.h) through the shell, as a hand plays it: K3 on
// Keys picks it on a keygroup track, a pad press sends its chord through the ordinary path (Capture's ring and Seq
// Record see every note), a strum's later notes go out from MIDI out's pass and ask it to wake for the next, a
// release lets the waiting ones play, recorded notes get their lengths, and leaving the track, the layout or every
// note (All Notes Off) stops what still sounds. The host tests (tests/melodee.cpp, render_layout) hold the chords and
// the player to Render's rules; this holds the wiring. And the Chords page's controls (pages/keys_page.cpp): its cards
// and their undo, Sample held, the wheel's deal, Minus and Plus held for Deviation and Humanize (and their taps, and
// Shift + Minus / Plus), and what the screen is given. Found OS 0.8.3: Render's chords through the track's arp (arp()).
// Found OS 0.8.6: Render on a plug-in track, its chords into the plug-in and through the arp (plugin_track()).
// Found OS 0.10.31: Render versions on the Chords page, through the buttons as a hand plays them (versions()).
// Run by tests/test_found.py.
#include "melodee/tools.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/scales.h"
#include "melodee/pages/page.h"
#include "melodee/plugin/plugin_runner.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/pad_job.h"
#include "melodee/shell/render_pads.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/snapshot.h"
#include "melodee/ui/paint.h"
#include "surface/controls.h"
#include "runtime/app.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace melodee {
namespace {

// MIDI out with no port open: the shell's pass, and the earliest time it asked to be woken (-1: none).
struct QuietOut final : MidiOutput {
    std::vector<MidiPortInfo> no_ports;
    int64_t woken = -1;
    const std::vector<MidiPortInfo>& ports() const override { return no_ports; }
    bool send(const std::string&, const MidiPacket&) override { return false; }
    bool sync(bool) override { return false; }
    void wake_at(Clock::time_point at) override {
        int64_t ns = std::chrono::duration_cast<std::chrono::nanoseconds>(at.time_since_epoch()).count();
        if (woken < 0 || ns < woken) woken = ns;
    }
};

class RenderCheck {
public:
    unsigned run() {
        shell = std::make_unique<Shell>(host);
        shell->load_engine();
        auto& c = shell->context();
        auto& project = shell->project();
        project.root = 9; project.scale = 1; // A natural minor, Render's own start
        c.load_sound(0, EngineKind::Keygroup, 0);
        c.select_track(0);
        c.open(PageId::Keys);
        blocks(4);

        // K3 LAYOUT on Keys reaches Render on a keygroup track, and picks it; its chords are made then. Found OS 0.8: the
        // card turns through the track's layouts (model/scales.h layout_choices()), Render last.
        std::array<PadLayout, layout_choice_most> layouts {};
        const int render_at = int(layout_choices(project.tracks[0], layouts)) - 1;
        auto cards = page_bindings(project, shell->ui(), c.pattern());
        expect(cards[2].kind == Binding::Kind::Layout && cards[2].max == render_at && layouts[size_t(render_at)] == PadLayout::Render,
               "LAYOUT reaches Render on a keygroup track");
        c.apply(cards[2], render_at);
        expect(project.tracks[0].layout == PadLayout::Render && render_pads(project.tracks[0]), "K3 picks Render");
        expect(c.render_state && c.render_state->fresh(project, 0), "its chords made as it was picked");
        const render::Grid grid = c.render_grid(0);

        // Strum Off: the chord at once, every note into Capture's ring, none in pad_keys; the release ends them all.
        uint64_t at = 10 * second;
        unsigned before = c.capture_ring->written;
        pad(5, true, 100, at);
        const auto& five = grid.pad[5];
        expect(c.capture_ring->written - before == five.n, "a press plays the pad's whole chord at once");
        for (unsigned k = 0; k < five.n && k < c.capture_ring->count(); ++k) {
            const auto& n = c.capture_ring->newest(five.n - 1 - k);
            expect(n.key == five.notes[k] && n.track == 0 && !n.length, "the chord's notes, lowest first, held");
        }
        expect(c.pad_keys[5][0] < 0 && (c.render_held >> 5 & 1) && c.holds_notes(0), "a Render pad is its player's, not pad_keys'");
        pad(5, false, 0, at + 100 * ms);
        for (unsigned k = 0; k < five.n; ++k) expect(c.capture_ring->newest(k).length > 0, "a release ends every note of the chord");
        expect(!c.render_state->busy(0) && !c.render_held && !c.holds_notes(0), "nothing sounds after the release");

        // Strum Medium: the first note now; the rest from MIDI out's pass, each when due, the pass woken for the next.
        c.render_set_strum(0, 2);
        expect(project.tracks[0].render.strum == 2 && c.dirty, "Strum set, and the project to save");
        at = 20 * second;
        before = c.capture_ring->written;
        pad(0, true, 100, at);
        const auto& one = c.render_grid(0).pad[0];
        expect(c.capture_ring->written - before == 1, "a strum's first note at once");
        QuietOut out;
        pump(at, out);
        expect(out.woken > int64_t(at) && out.woken < int64_t(at + 60 * ms), "MIDI out asked to wake for the next note");
        for (uint64_t now = at; now <= at + 200 * ms; now += ms) pump(now, out);
        expect(c.capture_ring->written - before == one.n, "the strum's later notes from MIDI out's pass");
        for (unsigned k = 0; k < one.n && k < c.capture_ring->count(); ++k)
            expect(c.capture_ring->newest(one.n - 1 - k).key == one.notes[k], "in Direction's order (Up)");
        QuietOut idle;
        pump(at + 300 * ms, idle);
        expect(idle.woken < 0, "nothing waiting: no wake asked");
        pad(0, false, 0, at + 300 * ms);

        // Seq Record: the chord's notes go into the pattern, as long as the pad was held; a strum's later notes too,
        // each with its length once its off has gone out.
        c.render_set_strum(0, 0);
        c.play();
        blocks(8);
        c.set_recording(true);
        blocks(8);
        expect(host.playing() && shell->ui().recording && !host.count_in(), "playing and recording");
        // Seq Record places a note by its stamp against the audio clock, which runs on this thread's renders here: the
        // presses carry no stamp (the shell's now, as a remote press), and the strum's times start from now.
        pad(2, true, 100, 0);
        blocks(86); // a quarter of a second at 44.1 kHz: half a beat at 120 BPM
        pad(2, false, 0, 0);
        const auto& two = grid.pad[2];
        auto& p = c.pattern();
        unsigned written = 0;
        std::string lengths;
        for (const auto& e : p.events)
            for (unsigned k = 0; k < two.n; ++k)
                if (e.key == two.notes[k]) { ++written; lengths += " " + std::to_string(e.length); }
        bool long_enough = written > 0;
        for (const auto& e : p.events) for (unsigned k = 0; k < two.n; ++k)
            if (e.key == two.notes[k]) long_enough &= unsigned(e.length) > sixteenth_ticks && unsigned(e.length) < ticks_per_quarter;
        expect(written == two.n, "every note of the chord recorded");
        expect(long_enough, "as long as it was held, about half a beat (lengths" + lengths + ")");
        c.render_set_strum(0, 4); // Roll
        at = now_ns();
        const size_t had = p.events.size();
        pad(9, true, 100, at);
        for (uint64_t now = at; now <= at + 600 * ms; now += 3 * ms) {
            if (now == at + 99 * ms) pad(9, false, 0, now);
            pump(now, out);
            blocks(1);
        }
        expect(p.events.size() - had == c.render_grid(0).pad[9].n, "a strum's later notes recorded too");
        bool held = false;
        for (const auto& h : c.held_notes) held |= h.key >= 0;
        expect(!held, "every recorded note given its length as its off went out");
        c.set_recording(false);

        // Leaving: the track changed, the layout left, every note stopped, the arp turned on: what sounds or waits stops.
        auto roll = [&](unsigned p_, uint64_t when) { pad(p_, true, 100, when); expect(c.render_state->busy(0), "a strum under way"); };
        roll(3, 50 * second);
        c.select_track(1);
        expect(!c.render_state->busy(0) && !c.holds_notes(0), "another track selected: its notes stop");
        pad(3, false, 0, 50 * second + 10 * ms);
        c.select_track(0);
        expect(shell->ui().page == PageId::Stage, "an empty track on the way left the Chords page");
        button(SurfaceButton::Sample, true, 50 * second + 500 * ms); button(SurfaceButton::Sample, false, 50 * second + 550 * ms);
        expect(shell->ui().page == PageId::Keys, "a Sample tap: back on the Chords page");
        roll(4, 51 * second);
        c.send({Command::Type::AllNotesOff, 255});
        expect(!c.render_state->busy(0), "All Notes Off stops Render's notes, waiting ones too");
        pad(4, false, 0, 51 * second + 10 * ms);
        roll(6, 52 * second);
        c.set_arp(0, true);
        expect(!c.render_state->busy(0), "the arp turned on: the pads' notes stop");
        c.set_arp(0, false);
        pad(6, false, 0, 52 * second + 10 * ms);
        roll(7, 53 * second);
        UiState sample = shell->ui(); // K3 on Keys in Render is DIRECTION: LAYOUT is Sample held's K3 there
        sample.sample_held = true;
        cards = page_bindings(project, sample, c.pattern());
        expect(cards[2].kind == Binding::Kind::Layout, "Sample held: K3 LAYOUT");
        c.apply(cards[2], 0); // Scale, the first
        expect(!c.render_state->busy(0) && project.tracks[0].layout == PadLayout::Scale, "Render left: its notes stop");
        pad(7, false, 0, 53 * second + 10 * ms);
        project.tracks[0].layout = PadLayout::Render;
        roll(8, 54 * second);
        project.tracks[0].levels = true; // anything else that takes the pads from Render: MIDI out's next pass stops it
        pump(54 * second + ms, out);
        expect(!c.render_state->busy(0), "the pads no longer Render's: the next pass stops its notes");
        pad(8, false, 0, 54 * second + 10 * ms);
        project.tracks[0].levels = false;

        // A change of key makes the chords again before the next press, on MIDI out's next pass.
        project.root = 2;
        expect(!c.render_state->fresh(project, 0), "the key changed");
        pump(55 * second, out);
        expect(c.render_state->fresh(project, 0), "the chords made again on the next pass, before a press");
        project.root = 9;
        pump(56 * second, out);
        c.stop();
        blocks(4);

        // The Chords page's cards (pages/keys_page.cpp, bindings.cpp render_cards()): K1 the last pad's voicing, K2
        // Strum, K3 Direction, Shift + K1-K3 Genre, Size, Bass, each through apply() and each a step of undo.
        using Kind = Binding::Kind;
        auto& ui = shell->ui();
        auto& rs = project.tracks[0].render;
        c.render_set_strum(0, 0);
        expect(ui.page == PageId::Keys && ui.track == 0 && render_pads(project.tracks[0]), "on Keys, in Render");
        pad(10, true, 100, 60 * second);
        pad(10, false, 0, 60 * second + 50 * ms); // pad 11, the last played
        cards = page_bindings(project, ui, c.pattern());
        auto shifted = page_bindings(project, ui, c.pattern(), true);
        expect(cards[0].kind == Kind::RenderVoicing && cards[0].id == 10 && cards[1].kind == Kind::RenderStrum && cards[2].kind == Kind::RenderDirection,
               "K1 pad 11's voicing, K2 Strum, K3 Direction");
        expect(shifted[0].kind == Kind::RenderGenre && shifted[1].kind == Kind::RenderSize && shifted[2].kind == Kind::RenderBass, "Shift: Genre, Size, Bass");
        const RenderSettings untouched = rs;
        const size_t kept = c.edits.size();
        c.apply(cards[0], 3);
        expect(rs.voice[10] == 3 && c.render_grid(0).pad[10].steps == 3, "K1: pad 11 three steps up, its chord made again");
        c.apply(cards[1], 2);
        c.apply(cards[2], 1);
        expect(rs.strum == 2 && rs.dir == 1 && c.render_grid(0).strum == 2 && c.render_grid(0).dir == 1, "K2 Strum Medium, K3 Direction Down");
        c.apply(shifted[0], 0);
        expect(rs.genre == 0 && rs.size == ENG_GENRE[0].size - 3 && rs.bass == ENG_GENRE[0].bass, "Shift + K1: Ambient, its Size and Bass with it");
        c.apply(shifted[1], 0);
        c.apply(shifted[2], 2);
        expect(rs.size == 0 && rs.bass == 2 && rs.size_touched && rs.bass_touched, "Shift + K2, K3: Size and Bass by hand");
        c.undo();
        expect(rs.bass == ENG_GENRE[0].bass && !rs.bass_touched && rs.size == 0 && c.render_state->fresh(project, 0), "undo: Bass as it was, the chords made again");
        expect(std::string(shell->ui().notice).find("Render") != std::string::npos, "undo names it: " + std::string(shell->ui().notice));
        for (unsigned n = 0; n < 5; ++n) c.undo();
        expect(rs == untouched && c.render_state->fresh(project, 0) && c.edits.size() == kept, "six undos: every card as it was");
        c.redo();
        expect(rs.voice[10] == 3 && rs.strum == 0, "redo: the voicing again, one step");
        c.undo();

        // Sample held: K1-K3 stay the project's key, the scale and LAYOUT, Shift adds nothing, and K3 leaves Render.
        button(SurfaceButton::Sample, true, 61 * second);
        cards = page_bindings(project, ui, c.pattern());
        shifted = page_bindings(project, ui, c.pattern(), true);
        expect(ui.sample_held && cards[0].kind == Kind::Root && cards[1].kind == Kind::Scale && cards[2].kind == Kind::Layout
               && cards[2].max == render_at, "Sample held: ROOT, SCALE, LAYOUT");
        expect(shifted[0].kind == Kind::Root && shifted[2].kind == Kind::Layout, "Sample held with Shift: the same");
        c.apply(cards[2], 0); // Scale
        expect(project.tracks[0].layout == PadLayout::Scale && !render_pads(project.tracks[0]), "Sample held, K3 leaves Render");
        button(SurfaceButton::Sample, false, 62 * second); // held a second: a look, no page opens
        expect(ui.page == PageId::Keys && !ui.sample_held, "Sample let go: still on Keys");
        cards = page_bindings(project, ui, c.pattern());
        c.apply(cards[2], render_at);
        expect(render_pads(project.tracks[0]), "and back to Render");

        // How a person reaches the Chords page: a Sample tap on Render's pads, from any page. Melodee only showed
        // Keys while Sample was held, and this check once opened it in code, so 0.7-test shipped with no way there.
        auto tap_sample = [&](uint64_t at) { button(SurfaceButton::Sample, true, at); button(SurfaceButton::Sample, false, at + 50 * ms); };
        c.open(PageId::Stage);
        tap_sample(62 * second + 100 * ms);
        expect(ui.page == PageId::Keys && !ui.sample_held, "a Sample tap on Render's pads opens the Chords page");
        tap_sample(62 * second + 300 * ms);
        expect(ui.page == PageId::Keys, "a second tap stays on it");
        c.select_track(1);
        expect(ui.page == PageId::Stage, "an empty track leaves the Chords page for Stage");
        c.select_track(0);
        tap_sample(62 * second + 500 * ms);
        expect(ui.page == PageId::Keys && render_pads(project.tracks[0]), "back on track 1, a tap opens it again");

        // The wheel: all four rows a take on; a pad held, its row alone.
        auto takes = [&](unsigned row) { return c.render_state->takes(project, 0, row); };
        RenderSettings was = rs;
        turn(1, 63 * second);
        bool all = true;
        for (unsigned r = 0; r < 4; ++r) all &= rs.rows[r] == (was.rows[r] + 1) % takes(r);
        expect(all, "the wheel deals all four rows");
        pad(13, true, 100, 64 * second); // pad 14, on the top row
        was = rs;
        turn(1, 64 * second + 10 * ms);
        expect(rs.rows[0] == (was.rows[0] + 1) % takes(0) && rs.rows[1] == was.rows[1] && rs.rows[2] == was.rows[2] && rs.rows[3] == was.rows[3],
               "a pad held: the wheel deals its row alone");
        pad(13, false, 0, 64 * second + 50 * ms);
        c.undo();
        expect(rs.rows == was.rows, "undo: the row dealt back");

        // Minus held: the wheel sets Deviation, the strip shows it alone, and its release does not move the octave;
        // Plus held: Humanize. A tap of either does nothing (Found OS 0.8: an instrument's octave is PAD BANK's).
        const int8_t octave = project.tracks[0].octave;
        button(SurfaceButton::Minus, true, 65 * second);
        cards = page_bindings(project, ui, c.pattern());
        expect(ui.render_nudge < 0 && cards[0].kind == Kind::RenderDeviation && !cards[1].bound() && !cards[2].bound(), "Minus held: DEVIATION alone");
        was = rs;
        turn(1, 65 * second + 100 * ms);
        expect(rs.dev == std::min(was.dev + 1, 2) && rs.rows == was.rows, "Minus held, the wheel: Deviation, no deal");
        turn(-1, 65 * second + 200 * ms);
        expect(rs.dev == was.dev, "and back");
        turn(-1, 65 * second + 300 * ms);
        expect(rs.dev == std::max(was.dev - 1, 0), "Tight");
        button(SurfaceButton::Minus, false, 65 * second + 400 * ms);
        expect(project.tracks[0].octave == octave && !ui.render_nudge, "Minus let go after the wheel turned: no octave");
        button(SurfaceButton::Plus, true, 66 * second);
        cards = page_bindings(project, ui, c.pattern());
        expect(cards[0].kind == Kind::RenderHumanize && !cards[1].bound(), "Plus held: HUMANIZE alone");
        was = rs;
        turn(2, 66 * second + 100 * ms);
        expect(rs.hum == std::min(was.hum + 2, 4) && rs.dev == was.dev && rs.rows == was.rows, "Plus held, the wheel: Humanize");
        button(SurfaceButton::Plus, false, 66 * second + 200 * ms);
        expect(project.tracks[0].octave == octave, "Plus let go after the wheel turned: no octave");
        const uint8_t humanize = rs.hum;
        button(SurfaceButton::Minus, true, 67 * second);
        button(SurfaceButton::Minus, false, 67 * second + 80 * ms);
        expect(project.tracks[0].octave == octave && rs.hum == humanize && rs.dev == was.dev, "a tap of Minus: nothing moves");
        button(SurfaceButton::Plus, true, 67 * second + 200 * ms);
        button(SurfaceButton::Plus, false, 67 * second + 280 * ms);
        expect(project.tracks[0].octave == octave, "a tap of Plus: nothing moves");
        // Shift + Minus undoes and Shift + Plus redoes, Render's steps as any.
        button(SurfaceButton::Shift, true, 68 * second);
        button(SurfaceButton::Minus, true, 68 * second + 50 * ms);
        button(SurfaceButton::Minus, false, 68 * second + 100 * ms);
        expect(rs.hum == was.hum && !ui.render_nudge, "Shift + Minus: Humanize undone");
        button(SurfaceButton::Plus, true, 68 * second + 200 * ms);
        button(SurfaceButton::Plus, false, 68 * second + 250 * ms);
        button(SurfaceButton::Shift, false, 68 * second + 300 * ms);
        expect(rs.hum == humanize && project.tracks[0].octave == octave, "Shift + Plus: redone");

        // The screen's copy (Snapshot::render_chords): the chords as made, the pads held, the last pad.
        auto snap = std::make_unique<Snapshot>();
        pad(6, true, 100, 69 * second);
        shell->snapshot(*snap, ms_of(69 * second));
        const auto& made = c.render_grid(0);
        expect(snap->render_chords.shown && snap->render_chords.held == 1u << 6 && snap->render_chords.last == 6, "the screen: pad 7 held, the last");
        bool names = true;
        for (unsigned p = 0; p < 16; ++p) {
            std::string want = made.pad[p].name;
            if (made.pad[p].steps) want.resize(want.rfind(' '));
            if (auto add = want.find("(add9)"); add != std::string::npos) want.replace(add, 6, "add9");
            names &= want == snap->render_chords.name[p].data() && snap->render_chords.band[p] == made.pad[p].cls && snap->render_chords.numeral[p][0];
        }
        expect(names, "the screen: each pad's name, band and numeral");
        { // Found OS 0.10.38, chord tones (shell/chord_tones.h): the chord a press plays is the chord heard, named as the page names it
            const auto& tones = shell->ui().chord_tones;
            uint16_t mask = 0;
            for (unsigned k = 0; k < made.pad[6].n; ++k) mask = uint16_t(mask | 1u << (made.pad[6].notes[k] % 12));
            expect(tones.track == 0 && tones.mask == mask && mask && render_shown_name(made.pad[6]) == tones.name,
                   std::string("chord tones: pad 7's chord heard, ") + tones.name);
        }
        pad(6, false, 0, 69 * second + 50 * ms);

        arp(out);
        plugin_track();
        versions();
        std::printf("MELODEE_RENDER_CHECK checks=%u failed=%u\n", checks, failures);
        return failures;
    }

private:
    // Found OS 0.8.3: Render's chords through the arp (Worn PK, 2026-11-27: "I want Arp to work with Render chords").
    // With the track's arp on, a Render pad's chord goes into it as the keys held, and the engine plays them one at a
    // time at its rate; let go, it stops, unless HOLD is on, when a new Render pad's chord takes the old one's place.
    // Seq Record writes the arp's notes, not the chord. The arp off, the chord plays straight again. The engine's notes
    // are read as Pad MIDI Out sends them (channel 1, Always), from its queue as each block is rendered.
    struct Heard { uint8_t key = 0; uint64_t frame = 0; };
    std::vector<Heard> listen(unsigned count) { // `count` blocks rendered: the notes they started
        std::vector<Heard> heard;
        for (unsigned n = 0; n < count; ++n) {
            blocks(1);
            MidiOutEvent e;
            while (host.take_midi(e)) if (e.kind == MidiOutEvent::Kind::NoteOn) heard.push_back({e.a, e.frame});
        }
        return heard;
    }
    void arp(QuietOut& out) {
        auto& c = shell->context();
        auto& project = shell->project();
        auto& t = project.tracks[0];
        c.open(PageId::Keys);
        c.render_set_strum(0, 0); c.render_set_direction(0, 0); c.render_set_humanize(0, 0); // every note at once, as struck
        host.send({Command::Type::MidiTrack, 0, 0, 1, 1}); // Pad MIDI Out on channel 1, Always
        listen(8);
        const render::Grid grid = c.render_grid(0);
        auto keys = [&](unsigned p) { // a pad's chord as the arp holds it: lowest first, each key once
            std::vector<uint8_t> k(grid.pad[p].notes, grid.pad[p].notes + grid.pad[p].n);
            std::sort(k.begin(), k.end());
            k.erase(std::unique(k.begin(), k.end()), k.end());
            return k;
        };
        auto played = [](const std::vector<Heard>& heard) { std::vector<uint8_t> k; for (const auto& h : heard) k.push_back(h.key); return k; };
        auto set_of = [](std::vector<uint8_t> k) { std::sort(k.begin(), k.end()); k.erase(std::unique(k.begin(), k.end()), k.end()); return k; };
        auto names = [](const std::vector<uint8_t>& k) { std::string s; for (auto n : k) s += " " + std::to_string(n); return s; };
        const double sixteenth = 44100.0 * 60 / (project.tempo / 10.0) / 4; // frames, at the arp's 1/16
        const unsigned step = unsigned(sixteenth / 128) + 1;                  // blocks a step
        const auto a = keys(0);
        unsigned other = 1; // a pad whose chord lacks a note of pad 1's, so pad 1's left held would show
        for (; other < 15; ++other) {
            const auto k = keys(other);
            if (!std::includes(k.begin(), k.end(), a.begin(), a.end())) break;
        }
        const auto b = keys(other);
        expect(a.size() >= 3 && b.size() >= 3 && !std::includes(b.begin(), b.end(), a.begin(), a.end()), "two Render pads with different chords");

        // On, a press: the chord's keys held, played one at a time at 1/16, lowest first (Up), round again.
        c.set_arp(0, true);
        expect(std::string(pad_job(project, shell->ui())) == "ARP", "the header's ARP chip on Render's pads");
        t.repeat = true;
        expect(std::string(pad_job(project, shell->ui())).empty(), "no ARP chip under Note Repeat");
        t.repeat = false;
        unsigned before = c.capture_ring->written;
        pad(0, true, 100, 0);
        expect(c.capture_ring->written - before == grid.pad[0].n && (c.render_held & 1), "the press: the chord into Capture's ring, the pad Render's");
        auto heard = listen(step * unsigned(2 * a.size() + 1));
        std::vector<uint8_t> twice = a;
        twice.insert(twice.end(), a.begin(), a.end());
        auto first = played(heard);
        if (first.size() > twice.size()) first.resize(twice.size());
        expect(first == twice, "the arp holds the chord's " + std::to_string(a.size()) + " keys, lowest first and round again:" + names(played(heard)));
        bool even = heard.size() >= 2;
        for (size_t n = 1; n < heard.size(); ++n) even &= std::abs(double(heard[n].frame - heard[n - 1].frame) - sixteenth) < 64;
        expect(even, "one note at a time, a sixteenth apart");
        pad(0, false, 0, 0);
        expect(!c.render_held && !c.holds_notes(0), "let go: nothing held");
        listen(step); // a step that fell as it let go
        expect(listen(step * 4).empty(), "let go, the arp stops");

        // HOLD: the chord plays on after the release; a fresh Render press replaces it, and only its chord is held.
        const Binding hold {Binding::Kind::ArpHold, 0, 0, 1, 0};
        c.apply(hold, 1);
        expect(t.arp_latch, "HOLD on");
        pad(0, true, 100, 0);
        listen(step);
        pad(0, false, 0, 0);
        listen(step);
        heard = listen(step * unsigned(2 * a.size() + 1));
        expect(heard.size() >= 2 * a.size() && set_of(played(heard)) == a, "HOLD: the chord plays on after the release:" + names(played(heard)));
        pad(other % 16, true, 100, 0);
        listen(step);
        heard = listen(step * unsigned(2 * b.size() + 1));
        expect(heard.size() >= 2 * b.size() && set_of(played(heard)) == b, "HOLD: a new Render pad's chord replaces the held one:" + names(played(heard)));
        pad(other % 16, false, 0, 0);
        expect(!listen(step * 2).empty(), "HOLD: and plays on after its release");
        c.apply(hold, 0);
        listen(step);
        expect(listen(step * 4).empty(), "HOLD off: the held chord goes");

        // A strum: its later notes join the arp's keys as MIDI out's pass sends them.
        c.render_set_strum(0, 2);
        uint64_t at = now_ns();
        pad(3, true, 100, at);
        for (uint64_t now = at; now <= at + 200 * ms; now += ms) pump(now, out);
        heard = listen(step * unsigned(2 * keys(3).size() + 2));
        expect(set_of(played(heard)) == keys(3), "a strum's later notes join the arp:" + names(played(heard)));
        pad(3, false, 0, at + 300 * ms);
        pump(at + 400 * ms, out);
        c.render_set_strum(0, 0);
        listen(step * 2);

        // Switching under a held chord: the arp off, or Note Repeat on, and what the arp held stops (render_off() first,
        // the way the notes went: an off sent straight would leave the arp holding them).
        pad(0, true, 100, 0);
        expect(!listen(step * 2).empty(), "a chord in the arp");
        c.set_repeat(0, true);
        listen(step);
        expect(!c.render_state->busy(0) && listen(step * 4).empty(), "Note Repeat on under it: the arp lets go of it");
        c.set_repeat(0, false);
        pad(0, false, 0, 0);
        pad(0, true, 100, 0);
        expect(!listen(step * 2).empty(), "a chord in the arp again");
        c.set_arp(0, false);
        listen(step);
        expect(!c.render_state->busy(0) && listen(step * 4).empty(), "the arp turned off under it: it stops");
        pad(0, false, 0, 0);
        c.set_arp(0, true);

        // Seq Record: the arp's notes as single notes, each where it played, none on another's tick: not the chord.
        auto& p = c.pattern();
        const std::vector<Event> had = p.events;
        c.play();
        blocks(8);
        c.set_recording(true);
        blocks(8);
        pad(0, true, 100, 0);
        bool pressed_written = false;
        for (const auto& h : c.held_notes) pressed_written |= h.key >= 0;
        expect(!pressed_written, "Seq Record with the arp: the press itself not written");
        for (unsigned n = 0; n < step * 6; n += 4) { blocks(4); pump(now_ns(), out); }
        pad(0, false, 0, 0);
        blocks(4);
        pump(now_ns(), out);
        c.set_recording(false);
        c.stop();
        blocks(4);
        pump(now_ns(), out);
        std::vector<Event> added;
        std::vector<Event> left = had;
        for (const auto& e : p.events) {
            auto same = std::find_if(left.begin(), left.end(), [&](const Event& o) { return o.tick == e.tick && o.key == e.key && o.pitch == e.pitch; });
            if (same != left.end()) left.erase(same); else added.push_back(e);
        }
        bool single = added.size() >= 4, chord = true, short_ = true;
        std::string where;
        for (size_t n = 0; n < added.size(); ++n) {
            where += " " + std::to_string(added[n].key) + "@" + std::to_string(added[n].tick);
            chord &= std::binary_search(a.begin(), a.end(), added[n].key);
            short_ &= added[n].length <= sixteenth_ticks;
            for (size_t m = 0; m < n; ++m) single &= added[m].tick != added[n].tick;
        }
        expect(single && chord, "Seq Record with the arp: its notes one at a time, from the chord:" + where);
        expect(short_, "each as long as the arp's gate");

        // The arp off: the chord plays straight again, every note together.
        c.set_arp(0, false);
        listen(step * 2);
        expect(std::string(pad_job(project, shell->ui())).empty(), "the arp off: no ARP chip");
        pad(0, true, 100, 0);
        heard = listen(4);
        bool together = heard.size() == grid.pad[0].n;
        for (const auto& h : heard) together &= h.frame == heard[0].frame;
        expect(together && set_of(played(heard)) == a, "the arp off: the chord straight, every note together:" + names(played(heard)));
        pad(0, false, 0, 0);
        listen(4);
        host.send({Command::Type::MidiTrack, 0, 0, 0, 0});
    }

    // Found OS 0.8.6: Render on a plug-in track (Worn PK, 2026-11-27: "has Render been built for plug-ins yet?"). The
    // plug-in here is a stand-in that writes down what it is sent, as Melodee Poly would hear it: each note on, and the
    // frame of the track's sound it lands on. Render is a plug-in track's third layout, as a keygroup's; a pad plays
    // its whole chord into the plug-in, every note together, and the release ends them all; with the arp on, the
    // chord's notes reach it one at a time, a sixteenth apart, lowest first; the arp off, the chord straight again.
    struct Listener final : PluginRunner {
        struct On { uint8_t key; uint64_t frame; };
        std::vector<On> ons;
        std::vector<uint8_t> offs;
        uint64_t frames = 0;
        void midi(uint8_t status, uint8_t key, uint8_t velocity) override {
            if ((status & 0xf0) == 0x90 && velocity) ons.push_back({key, frames});
            else if ((status & 0xf0) == 0x80 || (status & 0xf0) == 0x90) offs.push_back(key);
        }
        void silence() override {}
        void render(float*, float*, unsigned n) override { frames += n; }
    };
    void plugin_track() {
        auto& c = shell->context();
        auto& project = shell->project();
        auto listener = std::make_unique<Listener>();
        c.load_sound(1, EngineKind::Plugin, 0);
        project.tracks[1].plugin = 0;
        c.send({Command::Type::TrackPlugin, 1, 0, 0, 0});
        expect(host.offer_plugin(0, listener.get()), "the stand-in plug-in offered to the engine");
        c.select_track(1);
        c.open(PageId::Keys);
        blocks(4);
        std::array<PadLayout, layout_choice_most> layouts {};
        const unsigned count = layout_choices(project.tracks[1], layouts);
        auto cards = page_bindings(project, shell->ui(), c.pattern());
        expect(count == 3 && layouts[2] == PadLayout::Render && cards[2].kind == Binding::Kind::Layout && cards[2].max == 2,
               "a plug-in track's LAYOUT: Render third, as a keygroup's");
        c.apply(cards[2], 2);
        expect(project.tracks[1].layout == PadLayout::Render && render_pads(project.tracks[1]) && c.render_state->fresh(project, 1),
               "K3 picks Render on the plug-in track, its chords made");
        c.render_set_strum(1, 0); c.render_set_direction(1, 0); c.render_set_humanize(1, 0); // every note at once, as struck
        const render::Grid grid = c.render_grid(1);
        auto keys = [&](unsigned p) {
            std::vector<uint8_t> k(grid.pad[p].notes, grid.pad[p].notes + grid.pad[p].n);
            std::sort(k.begin(), k.end());
            k.erase(std::unique(k.begin(), k.end()), k.end());
            return k;
        };
        auto names = [](const std::vector<Listener::On>& on) { std::string s; for (const auto& n : on) s += " " + std::to_string(n.key); return s; };
        auto set_of = [](const std::vector<Listener::On>& on) {
            std::vector<uint8_t> k;
            for (const auto& n : on) k.push_back(n.key);
            std::sort(k.begin(), k.end());
            k.erase(std::unique(k.begin(), k.end()), k.end());
            return k;
        };
        const auto chord = keys(0);
        expect(chord.size() >= 3, "pad 1's chord has three notes or more");

        // A press: the whole chord into the plug-in, together; the release: every note off.
        listener->ons.clear(); listener->offs.clear();
        pad(0, true, 100, 0);
        blocks(4);
        bool together = !listener->ons.empty();
        for (const auto& on : listener->ons) together &= on.frame == listener->ons[0].frame;
        expect(listener->ons.size() == grid.pad[0].n && set_of(listener->ons) == chord && together,
               "a Render pad on a plug-in track: all " + std::to_string(grid.pad[0].n) + " notes of its chord reach the plug-in, together:" + names(listener->ons));
        pad(0, false, 0, 0);
        blocks(4);
        std::vector<uint8_t> offs = listener->offs;
        std::sort(offs.begin(), offs.end());
        offs.erase(std::unique(offs.begin(), offs.end()), offs.end());
        expect(offs == chord, "the release: every note of the chord off at the plug-in");

        // The arp on: the chord's notes one at a time, a sixteenth apart, lowest first (Up), and round again.
        const double sixteenth = 44100.0 * 60 / (project.tempo / 10.0) / 4; // frames, at the arp's 1/16
        const unsigned step = unsigned(sixteenth / 128) + 1;                  // blocks a step
        c.set_arp(1, true);
        blocks(2);
        listener->ons.clear();
        pad(0, true, 100, 0);
        blocks(step * unsigned(2 * chord.size() + 1));
        std::vector<uint8_t> first, twice = chord;
        twice.insert(twice.end(), chord.begin(), chord.end());
        for (size_t n = 0; n < listener->ons.size() && n < twice.size(); ++n) first.push_back(listener->ons[n].key);
        bool apart = listener->ons.size() >= 2;
        for (size_t n = 1; n < listener->ons.size(); ++n) apart &= std::abs(double(listener->ons[n].frame - listener->ons[n - 1].frame) - sixteenth) < 64;
        expect(first == twice, "the arp on: the chord's " + std::to_string(chord.size()) + " notes reach the plug-in lowest first, and round again:" + names(listener->ons));
        expect(apart, "one at a time, a sixteenth apart");
        pad(0, false, 0, 0);
        blocks(step);
        listener->ons.clear();
        blocks(step * 4);
        expect(listener->ons.empty(), "let go, the arp stops: nothing more reaches the plug-in");
        c.set_arp(1, false);
        blocks(2);
        listener->ons.clear();
        pad(0, true, 100, 0);
        blocks(4);
        together = listener->ons.size() == grid.pad[0].n;
        for (const auto& on : listener->ons) together &= on.frame == listener->ons[0].frame;
        expect(together && set_of(listener->ons) == chord, "the arp off: the chord straight into the plug-in again:" + names(listener->ons));
        pad(0, false, 0, 0);
        blocks(4);
        c.select_track(0);
        c.send({Command::Type::TrackPlugin, 1, 0, 0, int16_t(no_plugin)});
        host.offer_plugin(0, nullptr);
        blocks(4);
    }

    // Found OS 0.10.31, Render versions (render/versions.h; Worn PK, 2026-12-08, from mockups/render-versions, option A).
    // On the Chords page a pad held turns B1 to B3 into SUS, COLOR and FLIP; each press steps the held pad to its next
    // version and plays it at once while the pad stays down, one undo each, and after a family's last it is as dealt.
    // Let go: the pad keeps it, and B1 to B3 are the track's own again. A new take on its row, the wheel with no pad held
    // or Genre puts its pads back as dealt, while another row's stays; Strum leaves them. The screen is given each pad's
    // version and its notes out of the key, and a take writes the version's notes as played.
    void versions() {
        using B = SurfaceButton;
        auto& c = shell->context();
        auto& project = shell->project();
        auto& ui = shell->ui();
        auto& rs = project.tracks[0].render;
        c.select_track(0);
        c.open(PageId::Keys);
        rs = RenderSettings {};
        c.render_grid(0);
        expect(ui.page == PageId::Keys && render_pads(project.tracks[0]) && !project.tracks[0].arp && !ui.recording,
               "versions: track 1 on the Chords page, Render as it starts");
        const render::Grid dealt = c.render_grid(0);
        uint64_t at = 300 * second;
        auto press = [&](B b) { button(b, true, at); button(b, false, at + 20 * ms); at += 100 * ms; };
        auto same_notes = [](const render::PadChord& a, const render::PadChord& b) {
            return a.n == b.n && !std::memcmp(a.notes, b.notes, a.n);
        };
        auto heard = [&](unsigned before, const render::PadChord& chord) { // the newest notes Capture's ring saw: the chord's
            if (c.capture_ring->written - before < chord.n) return false;
            for (unsigned k = 0; k < chord.n; ++k)
                if (c.capture_ring->newest(chord.n - 1 - k).key != chord.notes[k]) return false;
            return true;
        };
        const std::string sus = "SUS / COLOR / FLIP";
        expect(drawn_keys() != sus && !c.render_version_key(0), "no pad held: B1 to B3 as ever (" + drawn_keys() + ")");

        // Pad 2 held: SUS, COLOR and FLIP; B1 steps it through SUS, each heard at once, each one undo.
        pad(1, true, 90, at);
        at += 50 * ms;
        expect(drawn_keys() == sus, "pad 2 held: " + drawn_keys());
        const unsigned sus_count = dealt.pad[1].counts[VER_SUS];
        expect(sus_count >= 3 && dealt.pad[1].counts[VER_COLOR] == 4 && dealt.pad[1].counts[VER_FLIP] == 4, "pad 2's families: SUS, COLOR, FLIP");
        const size_t kept = c.edits.size();
        unsigned before = c.capture_ring->written;
        press(B::TopLeft);
        const render::PadChord first = c.render_grid(0).pad[1];
        expect(rs.version[1] == 1 && first.version == 1 && first.cls == CL_SUS && !same_notes(first, dealt.pad[1]),
               std::string("B1: SUS's first, ") + first.name);
        expect(heard(before, first) && (c.render_held >> 1 & 1) && c.render_state->held(0, 1), "B1: the version heard at once, the pad still down");
        bool ended = true; // the chord it played before, every note ended by the step
        for (unsigned k = 0; k < dealt.pad[1].n; ++k) ended &= c.capture_ring->newest(first.n + k).length > 0;
        expect(ended, "B1: the chord before it ended");
        expect(c.edits.size() == kept + 1, "B1: one undo");
        press(B::TopLeft);
        expect(rs.version[1] == 2 && c.edits.size() == kept + 2 && std::string(c.render_grid(0).pad[1].name).find("sus4") != std::string::npos,
               std::string("B1 again: the next, ") + c.render_grid(0).pad[1].name);
        for (unsigned n = 2; n < sus_count; ++n) press(B::TopLeft);
        expect(rs.version[1] == sus_count, "B1 to the family's last");
        before = c.capture_ring->written;
        press(B::TopLeft);
        expect(rs.version[1] == 0 && same_notes(c.render_grid(0).pad[1], dealt.pad[1]) && heard(before, dealt.pad[1]),
               "B1 after the last: the chord as dealt, heard");
        // B3: FLIP's first, its other third out of the key and named; the screen given both.
        press(B::TopRight);
        const render::PadChord flip = c.render_grid(0).pad[1];
        expect(rs.version[1] == 1 + 2 * 4 && flip.outside[0], std::string("B3: FLIP's first, ") + flip.name + ", naming " + flip.outside);
        auto snap = std::make_unique<Snapshot>();
        shell->snapshot(*snap, ms_of(at));
        expect(snap->render_chords.version[1] == flip.version && std::string(snap->render_chords.outside[1].data()) == flip.outside
               && snap->render_chords.counts[1][VER_SUS] == sus_count, "the screen: pad 2's version and the notes it names");
        // Let go: the pad keeps it, and the keys are the track's again.
        pad(1, false, 0, at);
        at += 50 * ms;
        expect(rs.version[1] == flip.version && drawn_keys() != sus && !c.render_version_key(2), "let go: pad 2 keeps it, B1 to B3 the track's");
        before = c.capture_ring->written;
        pad(1, true, 80, at);
        pad(1, false, 0, at + 50 * ms);
        at += 100 * ms;
        expect(heard(before, flip), "pad 2 again: the version it kept");
        // Undo: one step at a time, the last first.
        c.undo();
        expect(rs.version[1] == 0, "undo: B3's step");
        c.undo();
        expect(rs.version[1] == sus_count, "undo: B1's last step");
        for (unsigned n = 0; n < sus_count; ++n) c.undo();
        expect(rs.version[1] == 0 && c.edits.size() == kept, "undo every step: as dealt, nothing more kept");
        c.redo();
        expect(rs.version[1] == 1, "redo: B1's first again");

        // Pad 14 (top row) on COLOR. The wheel with pad 14 held deals its row: its version goes, pad 2's (bottom row) stays.
        pad(13, true, 90, at);
        press(B::TopMiddle);
        expect(rs.version[13] == 1 + 1 * 4 && std::string(c.render_grid(0).pad[13].name) != dealt.pad[13].name, "pad 14 held, B2: COLOR's first");
        turn(1, at);
        at += 50 * ms;
        expect(rs.version[13] == 0 && rs.version[1] == 1, "the wheel with pad 14 held: its row dealt, its version gone, pad 2's kept");
        pad(13, false, 0, at);
        at += 50 * ms;
        c.undo();
        expect(rs.version[13] == 5 && rs.version[1] == 1, "undo: pad 14's version back with its row");
        c.render_set_strum(0, 2);
        expect(rs.version[13] == 5 && rs.version[1] == 1, "Strum leaves them");
        c.render_set_strum(0, 0);
        c.apply(render_shift_cards(project.tracks[0])[0], 0); // Genre: Ambient
        expect(rs.version == decltype(rs.version) {}, "Genre deals every row again: every pad as dealt");
        c.undo();
        expect(rs.version[13] == 5 && rs.version[1] == 1, "undo: both back");
        turn(1, at);
        at += 50 * ms;
        expect(rs.version == decltype(rs.version) {}, "the wheel with no pad held: every row dealt, every pad as dealt");
        c.undo();

        // A take writes what was heard: the version's notes as played.
        auto keys_of = [&](const Pattern& p) { std::multiset<int> keys; for (const auto& e : p.events) keys.insert(e.key); return keys; };
        c.play();
        blocks(8);
        c.set_recording(true);
        blocks(8);
        const auto had = keys_of(c.pattern());
        pad(2, true, 100, 0);
        blocks(20);
        press(B::TopLeft); // pad 3: SUS's first
        blocks(40);
        pad(2, false, 0, 0);
        blocks(8);
        c.set_recording(false);
        c.stop();
        blocks(4);
        const render::PadChord took = c.render_grid(0).pad[2];
        auto now = keys_of(c.pattern());
        for (int k : had) if (auto it = now.find(k); it != now.end()) now.erase(it);
        bool all = took.version == 1;
        for (unsigned k = 0; k < took.n; ++k) all &= now.count(took.notes[k]) > 0;
        expect(all, std::string("a take: the version's notes written as played, ") + took.name);
    }
    // The soft keys as the page draws them now ("SUS / COLOR / FLIP").
    std::string drawn_keys() {
        auto snap = std::make_unique<Snapshot>();
        shell->snapshot(*snap, 0);
        juce::Image image(juce::Image::ARGB, 320, 240, true);
        juce::Graphics g(image);
        ui::use_palette(snap->ui.settings.palette);
        ui::use_face(ui::palette().face >= 0 ? unsigned(ui::palette().face) : snap->ui.settings.font);
        ui::Paint p(g);
        ui::ControlsSeen seen;
        ui::audit_controls(&seen);
        page_spec(snap->ui.page).draw(p, *snap);
        ui::audit_controls(nullptr);
        return seen.keys[0].toStdString() + " / " + seen.keys[1].toStdString() + " / " + seen.keys[2].toStdString();
    }

    static constexpr uint64_t ms = 1000000, second = 1000 * ms;
    EngineHost host;
    std::unique_ptr<Shell> shell;
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    unsigned checks = 0, failures = 0;

    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 12) std::printf("MELODEE_RENDER_CHECK failed: %s\n", what.c_str());
    }
    void blocks(unsigned n) { for (unsigned k = 0; k < n; ++k) host.render(audio.data(), 128, 0.7f); }
    static uint64_t now_ns() {
        return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    }
    static uint32_t ms_of(uint64_t ns) { return uint32_t(ns / ms); }
    void pad(unsigned p, bool down, uint8_t velocity, uint64_t ns) {
        SurfaceEvent e;
        e.pad = int(p);
        e.midi.status = uint8_t(down ? 0x90 : 0x80);
        e.midi.key = uint8_t(p);
        e.midi.value = down ? velocity : 0;
        e.timestamp_ns = ns;
        shell->surface(e, ms_of(ns));
    }
    void button(SurfaceButton b, bool pressed, uint64_t ns) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        shell->surface(e, ms_of(ns));
    }
    void turn(int delta, uint64_t ns) { // the encoder
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Control;
        e.input.index = uint8_t(SurfaceControl::Wheel);
        e.input.delta = delta;
        shell->surface(e, ms_of(ns));
    }
    void pump(uint64_t ns, QuietOut& out) { shell->midi_output(out, MidiOutput::Clock::time_point(std::chrono::nanoseconds(int64_t(ns))), ms_of(ns)); }
};

} // namespace

int render_check() {
    auto check = std::make_unique<RenderCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
