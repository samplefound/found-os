// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/shell/ask.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/context.h"
#include "melodee/shell/delete_jobs.h"
#include "melodee/shell/looper_jobs.h"
#include "melodee/plugin/plugin_rack.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/step_edit.h"
#include "melodee/shell/track_copy.h"

namespace melodee {

void ask(Context& c, UiState::Ask kind, int target) {
    c.ui.ask = kind;
    c.ui.ask_target = target;
    c.ui.ask_pick = 0; // the wheel starts on CANCEL
}

bool ask_button(Context& c, SurfaceButton button) {
    using B = SurfaceButton;
    auto& ui = c.ui;
    if (ui.ask == UiState::Ask::None) return false;
    if (button == B::Play || button == B::Stop) return false; // the transport still answers
    if (button == B::WheelPush) button = ui.ask_pick == 2 ? B::TopRight : B::TopLeft; // the key the wheel highlights
    if (button == B::TopLeft) { // Cancel
        if (ui.ask == UiState::Ask::Rechop) c.chop_pending = nullptr; // the slices stay as they are
        if (ui.ask == UiState::Ask::ReplacePreset) { ui.ask = UiState::Ask::None; c.preset_ask_answered(false); return true; } // the name back
        ui.ask = UiState::Ask::None;
        return true;
    }
    if (button == B::TopMiddle && ui.ask == UiState::Ask::NewProject) { // KIT: a new project with the factory kit on track 1
        ui.ask = UiState::Ask::None;
        c.open_new_project_sheet(true); // Found OS 0.10: its tempo, key and scale first
        return true;
    }
    if (button != B::TopRight) return true;                                  // the rest wait
    auto kind = ui.ask;
    ui.ask = UiState::Ask::None;                                              // Do it
    if (kind == UiState::Ask::EraseKeyEvents) erase_key_events(c, int(ui.ask_target));
    else if (kind == UiState::Ask::EraseLane) c.clear_lane(int(ui.ask_target));
    else if (kind == UiState::Ask::ResetSettings) c.reset_settings();
    else if (kind == UiState::Ask::NewProject) c.open_new_project_sheet(false); // Found OS 0.10: its tempo, key and scale first
    else if (kind == UiState::Ask::ClearLoop) { looper_do(c, looper::Do::Clear, unsigned(ui.ask_target)); c.notice("L" + std::to_string(ui.ask_target + 1) + " cleared"); }
    else if (kind == UiState::Ask::LooperOff) set_looper(c, false);
    else if (kind == UiState::Ask::ClearPattern) { // the MENU's CLEAR NOTES: the selected track's notes in sequence n
        unsigned n = unsigned(ui.ask_target) % pattern_count;
        c.edit_pattern(ui.track, n, "Clear notes", [&] { c.clear_pattern(ui.track, n); });
        c.notice("Track " + std::to_string(ui.track % track_count + 1) + " cleared in SEQ " + std::to_string(n + 1));
    } else if (kind == UiState::Ask::ErasePunches) c.erase_punches(); // Erase + KEEP on Pad FX (pad-fx C)
    else if (kind == UiState::Ask::ClearTrack) clear_track(c, unsigned(ui.ask_target)); // Pad Bank held + Erase + pad
    else if (kind == UiState::Ask::DeleteFile) delete_asked(c);    // shell/delete_jobs.h: Erase in a browser
    else if (kind == UiState::Ask::CopySequence) c.copy_scene_now(c.project.scene % pattern_count, unsigned(ui.ask_target)); // Found OS 0.10
    else if (kind == UiState::Ask::ClearSequence) c.clear_scene_now(unsigned(ui.ask_target));
    else if (kind == UiState::Ask::ReplacePlugin && c.plugins) { // the picker's row asked about, picked again
        auto view = c.plugins->view();
        if (unsigned(ui.ask_target) < view.files.size()) { ui.plugin_replace = true; c.choose_plugin(view.files[size_t(ui.ask_target)]); }
        ui.plugin_replace = false;
    }
    else if (kind == UiState::Ask::ReplacePreset) c.preset_ask_answered(true); // Found OS 0.10.43: over the file of that name
    else if (kind == UiState::Ask::Rechop) { // issue 24 (3b): the change asked about, and no more asking this visit
        ui.chop_rechop_ok = true;
        auto change = std::move(c.chop_pending);
        c.chop_pending = nullptr;
        if (change) change();
    }
    else if (kind == UiState::Ask::Unfreeze) { // freeze plan F2c: live again at once; its prints stay for the next freeze
        unsigned t = unsigned(ui.ask_target) % track_count;
        bool thaw = c.deep(t) && !((c.deep_hold >> t) & 1); // freeze plan F2d: its plug-ins load first
        c.unfreeze(t);
        c.notice(thaw ? "Thawing track " + std::to_string(t + 1) : "Track " + std::to_string(t + 1) + " live");
    }
    return true;
}

std::string ask_title(const Project& project, const UiState& ui) {
    const auto& t = project.tracks[ui.track % track_count];
    switch (ui.ask) {
    case UiState::Ask::EraseKeyEvents: return "Erase " + key_label(t, int(ui.ask_target)) + " events?";
    case UiState::Ask::EraseLane: return "Erase " + lane_name(t, int(ui.ask_target), &project) + " motion?";
    case UiState::Ask::ResetSettings: return "Reset factory settings?";
    case UiState::Ask::NewProject: return "New project?";
    case UiState::Ask::TakeCardBack: return "Eject anyway?";
    case UiState::Ask::ClearLoop: return "Clear L" + std::to_string(ui.ask_target + 1) + "?";
    case UiState::Ask::LooperOff: return "Turn the Looper off?";
    case UiState::Ask::ClearPattern: return "Clear track " + std::to_string(ui.track % track_count + 1) + " in SEQ " + std::to_string(ui.ask_target % pattern_count + 1) + "?";
    case UiState::Ask::ErasePunches: return "Erase kept punches?";
    case UiState::Ask::ClearTrack: return "Clear track " + std::to_string(ui.ask_target % track_count + 1) + "?";
    case UiState::Ask::InstallUpdate: return ""; // Found OS: Melodee's updater is gone (shell/update.h)
    case UiState::Ask::Unfreeze: return "Unfreeze track " + std::to_string(ui.ask_target % track_count + 1) + "?";
    case UiState::Ask::DeleteFile: return std::string("Delete ") + ui.ask_name.data() + "?";
    case UiState::Ask::ReplacePlugin: return std::string("Replace ") + ui.ask_name.data() + "?";
    case UiState::Ask::Rechop: return std::string("Rechop ") + (ui.chop_sample < sample_slots ? project.samples[ui.chop_sample].name : "") + "?";
    case UiState::Ask::CopySequence: return "Copy SEQ " + std::to_string(project.scene % pattern_count + 1) + " to SEQ " + std::to_string(ui.ask_target % pattern_count + 1) + "?";
    case UiState::Ask::ClearSequence: return "Clear SEQ " + std::to_string(ui.ask_target % pattern_count + 1) + "?";
    case UiState::Ask::ReplacePreset: return std::string("Replace ") + ui.ask_name.data() + "?";
    default: return {};
    }
}

std::string ask_detail(const Project& project, const UiState& ui, const Pattern& pattern) {
    const auto& t = project.tracks[ui.track % track_count];
    std::string where = " in SEQ " + std::to_string(t.pattern % pattern_count + 1); // Found OS 0.10: the track's part of it
    unsigned count = 0;
    if (ui.ask == UiState::Ask::EraseKeyEvents) {
        for (const auto& e : pattern.events) count += e.key == ui.ask_target;
        return std::to_string(count) + (count == 1 ? " event" : " events") + where + " go.";
    }
    if (ui.ask == UiState::Ask::EraseLane) {
        count = pattern.lane_points(lane_param(int(ui.ask_target)), lane_pad(int(ui.ask_target)));
        return std::to_string(count) + (count == 1 ? " move" : " moves") + where + " go.";
    }
    if (ui.ask == UiState::Ask::ErasePunches) {
        count = unsigned(pattern.punches.size());
        return std::to_string(count) + (count == 1 ? " punch" : " punches") + where + " go.";
    }
    if (ui.ask == UiState::Ask::ResetSettings) return "Every setting as Found OS comes; projects stay.";
    if (ui.ask == UiState::Ask::TakeCardBack) return "What the computer was writing may be lost.";
    if (ui.ask == UiState::Ask::ClearLoop) return "Its audio and its undo go.";
    if (ui.ask == UiState::Ask::LooperOff) return "Every loop goes, and L1-L4 with them.";
    if (ui.ask == UiState::Ask::ClearPattern) return "Its notes and motion go; Shift + Minus brings them back.";
    if (ui.ask == UiState::Ask::ClearTrack) return "Its sound and notes go; Shift + Minus brings them back.";
    if (ui.ask == UiState::Ask::Unfreeze) return "Its sound plays live again; prints stay until what made them changes.";
    if (ui.ask == UiState::Ask::CopySequence) return "What it holds is replaced; Shift + Minus brings it back.";
    if (ui.ask == UiState::Ask::ClearSequence) return "Every track's notes in it go; Shift + Minus brings them back.";
    if (ui.ask == UiState::Ask::DeleteFile) return ui.delete_undo ? "Only undo holds it: undo is cleared, then it goes." : "It goes from the card. Undo can't bring it back.";
    if (ui.ask == UiState::Ask::ReplacePlugin) return "Its sound and settings go. Undo brings them back.";
    if (ui.ask == UiState::Ask::ReplacePreset) return "The saved preset takes this sound. Undo can't bring the old one back.";
    if (ui.ask == UiState::Ask::Rechop)
        return std::to_string(ui.ask_target) + (ui.ask_target == 1 ? " slice hit changes" : " slice hits change") + " sound. Undo brings them back.";
    if (ui.ask == UiState::Ask::NewProject)
        return ui.ask_target == 1 ? "Changes are saved first." : ui.ask_target == 2 || ui.ask_target == 3 ? "Unsaved changes are lost." : "The open project closes.";
    return {};
}

} // namespace melodee
