Found OS {version} for the Akai MPC Sample
==========================================

Found OS runs on the Akai MPC Sample in place of Akai's app, started from
the microSD card. It is built around the old MPC way of working: sixteen
tracks, one to a pad, recorded into sequences that a song arranges. Frank
writes drum grooves and Wren plays chords; both are built in.

Found OS changes nothing inside the MPC. It runs from files on the card,
and when it stops, or fails to start, Akai's app comes back.

Found OS is used day to day on one MPC Sample, on firmware 1.4.0.8. Not
tested: firmware 1.3.0.12 and 1.4.0.7, and opening projects from much
older builds.


Before you start
----------------
- Not affiliated with, endorsed by or supported by Akai Professional or
  inMusic. MPC and MPC Sample are trademarks of inMusic Brands.
- Back up your card first.
- On firmware 1.4, Found OS needs Developer Mode, which lets a computer on
  the MPC's USB-C port log in as root with no password. The stock app also
  has code that can mark the MPC's boot settings as having used Developer
  Mode. What either means for a warranty is not known.
- It starts only on the firmware it knows (below). After an update to any
  other firmware it doesn't start, and Akai's app runs as before.
- It comes as is, with no warranty, as the license says.


Requirements
------------
- An Akai MPC Sample on firmware 1.3.0.12, 1.4.0.7 or 1.4.0.8. Found OS
  has been tested on 1.4.0.8 only; the runtime under it starts on all
  three.
- On firmware 1.4: Developer Mode on, in the stock app's Settings on the
  DEV ENHANCEMENTS (BETA) page.
- A microSD card.


Install
-------
1. Back up the card. If it has a folder named "autorun" or a file named
   "autorun.sh" at its top level, move them somewhere safe: Found OS's
   replace them.
2. Unzip the release. It holds the folder "autorun" and the file
   "autorun.sh". Copy both to the top level of the card. Do not edit or
   rename anything inside them: the MPC does not start an autorun whose
   files have changed.
3. Optional: to use plug-ins, make a folder named "Plugins" inside the
   "FoundOS" folder on the card ("FoundOS/Plugins") and copy your plug-ins
   into it. A plug-in's release zip can go in as it is: Found OS unzips it
   the next time the plug-in picker opens.
4. On firmware 1.4, turn on Developer Mode in the stock app: Settings,
   on the DEV ENHANCEMENTS (BETA) page. Then switch the MPC off.
5. Put the card in the MPC and switch it on. The stock app starts first.
   On firmware 1.4 it asks whether to run the card's autorun script: press
   Yes. A few seconds later Found OS starts, with a new project open on
   the mixer's OVERVIEW.

Projects are saved in "FoundOS/Projects" on the card.

While Found OS runs, connect the MPC to a computer with USB-C and open
http://foundos.local in a browser. The page installs plug-ins, moves files
to and from the card, and holds the quickstart and the user guide. Both
are also in the source:
https://github.com/samplefound/found-os/blob/{version}/docs/QUICKSTART.md
https://github.com/samplefound/found-os/blob/{version}/docs/GUIDE.md


Update
------
Found OS has no updater. Delete "autorun" and "autorun.sh" from the card,
then copy the new version's in. Your projects are in "FoundOS", so leave
that folder alone.

A Melodee release zip on the card, or sent from the web page, is never
installed.


Back to the stock app
---------------------
- Press POWER briefly. On the Exit screen, press B3 (MPC APP): Found OS
  saves the project and the stock app runs until the next time the MPC is
  switched on. B2 (POWER OFF) saves the project and switches the MPC off.
- To stop Found OS from starting, delete the "autorun" folder and the
  "autorun.sh" file from the card (and put back any you moved away). Your
  projects stay in the "FoundOS" folder.
- Developer Mode is a separate setting in the stock app. Switch it off too
  if you no longer need it.


If it does not start
--------------------
Check that the firmware is 1.3.0.12, 1.4.0.7 or 1.4.0.8 (with Developer
Mode on) and that the "autorun" folder and "autorun.sh" sit at the top
level of the card. After a crash, Found OS writes a report to the card's
"FoundOS/Crashes" folder. Add it when you report a problem:
https://github.com/samplefound/found-os/issues


Version and source
------------------
Found OS {version}, source commit {commit}
Source code: {source}
Its runtime and its engine and model, the source's base/ and core/:
https://github.com/samplefound/found-os-base
https://github.com/samplefound/found-os-core


Credits
-------
Found OS started from Melodee (https://github.com/keremimo/melodee-sample)
by Kerem Kiliç (Ellic Studio), as it stood on 2026-11-25 (commit c14eec5),
and has been changed by Sample Found from there. It is not Melodee, and is
not made or supported by Ellic Studio. The runtime under it, found-os-base,
and its engine and model, found-os-core, are forks of his sample-base and
ellic-core.

Frank's groove statistics are adapted from the Groove MIDI Dataset
(https://magenta.tensorflow.org/datasets/groove) by Google LLC, licensed
CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/): its 4/4
performances in funk, hip hop and soul, cut into two-bar windows and
reduced to per-pad step statistics. No MIDI from the dataset is included.
A fourth style is measured from a notebook of written drum patterns,
reduced the same way, and no pattern from it is included.


License
-------
Found OS is licensed under the GNU Affero General Public License, version
3 only (licenses/LICENSE-AGPL-3.0.txt, in this folder). In plain words: you
may use it, change it and share it, and whoever shares a build, changed or
not, shares its source under the same license. The license text is what
governs.

Each file of the source keeps the license and copyright its header names:
- Files Sample Found wrote for Found OS: AGPL-3.0-only, Copyright (C) 2026
  Sample Found.
- Melodee's files: Kerem Kiliç's copyright, AGPL-3.0-only in src/ and
  base/, MIT in core/ (licenses/ellic-core-LICENSE.txt).
- Frank's and Wren's engines, in src/melodee/generate/ and
  src/melodee/render/: AGPL-3.0-only, Copyright (C) 2026 Sample Found,
  in each folder's LICENSE.md (licenses/Frank-LICENSE.md and
  Wren-LICENSE.md).

The licenses folder also holds the licenses of what the program carries:
JUCE and the libraries inside it (juce/, with JUCE.spdx.json), the VST3
SDK, the CLAP headers, the LV2 libraries, the plug-ins' runtime
(armhf-runtime/), the kernel modules (GPL-2.0) and the fonts (SIL Open
Font License 1.1). THIRD_PARTY.md, beside them, says where each comes from.
