// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include "melodee/web/mdns.h"
#include "melodee/web/web_server.h"
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

// Melodee's web page (docs/MELODEE.md, "Web page"): http://192.168.155.1
// on a computer joined to the MPC by USB-C. Its pages, the quickstart and the
// user guide come from the bundle (web/web_bundle.h). The device page shows
// the version running, the card and the plug-ins, and takes a plug-in zip. Found OS: Melodee's release zips (its
// updater, shell/update.h) are gone.
// - A plug-in zip (a release's -mpc-sample.zip). It goes to Melodee/Plugins
//   and is unzipped there at once (plugin/plugin_files.h, unzip_plugins());
//   an open picker lists it at once. One that will not unzip is
//   deleted again, with the reason. A plug-in listed there can be deleted
//   from the page too.
//
// The page's thread writes the card only while the base has it home; the
// service thread says so in publish().
namespace melodee::web {

// Port 80, which the stock web server gives up while Melodee runs (melodee_app.cpp); 8080 when it is held.
constexpr uint16_t port = 80, spare_port = 8080;

// What the page shows, from the service thread.
struct Facts {
    std::string version;                 // this build's
    std::string card;                    // the card's top folder while it is home; empty: no card or lent
    uint64_t card_free = 0, card_total = 0; // bytes, as About reads them
    std::string headphones;              // Found OS 0.10.14: the pair Settings plays ("" Off), marked on the page
};

class WebApp {
public:
    ~WebApp() { stop(); }
    bool start(std::string& error);
    void stop();
    // Service thread, every pass.
    void publish(const Facts& facts);
    bool take_note(std::string& text);                    // "Installed Melodee Poly", for the header
    bool take_files_changed() { return files_changed.exchange(false); } // the page changed the card: look again
    bool take_headphones_changed() { return headphones_changed.exchange(false); } // a pair loaded or deleted: read again

private:
    Reply handle(const Request& request, const Body& body);
    Reply status();
    Reply plugins();
    Reply upload_plugin(const Request& request, const Body& body);
    Reply delete_plugin(const Request& request); // ?file=<name in Melodee/Plugins>, bundle or folder and all
    // Found OS 0.10.14: headphone profiles in FoundOS/Headphones (shell/headphone_files.h).
    Reply headphones();
    Reply upload_headphones(const Request& request, const Body& body); // ?name=<the file's name>, the text as the body
    Reply delete_headphones(const Request& request); // ?file=<name>.txt
    Reply list_files(const Request& request);
    Reply send_file(const Request& request);
    Reply upload_file(const Request& request, const Body& body);
    Reply make_folder(const Request& request);
    Reply delete_entry(const Request& request);
    Facts current();
    Server server;
    Mdns mdns; // melodee.local
    std::mutex lock;
    Facts facts;
    std::string note;
    std::atomic<bool> files_changed {false};
    std::atomic<bool> headphones_changed {false};
};

} // namespace melodee::web
