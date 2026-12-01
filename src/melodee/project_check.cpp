// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// --melodee-project-check: Found OS's Project page B1 through the shell, as a hand presses it, onto a real project
// store in a folder of its own ($MELODEE_PROJECTS). Worn PK, 2026-11-27, on the unit: "When I go to Project, how come
// there is no option to just SAVE? That's why I keep getting multiple projects." Settled the same day ("Yes, B1
// SAVE"): B1 is SAVE, to the open project's own file with no Name sheet, Autosave On or Off; SHIFT + B1 is SAVE AS,
// a new name and a new file with the old one left as it was; a project with no file yet still gets SAVE AS. The
// encoder's push on B1's tile does what B1 does, and `status` carries melodee_unsaved (Context::dirty) so a session
// can check it before restarting the app. Run by tests/test_found.py.
#include "melodee/tools.h"
#include "drivers/platform.h"
#include "melodee/engine/engine_host.h"
#include "melodee/model/project_file.h"
#include "melodee/pages/page.h"
#include "melodee/shell/project_store.h"
#include "melodee/shell/shell.h"
#include "melodee/shell/snapshot.h"
#include "melodee/ui/paint.h"
#include "melodee/ui/tokens.h"
#include "runtime/app.h"
#include "runtime/screen.h"
#include "surface/controls.h"
#include "surface/leds.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

namespace melodee {
namespace {
namespace fs = std::filesystem;

class ProjectCheck {
public:
    unsigned run() {
        start();
        auto& c = shell->context();
        auto& ui = shell->ui();
        c.open(PageId::Project);
        pump();
        expect(ui.settings.autosave, "Autosave is On by default");

        // A new project, no file yet: B1 reads SAVE AS and opens the Name sheet; its SAVE makes the first file.
        expect(c.project_path.empty(), "a new project has no file");
        expect(b1_drawn() == "SAVE AS", "no file yet: B1 reads SAVE AS (drawn " + b1_drawn() + ")");
        button(SurfaceButton::TopLeft);
        expect(ui.name.open() && ui.name.target == NameTarget::ProjectSaveAs, "no file yet: B1 opens SAVE AS's Name sheet");
        button(SurfaceButton::TopRight); // the Name sheet's SAVE
        pump();
        const std::string first = c.project_path;
        expect(!first.empty() && files() == 1 && fs::exists(first), "SAVE AS made the project's file (" + std::to_string(files()) + " files)");
        expect(unsaved() == "0", "status after SAVE AS: melodee_unsaved=" + unsaved());

        // Autosave On, a file of its own: B1 reads SAVE (the tile UNSAVED) and writes that same file, no Name sheet.
        c.set_tempo(1000);
        pump();
        expect(c.dirty && unsaved() == "1", "a change: melodee_unsaved=" + unsaved());
        expect(b1_drawn() == "SAVE", "Autosave On with a file: B1 reads SAVE (drawn " + b1_drawn() + ")");
        unsigned saves = store->saves();
        button(SurfaceButton::TopLeft);
        expect(!ui.name.open(), "Autosave On: B1 opens no Name sheet");
        expect(!c.dirty, "Autosave On: B1 clears the changes at once");
        expect(std::string(ui.notice) == "Saved", "B1 says Saved (" + std::string(ui.notice) + ")");
        pump();
        expect(store->saves() == saves + 1, "B1 wrote one save");
        expect(c.project_path == first && files() == 1, "B1 wrote the same file: " + std::to_string(files()) + " files");
        expect(tempo_in(first) == 1000, "the file holds the change (tempo " + std::to_string(tempo_in(first)) + ")");
        expect(unsaved() == "0", "after B1: melodee_unsaved=" + unsaved());

        // The encoder's push on B1's tile (the wheel's first): the same SAVE.
        c.set_tempo(1050);
        pump();
        expect(ui.project_pick % 3 == 0, "the wheel is on B1's tile");
        button(SurfaceButton::WheelPush);
        pump();
        expect(!ui.name.open() && !c.dirty && files() == 1 && tempo_in(first) == 1050, "Push on B1's tile: SAVE to the same file");

        // SHIFT + B1: SAVE AS. Shift held, B1 reads SAVE AS; pressed, the Name sheet; saved, a second file, the first
        // left as it was.
        c.set_tempo(1100);
        pump();
        button(SurfaceButton::Shift, true);
        expect(b1_drawn() == "SAVE AS", "Shift held: B1 reads SAVE AS (drawn " + b1_drawn() + ")");
        button(SurfaceButton::TopLeft);
        button(SurfaceButton::Shift, false);
        expect(ui.name.open() && ui.name.target == NameTarget::ProjectSaveAs, "SHIFT + B1 opens SAVE AS's Name sheet");
        button(SurfaceButton::TopRight);
        pump();
        const std::string second = c.project_path;
        expect(files() == 2 && second != first && fs::exists(second), "SAVE AS: a second file (" + std::to_string(files()) + " files)");
        expect(tempo_in(first) == 1050 && tempo_in(second) == 1100, "the first file left as it was (tempo " + std::to_string(tempo_in(first)) + ")");
        expect(b1_drawn() == "SAVE", "Shift let go: B1 reads SAVE again (drawn " + b1_drawn() + ")");

        // Autosave Off: B1 is still SAVE; SHIFT + B1 still SAVE AS, and B1 on its Name sheet cancels it.
        ui.settings.autosave = false;
        c.set_tempo(1200);
        pump();
        expect(b1_drawn() == "SAVE", "Autosave Off: B1 reads SAVE (drawn " + b1_drawn() + ")");
        button(SurfaceButton::TopLeft);
        pump();
        expect(!ui.name.open() && !c.dirty && c.project_path == second && files() == 2 && tempo_in(second) == 1200,
               "Autosave Off: B1 saves to the same file");
        expect(unsaved() == "0", "Autosave Off, after B1: melodee_unsaved=" + unsaved());
        button(SurfaceButton::Shift, true);
        button(SurfaceButton::TopLeft);
        button(SurfaceButton::Shift, false);
        expect(ui.name.open() && ui.name.target == NameTarget::ProjectSaveAs, "Autosave Off: SHIFT + B1 opens SAVE AS's Name sheet");
        button(SurfaceButton::TopLeft); // CANCEL
        pump();
        expect(!ui.name.open() && files() == 2, "its CANCEL writes nothing");

        // Found OS 0.10 (a sequence owns its notes, model/sequence_columns.h): a project an older build saved converts as
        // it opens, and before its first save over the file, the file as it was is copied byte for byte beside it as
        // "<name> before 0.10", once; the project then saves as ever, with HOME.
        {
            auto older = std::make_unique<Project>();
            auto older_bank = std::make_unique<PatternBank>();
            older->tracks[0].engine = EngineKind::Sampler;
            older->tracks[0].in_scene[0] = 2; // SEQ 1 keeps P2: not columns
            Event e;
            e.tick = 0; e.key = 36; e.velocity = 100;
            older_bank->at[0][1].add(e);
            older->owned = false; // as an older build wrote it: no HOME
            const auto bytes = save_project(*older, *older_bank);
            const fs::path old_path = root / "Old Song.mldp";
            { std::ofstream out(old_path, std::ios::binary); out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size())); }
            store->load(old_path.string());
            pump();
            expect(c.project_path == old_path.string() && c.keep_original == old_path.string(), "an older project opens, its original to keep");
            expect(!c.patterns.at[0][0].empty() && c.patterns.at[0][1].empty(), "converted: SEQ 1's notes its own pattern 1");
            c.set_tempo(1300);
            c.open(PageId::Project);
            pump();
            button(SurfaceButton::TopLeft); // B1 SAVE (Autosave Off above: to the same file)
            pump();
            const fs::path kept = root / "Old Song before 0.10.mldp";
            std::ifstream in(kept, std::ios::binary);
            const std::vector<uint8_t> copy((std::istreambuf_iterator<char>(in)), {});
            expect(fs::exists(kept) && copy == bytes, "the original kept byte for byte as Old Song before 0.10");
            std::ifstream now_in(old_path, std::ios::binary);
            const std::vector<uint8_t> now_bytes((std::istreambuf_iterator<char>(now_in)), {});
            expect(tempo_in(old_path.string()) == 1300 && now_bytes != bytes && c.keep_original.empty(), "then saved over as ever");
            c.set_tempo(1310);
            button(SurfaceButton::TopLeft);
            pump();
            expect(!fs::exists(root / "Old Song before 0.10 2.mldp") && tempo_in(old_path.string()) == 1310, "the next save keeps nothing more");
        }

        // Found OS 0.10.7 (Worn PK, 2026-12-01: "On New project"): the sheet shows the next free Project N; B2 NAME
        // opens the Name sheet; a name on the card shows as the name it saves as; START names the project, and
        // Autosave's first file takes that name, so no Project N file comes first.
        {
            const std::string free_name = fs::path(store->free_path("")).stem().string();
            c.open_new_project_sheet(false);
            pump();
            expect(ui.page == PageId::NewProject && std::string(ui.new_sheet.name) == free_name,
                   "the sheet shows the next free name (" + std::string(ui.new_sheet.name) + ", free " + free_name + ")");
            button(SurfaceButton::TopMiddle); // B2 NAME
            pump();
            expect(ui.name.open() && ui.name.target == NameTarget::NewProject && std::string(ui.name.first_suggestion) == free_name,
                   "B2 NAME opens the Name sheet, K1 SUGGEST on the free name");
            ui.name.set("Old Song"); // on the card above
            button(SurfaceButton::TopRight); // the Name sheet's B3 KEEP
            pump();
            expect(!ui.name.open() && ui.page == PageId::NewProject && std::string(ui.new_sheet.name) == "Old Song 2",
                   "a name on the card shows as the name it saves as (" + std::string(ui.new_sheet.name) + ")");
            button(SurfaceButton::TopMiddle);
            pump();
            ui.name.set("Night Drive");
            button(SurfaceButton::TopLeft); // CANCEL: the name as it was
            pump();
            expect(!ui.name.open() && std::string(ui.new_sheet.name) == "Old Song 2", "the Name sheet's CANCEL leaves the name");
            button(SurfaceButton::TopMiddle);
            pump();
            ui.name.set("Night Drive");
            button(SurfaceButton::TopRight);
            pump();
            expect(std::string(ui.new_sheet.name) == "Night Drive", "B3 KEEP: the sheet's name is Night Drive");
            const unsigned before = files();
            button(SurfaceButton::TopRight); // START
            pump();
            expect(ui.page != PageId::NewProject && std::string(c.project.name) == "Night Drive" && c.project_path.empty() &&
                       files() == before, "START: the project is Night Drive, no file yet");
            c.set_tempo(1250); // a change, then Autosave's first write
            expect(c.autosave(), "Autosave writes it");
            pump();
            expect(fs::exists(root / "Night Drive.mldp") && files() == before + 1 && c.project_path == (root / "Night Drive.mldp").string(),
                   "Autosave's first file is Night Drive, no Project N first (" + std::to_string(files() - before) + " new)");
            const std::string next = fs::path(store->free_path("")).stem().string();
            c.open_new_project_sheet(false);
            pump();
            expect(std::string(ui.new_sheet.name) == next, "the next sheet: the next free name again, not Night Drive");
            button(SurfaceButton::TopRight);
            pump();
            expect(std::string(c.project.name) == next, "START with no name typed: " + next);
        }

        std::printf("MELODEE_PROJECT_CHECK checks=%u failed=%u\n", checks, failures);
        std::error_code error;
        fs::remove_all(folder, error);
        return failures;
    }

private:
    EngineHost host;
    std::unique_ptr<ProjectStore> store; // before the shell, which holds it, so the shell goes first
    std::unique_ptr<Platform> platform;
    std::unique_ptr<Shell> shell;
    std::unique_ptr<SurfaceLights> lights = std::make_unique<SurfaceLights>();
    fs::path folder, root;
    unsigned checks = 0, failures = 0;
    uint32_t now = 1000;

    // A folder of its own: its Projects the store's root, and a platform that finds no card.
    void start() {
        folder = fs::temp_directory_path() / ("found-os-project-check-" + std::to_string(getpid()));
        std::error_code error;
        fs::remove_all(folder, error);
        root = folder / "Projects";
        fs::create_directories(root, error);
        fs::create_directories(folder / "sys", error);
        fs::create_directories(folder / "proc", error);
        setenv("MELODEE_PROJECTS", root.c_str(), 1);
        platform = std::make_unique<Platform>(folder / "sys", folder / "proc");
        store = std::make_unique<ProjectStore>();
        shell = std::make_unique<Shell>(host);
        shell->set_store(store.get());
        shell->load_engine();
    }
    void expect(bool ok, const std::string& what) {
        ++checks;
        if (!ok && ++failures <= 16) std::printf("MELODEE_PROJECT_CHECK failed: %s\n", what.c_str());
    }
    // The service thread's requests and the MIDI thread's pass, a few times: saves land, lists come back.
    void pump() {
        for (int n = 0; n < 40; ++n) {
            store->service(*platform);
            now += 1;
            shell->lights(*lights, now);
        }
    }
    void button(SurfaceButton b, bool pressed) {
        SurfaceEvent e;
        e.input.kind = SurfaceInput::Kind::Button;
        e.input.index = uint8_t(b);
        e.input.pressed = pressed;
        now += 50;
        shell->surface(e, now);
    }
    void button(SurfaceButton b) { button(b, true); button(b, false); }
    // melodee_unsaved's value in `status`.
    std::string unsaved() const {
        const std::string s = shell->summary(), key = " melodee_unsaved=";
        const auto at = s.find(key);
        return at == std::string::npos ? std::string("missing") : s.substr(at + key.size(), s.find(' ', at + key.size()) - at - key.size());
    }
    // How many projects the folder holds.
    unsigned files() const {
        unsigned n = 0;
        std::error_code error;
        for (const auto& entry : fs::directory_iterator(root, error)) n += entry.path().extension() == ".mldp";
        return n;
    }
    // The tempo (tenths) a project's file holds, -1 when it does not open.
    int tempo_in(const std::string& path) const {
        std::ifstream in(path, std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), {});
        auto project = std::make_unique<Project>();
        auto patterns = std::make_unique<PatternBank>();
        return !bytes.empty() && load_project(bytes, *project, *patterns).empty() ? int(project->tempo) : -1;
    }
    // B1's label as the screen draws it now (the controls audit's record of the soft keys).
    std::string b1_drawn() {
        auto s = std::make_unique<Snapshot>();
        shell->snapshot(*s, now);
        juce::Image image(juce::Image::ARGB, screen_width, screen_height, true);
        ui::ControlsSeen seen;
        ui::audit_controls(&seen);
        {
            juce::Graphics g(image);
            ui::use_palette(s->ui.settings.palette);
            ui::use_face(ui::palette().face >= 0 ? unsigned(ui::palette().face) : s->ui.settings.font);
            ui::Paint p(g);
            page_spec(s->ui.page).draw(p, *s);
            draw_overlays(p, *s);
        }
        ui::audit_controls(nullptr);
        return seen.keys[0].toStdString();
    }
};

} // namespace

int project_check() {
    auto check = std::make_unique<ProjectCheck>(); // its engine host is large: off the stack
    return check->run() ? 1 : 0;
}

} // namespace melodee
