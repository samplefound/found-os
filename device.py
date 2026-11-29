#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-only
"""Run Found OS on an MPC Sample over SSH: the base's device.py
(base/device.py) with this repository's build, after reading the unit's model:
a Live 3 or a One+ answers SSH as root too, and this must never reach one. Same commands: start,
install-sd, uninstall-sd, status, ctl, screenshot (and stock)."""
from pathlib import Path
import importlib.util
import shlex
import sys

ROOT = Path(__file__).resolve().parent


def base_device():
    path = ROOT / "base/device.py"
    if not path.is_file():
        raise SystemExit("base/ is empty: run git submodule update --init")
    spec = importlib.util.spec_from_file_location("sample_base_device", path)
    module = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    module.BINARY = ROOT / "build/foundos"
    stock_identity = module.Device.check_identity

    def check_identity(self):
        model = self.run("tr -d '\\000' < /proc/device-tree/model").stdout.strip()
        if "MPC Sample" not in model:
            raise RuntimeError("This is not an MPC Sample: " + (model or "no model") + ". Nothing was changed.")
        stock_identity(self)
        print("Unit: " + model + ", firmware " + self.firmware())

    module.Device.check_identity = check_identity

    # A card the MPC Sample formats is named "MPC Sample", with a space: the base's card() splits its folder in two
    # and refuses, and scp -O hands the remote path to the unit's shell, which splits it too (Found OS 0.9.2,
    # 2026-11-29, before the first install-sd on Patrick's card).
    def card(self):
        listed = self.run('for d in /media/*/; do [ -d "$d" ] && echo "$d"; done', check=False).stdout.splitlines()
        found = [line.rstrip("/") for line in listed if line.strip()]
        if len(found) != 1:
            raise RuntimeError("Expected one SD card in the MPC")
        return found[0]

    stock_copy = module.Device.copy

    def copy(self, source, target):
        stock_copy(self, source, shlex.quote(target))

    module.Device.card = card
    module.Device.copy = copy
    return module


if __name__ == "__main__":
    base_device().cli(default_app="melodee")
