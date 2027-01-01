#!/usr/bin/env python3
"""Dil paketleri: tools/dil/xx.tsv -> <cikti>/XX.TLD ve ADLAR.TLD (bicim: src/dil.h).
    ci/dil-paket.py <ASSETS.BIN> <cikti-klasoru> [dil...]
Ana yazi tipinde olmayan harfler Noto yazi tiplerinden (SIL OFL) bit esleme olarak eklenir. Arapca, Farsca ve Hintcede harfler
birbirine baglandigi icin butun sozcukler tek sekildir; Arapca ve Farscada sozcukler gorsel siraya (soldan saga) dizilir.
Gerekenler (Debian): python3-pil python3-babel fonts-noto-core fonts-noto-cjk"""
import re
import struct
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from babel.dates import get_day_names, get_month_names
from PIL import Image, ImageDraw, ImageFont, features

K = Path(__file__).resolve().parent.parent
N = "/usr/share/fonts/truetype/noto/"
C = "/usr/share/fonts/opentype/noto/NotoSansCJK-%s.ttc"
AD = ["r11", "m11", "r13", "m13", "s13", "r14", "s14", "s15", "s17", "r20", "b22", "b28", "mono", "l44", "clk"]  # assets.h: F_*
KALIN = {"m11", "m13", "s13", "s14", "s15", "s17", "b22", "b28"}
UZUN = {"r11", "r13", "s13", "r14", "s14"}  # yalnizca uzun cumlelerde gecen sozcukler bu boylarda yeter
SOZCUK, RTL = {"ar", "fa", "hi"}, {"ar", "fa"}
YEREL = {"pt": "pt_BR", "zh": "zh_Hans_CN", "es": "es_ES"}
AYLAR = "Ocak Şubat Mart Nisan Mayıs Haziran Temmuz Ağustos Eylül Ekim Kasım Aralık".split()
GUNLER = "Pazartesi Salı Çarşamba Perşembe Cuma Cumartesi Pazar".split()


def font_yolu(dil, kalin):
    w = "Bold" if kalin else "Regular"
    if dil in ("zh", "ja", "ko"):
        return C % w, {"ja": 0, "ko": 1, "zh": 2}[dil]
    return N + {"ar": "NotoSansArabic", "fa": "NotoSansArabic", "hi": "NotoSansDevanagari"}.get(dil, "NotoSans") + f"-{w}.ttf", 0


def ana_yazi(yol):
    """ASSETS.BIN'deki yazi tipleri: ad -> (boy, taban cizgisi, harfler)"""
    b = Path(yol).read_bytes()
    n, = struct.unpack_from("<I", b, 4)
    o = {}
    m = re.search(r"typedef struct \{([^}]*)\} AEntry;", (K / "src/assets.h").read_text(encoding="utf-8"))
    alan = re.sub(r"\s+", " ", m.group(1))
    boy, yer, ad_n = aentry(alan)
    for i in range(n):
        e = b[8 + i * boy:8 + (i + 1) * boy]
        ad = e[yer["name"]:yer["name"] + ad_n].split(b"\0")[0].decode()
        if ad.startswith("f."):
            off, = struct.unpack_from("<I", e, yer["off"])
            px, asc, _, _, ng, _ = struct.unpack_from("<6H", b, off)
            o[ad[2:]] = (px, asc, {struct.unpack_from("<H", b, off + 12 + 16 * j)[0] for j in range(ng)})
    return o


def aentry(alan):
    b = {"char": 1, "u8": 1, "u16": 2, "i16": 2, "u32": 4, "u64": 8}
    p, yer, ad_n = 0, {}, 0
    for s in filter(None, (x.strip() for x in alan.split(";"))):
        t, adlar = s.split(" ", 1)
        for a in adlar.split(","):
            m = re.match(r"\s*(\w+)(?:\[(\d+)\])?", a)
            k = int(m.group(2) or 1)
            p = (p + b[t] - 1) // b[t] * b[t]
            yer[m.group(1)] = p
            if t == "char":
                ad_n = k
            p += b[t] * k
    return (p + 3) // 4 * 4, yer, ad_n


def coz(t):
    return t.replace("\\n", "\n").replace('\\"', '"').replace("\\\\", "\\")


def ozet(t):
    h = 2166136261
    b = t.encode("utf-16-le")
    for i in range(0, len(b), 2):
        h = ((h ^ (b[i] | b[i + 1] << 8)) * 16777619) & 0xFFFFFFFF
    return h


class Paket:
    def __init__(self, taban):
        self.taban, self.sira, self.metin = taban, {}, {}

    def kod(self, parca, dil, kisa):
        """(parca, dil) icin ozel kod; kisa: buyuk boylarda da gerekir"""
        k = (parca, dil)
        i, k0 = self.sira.get(k, (len(self.sira), False))
        self.sira[k] = (i, k0 or kisa)
        return chr(self.taban + i)

    def ekle(self, anahtar, t, dil, ortak):
        kisa = len(t) <= 45
        latin = lambda s: all(ord(c) in ortak for c in s)  # noqa: E731
        if dil not in SOZCUK:
            y = "".join(c if ord(c) in ortak or c == "\n" else self.kod(c, dil, kisa) for c in t)
        else:
            satirlar = []
            for satir in t.split("\n"):
                p = []
                for s in satir.split(" "):
                    b = [x for x in re.split(r"(%[0-9]*[a-z%]|[A-Za-z][A-Za-z0-9.@:/-]*)", s) if x]  # "وDock": Latin parca ana yazi tipiyle
                    b = [x if latin(x) else self.kod(x, dil, kisa) for x in b]
                    yerel = not latin(s)
                    if dil in RTL and yerel:
                        b.reverse()
                    p.append((yerel, "".join(b)))
                if dil in RTL:  # art arda gelen Latin sozcukler kendi arasinda soldan saga kalir
                    g = []
                    for yerel, s in p:
                        if g and not yerel and not g[-1][0]:
                            g[-1][1].append(s)
                        else:
                            g.append((yerel, [s]))
                    satirlar.append(" ".join(" ".join(x[1]) for x in reversed(g)))
                else:
                    satirlar.append(" ".join(s for _, s in p))
            y = "\n".join(satirlar)
        self.metin[ozet(anahtar)] = y

    def yaz(self, yol, ana):
        if len(self.sira) > 0x1000:
            sys.exit(f"{yol}: cok fazla sekil")
        pix, kayit = bytearray(b"\0"), []
        for ad in AD:
            px, asc, _ = ana[ad]
            yazi = {}
            for (parca, dil), (_, kisa) in self.sira.items():
                if ad in ("l44", "clk") or (not kisa and ad not in UZUN):
                    kayit.append(struct.pack("<HHhhHHI", 0, 0, 0, 0, 0, 0, 0))
                    continue
                if dil not in yazi:
                    f, no = font_yolu(dil, ad in KALIN)
                    yazi[dil] = ImageFont.truetype(f, px, index=no, layout_engine=ImageFont.Layout.RAQM)
                f = yazi[dil]
                sec = {"direction": "rtl" if dil in RTL else "ltr", "language": dil}
                x0, y0, x1, y1 = f.getbbox(parca, anchor="ls", **sec)
                w, h = x1 - x0, y1 - y0
                ilerle = round(f.getlength(parca, **sec) * 64)
                if w <= 0 or h <= 0:
                    kayit.append(struct.pack("<HHhhHHI", 0, ilerle, 0, 0, 0, 0, 0))
                    continue
                im = Image.new("L", (w, h))
                ImageDraw.Draw(im).text((-x0, -y0), parca, fill=255, font=f, anchor="ls", **sec)
                kayit.append(struct.pack("<HHhhHHI", 0, ilerle, x0, asc + y0, w, h, len(pix)))
                pix += im.tobytes()
        havuz, tablo = bytearray(), []
        for h in sorted(self.metin):
            tablo.append(struct.pack("<II", h, len(havuz) // 2))
            havuz += self.metin[h].encode("utf-16-le") + b"\0\0"
        b = struct.pack("<IIIII", 0x314C4454, len(tablo), len(havuz) // 2, len(AD), len(self.sira)) + b"".join(tablo) + havuz
        b += bytes(-len(b) % 4) + b"".join(kayit) + pix
        Path(yol).write_bytes(b)
        return f"{Path(yol).name}: {len(tablo)} metin, {len(self.sira)} sekil, {len(b) // 1024} KB"


def uret(is_):
    dil, varlik, cikti = is_
    ana = ana_yazi(varlik)
    ortak = set.intersection(*(ana[a][2] for a in AD if a not in ("l44", "clk", "mono")))
    if dil == "adlar":
        p = Paket(0xF000)
        for kod, ad in re.findall(r'\{"(\w\w)", u"([^"]+)"\}', (K / "src/dil.h").read_text(encoding="utf-8")):
            p.ekle(ad, ad, kod, ortak)
        return p.yaz(f"{cikti}/ADLAR.TLD", ana)
    p = Paket(0xE000)
    bicim = re.compile(r"%[0-9]*[a-z]")
    for n, s in enumerate((K / f"tools/dil/{dil}.tsv").read_text(encoding="utf-8").splitlines(), 1):
        a, b = map(coz, s.split("\t"))
        if bicim.findall(a) != bicim.findall(b):
            sys.exit(f"{dil}.tsv:{n}: bicim isaretleri farkli")
        p.ekle(a, b, dil, ortak)
    y = YEREL.get(dil, dil)

    def kisa_ay(i):  # kimi dilde kisa adin tek basina bicimi yoktur, yerine sayi gelir
        a = get_month_names("abbreviated", "stand-alone", y)[i]
        return a if not a[0].isdigit() or dil in ("zh", "ja", "ko") else get_month_names("abbreviated", "format", y)[i]

    for i in range(12):
        p.ekle(AYLAR[i], get_month_names("wide", "stand-alone", y)[i + 1], dil, ortak)
        p.ekle(f"ay:{i + 1}", kisa_ay(i + 1).rstrip("."), dil, ortak)
    for i in range(7):
        p.ekle(GUNLER[i], get_day_names("wide", "stand-alone", y)[i], dil, ortak)
        p.ekle(f"gun:{i + 1}", get_day_names("abbreviated", "stand-alone", y)[i].rstrip("."), dil, ortak)
    return p.yaz(f"{cikti}/{dil}.TLD", ana)


if __name__ == "__main__":
    if not features.check("raqm"):
        sys.exit("Pillow'da raqm destegi yok (Arapca ve Hintce icin gerekir)")
    Path(sys.argv[2]).mkdir(parents=True, exist_ok=True)
    diller = sys.argv[3:] or ["adlar"] + sorted(p.stem for p in (K / "tools/dil").glob("*.tsv") if p.stem != "en")
    with ProcessPoolExecutor() as h:
        for s in h.map(uret, [(d, sys.argv[1], sys.argv[2]) for d in diller]):
            print(s)
