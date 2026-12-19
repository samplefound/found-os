// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 0.10.44: CARTS, a DX7 plug-in's cartridges (Dexed's) as a browser on its Stage, B2's stop after PRESETS
// (Worn PK, 2026-12-18: "Presets is on B2 so let's make another option called Carts. This brings up the cart browser
// to cycle through and load. A cart replaces the default presets." His eight answers to mockups/carts/: "yes to all
// 8 questions"). A cart is a DX7 32-voice bulk dump, one 4,104-byte sysex message: F0 43 0n 09 20 00, the 32 voices of
// 128 packed bytes, a checksum and F7. A plug-in takes carts when its VST3 bundle holds Contents/Resources/Carts/
// (Factory, Dexed and SynprezFM in Dexed's), and the user's own go in FoundOS/Carts/<plug-in>/, listed as User.
// Plain C++, no JUCE: tests/melodee.cpp reads it too.
#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace melodee {

constexpr size_t cart_bytes = 4104;     // the whole dump, F0 to F7
constexpr unsigned cart_voices = 32;
constexpr const char* cart_user_folder = "User"; // Worn PK's answer 7: his own carts, as a folder named User
constexpr const char* cart_factory_folder = "Factory"; // listed first (the DX7's own, ROM1A the default)

// A 32-voice bulk dump as Dexed takes one (its PluginMidi.cpp, read): the header, the size, the checksum (the two's
// complement of the 4,096 voice bytes, seven bits) and the end byte. Anything else is left off the list.
inline bool valid_cart(const uint8_t* d, size_t n) {
    if (n != cart_bytes || !d) return false;
    if (d[0] != 0xF0 || d[1] != 0x43 || (d[2] & 0xF0) != 0 || d[3] != 0x09 || d[4] != 0x20 || d[5] != 0x00) return false;
    unsigned sum = 0;
    for (size_t i = 6; i < 6 + 4096; ++i) { if (d[i] & 0x80) return false; sum += d[i]; }
    return d[4102] == uint8_t((128 - (sum & 127)) & 127) && d[4103] == 0xF7;
}
inline bool valid_cart(const std::vector<uint8_t>& v) { return valid_cart(v.data(), v.size()); }

// A voice's name as Dexed shows it (Program::normalizePgmName, read): the top bit dropped, 92 (the DX7's yen) as Y,
// 126 as >, 127 as <, anything under 32 a space; then trimmed, as PRESETS lists a plug-in's program names.
inline std::string cart_voice_name(const uint8_t* cart, unsigned voice) {
    const uint8_t* at = cart + 6 + size_t(voice % cart_voices) * 128 + 118;
    std::string s;
    for (unsigned j = 0; j < 10; ++j) {
        unsigned c = at[j] & 0x7F;
        s += c == 92 ? 'Y' : c == 126 ? '>' : c == 127 ? '<' : c < 32 ? ' ' : char(c);
    }
    auto first = s.find_first_not_of(' '), last = s.find_last_not_of(' ');
    return first == std::string::npos ? std::string() : s.substr(first, last - first + 1);
}
inline std::array<std::string, cart_voices> cart_names(const uint8_t* cart) {
    std::array<std::string, cart_voices> out;
    for (unsigned v = 0; v < cart_voices; ++v) out[v] = cart_voice_name(cart, v);
    return out;
}

// Which cart a dump is: the FNV-1a of its 4,096 voice bytes (the header's channel left out), so the cart a plug-in's
// state holds is found among the files whatever they're named or wherever they've moved.
inline uint32_t cart_sum(const uint8_t* cart) {
    uint32_t h = 2166136261u;
    for (size_t i = 6; i < 6 + 4096; ++i) { h ^= cart[i]; h *= 16777619u; }
    return h;
}

// How an instrument is faded around a cart's dump (plugin_rack.cpp, run()), so the cut it makes doesn't click: out
// over `frames` of its output, counted across calls (the engine splits a block at each note, so a call can be a frame
// or two long), the dump at the start of the next call, then in over as many frames. start() as a cart waits; due()
// once the fade out is done; dumped() at that call, whether a dump went in or was taken back meanwhile.
struct CartFade {
    static constexpr unsigned frames = 128;
    enum class Phase : uint8_t { None, Out, Due, In };
    Phase phase = Phase::None;
    unsigned at = 0; // frames of the phase done
    void start() { if (phase == Phase::None) { phase = Phase::Out; at = 0; } }
    bool due() const { return phase == Phase::Due; }
    bool active() const { return phase != Phase::None; }
    void dumped() { phase = Phase::In; at = 0; }
    // The gain on frame `f` of this call (Due: silent until the dump's call).
    float gain(unsigned f) const {
        const float x = std::min(1.0f, float(at + f + 1) / float(frames));
        return phase == Phase::Out ? 1.0f - x : phase == Phase::In ? x : phase == Phase::Due ? 0.0f : 1.0f;
    }
    void advance(unsigned n) { // after a call of `n` frames
        if (phase != Phase::Out && phase != Phase::In) return;
        at += n;
        if (at >= frames) phase = phase == Phase::Out ? Phase::Due : Phase::None;
    }
};

// The order CARTS lists its top folders in: Factory first, then the plug-in's others by name, then User.
inline int cart_folder_rank(std::string_view name) {
    if (name == cart_factory_folder) return 0;
    if (name == cart_user_folder) return 2;
    return 1;
}

} // namespace melodee
