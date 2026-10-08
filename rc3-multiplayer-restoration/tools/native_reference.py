"""Optional checks against a user's decrypted Vita ELF; no game assets bundled.

RC3_VITA_ELF absent: report SKIP independently of the host C regression result.
RC3_VITA_ELF present: malformed files, missing tools and mismatches are errors.
"""
from pathlib import Path
import hashlib
import os
import struct


def load_elf(location):
    """Return path, SHA256 and a checked virtual-address reader for an ARM ELF."""
    path = Path(location)
    data = path.read_bytes()
    if len(data) < 52 or data[:7] != b"\x7fELF\x01\x01\x01":
        raise ValueError("RC3_VITA_ELF must be a decrypted 32-bit little-endian ELF, not a SELF container")
    if struct.unpack_from("<H", data, 18)[0] != 40:
        raise ValueError("RC3_VITA_ELF is not an ARM ELF")
    phoff = struct.unpack_from("<I", data, 28)[0]
    phentsize, phnum = struct.unpack_from("<HH", data, 42)
    if phentsize < 32 or not phnum or phoff + phentsize * phnum > len(data):
        raise ValueError("Invalid ELF program-header table")
    segments = []
    for index in range(phnum):
        kind, offset, va, _, size, memory_size, _, _ = struct.unpack_from("<8I", data, phoff + index * phentsize)
        if kind != 1:
            continue
        if size > memory_size or offset + size > len(data):
            raise ValueError("Invalid ELF load segment")
        segments.append((va, offset, size))

    def read(address, length):
        matches = [(offset + address - va) for va, offset, size in segments
                   if va <= address and address + length <= va + size]
        if len(matches) != 1:
            raise ValueError(f"No unique file-backed load segment for {address:#x}+{length}")
        return data[matches[0]:matches[0] + length]

    return path, hashlib.sha256(data).hexdigest(), read


def _reference():
    location = os.environ.get("RC3_VITA_ELF")
    if not location:
        print("SKIP: native-reference checks (RC3_VITA_ELF not set); host regressions still run.", flush=True)
        return None
    return load_elf(location)


def check_bytes(expected):
    reference = _reference()
    if reference is None:
        return
    path, digest, read = reference
    for address, wanted in expected.items():
        actual = read(address, len(wanted))
        if actual != wanted:
            raise AssertionError(f"Native bytes mismatch at {address:#x}: {actual.hex()} != {wanted.hex()}")
    print(f"PASS: {len(expected)} native byte checks; {path.name} SHA256={digest}", flush=True)


def check_instructions(expected):
    reference = _reference()
    if reference is None:
        return
    try:
        import capstone
    except ImportError as exc:
        raise RuntimeError("Optional native instruction checks require Capstone 5: python -m pip install 'capstone>=5,<6'") from exc
    path, digest, read = reference
    decoder = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB | capstone.CS_MODE_LITTLE_ENDIAN)
    for address, wanted in expected.items():
        instruction = next(decoder.disasm(read(address, 4), address, count=1), None)
        actual = (instruction.mnemonic, instruction.op_str) if instruction else None
        if actual != wanted:
            raise AssertionError(f"Native instruction mismatch at {address:#x}: {actual!r} != {wanted!r}")
    print(f"PASS: {len(expected)} native instruction checks; {path.name} SHA256={digest}", flush=True)
