#!/usr/bin/env python3
"""Replace selected PSARC entries allowing growth, preserve all others verbatim."""
from pathlib import Path
import argparse
import hashlib
import json
import struct
from psarc_select import Psarc
from psarc_add import clean_name, digest_range, encode, entry_sizes, stored_length


def replace_files(source, output, replacements):
    if source.resolve() == output.resolve() or output.exists():
        raise ValueError('output must be new and distinct from input')
    archive = Psarc(source)
    try:
        if archive.algorithm != 'zlib' or archive.flags != 0:
            raise ValueError('only plain case-sensitive zlib archive supported')
        archive.stream.seek(0)
        header = archive.stream.read(32)
        old_toc, entry_size, count, block_size, flags = struct.unpack('>5I', header[12:])
        rows = [archive.stream.read(entry_size) for _ in range(count)]
        changed = {}
        for name,path in replacements:
            clean_name(name)
            if name not in archive.names:
                raise ValueError('replacement path absent: '+name)
            index=archive.names.index(name)+1
            if index in changed:
                raise ValueError('duplicate replacement')
            changed[index]=(name,path.read_bytes())
        if not changed:
            raise ValueError('no replacements')
        plans=[]
        for index,entry in enumerate(archive.entries):
            if index in changed:
                payload,sizes=encode(changed[index][1],block_size)
                plans.append((len(changed[index][1]),sizes,payload))
            else:
                length=stored_length(archive,index)
                if entry.offset<old_toc or entry.offset+length>source.stat().st_size:
                    raise ValueError('source entry out of bounds')
                plans.append((entry.length,entry_sizes(archive,index),(entry.offset,length)))
        width=max(1,((block_size-1).bit_length()+7)//8)
        sizes=[v for _,s,_ in plans for v in s]
        toc=32+entry_size*count+width*len(sizes)
        offset,zindex=toc,0
        newrows=[]
        for raw,(length,size,location) in zip(rows,plans):
            newrows.append(raw[:16]+zindex.to_bytes(4,'big')+length.to_bytes(5,'big')+
                           offset.to_bytes(5,'big')+raw[30:])
            zindex+=len(size)
            offset+=len(location) if isinstance(location,bytes) else location[1]
        output.parent.mkdir(parents=True,exist_ok=True)
        with output.open('xb') as dst:
            dst.write(header[:12]+struct.pack('>5I',toc,entry_size,count,block_size,flags))
            dst.write(b''.join(newrows));dst.write(b''.join(s.to_bytes(width,'big')for s in sizes))
            for _,_,location in plans:
                if isinstance(location,bytes):
                    dst.write(location)
                else:
                    archive.stream.seek(location[0]);remaining=location[1]
                    while remaining:
                        data=archive.stream.read(min(remaining,4*1024*1024))
                        if not data:raise EOFError('source truncated')
                        dst.write(data);remaining-=len(data)
        rebuilt=Psarc(output)
        try:
            if rebuilt.names!=archive.names or rebuilt.read_entry(0)!=archive.read_entry(0):
                raise ValueError('manifest changed')
            for index,entry in enumerate(archive.entries):
                rebuilt.stream.seek(32+index*entry_size)
                row=rebuilt.stream.read(entry_size)
                if row[:16]!=rows[index][:16] or row[30:]!=rows[index][30:]:
                    raise ValueError('entry identity changed')
                if index in changed:
                    if rebuilt.read_entry(index)!=changed[index][1]:
                        raise ValueError('replacement content mismatch')
                else:
                    length=stored_length(archive,index)
                    if entry.length!=rebuilt.entries[index].length or entry_sizes(archive,index)!=entry_sizes(rebuilt,index):
                        raise ValueError('untouched metadata changed')
                    if digest_range(archive.stream,entry.offset,length)!=digest_range(rebuilt.stream,rebuilt.entries[index].offset,length):
                        raise ValueError('untouched compressed payload changed')
        finally:rebuilt.close()
        with output.open('rb') as f: output_sha=hashlib.file_digest(f,'sha256').hexdigest().upper()
        return dict(source=str(source.resolve()),output=str(output.resolve()),sha256=output_sha,
                    unchanged_entries_verified=count-len(changed),manifest_unchanged=True,
                    replacements=[dict(path=n,bytes=len(d),sha256=hashlib.sha256(d).hexdigest().upper())for n,d in changed.values()])
    finally:archive.close()


if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
    p.add_argument('--replace',action='append',nargs=2,required=True);p.add_argument('--report',type=Path)
    a=p.parse_args();r=replace_files(a.source,a.output,[(n,Path(f))for n,f in a.replace])
    if a.report:a.report.write_text(json.dumps(r,indent=2)+'\n')
    print(json.dumps(r,indent=2))
