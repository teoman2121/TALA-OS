#!/usr/bin/env python3
"""Masaustunun Linux surumunu ekransiz (wlroots headless) calistirir: gercek Wayland ve X11 uygulamalari,
tarayici ve AppImage acilir, girdi yuvadan verilir, ekran goruntuleri alinir.
Kullanim: linux-dene.py <tala> <cikti-klasoru> [AppImage]"""
import os, shutil, subprocess, sys, tempfile, time

tala, cikti = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
appimage = os.path.abspath(sys.argv[3]) if len(sys.argv) > 3 else None
os.makedirs(cikti, exist_ok=True)
kok, run = tempfile.mkdtemp(prefix="tala-ev-"), tempfile.mkdtemp(prefix="tala-run-")
ort = dict(os.environ, HOME=kok, XDG_RUNTIME_DIR=run, WLR_BACKENDS="headless", WLR_LIBINPUT_NO_DEVICES="1", TALA_DENEME="1",
           LANG="C.UTF-8", XDG_CURRENT_DESKTOP="TALA", XDG_SESSION_TYPE="wayland")
gunluk = open(cikti + "/gunluk.txt", "wb")
p = subprocess.Popen(["dbus-run-session", "--", tala], env=ort, stdout=gunluk, stderr=subprocess.STDOUT)
hata = []

def komut(s):
    subprocess.run(["tala-ac", "--komut", s], env=ort)
def cek(ad):
    ppm = f"{kok}/{ad}.ppm"
    komut("CEK " + ppm)
    for _ in range(40):
        if os.path.exists(ppm) and os.path.getsize(ppm) > 6000000: break
        time.sleep(0.05)
    time.sleep(0.1)
    subprocess.run(["convert", ppm, "-quality", "80", f"{cikti}/{ad}.jpg"])
    print("goruntu", ad, flush=True)
def fare(x, y): komut(f"FARE {x} {y}"); time.sleep(0.06)
def tikla(x, y, b=1): fare(x, y); komut(f"DUGME {b} 1"); time.sleep(0.05); komut(f"DUGME {b} 0"); time.sleep(0.1)
KOD = dict(zip("1234567890-=", range(2, 14))) | dict(zip("qwertyuiop[]", range(16, 28))) | dict(zip("asdfghjkl;'", range(30, 41))) | \
      dict(zip("zxcvbnm,./", range(44, 54))) | {" ": 57, "\n": 28, "esc": 1, "f3": 61, "f4": 62, "f11": 87, "tab": 15}
def tus(k, mod=None):
    if mod: komut(f"TUS {mod} 1")
    komut(f"TUS {KOD[k]} 1"); komut(f"TUS {KOD[k]} 0")
    if mod: komut(f"TUS {mod} 0")
    time.sleep(0.03)
def yaz(s):
    for c in s: tus(c)
def baslat(*a): return subprocess.Popen(a, env=dict(ort, WAYLAND_DISPLAY="wayland-0", DISPLAY=":0"), stdout=gunluk, stderr=subprocess.STDOUT)
bekle = time.sleep
def yasiyor(asama):
    if p.poll() is not None:
        hata.append(f"{asama}: masaustu kapandi (kod {p.returncode})")
        return False
    return True

adimlar = []
def adim(f): adimlar.append(f); return f

@adim
def acilis():
    bekle(5.5); cek("01-kilit"); tus("\n"); bekle(1.2); cek("02-masa")
@adim
def wayland():
    baslat("gtk3-widget-factory"); bekle(3); cek("03-gtk")
@adim
def x11():
    baslat("xterm", "-e", "sh", "-c", "echo merhaba X11; ls -la /; sleep 60"); bekle(3); cek("04-x11")
@adim
def mission():
    tus("f3"); bekle(0.8); cek("05-mission"); tus("f3"); bekle(0.6)
@adim
def tarayici():
    with open(kok + "/sayfa.html", "w") as f:
        f.write("<!doctype html><meta charset=utf-8><title>Deneme sayfası</title><body style='font:20px sans-serif;margin:40px'>"
                "<h1>Merhaba TALA-OS</h1><p>Bu sayfa gerçek tarayıcıda açıldı. ÇĞİÖŞÜ çğıöşü</p><input id=k placeholder='buraya yazın' "
                "style='font-size:20px;padding:8px;width:400px' autofocus><p style='height:2000px;background:linear-gradient(#9cf,#fc9)'></p>")
    subprocess.run(["tala-ac", kok + "/sayfa.html"], env=ort)
    bekle(1.2); cek("06-tarayici-aciliyor"); bekle(9); cek("07-tarayici")
    yaz("selam ig;'"); bekle(0.7); cek("08-yazi")
    tikla(1000, 600, 2); bekle(1); cek("09-sag-tik"); tus("esc"); bekle(0.3)
    for _ in range(6): komut("TEKER 1"); time.sleep(0.03)
    bekle(0.6); cek("10-kaydirma")
    tus("f11"); bekle(1); cek("11-f11"); tus("f11"); bekle(0.8)
@adim
def uygulama():
    if not appimage: return
    os.makedirs(kok + "/İndirilenler", exist_ok=True)
    hedef = kok + "/İndirilenler/" + os.path.basename(appimage)
    shutil.copy(appimage, hedef)
    subprocess.run(["tala-ac", hedef], env=ort); bekle(1); cek("12-appimage-onay")
    tus("\n"); bekle(12); cek("13-appimage")
    tus("f4"); bekle(1.5); cek("14-launchpad"); tus("esc"); bekle(0.8)

try:
    for f in adimlar:
        if not yasiyor(f.__name__): break
        t = time.time(); f(); print(f"{f.__name__}: {time.time() - t:.1f} sn", flush=True)
    yasiyor("son")
finally:
    p.terminate()
    try: p.wait(5)
    except subprocess.TimeoutExpired: p.kill()
gunluk.close()
print(open(cikti + "/gunluk.txt", errors="replace").read()[-6000:])
for h in hata: print("HATA:", h)
sys.exit(bool(hata))
