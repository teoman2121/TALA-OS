#!/usr/bin/env python3
"""TALA imleclerinden Xcursor temasi uretir (kendi imlecini temadan alan Linux uygulamalari icin).
Kullanim: imlec.py ASSETS.BIN <tema-klasoru>"""
import os, struct, sys

veri = open(sys.argv[1], "rb").read()
hedef = sys.argv[2]
n = struct.unpack_from("<I", veri, 4)[0]
kayit = {}
for i in range(n):
    ad, tur, w, h, ek, yer, boy = struct.unpack_from("<24s6I", veri, 8 + i * 48)
    kayit[ad.split(b"\0")[0].decode()] = (w, h, ek & 0xFFFF, ek >> 16, veri[yer:yer + boy])
os.makedirs(hedef + "/cursors")
open(hedef + "/index.theme", "w").write("[Icon Theme]\nName=TALA\nInherits=Adwaita\n")
ESLER = {"cur.arrow": ["left_ptr", "default", "arrow", "top_left_arrow"], "cur.ibeam": ["text", "xterm", "ibeam"],
         "cur.hand": ["pointer", "hand1", "hand2", "pointing_hand"]}
for ad, isimler in ESLER.items():
    w, h, hx, hy, px = kayit[ad]
    bas = struct.pack("<4sIII", b"Xcur", 16, 0x10000, 1) + struct.pack("<III", 0xFFFD0002, 24, 28)
    resim = struct.pack("<9I", 36, 0xFFFD0002, 24, 1, w, h, hx, hy, 0) + px[:w * h * 4]
    open(f"{hedef}/cursors/{isimler[0]}", "wb").write(bas + resim)
    for e in isimler[1:]:
        os.symlink(isimler[0], f"{hedef}/cursors/{e}")
