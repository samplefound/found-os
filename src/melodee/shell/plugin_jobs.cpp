// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// Plug-ins on the MIDI thread (docs/MELODEE.md, Plug-ins): the PLUG-INS picker
// opened for a PLUGIN track's instrument or for a chain's slot, Push on a
// plug-in there, PRESETS (its programs) and a pick there, the cards of the
// plug-in in view, and the rack kept in step with the project
// (plugin/plugin_rack.h does the loading on its own thread).
//
// A plug-in is an entry of Project::plugins: its path on the card. A PLUGIN
// track names its entry; a Plugin effect names it in its first parameter. A
// track or slot that already has one keeps its entry for the new plug-in; a
// new one takes an entry nothing uses. The rack loads what is used and lets go
// of the rest, so undo, a project switch or a removed effect need nothing more.
#include "melodee/shell/mixer_channels.h"
#include "melodee/shell/context.h"
#include "melodee/shell/ask.h"
#include "melodee/shell/delete_jobs.h"
#include "melodee/engine/effect_info.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/scales.h"
#include "melodee/plugin/plugin_files.h"
#include "melodee/plugin/plugin_rack.h"
#include "melodee/plugin/preset_rows.h"
#include "melodee/plugin/user_presets.h"
#include "melodee/shell/instrument_swap.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/screen_view.h"
#include "melodee/shell/stage_map.h"
#include "melodee/shell/features.h"
#include "melodee/shell/track_copy.h"
#include "melodee/ui/tokens.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

namespace melodee {
using Type = Command::Type;

namespace {
// An entry for a new plug-in: one never set first, else one nothing uses now.
int free_entry(const Project& project) {
    for (unsigned e = 0; e < max_plugins; ++e) if (!project.plugins[e].used()) return int(e);
    for (unsigned e = 0; e < max_plugins; ++e) if (!plugin_used_by(project, e)) return int(e);
    return -1;
}

} // namespace

// One instance plays one place: a track copy (or a copied chain) leaves two users on an entry, and the second and
// after each get an entry of their own with the same plug-in and its state as it is now.
void Context::split_shared_plugins() {
    std::array<bool, max_plugins> seen {};
    auto claim = [&](unsigned entry) -> int { // -1: keep it; else the entry to move to
        if (entry >= max_plugins) return -1;
        if (!seen[entry]) { seen[entry] = true; return -1; }
        int copy = free_entry(project);
        if (copy < 0 || seen[size_t(copy)]) return -1; // none free: it stays shared (and is heard twice)
        project.plugins[size_t(copy)] = project.plugins[entry];
        seen[size_t(copy)] = true;
        if (plugins) plugins->clone(entry, unsigned(copy));
        return copy;
    };
    for (unsigned t = 0; t < track_count; ++t) {
        auto& tr = project.tracks[t];
        if (tr.engine != EngineKind::Plugin) continue;
        int copy = claim(tr.plugin);
        if (copy < 0) continue;
        tr.plugin = uint8_t(copy);
        send({Type::TrackPlugin, uint8_t(t), 0, 0, int16_t(copy)});
    }
    for (unsigned n = 0; n < mix_chain_count; ++n) // every chain but the kit pads' (no plug-ins there)
        for (unsigned k = 0; k < project.chain(n).size; ++k) {
            const auto& s = project.chain(n).slots[k];
            if (s.kind != plugin_effect_kind) continue;
            int copy = claim(unsigned(s.params[0]));
            if (copy >= 0) set_effect_param(n, k, 0, copy);
        }
}

void Context::open_plugin_picker(UiState::PluginTarget target, unsigned chain, unsigned slot) {
    if (!plugins) { notice("Plug-ins are not available"); return; }
    ui.plugin_target = target;
    ui.plugin_chain = uint8_t(chain);
    ui.plugin_slot = uint8_t(slot);
    ui.plugin_back = target == UiState::PluginTarget::Instrument ? PageId::Stage : ui.page; // an instrument: Stage's B1 EDIT once loaded
    plugins->browse(plugins->view().folder); // where the picker was left, listed afresh, on the row it was on
    if (ui.page != PageId::Plugins) ui.plugin_from = ui.page;
    open(PageId::Plugins);
}

void Context::choose_plugin(const PluginFile& file) {
    if (!plugins) return;
    if (file.folder || file.several()) { plugins->browse(file.path); ui.plugins_cursor = 0; return; } // a folder, or a bundle's plug-ins
    if (!file.loadable()) { notice(file.why.empty() ? "Not a plug-in for this MPC" : file.why); return; }
    bool instrument = ui.plugin_target == UiState::PluginTarget::Instrument;
    if (instrument && file.instrument == 0) { notice(file.name + " is an effect"); return; }
    if (!instrument && file.instrument == 1) { notice(file.name + " is an instrument"); return; }
    if (file.path.size() + 1 > plugin_path_length) { notice("Its path is too long"); return; }

    int entry = -1;
    unsigned n = ui.plugin_chain, k = ui.plugin_slot;
    if (instrument) {
        const auto& t = track();
        if (t.engine == EngineKind::Plugin && t.plugin < max_plugins) entry = t.plugin;
    } else {
        if (n >= mix_chain_count || k >= project.chain(n).size) return;
        const auto& s = project.chain(n).slots[k];
        if (s.kind == plugin_effect_kind && unsigned(s.params[0]) < max_plugins) entry = s.params[0];
    }
    bool replace_asked = ui.plugin_replace;
    ui.plugin_replace = false;
    if (entry >= 0 && project.plugins[size_t(entry)].used() && !replace_asked
        && !(file.path == project.plugins[size_t(entry)].path && file.id == project.plugins[size_t(entry)].id)) {
        // Another plug-in over one in use: its sound and settings go (undo brings them back); ask first
        std::snprintf(ui.ask_name.data(), ui.ask_name.size(), "%s", project.plugins[size_t(entry)].name);
        ask(*this, UiState::Ask::ReplacePlugin, int(ui.plugins_cursor));
        return;
    }
    if (entry < 0) entry = free_entry(project);
    if (entry < 0) { notice("Every plug-in entry is in use"); return; }

    close_gesture();
    // An empty track turned PLUGIN: one undo step, as the carousel's KIT and MIDI ("New track"; shell/new_track.h).
    std::unique_ptr<Edit> made;
    if (instrument && !track().used()) {
        made = std::make_unique<Edit>(begin_edit("New track", ui.track, -1, false));
        made->motion_before.reset();
        made->track_before = std::make_unique<TrackState>(track_state(*this, ui.track));
    }
    auto& ref = project.plugins[size_t(entry)];
    bool same = file.path == ref.path && file.id == ref.id;
    // Found OS 0.10.32 (shell/instrument_swap.h): a keygroup track made a plug-in track in place, from the Samples
    // browser's SHIFT + B2 PLUG-IN. Its notes, name, strip, effects and layout stay; one undo step brings it back.
    if (!made && instrument && track().used() && track().engine != EngineKind::Plugin) {
        made = std::make_unique<Edit>(begin_edit(swap_to_plugin_what, ui.track, -1, false));
        made->motion_before.reset();
        made->track_before = std::make_unique<TrackState>(track_state(*this, ui.track));
        made->plugin = std::make_unique<PluginSwap>();
        made->plugin->entry = uint8_t(entry);
        made->plugin->before = ref; // an entry nothing plays (free_entry)
        made->plugin->state_before = plugins->state(unsigned(entry));
    }
    // Another plug-in over one in use: one undo step, the old plug-in back with its state (swap_plugin); on a
    // track, its name and pads too.
    if (!made && !same && ref.used()) {
        made = std::make_unique<Edit>(begin_edit((std::string("Replace ") + ref.name).c_str(), ui.track, -1, false));
        made->motion_before.reset();
        made->plugin = std::make_unique<PluginSwap>();
        made->plugin->entry = uint8_t(entry);
        made->plugin->before = ref;
        made->plugin->state_before = plugins->state(unsigned(entry));
        if (instrument) made->track_before = std::make_unique<TrackState>(track_state(*this, ui.track));
    }
    std::snprintf(ref.path, plugin_path_length, "%s", file.path.c_str());
    std::snprintf(ref.name, sizeof(ref.name), "%s", file.name.c_str());
    ref.id = file.id;
    if (!same) ref.preset[0] = 0; // another plug-in: none of its presets picked yet
    if (same) plugins->reload(unsigned(entry)); // picked again: opened afresh (after it failed or stopped working)
    if (instrument) {
        unsigned t = ui.track % track_count;
        auto& tr = project.tracks[t];
        tr.plugin = uint8_t(entry);
        send({Type::TrackPlugin, uint8_t(t), 0, 0, int16_t(entry)});
        if (tr.engine != EngineKind::Plugin) {
            const bool was_keygroup = tr.engine == EngineKind::Keygroup;
            load_sound(t, EngineKind::Plugin, 0);
            if (was_keygroup) { // Found OS 0.10.32: its instrument goes with it (undo brings it back)
                const Track fresh;
                tr.pads = fresh.pads; tr.zone_trims = fresh.zone_trims; tr.last_pad = 0;
            }
        }
        // Found OS 0.8.6: no Drums on a plug-in track (model/scales.h layout_choices()), a drum machine's (8W8, 9W9...)
        // either, which Melodee put on Drums when it was picked; one that was on Drums opens on Scale.
        if (tr.layout == PadLayout::Drums) tr.layout = PadLayout::Scale;
        std::string name = file.name;
        std::transform(name.begin(), name.end(), name.begin(), [](unsigned char ch) { return char(std::toupper(ch)); });
        tr.name_from(name.c_str());
        if (made) {
            if (!made->plugin) stage_go(ui, 0, 0); // a new track: B1, its INFO (Found OS), as a new keygroup's
            made->track_after = std::make_unique<TrackState>(track_state(*this, t));
        }
    } else {
        unsigned count = project.chain(n).count();
        if (k > count) k = count;
        if (project.chain(n).slots[k].kind != plugin_effect_kind) set_effect(n, k, EffectKind::Plugin);
        set_effect_param(n, k, 0, entry);
        ui.fx_cursor[UiState::cursor_of(n)] = uint8_t(k);
        ui.fx_row[UiState::cursor_of(n)] = 0;
    }
    if (made) {
        if (made->plugin) made->plugin->after = ref;
        edits.push(std::move(*made));
    }
    ui.plugin_row[size_t(entry)] = 0;
    dirty = true;
    plugins->sync(project, plugins_asleep());
    notice("Loading " + file.name);
    if (instrument && ui.plugin_back == PageId::Stage) stage_go(ui, EngineKind::Plugin, StageKind::PluginEdit); // its parameters
    open(ui.plugin_back);
    if (!instrument) picker_done(); // from the mixer's plus: back there
}

void Context::swap_plugin(Edit& e, bool after) {
    if (!e.plugin) return;
    auto& swap = *e.plugin;
    const unsigned entry = swap.entry % max_plugins;
    if (plugins) (after ? swap.state_before : swap.state_after) = plugins->state(entry); // the side left, as heard now
    project.plugins[entry] = after ? swap.after : swap.before;
    ui.plugin_row[entry] = 0;
    dirty = true;
    if (!plugins) return;
    plugins->restore(entry, after ? swap.state_after : swap.state_before);
    plugins->sync(project, plugins_asleep());
}

void Context::set_plugin_param(int32_t id, int value) {
    if (!plugins) return;
    unsigned entry = plugin_binding_entry(id), shown = plugin_binding_shown(id);
    auto& panel = ui.plugin_panel;
    if (plugin_binding_indexed(id)) { // a companion screen's own edit (plugin/companion_screen.h), by its index
        plugins->set_param_index(entry, plugins->live_generation(entry), int(shown - plugin_index_slot), value);
        dirty = true; // K1-K3's cards read it back at the panel's next tick
        return;
    }
    if (shown >= plugin_screen_slot) { // one of the three its own screen names
        unsigned k = shown - plugin_screen_slot;
        plugins->set_screen_param(entry, k, value);
        if (panel.entry == entry && panel.screen && k < 3) panel.params[k].value = int16_t(std::clamp(value, 0, plugin_param_max));
        dirty = true;
        return;
    }
    plugins->set_param(entry, shown, value);
    if (panel.entry == entry && !panel.screen)
        for (unsigned k = 0; k < 3; ++k)
            if (panel.row * 3u + k == shown) panel.params[k].value = int16_t(std::clamp(value, 0, plugin_param_max));
    dirty = true;
}

namespace {
std::string presets_folder(const UiState& ui) { return std::string(ui.presets_folder.data()); }
void set_presets_folder(UiState& ui, const std::string& folder) {
    ui.presets_folder.fill(0);
    folder.copy(ui.presets_folder.data(), ui.presets_folder.size() - 1);
}
} // namespace

// PRESETS opens where the preset picked last is: its folder, its row (plugin/preset_rows.h).
void Context::toggle_plugin_transport(unsigned entry) {
    if (entry >= max_plugins || !project.plugins[entry].used()) return;
    auto& ref = project.plugins[entry];
    ref.transport = !ref.transport;
    dirty = true;
    if (plugins) plugins->sync(project, plugins_asleep()); // heard from the next block
}

void Context::open_plugin_presets(unsigned entry) {
    if (!plugins || entry >= max_plugins) return;
    plugins->refresh_presets(entry); // Found OS 0.10.43: U- presets as the card has them now (one renamed on a computer)
    if (ui.preset_due && ui.presets_entry == entry) { // Stage's turn still to load: now, as the cursor means a row here
        ui.preset_due = 0;
        choose_plugin_program(ui.presets_cursor);
    }
    auto programs = plugins->programs(entry);
    if (programs.list.empty()) { notice(programs.finding ? "Looking for presets" : "No presets in this plug-in"); return; }
    auto place = preset_place(programs.list, programs.current);
    ui.presets_entry = uint8_t(entry);
    ui.presets_back = ui.page;
    set_presets_folder(ui, place.folder);
    ui.presets_cursor = uint16_t(place.row);
    open(PageId::PluginPresets);
}

void Context::choose_plugin_program(int index) {
    if (!plugins) return;
    auto programs = plugins->programs(ui.presets_entry);
    if (index < 0 || size_t(index) >= programs.list.size()) return;
    const auto& picked = programs.list[size_t(index)];
    plugins->select_program(ui.presets_entry, picked.index);
    if (ui.presets_entry < max_plugins) // its name kept with the project, shown again when it is opened
        std::snprintf(project.plugins[ui.presets_entry].preset, sizeof(project.plugins[0].preset), "%s", program_key(picked).c_str());
    dirty = true; // the plug-in's state, saved with the project, now holds it
}

void Context::push_plugin_preset() {
    if (!plugins) return;
    auto programs = plugins->programs(ui.presets_entry);
    auto inside = presets_folder(ui);
    auto rows = preset_rows(programs.list, inside, programs.current);
    if (rows.empty()) return;
    const auto& row = rows[std::min<size_t>(ui.presets_cursor, rows.size() - 1)];
    if (!row.folder) { choose_plugin_program(int(row.at)); return; }
    std::string into = inside.empty() ? row.name : inside + "/" + row.name;
    if (into.size() >= ui.presets_folder.size()) { notice("Folder name too long"); return; }
    set_presets_folder(ui, into);
    ui.presets_cursor = 0;
    if (!row.current) return;
    auto in = preset_rows(programs.list, into, programs.current); // the preset picked last is in here: open on it
    for (size_t n = 0; n < in.size(); ++n)
        if (in[n].current) { ui.presets_cursor = uint16_t(n); break; }
}

void Context::back_plugin_presets() {
    auto inside = presets_folder(ui);
    if (inside.empty() || !plugins) { open(ui.presets_back); return; }
    auto programs = plugins->programs(ui.presets_entry);
    ui.presets_cursor = uint16_t(preset_row_of_folder(programs.list, inside, programs.current));
    set_presets_folder(ui, preset_folder_up(inside));
}

void Context::pick_plugin_program(unsigned entry, int program) {
    if (!plugins || entry >= max_plugins) return;
    const auto programs = plugins->programs(entry);
    for (const auto& p : programs.list) {
        if (p.index != program) continue;
        plugins->select_program(entry, p.index);
        std::snprintf(project.plugins[entry].preset, sizeof(project.plugins[0].preset), "%s", program_key(p).c_str());
        dirty = true;
        return;
    }
}

// Found OS 0.10.43: a plug-in track's sound saved as a U- preset (plugin/user_presets.h), SHIFT + SAMPLE SELECT
// (Worn PK, 2026-12-18: "agree - use the shift command Save Sample"). The plug-in's whole state, nothing of the
// track's: not its name, volume or effects (Claude's call, open to his review; a template track's name is a stem's).
// The Name sheet starts on the preset picked last, a U- one's own name, else the track's name (Claude's call).
void Context::save_plugin_preset() {
    const auto& t = track();
    if (!plugins || t.engine != EngineKind::Plugin || t.plugin >= max_plugins) return;
    if (plugins->asleep(t.plugin)) { notice("Save Preset: unfreeze it first"); return; } // deep-frozen: its plug-in let go
    if (plugins->status(t.plugin) != PluginStatus::Ready) { notice("Save Preset: plug-in not open"); return; }
    if (!plugins->has_card()) { notice("Save Preset: no card"); return; } // said before a name is typed, not after
    plugins->refresh_presets(t.plugin); // the names on the card now, for the question on SAVE
    const std::string picked = project.plugins[t.plugin].preset;
    const auto listed = plugins->programs(t.plugin);
    std::string start = program_keyed(listed.list, picked) >= 0 ? user_preset_start(picked) : std::string(); // one that failed to load is gone
    if (user_preset_stem(start).empty()) start = std::string(t.name, strnlen(t.name, sizeof(t.name)));
    open_name(NameTarget::PluginPreset, start, user_preset_name_most, false);
}

// A name the plug-in's folder has already (case ignored, as the card sees it) is asked about first, never replaced
// without a word.
void Context::save_preset_named(const std::string& name) {
    const auto& t = track();
    if (!plugins || t.engine != EngineKind::Plugin || t.plugin >= max_plugins) return;
    if (user_preset_stem(name).empty()) { notice("Name it with a letter or number"); return; }
    if (plugins->preset_taken(t.plugin, name)) {
        preset_pending = name;
        preset_pending_entry = t.plugin;
        std::snprintf(ui.ask_name.data(), ui.ask_name.size(), "%s", user_preset_row(name).c_str());
        ask(*this, UiState::Ask::ReplacePreset, int(t.plugin));
        return;
    }
    plugins->save_preset(t.plugin, name, false);
}

// B3 REPLACE saves over it; CANCEL puts the name back on the sheet to change (Claude's call, open to review: names are
// slow to type on the pads).
void Context::preset_ask_answered(bool replace) {
    const std::string name = preset_pending;
    const uint8_t entry = preset_pending_entry;
    preset_pending.clear();
    preset_pending_entry = no_plugin;
    if (!plugins || entry >= max_plugins) return;
    if (replace) { plugins->save_preset(entry, name, true); return; }
    if (track().engine == EngineKind::Plugin && track().plugin == entry) open_name(NameTarget::PluginPreset, name, user_preset_name_most, false);
}

// Each save's outcome said; a saved one is the preset playing, so its row is kept with the project as a pick is.
void Context::presets_saved_tick() {
    PluginRack::PresetSaved saved;
    while (plugins->take_preset_saved(saved)) {
        // A U- save names the preset playing; a cart load changes what plays, so the project is saved (Autosave) even when
        // the cart's voice 1 has no name, and the name playing is that voice's (blank: none checked on PRESETS).
        if (saved.ok && saved.entry < max_plugins && (saved.sound || !saved.key.empty()) && saved.generation == plugins->live_generation(saved.entry)) {
            std::snprintf(project.plugins[saved.entry].preset, sizeof(project.plugins[0].preset), "%s", saved.key.c_str());
            dirty = true;
        }
        if (!saved.message.empty()) notice(saved.message);
    }
}

// Found OS 0.10.44: CARTS on a plug-in track's Stage (plugin/carts.h), its rows as PRESETS' (plugin/preset_rows.h).
namespace {
std::string carts_folder(const UiState& ui) { return std::string(ui.carts_folder.data()); }
void set_carts_folder(UiState& ui, const std::string& folder) {
    ui.carts_folder.fill(0);
    folder.copy(ui.carts_folder.data(), ui.carts_folder.size() - 1);
}
bool on_carts(const Context& c) {
    const auto& t = c.project.tracks[c.ui.track % track_count];
    return c.ui.page == PageId::Stage && t.engine == EngineKind::Plugin && t.plugin < max_plugins
           && stage_page_now(c.ui, t, stage_skip(c.project, c.ui, t)).kind == StageKind::PluginCarts;
}
} // namespace

uint16_t carts_place(const Context& c) {
    return uint16_t(1 + c.ui.track % track_count + track_count * c.project.tracks[c.ui.track % track_count].plugin);
}

namespace {
void place_carts(Context& c) { // on the cart loaded last, in its folder (the top: none)
    const auto carts = c.plugins->carts(c.project.tracks[c.ui.track % track_count].plugin);
    const auto place = preset_place(carts.list, carts.current);
    set_carts_folder(c.ui, place.folder);
    c.ui.carts_cursor = uint16_t(place.row);
}
} // namespace

void Context::carts_arrive() {
    const auto& t = track();
    if (!plugins || t.engine != EngineKind::Plugin || t.plugin >= max_plugins) return;
    ui.carts_at = carts_place(*this);
    carts_read_asked = plugins->carts_reads();
    carts_place_due = true;
    plugins->refresh_carts(t.plugin); // the user's carts as the card has them now
    place_carts(*this);               // by the list as it was; again once the reread lands (carts_seen())
}

// CARTS come to however it was reached (B2, SAMPLE held + B2, back to Stage, another track, another plug-in): once its
// plug-in is open, it opens on the cart loaded last and the card is read again, once each time; when that reread
// lands, the cursor is placed again (a cart added ahead of it moves its row). Each tick, and before the keys act.
void Context::carts_seen() {
    if (!plugins || !on_carts(*this)) { ui.carts_at = 0; carts_place_due = false; return; }
    const auto& t = track();
    if (ui.carts_at != carts_place(*this)) {
        if (ui.plugin_panel.entry == t.plugin && ui.plugin_panel.status == PluginStatus::Ready) carts_arrive();
        return;
    }
    if (carts_place_due && plugins->carts_reads() != carts_read_asked) {
        carts_place_due = false;
        place_carts(*this);
    }
}

void Context::cart_turn(int delta) {
    carts_seen();
    carts_place_due = false; // moved by hand: left where it is
    const auto& t = track();
    if (!plugins || t.plugin >= max_plugins) return;
    const auto carts = plugins->carts(t.plugin);
    const size_t count = preset_rows(carts.list, carts_folder(ui), carts.current).size();
    ui.carts_cursor = uint16_t(std::clamp<int>(ui.carts_cursor + delta, 0, std::max(int(count) - 1, 0)));
}

void Context::cart_push() {
    carts_seen();
    carts_place_due = false;
    const auto& t = track();
    if (!plugins || t.plugin >= max_plugins) return;
    const auto carts = plugins->carts(t.plugin);
    const auto inside = carts_folder(ui);
    const auto rows = preset_rows(carts.list, inside, carts.current);
    if (rows.empty()) { // nothing listed: a deep-frozen track (its plug-in let go) asks to unfreeze, as a cart would
        frozen_edit(UndoScope {UndoScope::Kind::Sound, uint8_t(ui.track % track_count), 0});
        return;
    }
    const auto& row = rows[std::min<size_t>(ui.carts_cursor, rows.size() - 1)];
    if (!row.folder) { // what plays is cut, no undo; a frozen track asks first, as a PRESETS pick does (freeze plan F2c)
        if (frozen_edit(UndoScope {UndoScope::Kind::Sound, uint8_t(ui.track % track_count), 0})) return;
        plugins->load_cart(t.plugin, carts.list[row.at].index);
        return;
    }
    const std::string into = inside.empty() ? row.name : inside + "/" + row.name;
    if (into.size() >= ui.carts_folder.size()) { notice("Folder name too long"); return; }
    set_carts_folder(ui, into);
    ui.carts_cursor = 0;
    const auto in = preset_rows(carts.list, into, carts.current); // the cart that plays is in here: open on it
    for (size_t n = 0; n < in.size(); ++n) if (in[n].current) { ui.carts_cursor = uint16_t(n); break; }
}

bool Context::carts_up() {
    if (!plugins || !on_carts(*this)) return false;
    carts_seen();
    carts_place_due = false;
    const auto inside = carts_folder(ui);
    if (inside.empty()) return false; // at the top: Back, as anywhere
    const auto carts = plugins->carts(track().plugin);
    ui.carts_cursor = uint16_t(preset_row_of_folder(carts.list, inside, carts.current));
    set_carts_folder(ui, preset_folder_up(inside));
    return true;
}

// Companion screens (plugin/companion_screen.h) ask; the shell makes the change as a pot turn on the plug-in's card
// makes it (apply(): a frozen track's question, one undo step per control) or as PRESETS picks a program. One asked of
// a plug-in replaced since is dropped. And why a screen stopped, said once.
void Context::companion_requests() {
    static std::vector<ScreenRequest> asked; // the MIDI thread's, its room kept
    asked.clear();
    plugins->take_screen_requests(asked);
    for (const auto& r : asked) {
        if (r.entry >= max_plugins || r.generation != plugins->live_generation(r.entry)) continue;
        if (r.program) { pick_plugin_program(r.entry, r.index); continue; }
        if (r.index < 0 || unsigned(r.index) >= plugin_screen_slot - plugin_index_slot) continue;
        Binding b {Binding::Kind::PluginParam, plugin_binding(r.entry, plugin_index_slot + unsigned(r.index)), 0, plugin_param_max, 0};
        apply(b, int(std::lround(std::clamp(r.value, 0.0f, 1.0f) * plugin_param_max)));
    }
    if (const auto why = plugins->screen_notice(); !why.empty()) notice(why);
}

// An input on a plug-in's own screen: handed to it. False when the page in view is not one (the page's own job then).
bool Context::plugin_screen_input(ScreenKey key, int value) {
    const auto at = plugin_screen_place(project, ui);
    if (at.entry < 0 || !plugins || !ui.plugin_panel.screen) return false;
    plugins->screen_input(unsigned(at.entry), {key, int32_t(value), ui.shift});
    return true;
}

// MUTE or ERASE tapped on a plug-in's own page (not an effect's strip, where the chain's own jobs act): handed to it
// when its page takes that button (melodee_screen.h keys()), asked now rather than from the panel's last refresh.
bool Context::plugin_screen_key(ScreenKey key) {
    const auto at = plugin_screen_place(project, ui);
    if (at.entry < 0 || at.area != 0 || !plugins || !ui.plugin_panel.screen) return false;
    const uint8_t bit = key == ScreenKey::Mute ? screen_key_mute : key == ScreenKey::Erase ? screen_key_erase : 0;
    if (!bit || !(plugins->screen_keys(unsigned(at.entry)) & bit)) return false;
    plugins->screen_input(unsigned(at.entry), {key, 1, ui.shift});
    return true;
}

int Context::plugin_in_focus() const {
    const auto& t = project.tracks[ui.track % track_count];
    if (ui.page == PageId::PluginPresets && ui.presets_entry < max_plugins) return ui.presets_entry;
    if (ui.page == PageId::Stage && t.engine == EngineKind::Plugin && t.plugin < max_plugins) return t.plugin; // B1 PRESETS, EDIT
    const bool mixer_fx = mixer_fx_lit(ui) && channel_chain(mixer_strip(ui)) >= 0; // the mixer's FX block: its lit effect
    if ((fx_chain_page(ui.page) && !ui.picker_open) || mixer_fx) {
        unsigned n = mixer_fx ? unsigned(channel_chain(mixer_strip(ui))) : page_chain(project, ui), k = ui.fx_cursor[UiState::cursor_of(n)];
        const auto& chain = project.chain(n);
        if (k < chain.count() && chain.slots[k].kind == plugin_effect_kind && unsigned(chain.slots[k].params[0]) < max_plugins)
            return chain.slots[k].params[0];
    }
    return -1;
}

void Context::plugins_tick(uint32_t at) {
    if (!plugins) return;
    if (library) plugins->set_card(library->card()); // the card's top folder, as the sample library found it
    split_shared_plugins();
    plugins->sync(project, plugins_asleep());
    delete_tick(*this); // the picker listed again once a plug-in is deleted (shell/delete_jobs.h)
    // The web page installed or deleted a plug-in: an open picker lists again, its cursor on the plug-in it was on.
    if (plugins->card_changes() != plugin_card_seen) {
        plugin_card_seen = plugins->card_changes();
        if (ui.page == PageId::Plugins) {
            auto view = plugins->view();
            const PluginFile on = ui.plugins_cursor < view.files.size() ? view.files[ui.plugins_cursor] : PluginFile {};
            plugin_came_back = false;
            plugins->browse(view.folder, on.path, on.id);
        }
    }
    if (ui.page == PageId::Plugins && plugins->changes() != plugin_view_seen) { // the picker's rows, and where going up lands
        plugin_view_seen = plugins->changes();
        auto view = plugins->view();
        ui.plugins_count = uint16_t(view.files.size());
        if (view.came_from >= 0 && !plugin_came_back) { ui.plugins_cursor = uint16_t(view.came_from); plugin_came_back = true; }
        if (ui.plugins_cursor >= ui.plugins_count) ui.plugins_cursor = uint16_t(ui.plugins_count ? ui.plugins_count - 1 : 0);
    }
    { // A plug-in's own screen in view: what it is told, each tick, so a pot reaches its picture at once.
        ScreenView view;
        if (const auto at = plugin_screen_place(project, ui); at.entry >= 0) {
            view.entry = uint8_t(at.entry);
            view.area = at.area;
            view.shift = ui.shift;
            view.playing = host.playing();
            view.colour = ui::track_colour(ui.track).getARGB() & 0xffffffu;
            for (unsigned k = 0; k < 3; ++k) { view.pots[k] = ui.pots[k].position; view.live[k] = ui.pots[k].engaged ? 1 : 0; }
        }
        plugins->screen_view(view);
    }
    companion_requests();
    presets_saved_tick();
    // The cards' texts twenty times a second, and a plug-in just come into focus (Stage opened, another track) at once:
    // until it is read, CARTS can't tell whether it is there (shell/features.h).
    const int entry = plugin_in_focus();
    if (at - plugin_panel_at >= 50 || (entry >= 0 && ui.plugin_panel.entry != uint8_t(entry))) {
        plugin_panel_at = at;
        { // the selected track's drum voices, for Keys and the pad lights (loaded after the pick, so asked each time)
            const auto& t = track();
            if (t.engine == EngineKind::Plugin && drum_pads(t)) plugins->drum_voices(t.plugin, ui.drum_voices);
            else if (ui.drum_voices.entry != no_plugin) ui.drum_voices = DrumVoices {};
        }
        if (entry < 0) ui.plugin_panel = PluginPanel {};
        else {
            plugins->panel(unsigned(entry), ui.plugin_row[size_t(entry)], ui.plugin_panel);
            ui.plugin_row[size_t(entry)] = ui.plugin_panel.row; // clamped to its rows
        }
    }
    carts_seen();
}

} // namespace melodee
