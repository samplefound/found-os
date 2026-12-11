// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once

// Found OS 0.10.32, an instrument track's type swapped in place (Worn PK, 2026-12-11, testing: "how do you swap
// between a plug-in to a keygroup without deleting the track and adding back in?"; "Yes, all three"). A plug-in track
// becomes a keygroup track from the plug-in picker's B3 KEYGROUP (SAMPLE SELECT opens the picker on a plug-in track),
// and a keygroup track a plug-in track from the Samples browser's SHIFT + B2 PLUG-IN (SAMPLE SELECT opens the browser
// on a keygroup track); the keys are Claude's call, B1 to B3 on the browser being taken. Either way the track keeps
// its notes in every sequence, its name, number and color, its mixer strip and effects, its layout and Render's and
// the arp's settings; only the sound changes. One undo step brings the old sound back, a plug-in with its settings.
namespace melodee {

class Context;

// B3 KEYGROUP on the plug-in picker: the plug-in track as an empty keygroup track, then the Samples browser for its
// instrument. CANCEL at the top of the browser before one loads undoes it (shell/new_track.cpp samples_cancel()).
void swap_to_keygroup(Context& c);
// The undo step's name, which samples_cancel() looks for.
constexpr const char* swap_to_keygroup_what = "Swap to keygroup";
constexpr const char* swap_to_plugin_what = "Swap to plug-in";

} // namespace melodee
