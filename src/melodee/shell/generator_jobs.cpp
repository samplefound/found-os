// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// Generators (roadmap P1, model/generators.h) from Steps: the EUCLID row of
// cards (STEPS pressed again twice, a kit) lays a Euclidean rhythm on the last
// pad's lane as its hits, steps and rotation turn. (Push's VARY sheet is cut in
// Found OS 0.10.)
#include "melodee/model/generators.h"
#include "melodee/model/scales.h"
#include "melodee/shell/context.h"
#include "melodee/shell/step_lane.h"
#include <algorithm>

namespace melodee {

void Context::set_euclid(Binding::Kind kind, int value) {
    using Kind = Binding::Kind;
    auto& t = track();
    int lane = steps_lane(t);
    if (lane < 0) return;
    auto& p = pattern();
    const EuclidLane* now = euclid_of(p, unsigned(lane));
    unsigned hits = now ? now->hits : 0, steps = now ? now->steps : std::min(p.steps(), euclid_max_steps), rotate = now ? now->rotate : 0;
    if (kind == Kind::EuclidHits) hits = unsigned(std::max(value, 0));
    else if (kind == Kind::EuclidSteps) steps = unsigned(std::clamp(value, 1, int(euclid_max_steps)));
    else if (kind == Kind::EuclidRotate) rotate = unsigned(std::max(value, 0));
    else return;
    hits = std::min(hits, steps); rotate %= steps;
    if (now && now->hits == hits && now->steps == steps && now->rotate == rotate) return;
    if (!lay_euclid(p, uint8_t(lane), hits, steps, rotate)) notice("No room for more notes");
    sync_pattern(ui.track, t.pattern);
    ui.held_edited = true;
}

} // namespace melodee
