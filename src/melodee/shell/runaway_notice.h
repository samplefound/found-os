// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/engine/effect_info.h"
#include "melodee/engine/punch.h"
#include "melodee/engine/runaway.h"
#include "melodee/model/project.h"
#include "melodee/model/sampler.h"
#include <string>

// The runaway guard's notice (engine/runaway.h; Found OS 0.8.1, Worn PK): which effect it reset and where, in the
// screen's own names, from RunawayLog's last: "T1 Shimmer: ran away, reset", "Bus D Echo: ran away, reset", "T2 A01
// Echo: ran away", "Pad FX Reverb: ran away, reset", "T3 Space knob: ran away, reset". A sound that turned into
// something that is not a number ran away as much as a loud one did, and is told the same way. The header holds
// about 30 capitals beside the BPM and the track's box (UiState::notice 31): a longer one drops ", reset", then
// the place. A PLUGIN track's instrument (Found OS 0.8.6) is named by its plug-in, as the picker named it, when the
// project is given: "T3 Melodee Poly: ran away"; a name that will not fit with the track, as "T3 Plug-in".
namespace melodee {

constexpr size_t runaway_notice_most = 30; // characters

inline std::string runaway_chain_name(unsigned chain) {
    if (chain == master_chain) return "Master";
    if (is_sub_chain(chain)) return "S" + std::to_string(chain - sub_chain(0) + 1);
    if (is_loop_chain(chain)) return "L" + std::to_string(chain - loop_chain(0) + 1);
    if (chain >= track_count) return std::string("Bus ") + char('A' + (chain - track_count) % bus_count);
    return "T" + std::to_string(chain + 1);
}

inline std::string runaway_notice(uint32_t last, const Project* project = nullptr) {
    const uint32_t site = RunawayLog::site_of(last);
    const unsigned n = runaway_index(site);
    const uint8_t kind = RunawayLog::kind_of(last);
    const std::string effect = effect_info(EffectKind(kind)).name;
    std::string where, what = effect;
    switch (runaway_place(site)) {
    case RunawayPlace::Chain: where = runaway_chain_name(n / max_slots); break;
    case RunawayPlace::Pad: {
        char label[4];
        pad_label(n / pad_slots % sampler_pads, label);
        where = "T" + std::to_string(n / pad_slots / sampler_pads + 1) + " " + label;
        break;
    }
    case RunawayPlace::Knob: where = "Knob FX"; break;
    case RunawayPlace::KnobIn: where = "Input FX"; break;
    case RunawayPlace::Macro: // a PLUGIN track's knob: its kind by the effect it runs
        where = "T" + std::to_string(n / 3 + 1);
        what = EffectKind(kind) == EffectKind::Echo ? "Echo knob" : EffectKind(kind) == EffectKind::Reverb ? "Space knob" : "Filter knob";
        break;
    case RunawayPlace::Punch: where = "Pad FX"; what = punch_title(PunchKind(kind)); break;
    case RunawayPlace::Flex: where = "Flex Beat"; what = punch_title(PunchKind(kind)); break;
    case RunawayPlace::Strip:
        where = n == strip_input ? "Input" : n > strip_input ? "S" + std::to_string(n - strip_input) : runaway_chain_name(n);
        what = "strip";
        break;
    case RunawayPlace::Compressor: what = "Compressor"; break;
    case RunawayPlace::Instrument: { // the track's plug-in, by its name; else, or too long to fit with the track, "Plug-in"
        const std::string track = "T" + std::to_string(n % track_count + 1);
        std::string name;
        if (project) {
            const auto& t = project->tracks[n % track_count];
            if (t.engine == EngineKind::Plugin && t.plugin < max_plugins) name = project->plugins[t.plugin].name;
        }
        for (const std::string& text : {track + " " + name + ": ran away, reset", track + " " + name + ": ran away"})
            if (!name.empty() && text.size() <= runaway_notice_most) return text;
        return track + " Plug-in: ran away, reset";
    }
    default: break;
    }
    const std::string named = where.empty() ? what : where + " " + what;
    for (const std::string& text : {named + ": ran away, reset", named + ": ran away", what + ": ran away, reset"})
        if (text.size() <= runaway_notice_most) return text;
    return what + ": ran away";
}

} // namespace melodee
