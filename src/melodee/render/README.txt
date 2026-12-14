Render's chord engine in Found OS
==================================

engine.h and engine_data.h are Render for MPC's own engine, copied unchanged from
~/_mpc-vst-render/vst/ at its commit 17a3451 (2026-11-22, Render 0.6). They are render.html's
generator in C, held to the web page chord for chord by that repository's tools/parity.py, so they
are never edited here: change them in Render and copy them again. tests/test_found.py checks that
these two files are still the same as Render's, byte for byte.

  engine.h       sha256 56063660b51d28da...
  engine_data.h  sha256 df81c05c56b8d03b...

LICENSE: every file in this folder is Sample Found's, under the AGPL-3.0-only like the rest of
Found OS (LICENSE.md beside them), relicensed from the PolyForm Shield License 1.0.0 on 2026-12-14,
earlier commits included. Render for MPC and Render's other copies keep their own license.

What Found OS adds around them, once written (render_chords.h, in this folder), is a port of the parts of Render's
plugin (render_vst.c) that turn the engine into sixteen pads: dealing rows, a pad's voicing, Genre
moving Size and Bass, and the player (Strum, Direction, Humanize, a release mid-strum). Render's
Learn, echo guard and MIDI port are the plugin's answers to MPC's host, and Found OS has none of
those problems, so they are left out.
