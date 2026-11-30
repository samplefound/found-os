// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// The Project page's jobs from the MPC's project page (parity phase 10):
// New project asks first (B3 DO IT, B1 CANCEL), and Load Kit takes another
// project's kit (pads, samples, their effects; no patterns) onto the
// selected track as one undo; a bank file loads into one bank of it. Push on an MPC kit in a Drum track's browser
// loads it the same way, whole (Found OS 0.9.1: Melodee's LOAD KIT sheet and its bank merges are cut).
#include "melodee/shell/ask.h"
#include "melodee/shell/card_access.h"
#include "melodee/shell/context.h"
#include "melodee/shell/lesson.h"
#include "melodee/shell/new_track.h"
#include "melodee/shell/project_kits.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/track_copy.h"
#include "melodee/model/scales.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>

namespace melodee {

void Context::ask_new_project() {
    // Autosave Off (issue 18): a project with a file is not saved first either, its changes are left behind (3)
    ask(*this, UiState::Ask::NewProject, !dirty ? 0 : project_path.empty() ? 2 : ui.settings.autosave ? 1 : 3);
}

void Context::start_new_project(bool kit) {
    if (dirty && !project_path.empty() && ui.settings.autosave) save_project(); // Autosave Off: left as it was saved
    // KIT: the MPC's factory kit on track 1 (shell/lesson.h), onto an empty kit while it loads. Not there (another
    // firmware): no tracks, as NEW.
    const bool factory = kit && store && std::filesystem::exists(factory_kit_path);
    new_project(factory);
    notice("New project");
    // Found OS 0.10 (settled by Worn PK, 2026-11-30): it opens on the Mixer's OVERVIEW (Context::switch_to), the kit
    // landing on track 1 there. This REVERSES Melodee's track types on track 1 at once: an empty track's pad opens them.
    if (factory) load_kit_file(factory_kit_path, factory_kit_name);
}

// Found OS 0.10 (Worn PK, 2026-11-29: "when you start a project a couple of questions pop up. Project Tempo? Project
// Key? Project Scale?"): one sheet (the mockup's screen 7, Claude's call), on the last new project's answers.
void Context::open_new_project_sheet(bool kit) {
    ui.new_sheet.tempo = uint16_t(std::clamp<unsigned>(ui.settings.new_tempo, 300, 3000));
    ui.new_sheet.root = uint8_t(ui.settings.new_root % 12);
    ui.new_sheet.scale = uint8_t(ui.settings.new_scale < scales().size() ? ui.settings.new_scale : chromatic_scale);
    ui.new_sheet.kit = kit;
    open(PageId::NewProject);
}

// The sheet's answers kept for the next one's start (Settings), then the new project at them.
void Context::start_new_project_at(bool kit, unsigned tempo, unsigned root, unsigned scale) {
    ui.settings.new_tempo = uint16_t(std::clamp(tempo, 300u, 3000u));
    ui.settings.new_root = uint8_t(root % 12);
    ui.settings.new_scale = uint8_t(scale < scales().size() ? scale : chromatic_scale);
    if (store) store->save_settings(ui.settings.text());
    start_new_project(kit);
}

void Context::load_kit_file(const std::string& path, const std::string& name) {
    if (!store) return;
    kit_from = path;
    store->load(path); // lands in load_kit() instead of switching (shell/lights.cpp)
    notice("Loading kit from " + name);
}

void Context::load_kit(const Project& from, const std::string& name) {
    int k = kit_track(from);
    if (k < 0) { notice("No kit in " + name); return; }
    if (ui.recording) { notice("Load Kit: not in a take"); return; }
    std::string what = "Load kit " + name;
    Edit edit = begin_edit(what.c_str(), ui.track, -1, false);
    edit.motion_before.reset(); // the kit brings no motion
    edit.track_before = std::make_unique<TrackState>(track_state(*this, ui.track));
    auto next = std::make_unique<TrackState>(*edit.track_before);
    auto result = import_kit(from, unsigned(k), next->track, [&](const SampleRef& ref) { return sample_slot(ref.path, ref.name); });
    restore_track(*this, ui.track, *next);
    edit.track_after = std::move(next);
    edits.push(std::move(edit));
    notice(result.missing ? what + ": " + std::to_string(result.missing) + " pads without a slot" : what);
    if (ui.page == PageId::Project) open(PageId::Stage); // the kit's sound (Sample held shows its pads)
    if (ui.page == PageId::Samples) browse_for_track(); // a Drum track now (import_kit()): its browser lists kits
    new_track_landed(*this); // a Drum track made for its kit: back to the page it was picked on
}

// A kit bank file (Push on one in the Samples browser): read on the service
// thread, then into the bank in view of the selected kit (files_landed()).
void Context::load_bank_file(const std::string& path, const std::string& name) {
    if (!library) return;
    if (track().engine != EngineKind::Sampler) { notice("Load Bank: kit tracks"); return; }
    if (!track().sample_kit()) { notice("Load Bank: Sample tracks"); return; } // Found OS 0.9.1: a Drum track loads kits whole
    bank_from = path;
    library->read_bank(path);
    notice("Loading " + name);
}

void Context::load_bank(const BankFile& bank, const std::string& name) {
    auto& t = track();
    if (t.engine != EngineKind::Sampler) { notice("Load Bank: kit tracks"); return; }
    if (ui.recording) { notice("Load Bank: not in a take"); return; }
    unsigned into = t.bank % sampler_banks;
    std::string bank_name = std::string("Bank ") + char('A' + into), what = "Load " + bank_name; // the notice holds 31 characters
    Edit edit = begin_edit(what.c_str(), ui.track, -1, false);
    edit.motion_before.reset(); // a bank brings no motion
    edit.track_before = std::make_unique<TrackState>(track_state(*this, ui.track));
    auto next = std::make_unique<TrackState>(*edit.track_before);
    auto result = import_bank(bank, into, next->track, [&](const SampleRef& ref) { return sample_slot(ref.path, ref.name); });
    restore_track(*this, ui.track, *next);
    edit.track_after = std::move(next);
    edits.push(std::move(edit));
    dirty = true;
    notice(result.missing ? bank_name + ": " + std::to_string(result.missing) + " pads had no slot" : bank_name + ": " + name);
}

// SD card access (parity phase 10b): the service thread lends the card; the
// page shows how it goes and owns the controls until it is back.
void Context::card_access() {
    if (!card || card_away(ui.card)) return;
    ui.sheet_open = false; ui.move_open = false;
    card->request.store(uint8_t(CardRequest::Lend));
    open(PageId::CardAccess);
}

} // namespace melodee
