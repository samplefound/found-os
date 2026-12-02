// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

// Answers multicast DNS (RFC 6762) for one name, "melodee.local", so a
// computer on the MPC's USB-C network opens the web page (web/web_app.h) at
// http://melodee.local. Only A questions for that name are answered, with
// the MPC's IPv4 address on the interface the question came in on.
// systemd-resolved keeps answering for the MPC's own name (mpc-sample.local)
// on the same port: both sockets share it (SO_REUSEADDR), and each multicast
// packet reaches both. It stops with Melodee, so the name goes with it.
namespace melodee::web {

constexpr const char* mdns_name = "foundos.local";

// The MPC's IPv4 address (network order) and the interface it is on (usb0), or 0 for both while it has none: no
// cable, no computer yet, or usb0 between losing its carrier and getting its address back (a rebind).
struct MdnsLink { uint32_t address = 0; unsigned index = 0; };
// The first interface up that is not loopback and has an IPv4 address (usb0; the radios are off).
MdnsLink mdns_own_link();

// What the responder does as the link comes and goes. Found OS started with the cable out never answered for the
// name (found 2026-12-01: started once, "no network", never again), so the responder follows the link instead:
// the group joined on the link's interface once it has an address (again on a new interface), and the name
// announced again each time the address comes back. Each pass `next` is told the link as it is now; after a join
// is tried, `joined_on` is told the interface it worked on, or 0 to try again next pass.
class MdnsFollow {
public:
    struct Step {
        unsigned leave = 0, join = 0; // interfaces to leave the group on and join it on, 0 none
        bool announce = false;        // announce the name twice, a second apart
    };
    Step next(const MdnsLink& now);
    void joined_on(unsigned index) { joined = index; }
private:
    unsigned joined = 0;
    uint32_t announced = 0;
};

class Mdns {
public:
    // `find`: where the MPC is now (mdns_own_link(), or a test's own).
    explicit Mdns(std::function<MdnsLink()> find = mdns_own_link) : find(std::move(find)) {}
    ~Mdns() { stop(); }
    // Its own thread, whether or not the MPC has a network yet; false only when the socket can't be made.
    bool start(std::string& error);
    void stop();

private:
    void run();
    std::function<MdnsLink()> find;
    int socket_fd = -1;
    std::atomic<bool> stopping {false};
    std::thread thread;
};

// The answer to one mDNS packet `query` (`size` bytes) for `name` at
// `address` (network order), or empty when it asks nothing of `name`.
// `legacy`: a one-shot query from a port other than 5353, answered with
// its id and question, as RFC 6762 6.7 says. Plain C++, for the tests.
std::vector<uint8_t> mdns_answer(const uint8_t* query, size_t size, const std::string& name, uint32_t address, bool legacy);
// An unsolicited announcement of `name` at `address`.
std::vector<uint8_t> mdns_announce(const std::string& name, uint32_t address);

} // namespace melodee::web
