#!/usr/bin/env python3
"""Add RC3 Vita's native class-0x0047 wrench controller to a converted level.

The converted multiplayer package already contains the visible PS3 multiplayer
wrench model (0x18AB).  Keep that row: it is useful as a callback-inert cosmetic
child.  The retained Vita controller (0x0047) is appended as an additional model
table row and its self-relative payload is copied intact.  Its header contains
animation/collision/controller metadata but no direct mesh, so engine_vert/vram
remain unchanged.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
from pathlib import Path


NATIVE_WRENCH = 0x0047
LEGACY_MP_WRENCH = 0x18AB


def u32(data: bytes | bytearray, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


def model_rows(data: bytes | bytearray) -> tuple[int, list[tuple[int, int, int]]]:
    table = u32(data, 0)
    count = u32(data, table)
    if count <= 0 or count > 0x1000:
        raise ValueError(f"invalid Moby model count {count} at {table:#x}")
    rows = []
    for index in range(count):
        row = table + 4 + index * 8
        model_id = struct.unpack_from("<H", data, row)[0]
        pointer = u32(data, row + 4)
        rows.append((model_id, pointer, row))
    return table, rows


def one_row(rows: list[tuple[int, int, int]], model_id: int) -> tuple[int, int, int]:
    matches = [row for row in rows if row[0] == model_id]
    if len(matches) != 1:
        raise ValueError(
            f"expected exactly one {model_id:#06x} row, found {len(matches)}"
        )
    return matches[0]


def sha256(data: bytes | bytearray) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("source_engine", type=Path)
    parser.add_argument("target_engine", type=Path)
    parser.add_argument("output_engine", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()

    source = args.source_engine.read_bytes()
    target = bytearray(args.target_engine.read_bytes())
    _, source_rows = model_rows(source)
    target_table, target_rows = model_rows(target)

    _, source_start, _ = one_row(source_rows, NATIVE_WRENCH)
    if not source_start:
        raise SystemExit("native wrench row is headerless")
    following = sorted(
        pointer for _, pointer, _ in source_rows if pointer > source_start
    )
    source_end = following[0] if following else u32(source, 0x48)
    if source_end <= source_start or source_end > len(source):
        raise SystemExit("could not bound native wrench resource blob")
    blob = source[source_start:source_end]

    native_matches = [row for row in target_rows if row[0] == NATIVE_WRENCH]
    if native_matches:
        raise SystemExit("target already contains native wrench class 0x0047")
    _, legacy_pointer, _ = one_row(target_rows, LEGACY_MP_WRENCH)

    # The converted table is immediately followed by model payload. Relocate
    # the small index table to the appended region so it can grow by one row
    # without moving any existing model payload or changing its pointers.
    old_count = len(target_rows)

    while len(target) & 0xF:
        target.append(0)
    graft_pointer = len(target)
    target.extend(blob)
    while len(target) & 0xF:
        target.append(0)
    relocated_table = len(target)
    old_table_bytes = target[target_table:target_table + 4 + old_count * 8]
    target.extend(old_table_bytes)
    target.extend(b"\0" * 8)
    new_row = relocated_table + 4 + old_count * 8
    struct.pack_into("<I", target, relocated_table, old_count + 1)
    struct.pack_into("<H", target, new_row, NATIVE_WRENCH)
    struct.pack_into("<I", target, new_row + 4, graft_pointer)
    struct.pack_into("<I", target, 0, relocated_table)

    # Reparse the modified table and verify the only 0x0047 row points at the
    # appended payload while the table itself stayed in place.
    rebuilt_table, rebuilt_rows = model_rows(target)
    rebuilt = one_row(rebuilt_rows, NATIVE_WRENCH)
    rebuilt_legacy = one_row(rebuilt_rows, LEGACY_MP_WRENCH)
    if (rebuilt_table != relocated_table or rebuilt[1] != graft_pointer or
            rebuilt_legacy[1] != legacy_pointer):
        raise SystemExit("post-graft model table verification failed")
    if target[graft_pointer:graft_pointer + len(blob)] != blob:
        raise SystemExit("post-graft payload verification failed")

    args.output_engine.parent.mkdir(parents=True, exist_ok=True)
    args.output_engine.write_bytes(target)
    report = {
        "source": str(args.source_engine),
        "target": str(args.target_engine),
        "output": str(args.output_engine),
        "preserved_visual_class": f"0x{LEGACY_MP_WRENCH:04X}",
        "preserved_visual_pointer": f"0x{legacy_pointer:08X}",
        "native_class": f"0x{NATIVE_WRENCH:04X}",
        "old_model_count": old_count,
        "new_model_count": old_count + 1,
        "old_table": f"0x{target_table:08X}",
        "relocated_table": f"0x{relocated_table:08X}",
        "new_row": f"0x{new_row:08X}",
        "source_range": [f"0x{source_start:08X}", f"0x{source_end:08X}"],
        "graft_pointer": f"0x{graft_pointer:08X}",
        "graft_size": len(blob),
        "input_sha256": sha256(args.target_engine.read_bytes()),
        "output_sha256": sha256(target),
    }
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
