// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-chop-check: Found OS 0.10.10, chops kept in the project (Worn PK, 2026-12-01: "Sample chops should only exist
// within the project and not affect the main sample"), through the shell, onto a project store and a Samples folder of
// its own. A WAV file chopped before (its slices in its own "atem" and "slic" chunks, as 0.10.9 and the MPC write them);
// a project from before that keeps no chop of it opens with the WAV's slices, read once, as the project's own; chopped
// again (Chop's slices kept, as Chop leaves them) and saved: the WAV's SHA-256 the same, then and a moment after (the
// write Found OS 0.10.9 made was on a thread of its own); opened again: the chop the project's (CHP2), not the WAV's;
// another project using the same file sees the WAV's slices; an MPC 3 export writes the project's slices into its copy
// and the original stays as it was. Found OS 0.10.35: Chop's chip and TO PADS sheet against where TO PADS lays the
// slices, Trim Sample's file name keeping its tempo and key, and the browser's delete when only undo holds a file. Run
// by tests/test_found.py.
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/engine/engine_info.h"
#include "melodee/model/project_file.h"
#include "melodee/shell/chop_place.h"
#include "melodee/shell/delete_jobs.h"
#include "melodee/shell/history.h"
#include "melodee/shell/mpc3_export.h"
#include "melodee/shell/sample_key_jobs.h"
#include "melodee/shell/mpc_wav_slices.h"
#include "melodee/shell/project_kits.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/stage_map.h"
#include "melodee/shell/zoom_view.h"
#include "surface/leds.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;

// SHA-256 (FIPS 180-4) of a file's bytes, as hex.
std::string sha256(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::vector<uint8_t> m {std::istreambuf_iterator<char>(in), {}};
    static const uint32_t k[64] {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
        0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
        0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
        0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
        0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
        0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
    uint32_t h[8] {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    const uint64_t bits = uint64_t(m.size()) * 8;
    m.push_back(0x80);
    while (m.size() % 64 != 56) m.push_back(0);
    for (int b = 7; b >= 0; --b) m.push_back(uint8_t(bits >> (8 * b)));
    auto rotr = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (size_t at = 0; at < m.size(); at += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = uint32_t(m[at + 4 * i]) << 24 | uint32_t(m[at + 4 * i + 1]) << 16 | uint32_t(m[at + 4 * i + 2]) << 8 | m[at + 4 * i + 3];
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3), s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            const uint32_t t1 = hh + (rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25)) + ((e & f) ^ (~e & g)) + k[i] + w[i];
            const uint32_t t2 = (rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    char out[65];
    for (int i = 0; i < 8; ++i) std::snprintf(out + 8 * i, 9, "%08x", h[i]);
    return out;
}

// A 16-bit stereo WAV at 44.1 kHz: a click every quarter second over silence, `frames` long.
void write_wav(const fs::path& path, uint32_t frames) {
    std::vector<uint8_t> out;
    auto u16 = [&](unsigned v) { out.push_back(uint8_t(v)); out.push_back(uint8_t(v >> 8)); };
    auto u32 = [&](uint32_t v) { u16(v & 0xffff); u16(v >> 16); };
    auto tag = [&](const char* t) { out.insert(out.end(), t, t + 4); };
    const uint32_t data = frames * 4;
    tag("RIFF"); u32(36 + data); tag("WAVE");
    tag("fmt "); u32(16); u16(1); u16(2); u32(44100); u32(44100 * 4); u16(4); u16(16);
    tag("data"); u32(data);
    for (uint32_t n = 0; n < frames; ++n) {
        const int16_t v = n % 11025 < 200 ? int16_t(12000 - n % 11025 * 50) : 0;
        u16(uint16_t(v)); u16(uint16_t(v));
    }
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
}

class ChopCheck {
public:
    unsigned run() {
        start();
        auto& c = shell->context();
        auto& ui = shell->ui();
        const fs::path wav = samples / "Break.wav";
        constexpr uint32_t frames = 88200;
        write_wav(wav, frames);
        // Its chop from before: three slices in the WAV, as Found OS 0.10.9 (and the MPC) wrote them.
        SampleChop before;
        before.slices.whole(0, 0); before.slices.add(20000, frames); before.slices.add(50000, frames);
        expect(write_mpc_slices(wav.string(), before) && read_mpc_slices(wav.string()).slices.count == 3, "the WAV chopped before: three slices in it");
        const std::string hash = sha256(wav);

        // A project from before that keeps no chop of it: opened, the WAV's slices are its chop, read once, its own.
        const fs::path a = projects / "Chop A.mldp";
        write_project(a, wav, frames);
        store->load(a.string());
        pump();
        expect(c.project_path == a.string() && c.project.chops[0].own && c.project.chops[0].slices.count == 3 && c.project.chops[0].slices.start[2] == 50000,
               "opened: the WAV's three slices, the project's own now");

        // Chopped again: five slices, as Chop leaves them (the region, the type, the cuts).
        ui.chop_sample = 0; ui.chop_from = 0; ui.chop_to = 0; ui.chop_mode = ChopMode::Manual;
        ui.slices.whole(0, 0);
        for (uint32_t at : {11025u, 22050u, 44100u, 66150u}) ui.slices.add(at, frames);
        ui.chop_hand.pin(44100);
        c.keep_chop();
        expect(c.project.chops[0].own && c.project.chops[0].slices.count == 5 && c.dirty, "chopped: five slices, the project changed");
        c.save_project_to(a.string());
        pump();
        expect(sha256(wav) == hash, "saved: the WAV's SHA-256 as it was (" + hash.substr(0, 8) + ")");
        std::this_thread::sleep_for(std::chrono::milliseconds(300)); // a write on a thread of its own would have landed
        expect(sha256(wav) == hash && read_mpc_slices(wav.string()).slices.count == 3, "and a moment after: the WAV untouched, its three slices");
        std::ifstream in(a, std::ios::binary);
        const std::string saved {std::istreambuf_iterator<char>(in), {}};
        expect(saved.find("CHP2") != std::string::npos, "the chop in the project's file (CHP2)");

        // Opened again: the project's chop, not the WAV's.
        c.new_project();
        pump();
        store->load(a.string());
        pump();
        const auto& kept = c.project.chops[0];
        expect(kept.own && kept.slices.count == 5 && kept.slices.start[3] == 44100 && kept.hand.pinned(44100),
               "opened again: its five slices (and the cut made by hand) from the project, not the WAV's three");
        expect(sha256(wav) == hash, "opening it wrote nothing either");

        // Another project using the same file and keeping no chop of it: the WAV's three slices.
        const fs::path b = projects / "Chop B.mldp";
        write_project(b, wav, frames);
        store->load(b.string());
        pump();
        expect(c.project.chops[0].slices.count == 3, "another project: the WAV's slices, not Chop A's (" + std::to_string(c.project.chops[0].slices.count) + ")");

        // An MPC 3 export of Chop A: its five slices written into the copy it makes; the original as it was.
        auto exported = std::make_unique<Project>();
        auto exported_bank = std::make_unique<PatternBank>();
        std::ifstream again(a, std::ios::binary);
        const std::vector<uint8_t> bytes {std::istreambuf_iterator<char>(again), {}};
        expect(load_project(bytes, *exported, *exported_bank).empty() && exported->chops[0].slices.count == 5, "Chop A read for the export: five slices");
        Mpc3Export report;
        const fs::path mpc = folder / "MPC 3";
        std::error_code error;
        fs::create_directories(mpc, error);
        const std::string why = export_mpc3_project(*exported, *exported_bank, mpc.string(), "Chop A", report);
        fs::path copy;
        for (const auto& entry : fs::recursive_directory_iterator(mpc, error))
            if (entry.path().filename() == "Break.wav") copy = entry.path();
        expect(why.empty() && report.chops == 1 && !copy.empty() && read_mpc_slices(copy.string()).slices.count == 5,
               "the MPC 3 export's copy holds the project's five slices (" + why + ")");
        expect(sha256(wav) == hash, "and the original is as it was");

        // Found OS 0.10.23 (Worn PK, 2026-12-06: "create a Sample track, load a sample, chop it and it gets assigned to
        // pads"; "no notes are written until played"; "the original sample goes away once it is chopped"; "all sample
        // chops to default to Mute Group 1"): on Chop, B3 lays each slice on its own pad from A01, the chopped pad gone,
        // all in group 1, no notes, Stage opening on slice 1; one undo puts it back; the chop stays with the sample, so
        // the file loaded again finds the same slot and its cuts.
        store->load(a.string());
        pump();
        {
            auto& t = c.project.tracks[0];
            ui.track = 0; t.last_pad = 0;
            for (int n = 0; n < 100; ++n) { pump(); std::this_thread::sleep_for(std::chrono::milliseconds(5)); } // the WAV read in, as Chop needs
            if (!c.project.samples[0].frames) c.project.samples.edit(0).frames = frames; // its length, as the unit's light pass sets it
            t.pads[0].group = 3; // the pad chopped in group 3: left to pick, TO PADS would keep 3; B3 takes group 1
            t.last_pad = 0;
            tap(SurfaceButton::Chop); // CHOP: the last pad, as on the unit
            pump();
            expect(ui.page == PageId::Chop && ui.chop_sample == 0 && ui.slices.count == 5, "Chop open on A01: its five slices (" + std::to_string(ui.slices.count) + ")");
            const auto& notes = c.patterns.at[0][c.project.scene % pattern_count];
            const size_t notes_before = notes.events.size();
            tap(SurfaceButton::TopRight); // B3 TO PADS
            pump();
            bool laid = true, grouped = true;
            for (unsigned n = 0; n < 5; ++n) {
                laid = laid && t.pads[n].used() && t.pads[n].sample == 0 && t.pads[n].start == (n ? ui.slices.start[n] : 0u);
                grouped = grouped && t.pads[n].group == 1;
            }
            expect(laid && !t.pads[5].used(), "B3: slices 1 to 5 on A01 to A05, A06 empty");
            expect(t.pads[0].end && t.pads[0].end <= 11025u, "A01 is slice 1, not the whole sample (the original gone)");
            expect(grouped, "every slice in mute group 1");
            expect(notes.events.size() == notes_before, "no notes written");
            expect(ui.page == PageId::Stage && t.last_pad == 0, "Stage opens on slice 1");
            expect(c.project.chops[0].slices.count == 5, "the chop kept with the sample");
            expect(c.sample_slot(wav.string(), "Break") == 0, "the file loaded again finds the same slot, so its cuts");
            c.undo();
            pump();
            bool cleared = true;
            for (unsigned n = 1; n < 5; ++n) cleared = cleared && !t.pads[n].used();
            expect(t.pads[0].used() && t.pads[0].start == 0 && t.pads[0].end == 0 && cleared, "one undo: the whole sample back on A01, the slices gone");
            expect(!c.ui.settings.slice_pattern, "the MENU's NOTES card starts off");
            // The fallback: another pad on this track (A16) already in group 1: the slices take the first free group, 2.
            t.pads[0].group = 0;
            t.pads[15] = t.pads[0]; t.pads[15].group = 1;
            t.last_pad = 0;
            tap(SurfaceButton::Chop);
            pump();
            tap(SurfaceButton::TopRight);
            pump();
            bool second = true;
            for (unsigned n = 0; n < 5; ++n) second = second && t.pads[n].used() && t.pads[n].group == 2;
            expect(second && t.pads[15].group == 1, "group 1 taken on this track (A16): the slices in group 2, A16 left in 1");
            c.undo();
            pump();
            t.pads[15] = PadSound {};
            // Found OS 0.10.34 (Worn PK, 2026-12-12: "I then went to bank B to load another sample to chop. Expectation was
            // those chops would be on Bank B"): the slices go from the first free pad of the chopped pad's bank, on through
            // the later banks, and only then from A01. This replaces 0.10.23's rule, from the first free pad from A01,
            // which put these on A09.
            const PadSound whole = t.pads[0];
            for (unsigned n = 1; n < 8; ++n) { t.pads[n] = whole; t.pads[n].start = 1000 * n; } // A01-A08 taken: a chop before
            t.pads[16] = whole; // the sample on B01
            t.bank = 1;
            t.last_pad = 16;
            tap(SurfaceButton::Chop);
            pump();
            tap(SurfaceButton::TopRight);
            pump();
            bool on_b = true;
            for (unsigned n = 16; n < 21; ++n) on_b = on_b && t.pads[n].used() && t.pads[n].sample == 0;
            expect(on_b && t.pads[16].end && t.pads[16].end <= 11025u && !t.pads[8].used() && !t.pads[21].used() && t.last_pad == 16, "chopped on B01, A01-A08 taken: the slices on B01-B05, A09 left empty");
            c.undo();
            pump();
            expect(t.pads[16].used() && t.pads[16].end == whole.end && !t.pads[17].used(), "one undo: the whole sample back on B01");
            t.pads[16] = PadSound {};
            // Chopped on H16 with H01-H15 taken: slice 1 there (the chopped pad goes first), then from A01's first free, A09.
            for (unsigned n = 112; n < 127; ++n) { t.pads[n] = whole; t.pads[n].start = 10 * n; }
            t.pads[127] = whole;
            t.bank = 7;
            t.last_pad = 127;
            tap(SurfaceButton::Chop);
            pump();
            tap(SurfaceButton::TopRight);
            pump();
            expect(t.pads[127].used() && t.pads[127].end && t.pads[8].used() && t.pads[9].used() && t.pads[10].used() && t.pads[11].used() && !t.pads[12].used(),
                   "chopped on H16, bank H full: slice 1 on H16, then from A01's first free: A09-A12");
            c.undo();
            pump();
            // No pad holds the region chopped: from the first free pad of the bank in view (C).
            for (unsigned n = 112; n < 128; ++n) t.pads[n] = PadSound {};
            t.bank = 2;
            t.last_pad = 40; // C09, empty
            ui.chop_sample = 0; ui.chop_from = 5; ui.chop_to = 0; // a region no pad holds
            c.chop_to_pads(SlicePlay::Poly, false, 1);
            pump();
            bool on_c = true;
            for (unsigned n = 32; n < 37; ++n) on_c = on_c && t.pads[n].used();
            expect(on_c && !t.pads[8].used(), "no pad chopped, bank C in view: the slices from C01");
            c.undo();
            pump();
            for (unsigned n = 1; n < 8; ++n) t.pads[n] = PadSound {};
            t.bank = 0; t.last_pad = 0;

            // Found OS 0.10.35 (Worn PK's 0.10.34 note 10: "the chops landed on the next open pad starting at A06, but when
            // I pressed to Pads, they landed on B01 through B08 as intended. Need to clean that up"): Chop's "lands on"
            // chip and the TO PADS sheet's "from" line say what TO PADS does, by the one placement it lays them by
            // (shell/chop_place.h). Each case: the pads slice_pads() names before B3, against where B3 laid the slices.
            auto said_then_laid = [&](const std::string& what, unsigned first) {
                tap(SurfaceButton::Chop);
                pump();
                const unsigned count = ui.slices.count;
                const int chopped = chopped_pad(t, ui.chop_sample, ui.chop_from, ui.chop_to);
                const auto landing = slice_pads(t, chopped, count);
                std::array<PadSound, sampler_pads> was;
                for (unsigned n = 0; n < sampler_pads; ++n) was[n] = t.pads[n];
                tap(SurfaceButton::TopRight); // B3 TO PADS
                pump();
                std::vector<unsigned> laid;
                for (unsigned n = 0; n < sampler_pads; ++n)
                    if (std::memcmp(&was[n], &t.pads[n], sizeof(PadSound)) != 0 && t.pads[n].used()) laid.push_back(n);
                std::vector<unsigned> said(landing.begin(), landing.end());
                std::sort(said.begin(), said.end());
                bool ordered = landing.size() == count;
                for (size_t k = 1; k < landing.size(); ++k) ordered = ordered && t.pads[landing[k]].start > t.pads[landing[k - 1]].start;
                expect(!landing.empty() && landing[0] == first && laid == said && ordered,
                       what + ": said " + (landing.empty() ? std::string("none") : std::to_string(landing[0])) + ", laid there in order");
                c.undo();
                pump();
            };
            for (unsigned n = 0; n < 5; ++n) { t.pads[n] = whole; t.pads[n].start = 1000 * (n + 1); } // A01-A05 another chop's: A06 free
            t.pads[16] = whole;
            t.bank = 1; t.last_pad = 16;
            said_then_laid("chopped on B01, A06 free (his report)", 16);
            t.pads[16] = PadSound {};
            t.pads[5] = whole; t.bank = 0; t.last_pad = 5; // chopped on A06 itself: it goes first
            said_then_laid("chopped on A06", 5);
            for (unsigned n = 0; n < 6; ++n) t.pads[n] = PadSound {};
            t.pads[0] = whole; t.bank = 0; t.last_pad = 0;
            said_then_laid("chopped on A01, the kit empty", 0);
            expect(slice_pads(t, -1, 3) == std::vector<unsigned> {1, 2, 3} && slice_pads(t, 0, 2) == std::vector<unsigned> {0, 1},
                   "the placement alone: A01 taken and not chopped, from A02; chopped, from A01");

            // Found OS 0.10.35 (Worn PK, 2026-12-12: "Yes, fix the names"): Trim Sample names its file from the source file's
            // whole name, its tempo and key kept, a key set by hand put in; only the slot's own name is cut to 27.
            {
                auto& ref = c.project.samples.edit(3);
                ref = SampleRef {};
                std::snprintf(ref.path, sizeof(ref.path), "%s", (samples / "Lantern-120.00bpm-Cm.wav").c_str());
                std::snprintf(ref.name, sizeof(ref.name), "%s", "Lantern-120.00bpm-Cm");
                ref.frames = frames;
                ref.key = make_key(0, true); ref.tempo = 1200;
                t.pads[12] = PadSound {}; t.pads[12].sample = 3; t.pads[12].start = 1000;
                t.last_pad = 12;
                const size_t waiting = std::count_if(c.pending_files.begin(), c.pending_files.end(), [](const Context::PendingFile& f) { return f.slot >= 0; });
                c.trim_sample();
                int held = -1;
                for (const auto& f : c.pending_files) if (f.slot >= 0 && f.pad == 12) held = f.slot;
                const std::string want = "Lantern-120.00bpm-Cm-Trimmed";
                expect(held >= 0 && std::string(c.project.samples[unsigned(held)].name) == want.substr(0, 27)
                           && derived_sample_name(c.project.samples[3], "-Trimmed", derived_name_most) == want,
                       "Trim Sample: Lantern-120.00bpm-Cm-Trimmed, its key kept (" + std::string(held >= 0 ? c.project.samples[unsigned(held)].name : "") + ")");
                if (held >= 0) c.drop_file(held);
                auto& hand = c.project.samples.edit(3);
                hand.key = make_key(2, true); hand.key_by_hand = true;
                expect(derived_sample_name(c.project.samples[3], "-Trimmed", derived_name_most) == "Lantern-120.00bpm-Dm-Trimmed",
                       "a key set by hand (D Minor) goes into the trimmed file's name");
                expect(std::count_if(c.pending_files.begin(), c.pending_files.end(), [](const Context::PendingFile& f) { return f.slot >= 0; }) == std::ptrdiff_t(waiting),
                       "the check's trim let go");
                t.pads[12] = PadSound {};
            }

            // Found OS 0.10.35 (Worn PK, 2026-12-12: "I still can't delete the recorded sample, despite it not being loaded on
            // any pads on the track"): the browser's delete asks what holds the file. On a pad: in use. Taken off the pad
            // with undo still able to put it back: undo alone holds it, and DELETE, asked so, clears undo and frees the
            // slot. A slot nothing holds is freed at once.
            {
                const fs::path take = samples / "261212-3-xxxbpm-yy.wav";
                write_wav(take, 4410);
                auto& ref = c.project.samples.edit(5);
                ref = SampleRef {};
                std::snprintf(ref.path, sizeof(ref.path), "%s", take.c_str());
                std::snprintf(ref.name, sizeof(ref.name), "%s", "261212-3-xxxbpm-yy");
                ref.frames = 4410;
                t.pads[9] = PadSound {}; t.pads[9].sample = 5;
                ui.page = PageId::Samples;
                expect(sample_hold(c, take.string()) == 1, "on A10: in use by this project");
                c.delete_pad(9);
                expect(!t.pads[9].used() && c.edits.size() > 0, "A10 deleted, one undo");
                expect(sample_hold(c, take.string()) == 2 && c.project.samples[5].used(), "off every pad, undo still holding it: undo alone");
                c.delete_path = take.string(); ui.ask_target = int(DeleteWhat::File); ui.delete_undo = false;
                ui.notice[0] = 0;
                delete_asked(c);
                expect(std::string(ui.notice) == "In use by this project" && c.edits.size() > 0, "asked without the cost: refused, undo kept");
                c.delete_path = take.string(); ui.delete_undo = true;
                ui.notice[0] = 0;
                delete_asked(c);
                expect(c.edits.size() == 0 && !c.edits.can_redo() && !c.project.samples[5].used() && c.delete_path.empty() && !ui.delete_undo
                           && std::string(ui.notice) != "In use by this project",
                       "asked with the cost: undo cleared, the slot freed, the file sent to go");
                auto& loose = c.project.samples.edit(6);
                loose = SampleRef {};
                std::snprintf(loose.path, sizeof(loose.path), "%s", (samples / "Loose.wav").c_str());
                std::snprintf(loose.name, sizeof(loose.name), "%s", "Loose");
                expect(sample_hold(c, (samples / "Loose.wav").string()) == 0 && !c.project.samples[6].used(), "a slot nothing holds: freed, nothing to ask beyond the usual");
                ui.page = PageId::Stage;
            }

            // Found OS 0.10.41 (Worn PK, 2026-12-15: "When END last turned"; the Live 3's Play to End, its guide p. 289):
            // on TRIM, once K2 (END) is the point last turned, a pad plays the last second before its end point, up to it,
            // on the audition voice; K1 turned, the pad plays as before, from its start.
            {
                // What a pad asks the engine for is read from the command (Context::last_audition): a check has no sample
                // in its engine (SampleLibrary::service() runs on the unit's service thread alone), so no voice to read.
                t.pads[0] = PadSound {}; t.pads[0].sample = 0; t.last_pad = 0; t.bank = 0; ui.track = 0;
                if (!c.project.samples[0].frames) c.project.samples.edit(0).frames = frames;
                ui.page = PageId::Stage;
                stage_go(ui, t, StageKind::Trim);
                auto turn_one = [&](SurfaceControl k, int seat, int to) { // the pot reported where its card stands, then a click
                    SurfaceEvent e;
                    e.input.kind = SurfaceInput::Kind::Control; e.input.index = uint8_t(k); e.input.value = uint8_t(seat); e.syncing = true;
                    now += 20; shell->surface(e, now);
                    e.syncing = false; e.input.value = uint8_t(to);
                    now += 20; shell->surface(e, now);
                };
                auto hit = [&](int pad) {
                    for (bool down : {true, false}) {
                        SurfaceEvent e;
                        e.pad = pad; e.midi.status = uint8_t(down ? 0x90 : 0x80); e.midi.key = uint8_t(pad); e.midi.value = down ? 100 : 0;
                        now += 30; shell->surface(e, now);
                        if (down) shell->lights(*lights, now);
                    }
                    shell->lights(*lights, now);
                };
                const uint32_t stops = c.pad_stops;
                turn_one(SurfaceControl::K2, 127, 126); // END from the file's end, a click in
                // Found OS 0.10.42 (his 0.10.41 step 1): START to END, what the pad played stops; a second turn of K2 no more.
                expect(c.pad_stops == stops + 1, "K2 turned from START: the pad stopped once (" + std::to_string(c.pad_stops - stops) + ")");
                turn_one(SurfaceControl::K2, 126, 125);
                expect(c.pad_stops == stops + 1, "K2 again, END still in focus: nothing more stopped");
                const auto h = trim_handles(c.project, ui);
                expect(ui.trim_focus == 1 && h.end < frames && h.end > 44100, "K2 turned: END in focus (" + std::to_string(h.end) + ")");
                const uint32_t before = c.auditions;
                hit(0);
                const auto& a = c.last_audition;
                expect(c.auditions == before + 1 && a.index == 1 && a.pad.sample == 0 && a.pad.start == h.end - 44100 && a.pad.end == h.end,
                       "Play to End: A01's last second up to END, on the audition voice at the pad's speed (" + std::to_string(a.pad.start) + " to "
                           + std::to_string(a.pad.end) + ", end " + std::to_string(h.end) + ")");
                turn_one(SurfaceControl::K1, 0, 1); // the start a click in: START in focus
                const uint32_t then = c.auditions;
                hit(0);
                expect(ui.trim_focus == 0 && c.auditions == then, "K1 turned: the pad plays as itself again, no audition");
                expect(c.pad_stops == stops + 2, "END to START: Play to End stopped too (" + std::to_string(c.pad_stops - stops) + " stops)");
                t.pads[0] = PadSound {};
            }
        }

        std::printf("MELODEE_CHOP_CHECK checks=%u failed=%u\n", checks, failures);
        fs::remove_all(folder, error);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<ProjectStore> store; // before the shell, which holds them, so the shell goes first
    std::unique_ptr<SampleLibrary> library;
    std::unique_ptr<Platform> platform;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SurfaceLights> lights = std::make_unique<SurfaceLights>();
    std::vector<int32_t> audio = std::vector<int32_t>(256 * 2);
    fs::path folder, samples, projects;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;

    void start() {
        folder = fs::temp_directory_path() / ("found-os-chop-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        samples = folder / "Samples";
        projects = folder / "Projects";
        for (const auto& f : {samples, projects, folder / "sys", folder / "proc"}) fs::create_directories(f, error);
        setenv("MELODEE_SAMPLES", samples.c_str(), 1);
        setenv("MELODEE_PROJECTS", projects.c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
        store = std::make_unique<ProjectStore>();
        library = std::make_unique<SampleLibrary>(host);
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->set_library(library.get());
        shell->load_engine();
        shell->ui().settings.autosave = false;
    }
    void tap(SurfaceButton b) {
        for (bool pressed : {true, false}) {
            SurfaceEvent e;
            e.input.kind = SurfaceInput::Kind::Button;
            e.input.index = uint8_t(b);
            e.input.pressed = pressed;
            now += 50;
            shell->surface(e, now);
        }
    }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 16) std::printf("MELODEE_CHOP_CHECK failed: %s\n", what.c_str());
    }
    // The service thread's and the MIDI thread's passes, the engine between: a project opens, its samples load.
    void pump() {
        auto& c = shell->context();
        for (int n = 0; n < 200; ++n) {
            store->service(*platform);
            host.render(audio.data(), 128, 0.7f);
            MidiOutEvent e;
            while (host.take_midi(e)) {}
            now += 5;
            shell->lights(*lights, now);
            if (n > 40 && !c.ui.loading && !c.reloading.pack && c.samples_to_load >= sample_slots) break;
        }
    }
    // A project as Found OS 0.10.9 saved it: a Drum kit's pad 1 playing the WAV, no chop kept (its slices in the WAV).
    void write_project(const fs::path& path, const fs::path& wav, uint32_t frames) {
        auto project = std::make_unique<Project>();
        auto bank = std::make_unique<PatternBank>();
        starting_project(*project, *bank);
        load_sound(project->tracks[0], EngineKind::Sampler, 0);
        std::snprintf(project->samples.edit(0).path, sizeof(SampleRef::path), "%s", wav.c_str());
        std::snprintf(project->samples.edit(0).name, sizeof(SampleRef::name), "Break");
        project->samples.edit(0).frames = frames;
        project->tracks[0].pads[0].sample = 0;
        const auto bytes = save_project(*project, *bank);
        std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    }
};

} // namespace

int chop_check() {
    auto check = std::make_unique<ChopCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
