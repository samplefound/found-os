// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// 16 Levels held's keys on the MIDI thread (shell/levels_keys.h has their rules): SCALE, the type in one press.
#include "melodee/shell/levels_keys.h"
#include "melodee/shell/context.h"

namespace melodee {

void levels_key(Context& c, unsigned key) {
    const auto keys = levels_keys(c.track());
    if (keys.key[key % 3] != LevelsKey::Scale) return;
    auto& t = c.track();
    c.ui.levels_hit = -1;
    if (t.engine == EngineKind::Sampler && !t.levels) t.levels_pad = t.last_pad; // a kit's last pad on all sixteen
    t.levels_kind = uint8_t(LevelsKind::Scale);
    t.levels = true;
    c.dirty = true;
    c.notice("16 Levels: Scale");
}

} // namespace melodee
