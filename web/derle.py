#!/usr/bin/env python3
"""Dil dosyalarini (diller/*.json) dogrular ve iki sayfanin icine gomer.
Metin degistirdikten sonra calistirin:  python3 derle.py
Turkce metinler sayfalarin kendisindedir; diller/tr.json yapinin ornegidir."""
import json
import re
import sys
from pathlib import Path

KOK = Path(__file__).resolve().parent
KODLAR = ["en", "de", "fr", "es", "it", "pt", "nl", "pl", "ru", "uk", "el", "ar", "fa", "hi", "zh", "ja", "ko",
          "id", "vi", "az"]
MESAJ = ["net", "unconfirmed", "bad", "exists", "closed", "rate", "fail", "sent", "reset", "changed", "invite",
         "confirmed", "expired", "out", "hello", "copy", "copied", "nocopy", "release",
         "kodyanlis", "kodeski", "posta", "yenikod"]
BOSLUK = {"en": "Space", "de": "Leertaste", "fr": "Espace", "es": "Espacio", "it": "Spazio", "pt": "Espaço",
          "nl": "Spatie", "pl": "Spacja", "ru": "Пробел", "uk": "Пробіл", "el": "Διάστημα", "ar": "مسافة",
          "fa": "فاصله", "hi": "स्पेस", "zh": "空格", "ja": "スペース", "ko": "Space", "id": "Spasi",
          "vi": "Cách", "az": "Boşluq"}
SAYFALAR = {
    "indirme": ["title", "desc", "nav", "hero", "desk", "net", "cards", "appsLead", "apps", "setLead", "setNote", "panes",
                "sec", "lock", "pw", "a11y", "keys", "know", "dl", "arch", "mob", "acc", "msg", "foot"],
    "hesap": ["titleH", "descH", "nav", "acc", "msg", "foot"],
}


def oku(kod):
    return json.loads((KOK / "diller" / f"{kod}.json").read_text(encoding="utf-8"))


def karsilastir(a, b, yer):
    """Ayni yapi, ayni HTML etiketleri, ayni yer tutucular."""
    if isinstance(a, dict):
        if not isinstance(b, dict) or set(a) != set(b):
            sys.exit(f"{yer}: anahtarlar farkli")
        for k in a:
            karsilastir(a[k], b[k], f"{yer}.{k}")
    elif isinstance(a, list):
        if not isinstance(b, list) or len(a) != len(b):
            sys.exit(f"{yer}: {len(a)} oge beklenirken {len(b) if isinstance(b, list) else 'liste yok'}")
        for i, (x, y) in enumerate(zip(a, b)):
            karsilastir(x, y, f"{yer}.{i}")
    else:
        if not isinstance(b, str) or not b.strip():
            sys.exit(f"{yer}: bos")
        if sorted(re.findall(r"</?[a-z]+>", a)) != sorted(re.findall(r"</?[a-z]+>", b)):
            sys.exit(f"{yer}: HTML etiketleri farkli: {b!r}")
        if ("{ad}" in a) != ("{ad}" in b):
            sys.exit(f"{yer}: {{ad}} yer tutucusu")


def yon_koru(v):
    """Sagdan sola yazilan dillerde '1920 × 1080' gibi ifadeler ters donmesin."""
    if isinstance(v, dict):
        return {k: yon_koru(x) for k, x in v.items()}
    if isinstance(v, list):
        return [yon_koru(x) for x in v]
    return re.sub(r"\d+\s*×\s*\d+", lambda m: "\u2066" + m.group(0).replace(" ", "\u00a0") + "\u2069", v)


def main():
    tr = oku("tr")
    hepsi = {}
    for kod in KODLAR:
        d = oku(kod)
        if len(d["msg"]) != len(MESAJ):
            sys.exit(f"{kod}.msg: {len(MESAJ)} oge beklenirken {len(d['msg'])}")
        d["msg"] = dict(zip(MESAJ, d["msg"]))
        karsilastir(tr, d, kod)
        if kod in ("ar", "fa"):
            d = yon_koru(d)
        d["keys"] = d["keys"] + [f"<kbd>⌘{BOSLUK[kod]}</kbd>"]
        hepsi[kod] = d

    for sayfa, bolumler in SAYFALAR.items():
        yol = KOK / sayfa / "index.html"
        html = yol.read_text(encoding="utf-8")
        veri = {kod: {b: hepsi[kod][b] for b in bolumler} for kod in KODLAR}
        blok = json.dumps(veri, ensure_ascii=False, separators=(",", ":")).replace("<", "\\u003c")
        html, n = re.subn(r'(<script type="application/json" id="diller">).*?(</script>)',
                          lambda m: m.group(1) + blok + m.group(2), html, flags=re.S)
        if n != 1:
            sys.exit(f"{sayfa}: dil blogu bulunamadi")
        yol.write_text(html, encoding="utf-8")
        print(f"{sayfa}/index.html: {len(KODLAR)} dil, {yol.stat().st_size // 1024} KB")


main()
