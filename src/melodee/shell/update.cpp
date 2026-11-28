// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#include "melodee/shell/update.h"

#ifndef MELODEE_VERSION
#define MELODEE_VERSION "dev"
#endif

namespace melodee {

const char* melodee_version() { return MELODEE_VERSION; }

void NoticeLink::note(const std::string& text) {
    std::lock_guard<std::mutex> guard(lock);
    notice = text;
    noticed = true;
}

bool NoticeLink::take_note(std::string& text) {
    std::lock_guard<std::mutex> guard(lock);
    if (!noticed) return false;
    noticed = false;
    text = notice;
    return true;
}

} // namespace melodee
