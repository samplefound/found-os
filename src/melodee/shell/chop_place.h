// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/model/project.h"
#include <vector>

// Found OS 0.10.35, where Chop's slices land, one placement for everything that says or does it (Worn PK's 0.10.34
// note 10: "the chops landed on the next open pad starting at A06, but when I pressed to Pads, they landed on B01
// through B08 as intended. Need to clean that up"): Context::chop_to_pads() lays them by it, and Chop's "lands on" chip
// and the TO PADS sheet's "from" line (pages/chop_page.cpp) say it. Found OS 0.10.34's rule (Worn PK, 2026-12-12): from
// the first free pad of the chopped pad's bank (the bank in view when no pad holds the region), on through the later
// banks, and only then from A01; the chopped pad is taken off first, so it counts as free. Pure: the checks read it.
namespace melodee {

// The pad chopped: the last pad when it holds the chop's sample; else the first holding the region chopped; -1 none.
inline int chopped_pad(const Track& t, unsigned sample, uint32_t from, uint32_t to) {
    const auto& last = t.pads[t.last_pad % sampler_pads];
    if (last.used() && last.sample == sample) return int(t.last_pad % sampler_pads);
    for (unsigned n = 0; n < sampler_pads; ++n)
        if (t.pads[n].sample == sample && t.pads[n].start == from && t.pads[n].end == to) return int(n);
    return -1;
}

// The pads `count` slices land on, in order (fewer where the kit runs out), `chopped` counted free.
inline std::vector<unsigned> slice_pads(const Track& t, int chopped, unsigned count) {
    std::vector<unsigned> out;
    const unsigned from = (chopped >= 0 ? unsigned(chopped) / 16 : t.bank % sampler_banks) * 16;
    for (unsigned looked = 0; looked < sampler_pads && out.size() < count; ++looked) {
        const unsigned n = (from + looked) % sampler_pads;
        if (!t.pads[n].used() || int(n) == chopped) out.push_back(n);
    }
    return out;
}

} // namespace melodee
