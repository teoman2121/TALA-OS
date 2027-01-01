#!/usr/bin/env python3
"""GCC ile uretilmis statik PIE ELF'i (ARM32, RISC-V 64, LoongArch 64) UEFI uygulamasina cevirir.
Kullanim: elf2efi.py os.elf BOOTX.EFI"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pewrite import DIR64, HIGHLOW, PAGE, align, write_pe  # noqa: E402

# e_machine -> (PE makinesi, R_*_RELATIVE turu)
MACH = {40: (0x01C2, 23), 243: (0x5064, 3), 258: (0x6264, 3)}
PT_LOAD, PT_DYNAMIC = 1, 2
DT_PLTRELSZ, DT_RELA, DT_RELASZ, DT_REL, DT_RELSZ, DT_RELR = 2, 7, 8, 17, 18, 36


def convert(src, dst):
    d = open(src, "rb").read()
    if d[:4] != b"\x7fELF" or d[5] != 1:
        sys.exit("kucuk endian ELF bekleniyordu")
    is64 = d[4] == 2
    etype, emach = struct.unpack_from("<HH", d, 16)
    # GNU ld, ilk bolumu 0'dan baslamayan PIE'nin turunu ET_EXEC (2) yazar; asil olcut asagidaki tablo
    if etype not in (2, 3) or emach not in MACH:
        sys.exit(f"desteklenmeyen ELF: tur {etype}, makine {emach}")
    machine, relative = MACH[emach]
    if is64:
        entry, phoff = struct.unpack_from("<QQ", d, 24)
        phsize, phnum = struct.unpack_from("<HH", d, 54)
    else:
        entry, phoff = struct.unpack_from("<II", d, 24)
        phsize, phnum = struct.unpack_from("<HH", d, 42)
    loads, dyn = [], None
    for i in range(phnum):
        if is64:
            typ, flags, off, va, _, fsz, msz, _ = struct.unpack_from("<IIQQQQQQ", d, phoff + i * phsize)
        else:
            typ, off, va, _, fsz, msz, flags, _ = struct.unpack_from("<IIIIIIII", d, phoff + i * phsize)
        if typ == PT_LOAD and msz:
            loads.append((va, off, fsz, msz, flags))
        elif typ == PT_DYNAMIC:
            dyn = (off, fsz)
    loads.sort()
    if not loads or loads[0][0] < PAGE:
        sys.exit("ilk sayfa PE basligi icin bos olmali (ci/efi.ld)")
    image = bytearray(align(max(va + msz for va, _, _, msz, _ in loads)))
    sections = []
    for va, off, fsz, msz, flags in loads:
        if va % PAGE:
            sys.exit(f"bolum sayfa hizali degil: {va:#x}")
        image[va:va + fsz] = d[off:off + fsz]
        name, ch = (".text", 0x60000020) if flags & 1 else (".data", 0xC0000040) if flags & 2 else (".rodata", 0x40000040)
        sections.append((name, va, msz, ch))

    tags = {}
    if dyn:
        fmt = "<qQ" if is64 else "<iI"
        for o in range(dyn[0], dyn[0] + dyn[1], struct.calcsize(fmt)):
            tag, val = struct.unpack_from(fmt, d, o)
            if tag == 0:
                break
            tags[tag] = val
    if tags.get(DT_PLTRELSZ) or tags.get(DT_RELR):
        sys.exit("beklenmeyen PLT/RELR yer degistirmeleri")
    relocs = []
    kind = DIR64 if is64 else HIGHLOW
    if DT_RELA in tags:                         # 64 bit: ek deger tabloda
        for o in range(tags[DT_RELA], tags[DT_RELA] + tags[DT_RELASZ], 24):
            where, info, addend = struct.unpack_from("<QQq", image, o)
            if info & 0xFFFFFFFF != relative:
                sys.exit(f"desteklenmeyen yer degistirme {info & 0xFFFFFFFF} @ {where:#x} (sembol {info >> 32})")
            struct.pack_into("<Q", image, where, addend & (2**64 - 1))
            relocs.append((where, kind))
    if DT_REL in tags:                          # ARM32: ek deger yerinde
        for o in range(tags[DT_REL], tags[DT_REL] + tags[DT_RELSZ], 8):
            where, info = struct.unpack_from("<II", image, o)
            if info & 0xFF != relative:
                sys.exit(f"desteklenmeyen yer degistirme {info & 0xFF} @ {where:#x} (sembol {info >> 8})")
            relocs.append((where, kind))
    if not relocs:
        sys.exit("yer degistirme tablosu yok: dosya konumdan bagimsiz (PIE) baglanmamis")
    write_pe(dst, machine, image, sections, entry, relocs)


if __name__ == "__main__":
    convert(sys.argv[1], sys.argv[2])
