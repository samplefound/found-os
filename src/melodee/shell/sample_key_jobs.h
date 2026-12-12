// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/engine/sampler.h"
#include "melodee/model/project.h"
#include "melodee/model/sample_key.h"
#include <string>
#include <vector>

// Found OS 0.10.33, a sample's key on Stage's TUNE (roadmap item 8; mockups/sample-key, all eight picks settled by Worn
// PK 2026-12-12: "All eight fine"). The line above the knobs says the pad's sample's key and tempo and where they came
// from (NAME or BY HAND); SHIFT + K1 KEY and SHIFT + K2 BPM set them by hand; SHIFT + B3 (TO C MINOR) moves the sample
// into the key of the sequence in hand: PITCH by the notes (model/sample_key.h key_move()), FINE to take off its
// tuning, on every pad of the track that plays it, as one undo. A key or tempo set by hand fills in a take's
// placeholders in its file name when the project is saved.
// Found OS 0.10.34 (Worn PK, 2026-12-12: "if you use the match Key feature for a sequence, it automatically aligns to
// the tempo too ... if you decide to use the standard workflow of Follow, then the match Key feature is disabled"): the
// press also locks the tempo, an Off Warp to Seq (fitted to the tempo playing from the sample's own), and marks each pad
// moved (PadSound::key_matched) so it stretches the Tones way whatever the kit's MODE; it needs the sample's tempo, and
// FOLLOW On turns it off. A tempo set by hand is whole BPM, 55 to 182 ("most samples are going to be in the 65 to 150
// range"), ERASE + K2 setting it back to Not set; a take's name follows later changes ("yes, follow changes").
namespace melodee {

class Context;
struct Binding;

// Its name read for its key, tempo and tuning (SampleRef::name_read), a value set by hand left as it is.
void read_sample_name(SampleRef& ref);
// Its tuning as the library measured it in its sound (SampleLibrary::tuning_of()), once: `read` once measured. A
// tuning its name gives wins.
void read_sample_heard(SampleRef& ref, bool read, bool known, int cents);
// Its file found under a new name (model/take_files.h renamed_take()): the path and name follow, and the name is read
// again.
void follow_renamed(SampleRef& ref, const std::string& path);
// Found OS 0.10.35: the name a file made from this sample goes by (Trim Sample's, Extract's, Save Sample's first
// suggestion): its file's whole name with its tempo and key, a key or tempo set by hand put in (model/sample_key.h
// made_name_with()), `tail` after it, only the title cut past `most` characters.
constexpr size_t derived_name_most = 120; // a file's name (SampleJob::name holds 127)
std::string derived_sample_name(const SampleRef& ref, const std::string& tail, size_t most);
// Found OS 0.10.35: a file Found OS made, whose name follows what a hand sets (fill_sample_names()): one in its Samples
// folder (`samples`, the library's root, <card>/FoundOS/Samples; empty: by that name) and its folders (trimmed,
// extracted, saved, resampled, recalled), or a take by its name ("261212-1-"). Any other file is his own.
bool found_os_made(const std::string& path, const std::string& samples = "");

// The line above TUNE's knobs, as parts drawn left to right (pages/stage_page.cpp): "KEY", the key, an arrow and the
// key it sounds in when the pad's PITCH moves it, the tempo, where they came from; or "KEY", "not set" and the hint.
// Found OS 0.10.34: `to`, the tempo a pad plays at on Warp's Seq (tenths), gives the tempo move "93 -> 120 BPM" (TempoTo
// after an Arrow); 0, or the sample's own tempo, none. The page drops the move first where the line has no room.
struct KeyLinePart {
    enum class Kind : uint8_t { Label, Key, Unset, Arrow, Tempo, TempoTo, Source, Hint };
    Kind kind = Kind::Label;
    std::string text;
};
std::vector<KeyLinePart> key_line(const SampleRef& ref, int pitch, unsigned to = 0);
// SHIFT + B3's label on TUNE: where the press goes, "TO C MINOR" (the sequence in hand's key and scale); "TO KEY" where
// the sequence's scale holds all 12 notes and has no key (scale_has_key()).
std::string key_press_label(const Project& project);
// Whether the press has somewhere to go: the sequence in hand's scale gives it a key.
inline bool key_press_scale(const Project& project) { return scale_has_key(project.scene_scale(project.scene % pattern_count)); }
// TUNE's pad: a kit's last pad, holding a sample (not an instrument); nullptr where the press and the cards have none.
inline const PadSound* key_press_pad(const Project& project, unsigned track) {
    const auto& t = project.tracks[track % track_count];
    if (t.engine != EngineKind::Sampler) return nullptr;
    const auto& pad = t.pads[t.last_pad % sampler_pads];
    if (!pad.used()) return nullptr;
    const auto& ref = project.samples[pad.sample % sample_slots];
    return ref.used() && !ref.instrument() ? &pad : nullptr;
}

// What the press would do now, in the order it says so (Found OS 0.10.34): move, or refuse for no key, no tempo, a
// sequence with no key (Chromatic), FOLLOW On. Its label is dim wherever it would refuse.
enum class KeyPress : uint8_t { Move, NoPad, NoKey, NoTempo, NoScale, Follow };
inline KeyPress key_press_state(const Project& project, unsigned track) {
    const PadSound* pad = key_press_pad(project, track);
    if (!pad) return KeyPress::NoPad;
    const auto& ref = project.samples[pad->sample % sample_slots];
    if (ref.key == key_none) return KeyPress::NoKey;
    if (!ref.tempo) return KeyPress::NoTempo;
    if (!key_press_scale(project)) return KeyPress::NoScale;
    if (project.tracks[track % track_count].params[sampler::Follow]) return KeyPress::Follow;
    return KeyPress::Move;
}

// SHIFT + B3 on TUNE.
void move_sample_to_key(Context& c);
// The notices the press gives (the check reads them; drawn in capitals).
constexpr const char* key_first_notice = "Set the key first: SHIFT + K1";
constexpr const char* key_tempo_notice = "Set the tempo first: SHIFT + K2"; // Found OS 0.10.34: Seq needs it
constexpr const char* key_scale_notice = "Pick a scale for the sequence"; // a Chromatic sequence: no key to move into
constexpr const char* key_follow_notice = "Turn FOLLOW off first";            // Found OS 0.10.34: FOLLOW On, the press is off
// SHIFT + K1 KEY and SHIFT + K2 BPM (Binding::Kind::SampleKey, SampleTempo; id the slot). K2 is whole BPM.
constexpr unsigned key_bpm_low = 55, key_bpm_high = 182; // 128 knob steps, one BPM each
void set_sample_key(Context& c, const Binding& b, int value);
// ERASE + SHIFT + K2 on TUNE: the sample's tempo back to Not set, by hand (the app's set-it-back gesture).
void clear_sample_tempo(Context& c, const Binding& b);
// A slot's pads' own tempo again (Follow, Warp's Seq) from the sample's tempo now, on every kit that plays it.
void refollow_sample(Context& c, unsigned slot);
// As the project is saved (Context::save_project_to): each sample with a key or tempo set by hand whose file name
// still waits for them ("xxxbpm", "yy") renamed to hold them, a take's name (model/take_files.h take_prefix()) to hold
// what a hand set now (Found OS 0.10.34, model/sample_key.h take_name_with()), unless the new name is taken or another
// project file in the projects' folders names the file; the project's path follows. How many were renamed.
unsigned fill_sample_names(Context& c, const std::string& project_file);
// Whether a project file under `root` (four folders deep, as the Project list's folders), other than `own`, names
// `sample_path`.
bool sample_named_elsewhere(const std::string& root, const std::string& own, const std::string& sample_path);

} // namespace melodee
