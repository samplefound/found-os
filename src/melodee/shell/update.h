// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include <mutex>
#include <string>

// This build's version, and the notices the service thread hands the MIDI thread. Found OS: Melodee's updates from
// the card (a newer Melodee release zip on the card, or sent through the web page, offered as "Update to <version>?"
// and installed by the base's installer script) are gone, so a Melodee release can never be installed over Found
// OS (Worn PK, 2026-11-27). Found OS goes onto the card by hand.
namespace melodee {

// This build's version: ./release.sh's VERSION, git describe, or "dev".
const char* melodee_version();

// A notice from the service thread ("Installed Melodee Poly", from the web page) for the header; the MIDI thread
// takes it once. Under a mutex, never used on the audio thread.
class NoticeLink {
public:
    void note(const std::string& text);
    bool take_note(std::string& text);

private:
    std::mutex lock;
    std::string notice;
    bool noticed = false;
};

} // namespace melodee
