#!/usr/bin/env python3
"""Tek bir COFF nesnesini (clang; ARM64, x86_64, i686) UEFI uygulamasina baglar (lld-link gerektirmez).
Kullanim: pelink.py os.obj BOOTX.EFI"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pewrite import DIR64, HIGHLOW, PAGE, align, write_pe  # noqa: E402

AMD64, I386, ARM64 = 0x8664, 0x014C, 0xAA64


def sext(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def x86_reloc(image, machine, typ, p, t, base_relocs, name):
    u32 = struct.unpack_from("<I", image, p)[0]
    if machine == AMD64 and typ == 0x01:       # ADDR64
        struct.pack_into("<Q", image, p, (struct.unpack_from("<Q", image, p)[0] + t) & (2**64 - 1))
        base_relocs.append((p, DIR64))
        return
    if machine == AMD64 and typ == 0x03:       # ADDR32NB
        v = u32 + t
    elif machine == AMD64 and 0x04 <= typ <= 0x09:  # REL32, REL32_1 .. REL32_5
        v = u32 + t - p - 4 - (typ - 0x04)
    elif machine == I386 and typ == 0x06:      # DIR32
        v = u32 + t
        base_relocs.append((p, HIGHLOW))
    elif machine == I386 and typ == 0x07:      # DIR32NB
        v = u32 + t
    elif machine == I386 and typ == 0x14:      # REL32
        v = u32 + t - p - 4
    else:
        sys.exit(f"desteklenmeyen relocation {typ:#x} ({name})")
    struct.pack_into("<I", image, p, v & 0xFFFFFFFF)


def link(obj_path, out_path):
    d = open(obj_path, "rb").read()
    machine, nsec, _, symoff, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", d, 0)
    if machine not in (AMD64, I386, ARM64):
        sys.exit(f"desteklenmeyen COFF makinesi {machine:#x}")
    entry = "_efi_main" if machine == I386 else "efi_main"  # i386 cdecl adlari '_' ile baslar
    strtab = symoff + nsym * 18

    def symname(raw):
        if raw[:4] == b"\0\0\0\0":
            o = strtab + struct.unpack_from("<I", raw, 4)[0]
            return d[o:d.index(b"\0", o)].decode()
        return raw.rstrip(b"\0").decode()

    secs = []
    for i in range(nsec):
        name, _, _, size, ptr, rptr, _, nrel, _, ch = struct.unpack_from("<8sIIIIIIHHI", d, 20 + optsz + i * 40)
        name = name.rstrip(b"\0").decode()
        first = 0
        if ch & 0x01000000 and nrel == 0xFFFF:
            nrel, first = struct.unpack_from("<I", d, rptr)[0], 1
        skip = ch & 0xA00 or name.startswith((".debug", ".pdata", ".xdata", ".drectve", ".llvm"))
        al = 1 << (((ch >> 20) & 0xF) - 1) if (ch >> 20) & 0xF else 16
        data = b"\0" * size if ch & 0x80 else d[ptr:ptr + size]
        relocs = [struct.unpack_from("<IIH", d, rptr + k * 10) for k in range(first, nrel)]
        secs.append(dict(name=name, size=size, ch=ch, al=al, data=data, relocs=relocs, skip=bool(skip), rva=None))

    syms = {}
    i = 0
    while i < nsym:
        raw, val, sn, _, cls, naux = struct.unpack_from("<8sIhHBB", d, symoff + i * 18)
        syms[i] = (symname(raw), val, sn, cls)
        i += 1 + naux

    image = bytearray(PAGE)

    def place(pred):
        for s in secs:
            if not s["skip"] and s["rva"] is None and pred(s):
                image.extend(b"\0" * (align(len(image), s["al"]) - len(image)))
                s["rva"] = len(image)
                image.extend(s["data"])

    text_rva = PAGE
    place(lambda s: not s["ch"] & 0x80000000)          # kod + salt okunur veri
    text_end = len(image)
    image.extend(b"\0" * (align(len(image), PAGE) - len(image)))
    data_rva = len(image)
    place(lambda s: True)                              # yazilabilir veri + bss
    common = {}
    for name, val, sn, cls in syms.values():
        if sn == 0 and cls == 2 and val and name not in common:
            image.extend(b"\0" * (align(len(image), 16) - len(image)))
            common[name] = len(image)
            image.extend(b"\0" * val)
    data_end = len(image)
    image.extend(b"\0" * (align(len(image), PAGE) - len(image)))

    def resolve(idx):
        name, val, sn, _ = syms[idx]
        if sn > 0:
            if secs[sn - 1]["rva"] is None:
                sys.exit(f"atilan bolume referans: {name}")
            return secs[sn - 1]["rva"] + val
        if name in common:
            return common[name]
        sys.exit(f"tanimsiz sembol: {name}")

    base_relocs = []
    for s in secs:
        if s["skip"]:
            continue
        for off, idx, typ in s["relocs"]:
            p = s["rva"] + off
            t = resolve(idx)
            if machine != ARM64:
                x86_reloc(image, machine, typ, p, t, base_relocs, syms[idx][0])
                continue
            ins = struct.unpack_from("<I", image, p)[0]
            if typ == 0x0E:                            # ADDR64
                v = struct.unpack_from("<Q", image, p)[0] + t
                struct.pack_into("<Q", image, p, v)
                base_relocs.append((p, DIR64))
                continue
            if typ == 0x02:                            # ADDR32NB
                ins = (ins + t) & 0xFFFFFFFF
            elif typ == 0x03:                          # BRANCH26
                delta = t + (sext(ins & 0x3FFFFFF, 26) << 2) - p
                ins = (ins & 0xFC000000) | ((delta >> 2) & 0x3FFFFFF)
            elif typ in (0x04, 0x05):                  # ADRP / ADR
                shift = 12 if typ == 0x04 else 0
                add = sext(((ins >> 29) & 3) | ((ins >> 3) & 0x1FFFFC), 21)
                imm = ((t + add) >> shift) - (p >> shift)
                ins = (ins & 0x9F00001F) | ((imm & 3) << 29) | (((imm >> 2) & 0x7FFFF) << 5)
            elif typ in (0x06, 0x07):                  # ADD / LDR alt 12 bit
                size = 0
                if typ == 0x07:
                    size = ins >> 30
                    if ins & 0x04800000 == 0x04800000:
                        size += 4
                if t & ((1 << size) - 1):
                    sys.exit(f"hizasiz ldr/str hedefi: {syms[idx][0]}")
                # LLD gibi: alan sayfa icinde kalmali (sayfa tasmasi ADRP'de hesaplandi)
                imm = (((t & 0xFFF) >> size) + ((ins >> 10) & 0xFFF)) & (0xFFF >> size)
                ins = (ins & ~(0xFFF << 10) & 0xFFFFFFFF) | (imm << 10)
            elif typ == 0x0F:                          # BRANCH19
                ins = (ins & 0xFF00001F) | ((((t - p) >> 2) & 0x7FFFF) << 5)
            elif typ == 0x10:                          # BRANCH14
                ins = (ins & 0xFFF8001F) | ((((t - p) >> 2) & 0x3FFF) << 5)
            elif typ == 0x11:                          # REL32
                ins = (ins + t - p - 4) & 0xFFFFFFFF
            else:
                sys.exit(f"desteklenmeyen relocation {typ:#x}")
            struct.pack_into("<I", image, p, ins)

    entry_rva = next(resolve(i) for i, v in syms.items() if v[0] == entry and v[2] > 0)
    write_pe(out_path, machine, image, [(".text", text_rva, text_end - text_rva, 0x60000020),
                                        (".data", data_rva, data_end - data_rva, 0xC0000040)], entry_rva, base_relocs)
    # hata ayiklama icin sembol haritasi
    funcs = sorted((secs[sn - 1]["rva"] + val, name) for name, val, sn, cls in syms.values()
                   if sn > 0 and secs[sn - 1]["rva"] is not None and cls in (2, 3) and not name.startswith((".", "$", "?")))
    with open(out_path + ".map", "w") as m:
        for rva, name in funcs:
            m.write(f"{rva:08x} {name}\n")


if __name__ == "__main__":
    link(sys.argv[1], sys.argv[2])
