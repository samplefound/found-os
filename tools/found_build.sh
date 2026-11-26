#!/bin/sh
# Builds Found OS for the MPC Sample (linux/arm64) in its container: the program, then its self-test. No stems.
# Nothing here touches a unit or a card. FULL=1 also runs the test suites, the monkey test and the page previews.
set -eu
cd "$(dirname "$0")/.."
python3 tools/found_deps.py
MELODEE_VERSION=$(printf %s "${MELODEE_VERSION:-0.1-test}" | tr -cd 'A-Za-z0-9._+-')
export MELODEE_VERSION
docker build --platform linux/arm64 -t sample-base-builder base/tools
docker build --platform linux/arm64 -t found-os-builder tools/plugin_support
BIN=${BIN:-build/foundos}  # the program is renamed (tools/found_rename.py)
CMD="make -j8 && $BIN --self-test build/test.wav"
if [ "${FULL:-0}" = 1 ]; then CMD="$CMD && python3 -m unittest discover -s tests && python3 -m unittest discover -s core/tests && $BIN --melodee-monkey && mkdir -p build/preview && $BIN --melodee-preview build/preview"; fi
docker run --rm --platform linux/arm64 -v "$PWD:/work" -e MELODEE_VERSION found-os-builder sh -c "$CMD"
