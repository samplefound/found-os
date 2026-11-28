// SPDX-License-Identifier: AGPL-3.0-only
// Found OS 0.9 (Worn PK, 2026-11-28): a fitted kit's pad note map read from the MPC's files onto the kit track it
// becomes (core/src/melodee/shell/mpc_program.cpp and mpc_project.cpp), so Generate's notes find the pads the fit put
// them on, as on the Live 3: an .xpm's <PadNoteMap> (number 1 is A01), an .xty's padNoteMap.noteForPad ("value0" is
// A01), and a kit track of an .xpj. A program with no map keeps Akai's chromatic one. Every fixture is written here,
// two pads each: no kit from any pack. Built against make's objects (tests/test_found.py), where JUCE is.
#include "melodee/shell/mpc_program.h"
#include "melodee/shell/mpc_project.h"
#include <juce_core/juce_core.h>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace melodee;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

namespace {
// The fit's moves, as tools/hhdpkits.py makes them: the kick's note 40 onto A01 (A01's 36 onto A05), the snare's 41
// onto A02 (A02's 37 onto A06); and a note past MIDI's on A16, held to 127 as it is read.
const std::vector<std::pair<int, int>> fit {{0, 40}, {4, 36}, {1, 41}, {5, 37}, {15, 200}};

PadNotes fitted() {
    PadNotes map = chromatic_pad_notes();
    for (const auto& [pad, note] : fit) map[size_t(pad)] = uint8_t(std::min(note, 127));
    return map;
}

std::vector<uint8_t> bytes(const std::string& text) { return std::vector<uint8_t>(text.begin(), text.end()); }

// A drum program of two pads (A01 Kick, A02 Snare) as MPC writes one, with its map or without.
std::string xpm(bool with_map) {
    std::string text = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<MPCVObject>\n  <Version>\n    <File_Version>2.1</File_Version>\n"
                       "    <Application>MPC-V</Application>\n  </Version>\n  <Program type=\"Drum\">\n    <ProgramName>Fit Test</ProgramName>\n"
                       "    <Instruments>\n";
    for (const char* name : {"Kick", "Snare"}) {
        const int number = name[0] == 'K' ? 1 : 2;
        text += "      <Instrument number=\"" + std::to_string(number) + "\">\n        <Layers>\n          <Layer number=\"1\">\n"
                "            <Active>True</Active>\n            <Volume>1.000000</Volume>\n            <SampleName>" + name + "</SampleName>\n"
                "          </Layer>\n        </Layers>\n      </Instrument>\n";
    }
    text += "    </Instruments>\n";
    if (with_map) {
        text += "    <PadNoteMap>\n";
        for (const auto& [pad, note] : fit)
            text += "      <PadNote number=\"" + std::to_string(pad + 1) + "\">\n        <Note>" + std::to_string(note) + "</Note>\n      </PadNote>\n";
        text += "    </PadNoteMap>\n";
    }
    return text + "  </Program>\n</MPCVObject>\n";
}

// The MPC 3's files: the ACVS header, then JSON, in gzip.
std::vector<uint8_t> acvs(const char* kind, const juce::var& data) {
    juce::DynamicObject::Ptr root = new juce::DynamicObject();
    root->setProperty("data", data);
    const std::string text = std::string("ACVS\n2.1\n") + kind + "\njson\nLinux\n" + juce::JSON::toString(juce::var(root.get()), true).toStdString();
    juce::MemoryOutputStream out;
    {
        juce::GZIPCompressorOutputStream gz(out, 9, juce::GZIPCompressorOutputStream::windowBitsGZIP);
        gz.write(text.data(), text.size());
    }
    const auto* at = static_cast<const uint8_t*>(out.getData());
    return std::vector<uint8_t>(at, at + out.getDataSize());
}

// A drum program as MPC 3 keeps it (an .xty's, an .xpj track's): two pads, the map as noteForPad's "value0" up.
juce::var json_program(bool with_map) {
    juce::DynamicObject::Ptr program = new juce::DynamicObject();
    program->setProperty("type", 0);
    program->setProperty("name", "Fit Test");
    juce::Array<juce::var> instruments;
    for (const char* name : {"Kick", "Snare"}) {
        juce::DynamicObject::Ptr layer = new juce::DynamicObject();
        layer->setProperty("active", true);
        layer->setProperty("sampleFile", juce::String(name) + ".wav");
        layer->setProperty("sampleName", name);
        juce::DynamicObject::Ptr instrument = new juce::DynamicObject();
        instrument->setProperty("layersv", juce::Array<juce::var> {juce::var(layer.get())});
        instruments.add(juce::var(instrument.get()));
    }
    juce::DynamicObject::Ptr drum = new juce::DynamicObject();
    drum->setProperty("instruments", instruments);
    program->setProperty("drum", juce::var(drum.get()));
    if (with_map) {
        juce::DynamicObject::Ptr notes = new juce::DynamicObject();
        for (const auto& [pad, note] : fit) notes->setProperty(juce::Identifier("value" + juce::String(pad)), note);
        juce::DynamicObject::Ptr map = new juce::DynamicObject();
        map->setProperty("noteForPad", juce::var(notes.get()));
        program->setProperty("padNoteMap", juce::var(map.get()));
    }
    return juce::var(program.get());
}

juce::var xty(bool with_map) {
    juce::DynamicObject::Ptr track = new juce::DynamicObject();
    track->setProperty("program", json_program(with_map));
    return juce::var(track.get());
}

// An MPC Sample project of one drum track and one empty sequence.
juce::var xpj(bool with_map) {
    juce::DynamicObject::Ptr track = new juce::DynamicObject();
    track->setProperty("name", "Drums");
    track->setProperty("program", json_program(with_map));
    juce::DynamicObject::Ptr sequence = new juce::DynamicObject();
    sequence->setProperty("name", "Sequence 01");
    sequence->setProperty("bpm", 90);
    sequence->setProperty("lengthPulses", 7680);
    juce::DynamicObject::Ptr entry = new juce::DynamicObject(); // sequences by their number: {"key": 0, "value": {...}}
    entry->setProperty("key", 0);
    entry->setProperty("value", juce::var(sequence.get()));
    juce::DynamicObject::Ptr project = new juce::DynamicObject();
    project->setProperty("tracks", juce::Array<juce::var> {juce::var(track.get())});
    project->setProperty("sequences", juce::Array<juce::var> {juce::var(entry.get())});
    return juce::var(project.get());
}
} // namespace

int main() {
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("found-pad-notes");
    folder.createDirectory();
    const std::string at = folder.getFullPathName().toStdString();
    for (bool with_map : {true, false}) {
        const PadNotes want = with_map ? fitted() : chromatic_pad_notes();
        // The .xpm: its <PadNoteMap> read into the program, then onto the kit.
        KeygroupProgram program;
        CHECK(parse_mpc_program(xpm(with_map), program).empty());
        CHECK(program.pad_notes.size() == (with_map ? fit.size() : 0u));
        if (with_map) CHECK(program.pad_notes[0] == std::make_pair(0, 40) && program.pad_notes[4] == std::make_pair(15, 200));
        auto project = std::make_unique<Project>();
        MpcImport report;
        CHECK(import_mpc_program(bytes(xpm(with_map)), at + "/Fit Test.xpm", *project, report).empty());
        CHECK(project->tracks[0].engine == EngineKind::Sampler && report.pads == 2 && project->tracks[0].pad_notes == want);
        // The .xty: the MPC 3's program, gzip around JSON.
        auto from_xty = std::make_unique<Project>();
        MpcImport xty_report;
        CHECK(import_mpc_program(acvs("SerialisableTrackData", xty(with_map)), at + "/Fit Test.xty", *from_xty, xty_report).empty());
        CHECK(from_xty->tracks[0].engine == EngineKind::Sampler && xty_report.pads == 2 && from_xty->tracks[0].pad_notes == want);
        // A kit track of an MPC Sample project.
        auto from_xpj = std::make_unique<Project>();
        auto patterns = std::make_unique<PatternBank>();
        MpcImport xpj_report;
        CHECK(import_mpc_project(acvs("SerialisableProjectData", xpj(with_map)), at + "/Fit Test.xpj", *from_xpj, *patterns, xpj_report).empty());
        CHECK(from_xpj->tracks[0].engine == EngineKind::Sampler && from_xpj->tracks[0].pad_notes == want);
    }
    // The lowest pad answers a note two pads hold (model/sampler.h pad_of_note()), as the .xpj import's notes do.
    PadNotes twice = fitted();
    twice[9] = 40;
    CHECK(pad_of_note(twice, 40) == 0 && pad_of_note(twice, 36) == 4 && pad_of_note(twice, 45) == -1);
    folder.deleteRecursively();
    std::puts("pad notes ok");
}
