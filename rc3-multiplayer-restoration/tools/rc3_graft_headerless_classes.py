#!/usr/bin/env python3
"""Append headerless (logic-only) Moby class rows to a converted RC3 engine.

Retail Vita campaign levels register native weapon logic classes such as the
N60 shot controller 0x1851 as model-table rows whose header pointer is zero.
Converted multiplayer levels lack those rows, so spawning the class indexes the
class tables with 0xFF.  This tool relocates the model index table to the end
of the file and appends one zero-pointer row per requested class; existing
model payload and pointers are untouched.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path


def u32(data: bytes | bytearray, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def model_rows(data: bytes | bytearray) -> tuple[int, list[tuple[int, int]]]:
    table = u32(data, 0)
    count = u32(data, table)
    if count <= 0 or count > 0x1000:
        raise ValueError(f"invalid Moby model count {count} at {table:#x}")
    return table, [
        (struct.unpack_from("<H", data, table + 4 + i * 8)[0],
         u32(data, table + 8 + i * 8))
        for i in range(count)
    ]


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("target_engine", type=Path)
    parser.add_argument("output_engine", type=Path)
    parser.add_argument("classes", nargs="+", help="hex class ids")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()

    target = bytearray(args.target_engine.read_bytes())
    old_table, rows = model_rows(target)
    present = {cls for cls, _ in rows}
    wanted = []
    for text in args.classes:
        cls = int(text, 16)
        if cls in present or cls in wanted:
            raise SystemExit(f"class {cls:#06x} already present or repeated")
        wanted.append(cls)
    if len(rows) + len(wanted) + 2 > 0xF0:
        raise SystemExit("class table would exceed 240 runtime indices")

    while len(target) & 0xF:
        target.append(0)
    new_table = len(target)
    target.extend(target[old_table:old_table + 4 + len(rows) * 8])
    for cls in wanted:
        target.extend(struct.pack("<HHI", cls, 0, 0))
    struct.pack_into("<I", target, new_table, len(rows) + len(wanted))
    struct.pack_into("<I", target, 0, new_table)

    table, rebuilt = model_rows(target)
    if table != new_table or rebuilt[:len(rows)] != rows or \
            [c for c, p in rebuilt[len(rows):] if p == 0] != wanted:
        raise SystemExit("post-graft verification failed")

    args.output_engine.parent.mkdir(parents=True, exist_ok=True)
    args.output_engine.write_bytes(target)
    report = {
        "target": str(args.target_engine),
        "output": str(args.output_engine),
        "old_table": f"0x{old_table:08X}",
        "new_table": f"0x{new_table:08X}",
        "old_count": len(rows),
        "new_count": len(rebuilt),
        "added_headerless": [f"0x{c:04X}" for c in wanted],
        "output_sha256": hashlib.sha256(target).hexdigest().upper(),
    }
    if args.report:
        args.report.write_text(json.dumps(report, indent=2) + "\n",
                               encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
