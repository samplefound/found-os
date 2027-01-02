// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#include "melodee/shell/sample_key_jobs.h"
#include "melodee/engine/sampler.h"
#include "melodee/model/project_file.h"
#include "melodee/model/take_files.h"
#include "melodee/shell/bindings.h"
#include "melodee/shell/context.h"
#include "melodee/shell/follow_tempo.h"
#include "melodee/shell/history.h"
#include "melodee/shell/on_card.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/sample_library.h"
#include "melodee/shell/undo_scope.h"
#include <cctype>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>

namespace melodee {
namespace fs = std::filesystem;

namespace {
// The middle dot the line's tempo and hint start with, two spaces after it (as the mockup sets them).
const std::string dot = "\xc2\xb7  ";
} // namespace

void read_sample_name(SampleRef& ref) {
    ref.name_read = true;
    if (!ref.used() || ref.instrument()) return;
    const auto said = read_name_key(fs::path(ref.path).stem().string());
    if (!ref.key_by_hand) ref.key = said.key;
    if (!ref.tempo_by_hand) ref.tempo = said.tempo;
    if (said.tuned) { ref.tuning = said.cents; ref.tuning_from = tuning_named; }
    else if (ref.tuning_from == tuning_named) { ref.tuning = 0; ref.tuning_from = tuning_unknown; } // its new name says none
}

void read_sample_heard(SampleRef& ref, bool read, bool known, int cents) {
    if (ref.sound_read || !read) return;
    ref.sound_read = true;
    if (ref.tuning_from == tuning_named) return; // a tuning in its name wins
    ref.tuning = int8_t(known ? std::clamp(cents, -50, 50) : 0);
    ref.tuning_from = known ? tuning_heard : tuning_unknown;
}

std::string derived_sample_name(const SampleRef& ref, const std::string& tail, size_t most) {
    std::string stem = ref.path[0] == '/' ? fs::path(ref.path).stem().string() : std::string();
    if (stem.empty()) stem = ref.name[0] ? ref.name : "SAMPLE";
    return made_name_with(stem, ref.key, ref.key_by_hand, ref.tempo, ref.tempo_by_hand, tail, most);
}

bool found_os_made(const std::string& path, const std::string& samples) {
    if (!take_prefix(fs::path(path).filename().string()).empty()) return true;
    if (samples.empty()) return path.find("/FoundOS/Samples/") != std::string::npos;
    const std::string folder = samples.back() == '/' ? samples : samples + "/";
    return path.compare(0, folder.size(), folder) == 0;
}

void follow_renamed(SampleRef& ref, const std::string& path) {
    std::snprintf(ref.path, sizeof(ref.path), "%s", path.c_str());
    std::snprintf(ref.name, sizeof(ref.name), "%s", fs::path(path).stem().string().c_str());
    ref.name_read = false;
}

std::string key_short(int key) {
    if (key < 0) return "";
    return std::string(note_letter(key_pitch(key))) + (key_minor(key) ? "m" : "");
}

HeardTempo heard_tempo(const PadSound& pad, const BeatGrid& beats, uint32_t frames) {
    HeardTempo out;
    const uint32_t end = pad.end && pad.end <= frames ? pad.end : frames, start = std::min(pad.start, end), length = end - start;
    if (pad.beats && length) { // # BEATS: exact over the region
        out.tenths = uint16_t(std::clamp<long>(std::lround(pad.beats * 60.0 * 44100.0 * 10.0 / length), 1, 65535));
        out.exact = true;
        return out;
    }
    if (!beats.found()) return out;
    std::vector<uint32_t> gaps;
    for (size_t n = 1; n < beats.at.size(); ++n)
        if (beats.at[n - 1] >= start && beats.at[n] < end && beats.at[n] > beats.at[n - 1]) gaps.push_back(beats.at[n] - beats.at[n - 1]);
    // The whole pulse inside the region, or too few beats in it to say: the sample's own tempo.
    const bool all = beats.pulse_from >= start && beats.pulse_to <= end;
    if (all || gaps.size() < 3) { out.tenths = beats.tempo; return out; }
    std::nth_element(gaps.begin(), gaps.begin() + std::ptrdiff_t(gaps.size() / 2), gaps.end());
    out.tenths = uint16_t(std::clamp<long>(std::lround(60.0 * 44100.0 * 10.0 / gaps[gaps.size() / 2]), 1, 65535));
    return out;
}

// The tempo heard on the line, "~134 BPM" (# BEATS's without the "~").
static std::string heard_tempo_text(HeardTempo tempo) {
    return dot + (tempo.exact ? "" : "~") + std::to_string(std::lround(tempo.tenths / 10.0)) + " BPM";
}

std::vector<KeyLinePart> key_line(const SampleRef& ref, int pitch, unsigned to, const HeardKeys* heard, HeardTempo tempo, bool compact) {
    using K = KeyLinePart::Kind;
    std::vector<KeyLinePart> parts {{K::Label, "KEY"}};
    if (ref.key == key_none && heard && heard->found()) { // Found OS 0.10.39: the keys its chords fit, for his ear
        const std::string of = std::to_string(heard->chords);
        for (unsigned n = 0; n < 2; ++n) {
            const auto& option = heard->option[n];
            if (option.key < 0) break;
            const std::string count = std::to_string(option.fit) + (compact ? "/" + of : " of " + of + " fit");
            parts.push_back({K::Count, (n ? dot : std::string()) + count});
            parts.push_back({K::Key, key_short(option.key)});
        }
        if (ref.tempo) parts.push_back({K::Tempo, dot + tempo_text(ref.tempo) + " BPM"}); // set, from its name or by hand
        // Found OS 0.10.40 (Worn PK, 2026-12-15: "tempo doesn't need a tenth"): the tempo heard in whole BPM, where
        // SHIFT + K2's first turn lands; a name's tenths still show (above).
        else if (tempo.tenths) parts.push_back({K::Tempo, heard_tempo_text(tempo)});
        return parts;
    }
    if (ref.key == key_none) { // a take before its key is set: where to set it
        parts.push_back({K::Unset, "not set"});
        parts.push_back({K::Hint, dot + "SHIFT + K1"});
        return parts;
    }
    parts.push_back({K::Key, key_name(ref.key)});
    const int moved = ((pitch % 12) + 12) % 12;
    if (moved) { // PITCH moves its key: the key it sounds in, worked out from PITCH (so a turn by hand says it too)
        parts.push_back({K::Arrow, ""});
        parts.push_back({K::Key, key_name(key_moved(ref.key, pitch))});
    }
    if (ref.tempo && to && to != ref.tempo) { // Found OS 0.10.34: on Seq, the tempo it is fitted to
        parts.push_back({K::Tempo, dot + tempo_text(ref.tempo)});
        parts.push_back({K::Arrow, ""});
        parts.push_back({K::TempoTo, tempo_text(to) + " BPM"});
    } else if (ref.tempo) parts.push_back({K::Tempo, dot + tempo_text(ref.tempo) + " BPM"});
    // Found OS 0.10.41 (Worn PK, 2026-12-15: "once you set the key by hand, the assumed tempo disappears so you have to
    // remember what it is"): with KEY set and BPM not, the tempo heard stays until BPM is set.
    else if (tempo.tenths) parts.push_back({K::Tempo, heard_tempo_text(tempo)});
    parts.push_back({K::Source, ref.key_by_hand || ref.tempo_by_hand ? "BY HAND" : "NAME"});
    return parts;
}

std::string key_press_label(const Project& project) {
    const unsigned seq = project.scene % pattern_count;
    if (!key_press_scale(project)) return "TO KEY";
    return "TO " + sequence_key_name(project.scene_root(seq), project.scene_scale(seq));
}

void move_sample_to_key(Context& c) {
    // Refused, nothing changed, in this order: no key; no tempo (Seq fits the pad from it, Found OS 0.10.34); a sequence
    // whose scale holds all 12 notes (Chromatic), which has no key to move into (2026-12-12, the coordinator's call);
    // FOLLOW On, the kit's own way of keeping time, which turns the press off (Worn PK, 2026-12-12). The kit's MODE no
    // longer matters (0.10.33 refused Tape): a pad moved stretches the Tones way whatever it is.
    switch (key_press_state(c.project, c.ui.track)) {
    case KeyPress::NoPad: return;
    case KeyPress::NoKey: c.notice(key_first_notice); return;
    case KeyPress::NoTempo: c.notice(key_tempo_notice); return;
    case KeyPress::NoScale: c.notice(key_scale_notice); return;
    case KeyPress::Follow: c.notice(key_follow_notice); return;
    case KeyPress::Move: break;
    }
    const PadSound* held = key_press_pad(c.project, c.ui.track);
    auto& t = c.track();
    const unsigned slot = held->sample % sample_slots;
    const auto& ref = c.project.samples[slot];
    const unsigned seq = c.project.scene % pattern_count;
    const int shift = key_move(ref.key, c.project.scene_root(seq), c.project.scene_scale(seq));
    const std::string where = key_press_label(c.project);
    Edit edit = c.begin_edit(where.c_str(), c.ui.track, -1, false);
    // Every pad of this track that plays this sample (a chop's slices too): PITCH to the move, from the sample's own key,
    // so a second press does the same; FINE to take off its tuning where it is known; Found OS 0.10.34: an Off Warp to
    // Seq, the pad's own tempo from the sample's (the half or double nearest the tempo playing, whole bars of the region
    // where it is near them: shell/follow_tempo.h), so it plays at the tempo with its length fitted; a Warp already on
    // stays; and the pad marked as moved, so it stretches the Tones way.
    for (unsigned n = 0; n < sampler_pads; ++n) {
        if (!t.pads[n].used() || t.pads[n].sample % sample_slots != slot) continue;
        PadState before = pad_state(t, n), after = before;
        after.sound.pitch = int8_t(shift);
        if (ref.tuning_from != tuning_unknown) after.sound.fine = int8_t(std::clamp(-int(ref.tuning), -50, 50));
        if (after.sound.warp == warp_off) after.sound.warp = warp_seq;
        if (after.sound.warp == warp_seq && !after.sound.beats && ref.frames) {
            const uint32_t end = after.sound.end ? after.sound.end : ref.frames, length = end > after.sound.start ? end - after.sound.start : 0;
            if (const uint16_t own = follow_tempo(length, ref.tempo, c.project.tempo)) after.sound.own_tempo = own;
        }
        after.sound.key_matched = true;
        edit.pads_before.emplace_back(uint8_t(n), before);
        edit.pads_after.emplace_back(uint8_t(n), after);
        c.restore_pad(c.ui.track, n, after);
    }
    const size_t moved = edit.pads_after.size();
    if (!moved) return;
    bool changed = false; // pressed again with nothing to move: no undo step
    for (size_t k = 0; k < moved; ++k) {
        const auto &a = edit.pads_before[k].second.sound, &b = edit.pads_after[k].second.sound;
        changed |= a.pitch != b.pitch || a.fine != b.fine || a.warp != b.warp || a.own_tempo != b.own_tempo || a.key_matched != b.key_matched;
    }
    if (changed) { c.edits.push(std::move(edit)); c.dirty = true; }
    c.notice(moved == 1 ? where : std::to_string(moved) + " PADS " + where);
}

// TUNE's pad and what is heard of its sample (Found OS 0.10.39): the options and the tempo, none where nothing is.
namespace {
struct Heard { int slot = -1; HeardKeys keys; HeardTempo tempo; };
Heard heard_now(Context& c) {
    Heard out;
    const PadSound* pad = key_press_pad(c.project, c.ui.track);
    if (!pad || !c.library) return out;
    out.slot = int(pad->sample % sample_slots);
    const LoadedSample sample = c.library->slot(unsigned(out.slot));
    if (!sample.frames || sample.instrument) return out;
    out.keys = heard_keys_of(*pad, sample.chords, sample.frames);
    out.tempo = heard_tempo(*pad, sample.beats, sample.frames);
    return out;
}
} // namespace

void take_heard_key(Context& c, unsigned n) {
    const Heard heard = heard_now(c);
    if (heard.slot < 0 || !heard.keys.found() || n > 1 || heard.keys.option[n].key < 0) return;
    const unsigned slot = unsigned(heard.slot);
    UndoScope scope;
    scope.kind = UndoScope::Kind::Sample; scope.track = uint8_t(c.ui.track); scope.index = uint16_t(slot);
    auto edit = c.scope_edit(scope, "KEY");
    auto& ref = c.project.samples.edit(slot);
    ref.key = heard.keys.option[n].key;
    ref.key_by_hand = true;
    if (edit && c.finish_scope(*edit)) { c.edits.push(std::move(*edit)); c.dirty = true; }
    std::string name = key_name(ref.key);
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char ch) { return char(std::toupper(ch)); });
    c.notice("KEY " + name);
}

void set_sample_key(Context& c, const Binding& b, int value) {
    const unsigned slot = unsigned(std::max(b.id, 0)) % sample_slots;
    if (!c.project.samples[slot].used()) return;
    auto& ref = c.project.samples.edit(slot);
    if (b.kind == Binding::Kind::SampleKey) {
        ref.key = int8_t(value <= 0 ? key_none : std::min(value, 24) - 1);
        ref.key_by_hand = true;
    } else { // Found OS 0.10.34: whole BPM, 55 to 182
        if (!ref.tempo) { // Found OS 0.10.39: from Not set, the first turn lands on the tempo heard
            const Heard heard = heard_now(c);
            if (heard.slot == int(slot) && heard.tempo.tenths) value = int(std::lround(heard.tempo.tenths / 10.0));
        }
        ref.tempo = uint16_t(std::clamp(value, int(key_bpm_low), int(key_bpm_high)) * 10);
        ref.tempo_by_hand = true;
        refollow_sample(c, slot);
    }
    c.dirty = true;
}

void clear_sample_tempo(Context& c, const Binding& b) {
    const unsigned slot = unsigned(std::max(b.id, 0)) % sample_slots;
    if (!c.project.samples[slot].used()) return;
    c.touch_gesture(b); // one undo step with the card's turns
    auto& ref = c.project.samples.edit(slot);
    ref.tempo = 0;
    ref.tempo_by_hand = true;
    refollow_sample(c, slot);
    c.dirty = true;
}

// Context::follow_tempos() for one sample, on every kit: a pad that follows (Follow on) or plays at the tempo (Warp's
// Seq without # Beats) takes its own tempo again, from the sample's tempo when it has one.
void refollow_sample(Context& c, unsigned slot) {
    slot %= sample_slots;
    const auto& ref = c.project.samples[slot];
    const uint32_t frames = ref.frames;
    if (!frames) return;
    for (unsigned t = 0; t < track_count; ++t) {
        auto& tr = c.project.tracks[t];
        if (tr.engine != EngineKind::Sampler) continue;
        for (unsigned n = 0; n < sampler_pads; ++n) {
            auto& pad = tr.pads[n];
            if (!pad.used() || pad.sample % sample_slots != slot) continue;
            if (!tr.params[sampler::Follow] && !(pad.warp == warp_seq && !pad.beats)) continue;
            const uint32_t end = pad.end ? pad.end : frames, length = end > pad.start ? end - pad.start : 0;
            if (length < 4410) continue;
            const auto beats = c.library ? c.library->slot(slot).beats : BeatGrid {};
            pad.own_tempo = follow_tempo(length, ref.tempo ? ref.tempo : beats.found() ? beats.tempo : 0, c.project.tempo);
            c.send_pad(t, n);
        }
    }
}

bool sample_named_elsewhere(const std::string& root, const std::string& own, const std::string& sample_path) {
    if (root.empty() || sample_path.empty()) return false;
    std::error_code error;
    const fs::path mine = own.empty() ? fs::path() : fs::weakly_canonical(own, error);
    bool found = false;
    std::function<void(const fs::path&, unsigned)> walk = [&](const fs::path& at, unsigned depth) {
        for (const auto& item : fs::directory_iterator(at, error)) {
            if (found) return;
            const auto name = item.path().filename().string();
            if (name.empty() || name[0] == '.') continue;
            if (item.is_directory(error)) { if (depth < 4) walk(item.path(), depth + 1); continue; }
            if (item.path().extension() != ".mldp") continue;
            if (!mine.empty() && fs::weakly_canonical(item.path(), error) == mine) continue;
            std::ifstream in(item.path(), std::ios::binary);
            const std::string bytes {std::istreambuf_iterator<char>(in), {}};
            found = bytes.find(sample_path) != std::string::npos;
        }
    };
    walk(root, 0);
    return found;
}

unsigned fill_sample_names(Context& c, const std::string& project_file) {
    std::string root;
    if (c.store) { ProjectStore::View v; c.store->view(v); root = v.root; }
    if (root.empty() && !project_file.empty()) root = fs::path(project_file).parent_path().string();
    unsigned renamed = 0;
    for (unsigned n = 0, span = unsigned(c.project.samples.span()); n < span; ++n) {
        const auto& ref = c.project.samples[n];
        if (!ref.used() || ref.path[0] != '/' || ref.instrument() || !(ref.key_by_hand || ref.tempo_by_hand)) continue;
        const fs::path was(ref.path);
        const std::string stem = was.stem().string();
        // Found OS 0.10.34: a take's name follows what a hand set, later changes and Not set too; any other name only
        // has its placeholders filled. Found OS 0.10.35 (his 0.10.34 note 9): every file Found OS made follows so, a
        // name with no part for a value rebuilt as "<title>-<tempo>bpm-<key>[-<rest>]"; his own files never are.
        const std::string filled = found_os_made(ref.path, c.library ? c.library->root() : std::string()) ? made_name_with(stem, ref.key, ref.key_by_hand, ref.tempo, ref.tempo_by_hand)
                                                           : filled_name(stem, ref.key, ref.tempo);
        if (filled == stem) continue; // nothing waits to be filled in, or nothing set to fill it with
        const fs::path now = was.parent_path() / (filled + was.extension().string());
        // Found OS 1.0.1: only on the card. A sample on the MPC's internal drive keeps its name, whatever its name says.
        if (!path_on_card(was.string(), root)) continue;
        std::error_code error;
        if (now.string().size() >= sizeof(SampleRef::path) || fs::exists(now, error) || !fs::is_regular_file(was, error)) continue;
        if (sample_named_elsewhere(root, project_file, ref.path)) continue; // another project would lose it
        fs::rename(was, now, error);
        if (error) continue;
        auto& edit = c.project.samples.edit(n);
        std::snprintf(edit.path, sizeof(edit.path), "%s", now.string().c_str());
        std::snprintf(edit.name, sizeof(edit.name), "%s", filled.c_str());
        // A long sample is read from its file as it plays (engine/stream_pager.cpp opens it by its path again): it is
        // read again from the new one. One in memory needs nothing more.
        if (c.library && c.library->measure(n).streamed) c.library->load(n, now.string(), false, false);
        ++renamed;
    }
    return renamed;
}

} // namespace melodee
