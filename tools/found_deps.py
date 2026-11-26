#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
"""Fetch the pinned dependencies without the stem separator's (Patrick doesn't want stems, question 46)."""
from pathlib import Path
import importlib.util
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def load(path, name):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


base = load(ROOT / "base/tools/dependencies.py", "sample_base_dependencies")
juce = ROOT / "build/deps/JUCE"
if not juce.exists():
    juce.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["git", "-c", "advice.detachedHead=false", "clone", "-q", "--depth", "1", "--branch", "9.0.5",
                    "https://github.com/juce-framework/JUCE.git", str(juce)], check=True)
if subprocess.check_output(["git", "-C", str(juce), "rev-parse", "HEAD"], text=True).strip() != base.JUCE_REVISION:
    raise SystemExit("JUCE revision mismatch; remove build/deps/JUCE and rebuild")
app = load(ROOT / "src/melodee/dependencies.py", "app_dependencies")
app.prepare_stems = lambda root: None
app.prepare(ROOT)
print("dependencies ready, stems left out")
