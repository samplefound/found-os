// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#include "melodee/shell/instrument_swap.h"
#include "melodee/engine/engine_info.h"
#include "melodee/plugin/plugin_rack.h"
#include "melodee/shell/context.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/track_copy.h"
#include <memory>

namespace melodee {

void swap_to_keygroup(Context& c) {
    const unsigned t = c.ui.track % track_count;
    const Track& was = c.project.tracks[t];
    if (was.engine != EngineKind::Plugin) return;
    if (c.ui.recording) { c.notice("Swap: not in a take"); return; }
    c.close_gesture();
    Edit edit = c.begin_edit(swap_to_keygroup_what, t, -1, false);
    edit.motion_before.reset();
    edit.track_before = std::make_unique<TrackState>(track_state(c, t));
    if (was.plugin < max_plugins && c.project.plugins[was.plugin].used()) { // undo brings it back as it sounds now
        edit.plugin = std::make_unique<PluginSwap>();
        edit.plugin->entry = was.plugin;
        edit.plugin->before = edit.plugin->after = c.project.plugins[was.plugin];
        if (c.plugins) edit.plugin->state_before = c.plugins->state(was.plugin);
    }
    auto next = std::make_unique<TrackState>(track_state(c, t));
    Track& tr = next->track;
    load_sound(tr, EngineKind::Keygroup, 0); // the engine and its values; the name stays if it was given (Track::named)
    tr.name_from("KEYS");                   // as a new keygroup track is named until its instrument loads
    const Track fresh;                      // no instrument yet: its pad 1 is what the browser loads
    tr.pads = fresh.pads;
    tr.zone_trims = fresh.zone_trims;
    tr.last_pad = 0;
    restore_track(c, t, *next);
    edit.track_after = std::move(next);
    c.edits.push(std::move(edit));
    if (c.plugins) c.plugins->sync(c.project, c.plugins_asleep()); // the plug-in no track plays now is let go
    c.notice("Keygroup: pick its instrument");
    c.open(PageId::Samples);
    if (c.library) c.library->rescan();
}

} // namespace melodee
