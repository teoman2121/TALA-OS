"""PE32 / PE32+ UEFI uygulamasi yazici (pelink.py ve elf2efi.py ortak kullanir)."""
import struct

PAGE = 0x1000
DIR64, HIGHLOW = 10, 3                     # temel yer degistirme turleri
MACHINES = {0xAA64: "ARM64", 0x8664: "x86_64", 0x014C: "i686", 0x01C2: "ARM32", 0x5064: "RISC-V 64",
            0x6264: "LoongArch 64"}
PE32 = (0x014C, 0x01C2)                    # 32 bit makineler


def align(v, a=PAGE):
    return (v + a - 1) // a * a


def write_pe(out, machine, image, sections, entry, relocs):
    """image: ilk sayfasi baslik icin bos, dosya duzeni = bellek duzeni.
    sections: (ad, rva, bellek boyu, ozellikler); relocs: (rva, tur)."""
    pe32 = machine in PE32
    image = bytearray(image)
    image.extend(b"\0" * (align(len(image)) - len(image)))
    reloc_rva = len(image)
    pages = {}
    for rva, typ in sorted(relocs):
        pages.setdefault(rva & ~0xFFF, []).append(typ << 12 | (rva & 0xFFF))
    blocks = bytearray()
    for page, ents in (pages or {PAGE: [0, 0]}).items():
        if len(ents) % 2:
            ents.append(0)
        blocks += struct.pack("<II", page, 8 + 2 * len(ents)) + struct.pack(f"<{len(ents)}H", *ents)
    image.extend(blocks)
    image.extend(b"\0" * (align(len(image)) - len(image)))
    sections = list(sections) + [(".reloc", reloc_rva, len(blocks), 0x42000040)]

    size = len(image)
    code = sum(align(v) for _, _, v, c in sections if c & 0x20)
    data = sum(align(v) for _, _, v, c in sections if not c & 0x20)
    first_code = next((r for _, r, _, c in sections if c & 0x20), PAGE)
    hdr = bytearray(PAGE)
    hdr[0:2] = b"MZ"
    struct.pack_into("<I", hdr, 0x3C, 0x40)
    hdr[0x40:0x44] = b"PE\0\0"
    optsize = 224 if pe32 else 240
    struct.pack_into("<HHIIIHH", hdr, 0x44, machine, len(sections), 0, 0, 0, optsize, 0x0102 if pe32 else 0x0022)
    o = 0x58
    common = (10, 0, 0, 0, 0, 0, 0)        # isletim sistemi/goruntu/alt sistem surumleri, Win32VersionValue
    if pe32:
        struct.pack_into("<HBBIIIIII", hdr, o, 0x10B, 14, 0, code, data, 0, entry, first_code, 0)
        struct.pack_into("<IIIHHHHHHIIIIHHIIIIII", hdr, o + 28, 0, PAGE, PAGE, *common[1:], 0, size, PAGE, 0, 10, 0x0140,
                         0x100000, 0x10000, 0x100000, 0x1000, 0, 16)
        dirs = o + 96
    else:
        struct.pack_into("<HBBIIIII", hdr, o, 0x20B, 14, 0, code, data, 0, entry, first_code)
        struct.pack_into("<QIIHHHHHHIIIIHHQQQQII", hdr, o + 24, 0, PAGE, PAGE, *common[1:], 0, size, PAGE, 0, 10, 0x0160,
                         0x100000, 0x10000, 0x100000, 0x1000, 0, 16)
        dirs = o + 112
    struct.pack_into("<II", hdr, dirs + 5 * 8, reloc_rva, len(blocks))
    sh = o + optsize
    for name, rva, vsize, ch in sections:
        struct.pack_into("<8sIIIIIIHHI", hdr, sh, name.encode(), vsize, rva, align(vsize), rva, 0, 0, 0, 0, ch)
        sh += 40
    if sh > PAGE:
        raise SystemExit("PE basligi bir sayfaya sigmiyor")
    image[0:PAGE] = hdr
    with open(out, "wb") as f:
        f.write(image)
    print(f"{out}: {MACHINES[machine]}, {size // 1024} KB, {len(relocs)} yer degistirme")
