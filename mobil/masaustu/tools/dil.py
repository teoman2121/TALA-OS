#!/usr/bin/env python3
"""tools/dil/en.tsv (Turkce <sekme> Ingilizce) -> src/dil_en.h: ozete gore sirali tablo.
Bicim isaretleri (%s, %d ...) iki dilde ayni sirada olmali."""
import re
import sys
from pathlib import Path

K = Path(__file__).resolve().parent.parent
B = re.compile(r"%[0-9]*[a-z%]")


def coz(t):
    return t.replace('\\n', '\n').replace('\\"', '"').replace('\\\\', '\\')


def ozet(t):
    h = 2166136261
    b = coz(t).encode("utf-16-le")
    for i in range(0, len(b), 2):
        h = ((h ^ (b[i] | b[i + 1] << 8)) * 16777619) & 0xFFFFFFFF
    return h


satir, gorulen = [], {}
for n, s in enumerate((K / "tools/dil/en.tsv").read_text(encoding="utf-8").splitlines(), 1):
    if not s:
        continue
    a, b = s.split("\t")
    if [x for x in B.findall(a) if x != "%%"] != [x for x in B.findall(b) if x != "%%"]:
        sys.exit(f"{n}: bicim isaretleri farkli: {a!r} / {b!r}")
    h = ozet(a)
    if h in gorulen:
        if gorulen[h] == a:
            continue
        sys.exit(f"{n}: ozet cakismasi: {a!r} / {gorulen[h]!r}")
    gorulen[h] = a
    satir.append((h, b))
satir.sort()
with open(K / "src/dil_en.h", "w", encoding="utf-8") as f:
    f.write("/* tools/dil.py uretir; elle degistirmeyin. Kaynak: tools/dil/en.tsv */\n"
            "static const struct { u32 h; const CH *s; } DIL_EN[] = {\n")
    for h, b in satir:
        f.write(f'    {{0x{h:08X}u, u"{b}"}},\n')
    f.write("};\n")
print(len(satir), "metin")
