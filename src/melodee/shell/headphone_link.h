// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
// Found OS 0.10.14: Settings' Headphones between the shell and the service thread (shell/headphone_eq.h). The MIDI
// thread says which pair Settings picks; the service thread says which pairs the card holds, read from
// FoundOS/Headphones, and loads the picked one into the audio thread's HeadphoneOut. Under a mutex, never used on the
// audio thread.
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace melodee {

class HeadphoneLink {
public:
    // MIDI thread: the pair Settings picks ("" Off).
    void want(const std::string& name) {
        std::lock_guard<std::mutex> held(lock);
        wanted_name = name;
    }
    // Service thread.
    std::string wanted() const {
        std::lock_guard<std::mutex> held(lock);
        return wanted_name;
    }
    // Service thread: the pairs on the card now, sorted.
    void offer(std::vector<std::string> names) {
        std::lock_guard<std::mutex> held(lock);
        if (names == offered && offered_once) return;
        offered = std::move(names);
        offered_once = fresh = true;
    }
    // MIDI thread: once after each change.
    bool take_names(std::vector<std::string>& out) {
        std::lock_guard<std::mutex> held(lock);
        if (!fresh) return false;
        out = offered;
        fresh = false;
        return true;
    }

private:
    mutable std::mutex lock;
    std::string wanted_name;
    std::vector<std::string> offered;
    bool offered_once = false, fresh = false;
};

} // namespace melodee
