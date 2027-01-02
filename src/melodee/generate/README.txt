Generate's grooves in Found OS
==============================

gen_stats.h is Generate for MPC's own, copied unchanged from ~/_mpc-vst-generate's vst/ at its commit f732783
(2026-11-20; its vst/ last changed in 0428225, 2026-11-12, Generate 1.3). gen_stats.h is the statistics Generate's page measured from the Groove MIDI Dataset
(Google LLC, CC BY 4.0, credited in its own header) and from a notebook of written drum patterns, read out of the page
by Generate's tools/extract_stats.py, so it is never edited here: change it in Generate and copy it again.
tests/test_found.py checks that it is still Generate's, byte for byte.

  gen_stats.h  sha256 eda40c7fcfed480a...

LICENSE: gen_stats.h and generate_groove.h are Sample Found's, under the AGPL-3.0-only like the rest of Found OS
(LICENSE.md beside them), relicensed from the PolyForm Shield License 1.0.0 on 2026-12-14, earlier commits included.
Generate for MPC and Generate's other copies keep their own license. The dataset's CC BY credit travels with
gen_stats.h.

What Found OS adds around them (generate_groove.h, in this folder) is a port of the plugin's engine (generate_vst.c,
1.3), function for function under the plugin's names: a groove from the seed of its number, the takes, the
densities, Feel, the lists the punch-ins play from (the groove, Fill's three, Strip, Half-time), the punch-ins
decided a 32nd at a time with Hold's latching, and the plugin's run(), which works each 32nd out a 16th ahead and
works it out again when a press or release lands on or before it. tests/found_generate.cpp holds it to the plugin's
own code against tests/generate_fixture.h, which tools/generate_fixture.c writes from the plugin itself (65,060
cases, all 100 grooves).

Found OS's own, not in the plugin it was copied from (Found OS 1.0, 2027-01-01): Timing, every drum but the kick up to
40 ms early or late, as on Frank x FM-1. The Player moves a hit as it plays it, by milliseconds at the tempo then, so
the kick, the punch-ins' choices and a groove's number never change and at 0 every case above still matches the plugin.
A hit stays inside its own bar (the FM-1: inside the two bars), since a sequence here can be one bar or three. tests/found_generate.cpp's timing_cases() holds it.

Also Found OS's own (1.0.1, 2027-01-02): where the sequence isn't whole pairs of bars, a hit of bar 2's first beat that
Feel plays early is played on the beat (bars_apart(), on_its_bar()). A one-bar sequence plays only bar 1 of a groove,
so until then that hit sounded at the end of the bar with nothing after it, in 11 of the 100 grooves with Feel at
Rigid or looser. In two bars, four or eight every case still matches the plugin.

Left out, as the plugin's answers to MPC's host that Found OS does not have: the VST2 interface, the ALSA port and its
MIDI out (Found OS plays the pads itself, so a hit's length and ending what sounds on a stop or a jump are the
caller's), the log, the threads and the mutex handoff, the knob positions and the Q-Link touch filter,
audioMasterAutomate and the lanes it reports to the page, the state chunk, the echo guard and pad_of (Found OS knows
which pad was pressed), and the screen corner's code and words.

Exactness, measured 2026-11-28: every pad, velocity, note and 32nd matches the plugin on every build tried. A hit's
time matches to the last bit wherever the two are built alike: on the Mac without fused multiply-adds (the fixture),
on glibc without them (the same bits as the plugin's armhf build for the One+), and with Found OS's compiler and flags
(g++ 12, -std=c++17 -O2, arm64, in its build container), the same bits as the plugin's own arm64 build for the Live
III, flags and all. The plugin's own builds differ from each other there by up to 1.24e-12 quarter notes (glibc's sin
is not Apple's in the last bit, and gcc fuses multiplies into adds on arm64), which is why the test holds each case's
times to a millionth of a quarter note and the whole run's to the last bit only on an arm64 Mac.
