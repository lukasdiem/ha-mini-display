"""Checks that the ZHA quirk matches the firmware's attribute table.

Imports ha/zha_quirks/ha_mini_display.py (which validates and registers the
quirk with zha-quirks), then compares its attribute ids, types and enum values
with firmware/components/zigbee/include/hamd/zigbee/attributes.hpp.

Usage: python tools/check_quirk.py
"""

from __future__ import annotations

import importlib.util
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HEADER = ROOT / "firmware/components/zigbee/include/hamd/zigbee/attributes.hpp"
QUIRK = ROOT / "ha/zha_quirks/ha_mini_display.py"

ROW = re.compile(
    r"Attribute\{0x([0-9A-Fa-f]{4}), StateKey::(\w+), ZclType::(\w+), (\w+), (\w+), (\w+), (true|false)\}"
)
CLUSTER = re.compile(r"kClusterId = 0x([0-9A-Fa-f]{4});")
TYPE_IDS = {"Bool": 0x10, "Uint8": 0x20, "Uint16": 0x21, "Enum8": 0x30}


def number(text: str) -> int:
    return int(text, 0)


def main() -> int:
    header = HEADER.read_text(encoding="utf-8")
    rows = {number("0x" + m[0]): m for m in ROW.findall(header)}
    cluster_id = number("0x" + CLUSTER.search(header)[1])

    spec = importlib.util.spec_from_file_location("ha_mini_display", QUIRK)
    quirk = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(quirk)
    cluster = quirk.MiniDisplayCluster

    errors: list[str] = []
    if cluster.cluster_id != cluster_id:
        errors.append(f"cluster id {cluster.cluster_id:#06x} != firmware {cluster_id:#06x}")

    defs = {d.id: d for d in cluster.attributes.values()}
    if set(defs) != set(rows):
        errors.append(f"attribute ids differ: quirk {sorted(defs)} firmware {sorted(rows)}")

    for attr_id in sorted(set(defs) & set(rows)):
        _, key, zcl_type, lo, hi, _, _ = rows[attr_id]
        d = defs[attr_id]
        if d.manufacturer_code is not None:
            errors.append(f"{d.name}: must be sent without a manufacturer code")
        if d.zcl_type.value != TYPE_IDS[zcl_type]:
            errors.append(f"{d.name}: ZCL type {d.zcl_type.value:#04x} != firmware {zcl_type}")
        enum_values = getattr(d.type, "__members__", None)
        if zcl_type == "Enum8" and enum_values:
            low, high = number(lo), number(hi)
            for name, member in enum_values.items():
                if not low <= member.value <= high:
                    errors.append(f"{d.name}.{name} = {member.value} is outside firmware range {low}..{high}")

    for e in errors:
        print(f"error: {e}", file=sys.stderr)
    if not errors:
        print(f"quirk matches firmware: {len(rows)} attributes on cluster {cluster_id:#06x}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
