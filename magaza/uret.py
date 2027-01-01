#!/usr/bin/env python3
"""Uygulama magazasinin katalogu: uygulamalar.json'daki her uygulamanin guncel AppImage'ini gelistiricinin kendi
yayin sayfasindan bulur, mimari basina bir dosya yazar: <cikti>/katalog-<mimari>.tsv
Sutunlar: id ad gelistirici kategori kisa uzun surum tarih boyut sha256 adres ikon site lisans
Kullanim: uret.py <cikti-klasoru>      (GITHUB_TOKEN varsa istek siniri yukselir)"""
import concurrent.futures as cf
import datetime
import json
import os
import re
import sys
import urllib.request

cikti = sys.argv[1]
burasi = os.path.dirname(os.path.abspath(__file__))
JETON = os.environ.get("GITHUB_TOKEN")
MIMARI = {"ARM64": r"arm64|aarch64", "ARM32": r"armv7l?|armhf", "i686": r"i[36]86|ia32|x86[-_.]?32"}
X64 = r"x86[-_]64|amd64|x64|64bit"


def al(adres, yontem="GET", sinir=30):
    b = {"User-Agent": "TALA-OS-magaza"}
    if JETON and adres.startswith("https://api.github.com/"):
        b["Authorization"] = "Bearer " + JETON
    return urllib.request.urlopen(urllib.request.Request(adres, headers=b, method=yontem), timeout=sinir)


def oku(adres):
    with al(adres) as y:
        return y.read().decode("utf-8", "replace")


def surum_sirasi(s):
    return [int(x) for x in re.findall(r"\d+", s)]


def github(u):
    """son kararli surumun dosyalari: [(ad, adres, boyut, sha256)], surum, tarih"""
    y = json.loads(oku(f"https://api.github.com/repos/{u['repo']}/releases/latest"))
    d = [(a["name"], a["browser_download_url"], a["size"], (a.get("digest") or "").removeprefix("sha256:")) for a in y["assets"]
         if a["name"].lower().endswith(".appimage") and "debug" not in a["name"].lower() and re.search(u.get("desen", ""), a["name"])]
    return d, y["tag_name"], y["published_at"][:10]


def baglantilar(adres):
    return re.findall(r'href="([^"?#]+)"', oku(adres))


def dizin(taban, klasor_deseni, alt, dosya_deseni, ozet=None):
    """surum klasorlerinden en yenisi; dosyalar oradan"""
    k = sorted((x for x in baglantilar(taban) if re.fullmatch(klasor_deseni, x)), key=surum_sirasi)
    for klasor in reversed(k[-4:]):
        yer = taban + klasor + alt
        try:
            dosyalar = [x for x in baglantilar(yer) if re.search(dosya_deseni, x)]
        except OSError:
            continue
        if not dosyalar:
            continue
        en = max(surum_sirasi(re.sub(X64 + r"|aarch64", "", x)) for x in dosyalar)
        sonuc, tarih = [], ""
        for x in dosyalar:
            if surum_sirasi(re.sub(X64 + r"|aarch64", "", x)) != en:
                continue
            with al(yer + x, "HEAD") as y:
                boy, zaman = int(y.headers.get("Content-Length") or 0), y.headers.get("Last-Modified")
            if zaman:
                tarih = datetime.datetime.strptime(zaman, "%a, %d %b %Y %H:%M:%S %Z").strftime("%Y-%m-%d")
            o = ""
            if ozet:
                try:
                    o = next((s.split()[0] for s in oku(yer + ozet.replace("*", x)).splitlines() if x in s or "*" in ozet), "")
                except OSError:
                    pass
            sonuc.append((x, yer + x, boy, o if re.fullmatch(r"[0-9a-f]{64}", o) else ""))
        return sonuc, ".".join(map(str, en[:3])), tarih
    raise LookupError("dosya bulunamadi")


def libreoffice(_):
    a = "https://appimages.libreitalia.org/LibreOffice-fresh.standard-x86_64.AppImage"
    with al(a, "HEAD") as y:
        s = re.search(r"\d+\.\d+\.\d+", y.geturl())
        z = y.headers.get("Last-Modified")
        t = datetime.datetime.strptime(z, "%a, %d %b %Y %H:%M:%S %Z").strftime("%Y-%m-%d") if z else ""
        return [("LibreOffice-x86_64.AppImage", a, int(y.headers.get("Content-Length") or 0), "")], s.group() if s else "", t


KAYNAK = {
    "libreoffice": libreoffice,
    "gimp": lambda u: dizin("https://download.gimp.org/gimp/", r"v3\.\d*[02468]/", "linux/", r"^GIMP-[\d.]+-(x86_64|aarch64)\.AppImage$", "SHA256SUMS"),
    "krita": lambda u: dizin("https://download.kde.org/stable/krita/", r"\d+\.\d+\.\d+(\.\d+)?/", "", r"^krita-[\d.]+-(x86_64|aarch64)\.(AppImage|appimage)$", "*.sha256"),
    "kdenlive": lambda u: dizin("https://download.kde.org/stable/kdenlive/", r"\d+\.\d+/", "linux/", r"^kdenlive-[\d.]+-(x86_64|aarch64)\.(AppImage|appimage)$", "*.sha256"),
}


def mimari_sec(dosyalar, mimari):
    if mimari == "x86_64":
        diger = "|".join(MIMARI.values())
        u = [d for d in dosyalar if re.search(X64, d[0], re.I)] or [d for d in dosyalar if not re.search(diger, d[0], re.I)]
    else:
        u = [d for d in dosyalar if re.search(MIMARI[mimari], d[0], re.I)]
    return max(u, key=lambda d: (surum_sirasi(re.sub(X64, "", d[0])), "release" in d[0])) if u else None


def coz(u):
    try:
        dosyalar, surum, tarih = (KAYNAK[u["kaynak"]] if "kaynak" in u else github)(u)
    except Exception as e:  # noqa: BLE001  bir uygulamanin sitesi kapaliysa digerleri etkilenmesin
        return u, None, f"{type(e).__name__}: {e}"
    surum = re.search(r"\d[\w.]*", re.sub(r"^[^\d]*", "", surum) or surum)
    ikon = f"https://dl.flathub.org/repo/appstream/x86_64/icons/128x128/{u['ikon']}.png"
    try:
        al(ikon, "HEAD").close()
    except OSError:
        ikon = ""
    return u, (dosyalar, surum.group() if surum else "", tarih, ikon), None


os.makedirs(cikti, exist_ok=True)
with cf.ThreadPoolExecutor(12) as h:
    sonuc = list(h.map(coz, json.load(open(os.path.join(burasi, "uygulamalar.json"), encoding="utf-8"))))
eksik = 0
for mimari in ("x86_64", "ARM64", "ARM32", "i686", "RISC-V", "LoongArch"):
    satirlar = []
    for u, b, _ in sonuc:
        d = mimari_sec(b[0], mimari) if b and mimari in ("x86_64", *MIMARI) else None
        if d:
            satirlar.append("\t".join([u["id"], u["ad"], u["gel"], u["kat"], u["kisa"], u["uzun"], b[1], b[2], str(d[2]), d[3], d[1], b[3], u["site"], u["lis"]]))
    with open(f"{cikti}/katalog-{mimari}.tsv", "w", encoding="utf-8") as f:
        f.write(f"#TALA-MAGAZA 1 {datetime.date.today()}\n" + "\n".join(satirlar) + "\n")
    print(f"{mimari}: {len(satirlar)} uygulama")
for u, b, e in sonuc:
    if not b or not b[0]:
        eksik += 1
        print("ALINAMADI", u["id"], e or "AppImage yok")
    elif not b[3]:
        print("ikon yok", u["id"], u["ikon"])
sys.exit(eksik > len(sonuc) // 3)
