#!/usr/bin/env python3
"""Graft exact retail Vita resident Hypershot/Gravity Boots into an MP level.

Copy self-relative model/animation blobs, native split vertex/index streams,
and the exact referenced native texture descriptors/pixels. No art conversion.
"""
from pathlib import Path
import argparse
import hashlib
import json
import struct
from rc3_graft_native_wrench import model_rows, u32
from rc3_vita_engine_validator import validate, texture_index_count


def aligned_append(out, data, alignment=16):
    out.extend(bytes((-len(out)) % alignment))
    start = len(out)
    out.extend(data)
    return start


def sha(data):
    return hashlib.sha256(data).hexdigest().upper()


def graft(source_dir, target_dir, output_dir):
    names = ('engine.ps3', 'engine_vert.ps3', 'vram.ps3')
    source = [(source_dir / n).read_bytes() for n in names]
    old = [(target_dir / n).read_bytes() for n in names]
    engine, vertices, vram = map(bytearray, old)
    se, sv, st = source
    old_table, old_rows = model_rows(engine)
    _, rows = model_rows(se)
    if any(c in (0xAD, 0xD0) for c, _, _ in old_rows):
        raise ValueError('target already has a traversal model')
    if len(old_rows) + 4 > 240:
        raise ValueError('insufficient native model indices including stream reserves')
    old_tc = u32(engine, 0x58)
    old_tp = u32(engine, 0x54)
    descriptors = bytearray(engine[old_tp:old_tp + old_tc * 0x74])
    if len(descriptors) != old_tc * 0x74:
        raise ValueError('truncated target texture table')
    remap, added, texture_report = {}, [], []
    for cls in (0xD0, 0xAD):
        matches = [p for c, p, _ in rows if c == cls]
        if len(matches) != 1 or not matches[0]:
            raise ValueError('retail model missing or ambiguous')
        start = matches[0]
        end = min([p for _, p, _ in rows if p > start] + [u32(se, 0x48)])
        if not start < end <= len(se):
            raise ValueError('invalid retail model bounds')
        blob = bytearray(se[start:end])
        mesh = u32(blob, 0)
        if not mesh or u32(blob, 4) != 0 or mesh + 32 > len(blob):
            raise ValueError('only the proven single native mesh layout supported')
        counts = (u32(blob, mesh), u32(blob, mesh + 4))
        tex_offsets = (u32(blob, mesh + 8), u32(blob, mesh + 12))
        index_count = 0
        # Conservative native validator span: sum of both material-list extents.
        for count, offset in zip(counts, tex_offsets):
            if count and (offset + count * 16 > len(blob)):
                raise ValueError('model materials escape self-relative blob')
            index_count += texture_index_count(blob, offset, count, 16)
            for i in range(count):
                record = offset + i * 16
                texture = struct.unpack_from('<i', blob, record)[0]
                if texture < 0:  # Native metal/environment-map sentinel.
                    continue
                if texture >= u32(se, 0x58):
                    raise ValueError('invalid source texture')
                if texture not in remap:
                    where = u32(se, 0x54) + texture * 0x74
                    descriptor = bytearray(se[where:where + 0x74])
                    pixel_start, pixel_size = u32(descriptor, 0), u32(descriptor, 0x1C)
                    if not pixel_size or pixel_start + pixel_size > len(st):
                        raise ValueError('invalid native texture allocation')
                    pixels = st[pixel_start:pixel_start + pixel_size]
                    new_pixel = aligned_append(vram, pixels)
                    struct.pack_into('<I', descriptor, 0, new_pixel)
                    remap[texture] = old_tc + len(remap)
                    descriptors.extend(descriptor)
                    texture_report.append(dict(source=texture, target=remap[texture],
                                               bytes=pixel_size, pixel_sha256=sha(pixels)))
                struct.pack_into('<I', blob, record, remap[texture])
        regular, metal = struct.unpack_from('<HH', blob, mesh + 0x18)
        spans = [(mesh + 0x10, regular * 32 + metal * 24),
                 (mesh + 0x14, index_count * 2)]
        span_report = []
        for field, length in spans:
            offset = u32(blob, field)
            if not length or offset + length > len(sv):
                raise ValueError('native vertex/index span outside source')
            raw = sv[offset:offset + length]
            new = aligned_append(vertices, raw)
            struct.pack_into('<I', blob, field, new)
            span_report.append(dict(source=offset, target=new, bytes=length, sha256=sha(raw)))
        pointer = aligned_append(engine, blob)
        added.append(dict(class_id=f'{cls:04X}', source=start, source_end=end,
                          target=pointer, bytes=len(blob), streams=span_report))
    table = aligned_append(engine, old[0][old_table:old_table + 4 + 8 * len(old_rows)])
    for item in added:
        engine.extend(struct.pack('<HHI', int(item['class_id'], 16), 0, item['target']))
    struct.pack_into('<I', engine, table, len(old_rows) + len(added))
    struct.pack_into('<I', engine, 0, table)
    # Preserve the retail loader's 64 spare runtime texture records.
    descriptors.extend(bytes(64 * 0x74))
    texture_table = aligned_append(engine, descriptors, 256)
    struct.pack_into('<II', engine, 0x54, texture_table, old_tc + len(remap))
    check = validate(engine, vertices)
    if not check['valid']:
        raise ValueError(check)
    _, rebuilt = model_rows(engine)
    if [(c,p) for c,p,_ in rebuilt[:len(old_rows)]] != [(c,p) for c,p,_ in old_rows]:
        raise ValueError('existing model table changed')
    if vertices[:len(old[1])] != old[1] or vram[:len(old[2])] != old[2]:
        raise ValueError('existing GPU bytes changed')
    permitted = {0, 1, 2, 3, *range(0x54, 0x5C)}
    if any(a != b and i not in permitted for i,(a,b) in enumerate(zip(engine,old[0]))):
        raise ValueError('existing engine payload changed')
    output_dir.mkdir(parents=True, exist_ok=True)
    result = [engine, vertices, vram]
    for name, data in zip(names, result):
        (output_dir / name).write_bytes(data)
    report = dict(models=added, textures=texture_report, validation=check,
                  source={n:sha(d) for n,d in zip(names,source)},
                  baseline={n:sha(d) for n,d in zip(names,old)},
                  output={n:dict(bytes=len(d), sha256=sha(d)) for n,d in zip(names,result)},
                  preserved='All prior model rows, engine payloads (except three header fields), vertices and pixels unchanged')
    (output_dir / 'graft-manifest.json').write_text(json.dumps(report, indent=2)+'\n')
    return report


if __name__ == '__main__':
    p=argparse.ArgumentParser()
    p.add_argument('source_dir',type=Path);p.add_argument('target_dir',type=Path)
    p.add_argument('output_dir',type=Path)
    a=p.parse_args()
    print(json.dumps(graft(a.source_dir,a.target_dir,a.output_dir),indent=2))
