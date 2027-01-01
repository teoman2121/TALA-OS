#!/usr/bin/env python3
"""hdiutil, El Torito acilis bolumu boyutunu 4 sektor yazar; gercek boyuta duzelt.

Alan 16 bitlik: imaj 32 MB'tan buyukse 0 yazilir; EDK II bu durumda bolumu
CD sonuna kadar kabul eder."""
import os
import struct
import sys

iso, img = sys.argv[1], sys.argv[2]
with open(iso, "r+b") as f:
    f.seek(17 * 2048)
    boot = f.read(2048)
    if b"EL TORITO" not in boot:
        sys.exit("El Torito kaydi bulunamadi")
    entry = struct.unpack_from("<I", boot, 0x47)[0] * 2048 + 32
    sectors = os.path.getsize(img) // 512
    f.seek(entry + 6)
    f.write(struct.pack("<H", sectors if sectors <= 0xFFFF else 0))
