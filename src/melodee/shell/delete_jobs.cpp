// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/shell/delete_jobs.h"
#include "melodee/model/card_folders.h"
#include "melodee/plugin/plugin_rack.h"
#include "melodee/shell/ask.h"
#include "melodee/shell/context.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/sample_lists.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>

namespace melodee {
namespace fs = std::filesystem;

namespace {
// `path` is `folder` or lies in it.
bool within(const std::string& path, const std::string& folder) {
    if (folder.empty() || path.size() < folder.size() || path.compare(0, folder.size(), folder)) return false;
    return path.size() == folder.size() || path[folder.size()] == '/' || folder.back() == '/';
}

// The data folder that is an MPC 3 track's, program's or project's own; empty for any other file.
std::string owned_folder(const std::string& path) {
    const fs::path file(path);
    std::string kind = file.extension().string();
    for (auto& c : kind) c = char(std::tolower(static_cast<unsigned char>(c)));
    const char* tail = kind == ".xty" ? "_[TrackData]" : kind == ".xpm" ? "_[ProgramData]" : kind == ".xpj" ? "_[ProjectData]" : nullptr;
    return tail ? (file.parent_path() / (file.stem().string() + tail)).string() : std::string();
}

// A sample slot of the open project plays `path`, something in it, or something in its data folder. Found OS 0.10.35:
// `held`, only the slots something holds (Context::samples_held()).
bool sample_in_use(const Context& c, const std::string& path, const std::array<bool, sample_slots>* held = nullptr) {
    const std::string data = owned_folder(path);
    for (unsigned n = 0, span = unsigned(c.project.samples.span()); n < span; ++n) {
        const auto& ref = c.project.samples[n];
        if (!ref.used() || (held && !(*held)[n])) continue;
        std::string file = ref.path;
        part_of_file(ref.path, &file); // "<file>#<pad>": a pad of a program (shell/sample_lists.h)
        if (within(file, path) || (!data.empty() && within(file, data))) return true;
    }
    return false;
}

bool plugin_in_use(const Context& c, const std::string& path) {
    for (const auto& ref : c.project.plugins)
        if (ref.used() && within(ref.path, path)) return true;
    return false;
}

// Found OS 0.10.35 (Worn PK's 0.10.34 testing, 2026-12-12: "I still can't delete the recorded sample, despite it not being
// loaded on any pads on the track. it's been deleted from every pad and the project saved"): a slot stays in the project
// while an undo or redo could put it back (Context::free_unused_samples()), so the file read as in use. Now a slot nothing
// at all holds is freed first; one a pad, a layer, a file being made or Chop holds still refuses; one only undo holds
// asks, the cost named, and DELETE clears undo, frees the slot, then deletes (an undo step left pointing at a freed slot
// could play another sample later).
void ask_delete(Context& c, const std::string& path, const std::string& name, DeleteWhat what, bool undo = false) {
    c.delete_path = path;
    c.ui.delete_undo = undo;
    std::snprintf(c.ui.ask_name.data(), c.ui.ask_name.size(), "%s", name.c_str());
    ask(c, UiState::Ask::DeleteFile, int(what));
}
} // namespace

int sample_hold(Context& c, const std::string& path) {
    if (c.free_unused_samples()) c.dirty = true; // what nothing holds goes now, not at the next save
    const auto held = c.samples_held(false);
    if (sample_in_use(c, path, &held)) return 1;
    return sample_in_use(c, path) ? 2 : 0;
}

bool samples_erase(Context& c) {
    if (!c.library) return false;
    const auto files = c.library->files();
    if (files.empty()) return false;
    const auto& file = files[std::min<size_t>(c.ui.files_cursor, files.size() - 1)]; // as the page draws the cursor
    if (file.list) return false; // STARRED and RECENT themselves stay
    if (list_folder(c.library->folder())) { c.library->unlist(file.path); return true; } // in a list: off it, the file kept
    const std::string card = c.library->card(), samples = samples_folder(card); // <card>/Melodee/Samples
    const std::string name = fs::path(file.path).filename().string();
    if (part_of_file(file.path)) { c.notice("Delete: the file, not a preset"); return true; }
    if (card.empty() || !within(file.path, card) || file.path == card) { c.notice("Delete: files on the card only"); return true; }
    if (fs::path(file.path).parent_path().string() == card) { c.notice("Delete: not the card's folders"); return true; }
    // In Melodee's folder only what is in its Samples folder: the samples are the user's, the rest Melodee's.
    if (within(file.path, (fs::path(card) / "FoundOS").string()) && (!within(file.path, samples) || file.path == samples)) {
        c.notice("Delete: not in Found OS folder");
        return true;
    }
    const int hold = sample_hold(c, file.path);
    if (hold == 1) { c.notice("In use by this project"); return true; }
    const bool program = !file.folder && !owned_folder(file.path).empty();
    ask_delete(c, file.path, name, file.folder && !file.presets ? DeleteWhat::Folder : program ? DeleteWhat::Program : DeleteWhat::File, hold == 2);
    return true;
}

bool plugins_erase(Context& c) {
    if (!c.plugins || !c.library) return false;
    const auto view = c.plugins->view();
    if (view.files.empty()) return false;
    const auto& file = view.files[std::min<size_t>(c.ui.plugins_cursor, view.files.size() - 1)];
    if (view.root.empty() || !within(file.path, view.root) || file.path == view.root) { c.notice("Delete: card plug-ins only"); return true; }
    if (file.path == view.folder) { c.notice("Delete: whole bundle only"); return true; } // a bundle's plug-ins, listed
    if (plugin_in_use(c, file.path)) { c.notice("In use by this project"); return true; }
    ask_delete(c, file.path, file.name.empty() ? fs::path(file.path).filename().string() : file.name,
               file.folder ? DeleteWhat::PluginFolder : DeleteWhat::Plugin);
    return true;
}

void delete_asked(Context& c) {
    if (!c.library || c.delete_path.empty()) return;
    const auto what = DeleteWhat(c.ui.ask_target);
    const bool plugin = what == DeleteWhat::Plugin || what == DeleteWhat::PluginFolder;
    // Asked again here: the project may have taken it up since the question. Found OS 0.10.35: held by undo alone and
    // asked so, undo is cleared and the slot freed first.
    if (plugin ? plugin_in_use(c, c.delete_path) : sample_in_use(c, c.delete_path)) {
        const int hold = plugin ? 1 : sample_hold(c, c.delete_path);
        if (hold == 1 || (hold == 2 && !c.ui.delete_undo)) { c.notice("In use by this project"); c.delete_path.clear(); return; }
        if (hold == 2) {
            c.close_gesture();
            c.edits.clear();
            c.free_unused_samples();
            c.dirty = true;
        }
    }
    c.ui.delete_undo = false;
    if (!plugin) { c.stop_preview(); c.library->preview({}); } // what was heard of it stops
    c.library->remove(c.delete_path);
    c.delete_path.clear();
}

void delete_tick(Context& c) {
    if (!c.library || !c.plugins) return;
    const unsigned done = c.library->removals();
    if (done == c.removals_seen) return;
    c.removals_seen = done;
    if (c.ui.page == PageId::Plugins) c.plugins->browse(c.plugins->view().folder); // its rows, without what went
}

} // namespace melodee
