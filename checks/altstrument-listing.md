# The Altstrument listing: info.yaml and its picture

Asked for 2027-01-02, once 1.0.0 was out. altstrument.org reads `info.yaml` from `main` and its words win over the
site's own entry, except for how it is installed, its tags and its picture, which are the site's.

## What everything should do

| # | Sequence | Expected | Test |
| --- | --- | --- | --- |
| 1 | `ifw check` in the repo's top folder (the `instrument-firmware` package) | Valid. One warning stays, that it has no copy of Altstrument's own schema | run it |
| 2 | The id | The same on every later version: a changed id is a new listing | `ent_GR3TMFHG1PWPZV09MTCDDQ12TG`, compare |
| 3 | Every claim | Said by the README, the guide or the last release's file in `checks/`, and nothing stronger | read each against them |
| 4 | Tested | One MPC Sample, firmware 1.4.0.8, this version only after it has passed on a unit | `checks/release-<version>.md` |
| 5 | The credit | Melodee by Kerem Kiliç (Ellic Studio), and the Groove MIDI Dataset | read |
| 6 | The warnings | Back up the card, the two that get replaced, Developer Mode and what it opens | read |
| 7 | `release_asset` | Matches the zip on the latest release, and only that | compare with the releases page |
| 8 | Every link | Opens | open each |
| 9 | The picture | 1280 x 720, in Neon, of the quiet house as on the startup screen, both windows turned; the name reads at 176 px wide, and a crop to 2:1 cuts nothing off; no maker's name and none of Melodee's art | look |
| 10 | Off-normal: a firmware between the three it knows | The range can't say "one of three", so the notes do | read `artifacts` |
| 11 | Off-normal: the site's own entry has a picture, or doesn't read this file | Its picture beats ours, so it needs a change on the site as well, sent after this is on `main` | see the entry |

After each release: rows 2 to 4 and 7, `tested`, and the "Version ... was tested" sentence.

## Results

Builder's run, 2027-01-02: rows 1 to 10 pass. Row 11 is drafted and waits.

The harsh critic, 2027-01-02, first pass: NOT YET. Fixed here:

1. Tune's line left out that the loop needs its tempo set before it can move.
2. Developer Mode's paragraph left out that Akai's app can mark the MPC's boot settings as having used it.
3. "The two likeliest keys" said more than the guide, which says to try both.
4. "Deleting the two" didn't name them, and "each pad is a track" beside "a chord on each pad" read as a contradiction.

5. "Changes nothing inside the MPC" became "installs nothing", because of the fault below. The README, the zip's README
   and the release notes still say the first, which is right again once 1.0.1 has the guard.

The critic's last pass, the same day: SHIP with those words.

Found on the way, in Found OS and not in the listing, and fixed in 1.0.1: `fill_sample_names()` in
`src/melodee/shell/sample_key_jobs.cpp` doesn't check where a sample is. One on the MPC's internal drive with `xxxbpm` or
`yy` in its name would be renamed there on a save, once its tempo or key was set by hand. Read, not tried.

## For 1.0.1, 2027-01-02

Nothing was merged before 1.0.1 came out, so the listing starts there. The picture is the quiet house Worn PK picked for
the startup screen, in place of the Overview. Its letters are solid, since an outline is lost at 176 px wide. The text names
fewer kinds of track and drops parameter locks, since Worn PK means to simplify Found OS. "Installs nothing inside the
MPC" stays: it is true and says less. Worn PK's seven steps on an MPC Sample, in `release-1.0.1.md`, are the test it claims.

The site's own entry was brought up to 1.0.0 by its owner the same day, so row 11 is now its picture, its list of files to
read and the version.

Rerun 2027-01-02 on `218fdb6`, by the builder and then the harsh critic: rows 1 to 10 pass, row 11 is drafted and waits.
The critic: SHIP, with this line to add.
