"""Convert the original PS3 multiplayer map images for the retained Vita loader.

Input is an extracted global/maps directory. Output keeps the 36-byte header
read by 0x81243658 and swizzles every BC3 mip without recompression.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from rc3_vita_texture_analysis import mip_layout, morton_index, swizzle_blocks

def convert(source: Path, output: Path):
    output.mkdir(parents=True,exist_ok=True)
    report=[]
    for index in range(6):
        stem=f'maps_mp[{index}]'
        header=(source/(stem+'.ps3')).read_bytes()
        pixels=(source/(stem+'.vram')).read_bytes()
        assert len(header)==0x24 and header[6]==0x88
        pointer=struct.unpack_from('>I',header)[0]
        width,height=struct.unpack_from('>HH',header,0x18)
        mips=header[5]
        assert pointer==0 and width==height==512 and mips==10
        converted=bytearray()
        for _,_,_,bw,bh,offset,size in mip_layout(width,height,mips,16):
            linear=pixels[offset:offset+size]
            assert len(linear)==size
            swizzled=swizzle_blocks(linear,bw,bh,16)
            # Exact lossless block roundtrip, all mips including 1x1/2x2.
            check=bytearray(size)
            for position in range(bw*bh):
                target=morton_index(position,bw,bh)*16
                check[target:target+16]=swizzled[position*16:(position+1)*16]
            assert bytes(check)==linear
            converted.extend(swizzled)
        assert len(converted)==len(pixels)==349552
        descriptor=bytearray(0x24)
        descriptor[7]=0x87
        struct.pack_into('<I',descriptor,8,struct.unpack_from('>I',header,8)[0])
        struct.pack_into('<I',descriptor,12,mips)
        struct.pack_into('<HHI',descriptor,0x18,height,width,len(converted))
        descriptor[0x20:0x24]=header[0x20:0x24]
        (output/(stem+'.ps3')).write_bytes(descriptor)
        (output/(stem+'.vram')).write_bytes(converted)
        report.append(dict(index=index,width=width,height=height,mips=mips,format='BC3',
                           lossless_all_mips=True,source_header_sha256=hashlib.sha256(header).hexdigest(),
                           source_vram_sha256=hashlib.sha256(pixels).hexdigest(),
                           vita_header_sha256=hashlib.sha256(descriptor).hexdigest(),
                           vita_vram_sha256=hashlib.sha256(converted).hexdigest()))
    (output/'conversion.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('source',type=Path)
    parser.add_argument('output',type=Path)
    args=parser.parse_args()
    convert(args.source,args.output)
