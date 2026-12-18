// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
#pragma once
#include "melodee/engine/sampler.h"
#include "melodee/model/project.h"
#include "melodee/engine/chord_find.h"
#include "melodee/engine/onsets.h"
#include "melodee/model/sample_key.h"
#include <algorithm>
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
// Found OS 0.10.39 (Worn PK, 2026-12-13, picks 1 to 6): a sample with no key set shows the keys its chords fit instead
// of "not set", "6 of 8 fit C#m  5 of 8 fit G#m", and a tempo, "~93 BPM" as heard, plain from # BEATS or where set;
// `compact` says "6/8 C#m" where the line has no room for the words. Count is the dim "6 of 8 fit", Key the key
// (short, "C#m", "E"). With no options heard (a sound with one chord or none, or not read yet) the line is as before.
struct KeyLinePart {
    enum class Kind : uint8_t { Label, Key, Unset, Arrow, Tempo, TempoTo, Source, Hint, Count };
    Kind kind = Kind::Label;
    std::string text;
};
// The tempo TUNE shows as heard (tenths of a BPM, 0 none): # BEATS's over the pad's region when set (`exact`), else the
// sample's own beats (engine/onsets.cpp) over its region: the steady pulse's tempo, or where the region holds at least
// four of its beats, their middle spacing. Pick 5, 2026-12-13.
struct HeardTempo { uint16_t tenths = 0; bool exact = false; };
HeardTempo heard_tempo(const PadSound& pad, const BeatGrid& beats, uint32_t frames);
// The keys the pad's region's chords fit (engine/chord_find.h heard_keys()).
inline HeardKeys heard_keys_of(const PadSound& pad, const ChordFrames& chords, uint32_t frames) {
    const uint32_t end = pad.end && pad.end <= frames ? pad.end : frames;
    return heard_keys(chords, std::min(pad.start, end), end);
}
// A key as the readout and SHIFT + B1 / B2 name it: "C#m", "E".
std::string key_short(int key);
std::vector<KeyLinePart> key_line(const SampleRef& ref, int pitch, unsigned to = 0, const HeardKeys* heard = nullptr, HeardTempo tempo = {},
                                  bool compact = false);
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
// Found OS 0.10.39, SHIFT + B1 and B2 on TUNE (pick 3): the heard option `n` (0, 1) into the sample's KEY, as by hand
// (so a take's "yy" fills at the save), one undo; the notice names it. Nothing where TUNE shows no options.
void take_heard_key(Context& c, unsigned n);
// SHIFT + K1 KEY and SHIFT + K2 BPM (Binding::Kind::SampleKey, SampleTempo; id the slot). K2 is whole BPM. Found OS
// 0.10.39 (pick 3): K2's first turn from Not set lands on the tempo heard, where one is.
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
