#!/usr/bin/env python3
"""Convert RC3 PS3 SCREAM v5 sound banks to Vita SCREAM v12 banks.

The structural conversion is deterministic, but v5 stores a quantized pitch
while v12 stores the original compiled sample-rate float. Reference pairs are
therefore required to recover exact rates. Unseen rates are rejected unless
the caller explicitly permits interpolation.
"""

from __future__ import annotations

import argparse
import bisect
import hashlib
import json
import math
import struct
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path


class ConversionError(RuntimeError):
    pass


def sha256(data: bytes | bytearray) -> str:
    return hashlib.sha256(data).hexdigest().upper()


def align_up(value: int, alignment: int) -> int:
    return (value + alignment - 1) // alignment * alignment


@dataclass(frozen=True)
class SourceBank:
    data: bytes
    sblk_offset: int
    sblk_size: int
    data_offset: int
    data_size: int
    cue_offset: int
    grain_offset: int
    tone_offset: int
    name_offset: int
    cue_count: int
    grain_count: int
    stream_count: int
    grains: tuple[int, ...]
    tone_starts: tuple[int, ...]
    tone_sizes: dict[int, int]

    @classmethod
    def parse(cls, data: bytes) -> "SourceBank":
        if len(data) < 0x60:
            raise ConversionError("source bank is too small")

        u16 = lambda offset: struct.unpack_from(">H", data, offset)[0]
        u32 = lambda offset: struct.unpack_from(">I", data, offset)[0]
        if u32(0) != 3 or u32(4) != 2:
            raise ConversionError("source is not a two-section version-3 BNK")

        sblk_offset = u32(8)
        sblk_size = u32(0x0C)
        data_offset = u32(0x10)
        data_size = u32(0x14)
        if data[sblk_offset : sblk_offset + 4] != b"klBS":
            raise ConversionError("source does not contain a big-endian SBlk")
        if u32(sblk_offset + 4) != 5:
            raise ConversionError("source SBlk is not version 5")
        if data_offset + data_size != len(data):
            raise ConversionError("source data section does not end at EOF")

        cue_count, grain_count, stream_count = struct.unpack_from(
            ">3H", data, sblk_offset + 0x16
        )
        cue_offset = sblk_offset + u32(sblk_offset + 0x1C)
        grain_offset = sblk_offset + u32(sblk_offset + 0x20)
        tone_offset = sblk_offset + u32(sblk_offset + 0x34)
        name_offset = sblk_offset + u32(sblk_offset + 0x38)
        grains = tuple(u32(grain_offset + index * 8) for index in range(grain_count))
        tone_starts = tuple(sorted({value & 0xFFFFFF for value in grains if value >> 24 == 1}))
        if not tone_starts:
            raise ConversionError("source has no waveform records")
        tone_sizes = {
            start: (
                tone_starts[index + 1] if index + 1 < len(tone_starts) else name_offset - tone_offset
            )
            - start
            for index, start in enumerate(tone_starts)
        }

        for start, size in tone_sizes.items():
            if size < 0x60 or size % 8:
                raise ConversionError(
                    f"unsupported waveform record at 0x{tone_offset + start:X}: size 0x{size:X}"
                )

        return cls(
            data=data,
            sblk_offset=sblk_offset,
            sblk_size=sblk_size,
            data_offset=data_offset,
            data_size=data_size,
            cue_offset=cue_offset,
            grain_offset=grain_offset,
            tone_offset=tone_offset,
            name_offset=name_offset,
            cue_count=cue_count,
            grain_count=grain_count,
            stream_count=stream_count,
            grains=grains,
            tone_starts=tone_starts,
            tone_sizes=tone_sizes,
        )

    def tone_record(self, relative_offset: int) -> bytes:
        size = self.tone_sizes[relative_offset]
        start = self.tone_offset + relative_offset
        return self.data[start : start + size]

    def stream_key(self, tone: bytes) -> tuple[bytes, bytes]:
        stream_offset = int.from_bytes(tone[0x10:0x14], "big")
        stream_size = int.from_bytes(tone[0x14:0x18], "big")
        start = self.data_offset + stream_offset
        raw = self.data[start : start + stream_size]
        if len(raw) != stream_size or stream_size < 0x20:
            raise ConversionError(
                f"invalid stream range 0x{stream_offset:X}+0x{stream_size:X}"
            )
        return hashlib.sha256(raw[0x10:-0x10]).digest(), tone[2:4]


@dataclass
class RateMaps:
    composite: dict[tuple[bytes, bytes], bytes]
    tone: dict[bytes, bytes]
    tone_points: dict[int, list[tuple[int, float]]]
    reference_pairs: list[tuple[Path, Path]]


def parse_vita_rate_records(source: SourceBank, target: bytes) -> list[tuple[tuple[bytes, bytes], bytes]]:
    if len(target) < 0x70:
        raise ConversionError("reference Vita bank is too small")
    u16 = lambda offset: struct.unpack_from("<H", target, offset)[0]
    u32 = lambda offset: struct.unpack_from("<I", target, offset)[0]
    sblk = u32(8)
    if target[sblk : sblk + 4] != b"SBlk" or u32(sblk + 4) != 12:
        raise ConversionError("reference target is not a little-endian SBlk v12 bank")
    cue_count, grain_count, stream_count = struct.unpack_from("<3H", target, sblk + 0x38)
    if (cue_count, grain_count, stream_count) != (
        source.cue_count,
        source.grain_count,
        source.stream_count,
    ):
        raise ConversionError("reference source/target table counts differ")

    grain_offset = sblk + u32(sblk + 0x1C)
    tone_offset = sblk + u32(sblk + 0x2C)
    records: list[tuple[tuple[bytes, bytes], bytes]] = []
    for index, source_value in enumerate(source.grains):
        if source_value >> 24 != 1:
            continue
        target_value = u32(grain_offset + index * 8)
        if target_value >> 24 != 1:
            raise ConversionError(f"reference grain {index} is not a waveform")
        source_tone = source.tone_record(source_value & 0xFFFFFF)
        target_tone = tone_offset + (target_value & 0xFFFFFF)
        rate = target[target_tone + 0x4C : target_tone + 0x50]
        if len(rate) != 4:
            raise ConversionError(f"reference waveform {index} has no sample rate")
        records.append((source.stream_key(source_tone), rate))
    return records


def collect_reference_pairs(ps3_root: Path, vita_root: Path) -> list[tuple[Path, Path]]:
    pairs: list[tuple[Path, Path]] = []
    for vita in sorted(vita_root.glob("level*/sound.bnk")):
        ps3 = ps3_root / vita.parent.name / "sound.bnk"
        if ps3.is_file():
            pairs.append((ps3, vita))
    if not pairs:
        raise ConversionError("reference roots contain no matching level*/sound.bnk pairs")
    return pairs


def train_rates(reference_pairs: list[tuple[Path, Path]]) -> RateMaps:
    composite_values: dict[tuple[bytes, bytes], set[bytes]] = defaultdict(set)
    tone_values: dict[bytes, set[bytes]] = defaultdict(set)
    for ps3_path, vita_path in reference_pairs:
        source = SourceBank.parse(ps3_path.read_bytes())
        for key, rate in parse_vita_rate_records(source, vita_path.read_bytes()):
            composite_values[key].add(rate)
            tone_values[key[1]].add(rate)

    composite: dict[tuple[bytes, bytes], bytes] = {}
    for key, values in composite_values.items():
        if len(values) != 1:
            raise ConversionError("reference pairs disagree for an audio/pitch sample-rate key")
        composite[key] = next(iter(values))

    tone = {
        key: next(iter(values))
        for key, values in tone_values.items()
        if len(values) == 1
    }
    tone_points: dict[int, list[tuple[int, float]]] = defaultdict(list)
    for key, rate in tone.items():
        tone_points[key[0]].append((key[1], struct.unpack("<f", rate)[0]))
    for points in tone_points.values():
        points.sort()
    return RateMaps(composite, tone, dict(tone_points), reference_pairs)


def estimate_rate(tone_key: bytes, maps: RateMaps) -> float:
    center, fine = tone_key
    points = maps.tone_points.get(center, [])
    if len(points) < 2:
        raise ConversionError(
            f"cannot estimate unseen sample-rate key {tone_key.hex().upper()}"
        )

    fines = [point[0] for point in points]
    right = bisect.bisect_left(fines, fine)
    if right == 0:
        left, right = 0, 1
    elif right == len(points):
        left, right = len(points) - 2, len(points) - 1
    else:
        left = right - 1
    x0, y0 = points[left]
    x1, y1 = points[right]
    if x0 == x1:
        return y0
    ratio = (fine - x0) / (x1 - x0)
    return float(round(math.exp(math.log(y0) + ratio * (math.log(y1) - math.log(y0)))))


def resolve_rate(
    source: SourceBank,
    tone: bytes,
    maps: RateMaps,
    allow_estimated: bool,
    estimates: dict[str, float],
) -> bytes:
    composite_key = source.stream_key(tone)
    if composite_key in maps.composite:
        return maps.composite[composite_key]
    tone_key = composite_key[1]
    if tone_key in maps.tone:
        return maps.tone[tone_key]
    if not allow_estimated:
        raise ConversionError(
            f"no exact reference rate for tone key {tone_key.hex().upper()}"
        )
    rate = estimate_rate(tone_key, maps)
    estimates[tone_key.hex().upper()] = rate
    return struct.pack("<f", rate)


def convert_tone(source_tone: bytes, rate: bytes) -> bytes:
    target = bytearray(len(source_tone) + 0x30)
    struct.pack_into("<I", target, 0, 1)
    target[4:6] = source_tone[0:2]
    target[6:8] = source_tone[4:6][::-1]
    target[8:10] = source_tone[6:8][::-1]
    target[10:12] = source_tone[8:10]
    target[12:14] = source_tone[10:12][::-1]
    target[14:16] = source_tone[12:14][::-1]
    target[18] = source_tone[15]
    target[19] = source_tone[14] | 0x08
    struct.pack_into("<f", target, 0x18, 1.0)
    struct.pack_into("<f", target, 0x1C, 1.0)
    for offset in range(0x20, 0x38, 4):
        struct.pack_into("<f", target, offset, -1.0)
    struct.pack_into("<I", target, 0x44, int.from_bytes(source_tone[0x10:0x14], "big"))
    struct.pack_into("<I", target, 0x48, int.from_bytes(source_tone[0x14:0x18], "big"))
    target[0x4C:0x50] = rate
    for source_offset, target_offset in zip(range(0x24, 0x60, 4), range(0x54, 0x90, 4)):
        struct.pack_into(
            "<I",
            target,
            target_offset,
            int.from_bytes(source_tone[source_offset : source_offset + 4], "big"),
        )

    tail = source_tone[0x60:]
    copied_suffix = 24 if len(tail) % 16 == 8 else 0
    structured = tail[:-copied_suffix] if copied_suffix else tail
    for relative in range(0, len(structured), 16):
        packet = tail[relative : relative + 16]
        converted = bytearray(16)
        converted[0:4] = packet[0:4]
        for offset in (4, 6, 8, 10):
            converted[offset : offset + 2] = packet[offset : offset + 2][::-1]
        converted[12:16] = packet[12:16][::-1]
        target[0x90 + relative : 0xA0 + relative] = converted
    if copied_suffix:
        target[-copied_suffix:] = tail[-copied_suffix:]
    return bytes(target)


def convert_bank(
    source: SourceBank,
    maps: RateMaps,
    allow_estimated: bool,
) -> tuple[bytes, dict[str, float]]:
    data = source.data
    be32 = lambda offset: struct.unpack_from(">I", data, offset)[0]
    new_tone_offsets = {
        source_offset: source_offset + index * 0x30
        for index, source_offset in enumerate(source.tone_starts)
    }
    estimates: dict[str, float] = {}

    tones = bytearray()
    for source_offset in source.tone_starts:
        tone = source.tone_record(source_offset)
        rate = resolve_rate(source, tone, maps, allow_estimated, estimates)
        tones.extend(convert_tone(tone, rate))

    cues = bytearray()
    for index in range(source.cue_count):
        start = source.cue_offset + index * 0x0C
        record = data[start : start + 0x0C]
        converted = bytearray(0x24)
        struct.pack_into("<I", converted, 0, 1)
        converted[4:8] = record[0:4]
        converted[8] = record[4]
        converted[9] = record[5]
        converted[10] = record[7]
        converted[11] = 1
        struct.pack_into("<I", converted, 0x0C, int.from_bytes(record[8:12], "big"))
        struct.pack_into("<f", converted, 0x10, 1.0)
        cues.extend(converted)

    same_endian_opcodes = {0x14, 0x18, 0x1A, 0x20, 0x26, 0x29, 0x2B}
    grains = bytearray()
    for index, value in enumerate(source.grains):
        opcode = value >> 24
        parameter = value & 0xFFFFFF
        if opcode == 1:
            converted_value = 0x01000000 | new_tone_offsets[parameter]
        elif opcode in (4, 0x30):
            converted_parameter = parameter + 0x30 * bisect.bisect_right(
                source.tone_starts, parameter
            )
            converted_value = opcode << 24 | converted_parameter
        elif opcode in same_endian_opcodes:
            converted_value = value
        else:
            converted_value = (
                opcode << 24
                | (value & 0xFF) << 16
                | value & 0xFF00
                | (value >> 16) & 0xFF
            )
            argument = value >> 16 & 0xFF
            if opcode == 0x1C and argument == 0x9C:
                converted_value = opcode << 24 | 0x9D
            if opcode == 0x1D and argument in (0x01, 0x0A, 0xC1):
                converted_value = opcode << 24 | {0x01: 0, 0x0A: 9, 0xC1: 0xC2}[argument]
        second = be32(source.grain_offset + index * 8 + 4)
        grains.extend(struct.pack("<II", converted_value, second))

    table1 = 0x50
    table2 = table1 + len(cues)
    table3 = table2 + len(grains)
    table4 = table3 + len(tones)
    sblk_size = (
        source.sblk_size
        + 0x10
        + source.cue_count * 0x18
        + len(source.tone_starts) * 0x30
        + 9
    )
    data_offset = source.sblk_offset + align_up(sblk_size, 0x10)

    names = bytearray(
        data[source.name_offset : source.sblk_offset + source.sblk_size]
    )
    struct.pack_into("<I", names, 8, int.from_bytes(names[8:12], "big"))
    struct.pack_into("<I", names, 12, int.from_bytes(names[12:16], "big"))
    for index in range(source.cue_count):
        record = 0x10 + index * 0x10
        for relative, size in ((0, 4), (4, 4), (8, 2), (10, 2), (12, 2), (14, 2)):
            start = record + relative
            names[start : start + size] = names[start : start + size][::-1]
    names.extend(b"\0\0\0\0\1\0\0\0\0")
    padding = data_offset - (source.sblk_offset + table4 + len(names))
    if padding < 0:
        raise ConversionError("converted metadata exceeded the computed data offset")
    names.extend(bytes(padding))

    sblk_header = bytearray(0x50)
    struct.pack_into(
        "<9I",
        sblk_header,
        0,
        0x6B6C4253,
        12,
        3,
        0,
        0,
        0x100,
        table1,
        table2,
        0,
    )
    struct.pack_into(
        "<5I",
        sblk_header,
        0x24,
        sblk_size - 9,
        table4,
        table3,
        table4,
        0,
    )
    struct.pack_into(
        "<HHI",
        sblk_header,
        0x38,
        source.cue_count,
        source.grain_count,
        source.stream_count,
    )
    metadata = sblk_header + cues + grains + tones + names
    if len(metadata) != data_offset - source.sblk_offset:
        raise ConversionError("converted metadata length does not match its header")

    audio = bytearray(
        data[source.data_offset : source.data_offset + source.data_size]
    )
    streams: set[tuple[int, int]] = set()
    for tone_offset in source.tone_starts:
        tone = source.tone_record(tone_offset)
        streams.add(
            (
                int.from_bytes(tone[0x10:0x14], "big"),
                int.from_bytes(tone[0x14:0x18], "big"),
            )
        )
    for stream_offset, stream_size in streams:
        start = source.data_offset + stream_offset
        raw = data[start : start + stream_size]
        loop_frames = [
            relative
            for relative in range(0, stream_size, 16)
            if raw[relative + 1] & 0x0F == 3
        ]
        loop_start = (loop_frames[0] // 16 - 1) * 28 if loop_frames else 0xFFFFFFFF
        loop_end = (stream_size // 16 - 2) * 28 if loop_frames else 0
        converted = (
            struct.pack("<8I", 0, 1, 0x10, 0, 0, 1, loop_start, loop_end)
            + raw[0x10:-0x10]
        )
        audio[stream_offset : stream_offset + stream_size] = converted

    outer_header = struct.pack(
        "<8I",
        3,
        2,
        source.sblk_offset,
        sblk_size,
        data_offset,
        source.data_size,
        0,
        0,
    )
    output = outer_header + metadata + audio
    if len(output) != data_offset + source.data_size:
        raise ConversionError("converted file length does not match its header")
    return bytes(output), estimates


def validate_references(maps: RateMaps) -> list[dict[str, object]]:
    results: list[dict[str, object]] = []
    for ps3_path, vita_path in maps.reference_pairs:
        source = SourceBank.parse(ps3_path.read_bytes())
        converted, estimates = convert_bank(source, maps, False)
        expected = vita_path.read_bytes()
        exact = converted == expected
        results.append(
            {
                "level": vita_path.parent.name,
                "ps3": str(ps3_path),
                "vita": str(vita_path),
                "size": len(expected),
                "expected_sha256": sha256(expected),
                "converted_sha256": sha256(converted),
                "differing_bytes": 0 if exact else sum(
                    left != right for left, right in zip(converted, expected)
                ) + abs(len(converted) - len(expected)),
                "exact": exact,
                "estimated_rates": estimates,
            }
        )
    return results


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument(
        "--reference-root",
        nargs=2,
        metavar=("PS3_ROOT", "VITA_ROOT"),
        type=Path,
        required=True,
        help="roots containing matching level*/sound.bnk files",
    )
    parser.add_argument(
        "--validate-references",
        action="store_true",
        help="byte-compare converted reference banks before writing output",
    )
    parser.add_argument(
        "--allow-estimated-rates",
        action="store_true",
        help="interpolate unseen v12 rate floats and flag them in the report",
    )
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()

    pairs = collect_reference_pairs(*args.reference_root)
    maps = train_rates(pairs)
    validation = validate_references(maps) if args.validate_references else []
    if validation and not all(item["exact"] for item in validation):
        raise ConversionError("one or more reference pairs did not reproduce exactly")

    source_data = args.source.read_bytes()
    source = SourceBank.parse(source_data)
    output, estimates = convert_bank(source, maps, args.allow_estimated_rates)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(output)

    report_path = args.report or args.output.with_suffix(args.output.suffix + ".json")
    references_exact = bool(validation) and all(item["exact"] for item in validation)
    report = {
        "source": str(args.source),
        "output": str(args.output),
        "source_size": len(source_data),
        "output_size": len(output),
        "source_sha256": sha256(source_data),
        "output_sha256": sha256(output),
        "reference_pair_count": len(pairs),
        "reference_validation": validation,
        "all_references_exact": references_exact,
        "exact_composite_rate_keys": len(maps.composite),
        "exact_unambiguous_tone_keys": len(maps.tone),
        "estimated_rates": estimates,
        "retail_exact": not estimates,
        "controlled_hardware_test_ready": references_exact,
        "hardware_safety_judgment": (
            "Structurally validated for a controlled test; estimated sample-rate "
            "floats may affect pitch but do not alter table or stream bounds."
            if references_exact and estimates
            else "All reference validation and exact-field requirements passed."
            if references_exact
            else "Not ready: run --validate-references before hardware testing."
        ),
    }
    report_path.parent.mkdir(parents=True, exist_ok=True)
    report_path.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(f"{len(output):10d}  {sha256(output)}  {args.output}")
    print(f"reference pairs: {len(pairs)}")
    print(f"estimated rate keys: {len(estimates)}")
    print(f"report: {report_path}")


if __name__ == "__main__":
    main()
