#!/usr/bin/env python3
"""Create a new zlib PSARC with added paths; copy original payloads verbatim.

Input is read-only. Output must not exist. Existing names cannot be replaced.
The manifest and offsets/block indices are rebuilt; original file hashes,
compression-size records, TOC extension bytes, and stored payloads are retained.
Verification is mandatory and compares every original compressed payload.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import struct
import zlib
from pathlib import Path, PurePosixPath

from psarc_select import Psarc


def digest_range(stream, offset: int, length: int) -> str:
    stream.seek(offset)
    digest = hashlib.sha256()
    while length:
        data = stream.read(min(length, 4 * 1024 * 1024))
        if not data:
            raise EOFError("truncated stored entry payload")
        digest.update(data)
        length -= len(data)
    return digest.hexdigest()


def entry_sizes(archive: Psarc, index: int) -> list[int]:
    entry = archive.entries[index]
    count = (entry.length + archive.block_size - 1) // archive.block_size
    sizes = archive.compressed_sizes[entry.zindex:entry.zindex + count]
    if len(sizes) != count:
        raise ValueError("entry block table exceeds TOC")
    return sizes


def stored_length(archive: Psarc, index: int) -> int:
    remaining = archive.entries[index].length
    length = 0
    for size in entry_sizes(archive, index):
        expected = min(remaining, archive.block_size)
        length += size or expected
        remaining -= expected
    return length


def encode(data: bytes, block_size: int) -> tuple[bytes, list[int]]:
    blocks, sizes = [], []
    for start in range(0, len(data), block_size):
        raw = data[start:start + block_size]
        compressed = zlib.compress(raw, 9)
        if len(compressed) < len(raw):
            blocks.append(compressed)
            sizes.append(len(compressed))
        else:
            blocks.append(raw)
            sizes.append(0 if len(raw) == block_size else len(raw))
    return b"".join(blocks), sizes


def clean_name(name: str) -> str:
    if "\\" in name or "\n" in name or "\r" in name or "\0" in name:
        raise ValueError(f"invalid archive path: {name!r}")
    path = PurePosixPath(name)
    if not name or path.is_absolute() or ".." in path.parts or ":" in name:
        raise ValueError(f"archive path must be relative and canonical: {name!r}")
    if str(path) != name or name == ".":
        raise ValueError(f"noncanonical archive path: {name!r}")
    return name


def add_files(source: Path, output: Path, additions: list[tuple[str, Path]]) -> dict:
    if source.resolve() == output.resolve() or output.exists():
        raise ValueError("output must be a new path distinct from the input")
    if not additions:
        raise ValueError("at least one addition is required")
    archive = Psarc(source)
    try:
        if archive.algorithm != "zlib" or archive.flags != 0:
            raise ValueError("only unencrypted, case-sensitive zlib PSARC flags=0 supported")
        archive.stream.seek(0)
        header = archive.stream.read(32)
        old_toc, entry_size, old_count, block_size, _ = struct.unpack(">5I", header[12:])
        if old_toc < 32 + entry_size * old_count or not block_size:
            raise ValueError("invalid input TOC")
        raw_rows = [archive.stream.read(entry_size) for _ in range(old_count)]
        names = list(archive.names)
        old_manifest = archive.read_entry(0)
        if old_manifest.decode("utf-8-sig").splitlines() != names:
            raise ValueError("input manifest uses noncanonical path separators")
        seen = set(names)
        added_data = []
        for name, path in additions:
            clean_name(name)
            if name in seen:
                raise ValueError(f"duplicate/existing archive path: {name}")
            seen.add(name)
            names.append(name)
            data = path.read_bytes()
            added_data.append((name, data, hashlib.sha256(data).hexdigest()))
        # Preserve the original manifest's BOM and trailing-newline convention.
        bom = b"\xef\xbb\xbf" if old_manifest.startswith(b"\xef\xbb\xbf") else b""
        newline = b"\r\n" if b"\r\n" in old_manifest else b"\n"
        manifest = bom + newline.join(name.encode("utf-8") for name in names)
        if old_manifest.endswith(b"\n"):
            manifest += newline
        manifest_payload, manifest_sizes = encode(manifest, block_size)
        # Each row: raw metadata, expanded length, size records, source location.
        plans = [(raw_rows[0], len(manifest), manifest_sizes, ("new", manifest_payload))]
        for index in range(1, old_count):
            entry = archive.entries[index]
            length = stored_length(archive, index)
            if entry.offset < old_toc or entry.offset + length > source.stat().st_size:
                raise ValueError(f"entry {index} points outside input payload")
            plans.append((raw_rows[index], entry.length, entry_sizes(archive, index),
                          ("old", entry.offset, length)))
        for name, data, _ in added_data:
            payload, sizes = encode(data, block_size)
            row = hashlib.md5(name.encode("utf-8")).digest() + bytes(entry_size - 16)
            plans.append((row, len(data), sizes, ("new", payload)))
        size_width = max(1, ((block_size - 1).bit_length() + 7) // 8)
        count = len(plans)
        all_sizes = [size for _, _, sizes, _ in plans for size in sizes]
        toc_length = 32 + entry_size * count + size_width * len(all_sizes)
        offset, zindex = toc_length, 0
        rows = []
        for raw, length, sizes, location in plans:
            rows.append(raw[:16] + zindex.to_bytes(4, "big") +
                        length.to_bytes(5, "big") + offset.to_bytes(5, "big") + raw[30:])
            zindex += len(sizes)
            offset += len(location[1]) if location[0] == "new" else location[2]
        output.parent.mkdir(parents=True, exist_ok=True)
        with output.open("xb") as target:
            target.write(header[:12] + struct.pack(">5I", toc_length, entry_size, count,
                                                 block_size, archive.flags))
            target.write(b"".join(rows))
            target.write(b"".join(size.to_bytes(size_width, "big") for size in all_sizes))
            for _, _, _, location in plans:
                if location[0] == "new":
                    target.write(location[1])
                    continue
                archive.stream.seek(location[1])
                remaining = location[2]
                while remaining:
                    data = archive.stream.read(min(remaining, 4 * 1024 * 1024))
                    if not data:
                        raise EOFError("input truncated while copying")
                    target.write(data)
                    remaining -= len(data)
        rebuilt = Psarc(output)
        try:
            if rebuilt.names != names or rebuilt.read_entry(0) != manifest:
                raise ValueError("rebuilt manifest verification failed")
            rebuilt.stream.seek(32)
            new_rows = [rebuilt.stream.read(entry_size) for _ in range(count)]
            for index in range(1, old_count):
                if (raw_rows[index][:16] != new_rows[index][:16] or
                        raw_rows[index][30:] != new_rows[index][30:] or
                        archive.entries[index].length != rebuilt.entries[index].length or
                        entry_sizes(archive, index) != entry_sizes(rebuilt, index)):
                    raise ValueError(f"original metadata changed for entry {index}")
                length = stored_length(archive, index)
                old_hash = digest_range(archive.stream, archive.entries[index].offset, length)
                new_hash = digest_range(rebuilt.stream, rebuilt.entries[index].offset, length)
                if old_hash != new_hash:
                    raise ValueError(f"original payload changed for entry {index}")
            for index, (name, data, digest) in enumerate(added_data, start=old_count):
                if hashlib.sha256(rebuilt.read_entry(index)).hexdigest() != digest:
                    raise ValueError(f"addition verification failed: {name}")
        finally:
            rebuilt.close()
        return {"source": str(source.resolve()), "output": str(output.resolve()),
                "original_payloads_verified": old_count - 1,
                "output_bytes": output.stat().st_size,
                "additions": [{"path": name, "bytes": len(data), "sha256": digest}
                              for name, data, digest in added_data]}
    finally:
        archive.close()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--add", nargs=2, action="append", metavar=("ARCHIVE_PATH", "FILE"), required=True)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    report = add_files(args.source, args.output, [(name, Path(path)) for name, path in args.add])
    if args.report:
        if args.report.resolve() in (args.source.resolve(), args.output.resolve()):
            raise ValueError("report cannot overwrite an archive")
        with args.report.open("x", encoding="utf-8") as stream:
            json.dump(report, stream, indent=2)
            stream.write("\n")
    print(f"Created {report['output_bytes']:,} bytes; verified {report['original_payloads_verified']} "
          f"unchanged payloads and {len(report['additions'])} additions.")


if __name__ == "__main__":
    main()
