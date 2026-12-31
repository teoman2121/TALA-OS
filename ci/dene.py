#!/usr/bin/env python3
"""ISO'yu QEMU'da acar ve gercekten calistigini dener.

Kullanim: dene.py <mimari> <dosya.iso> <goruntu klasoru> [--usb] [--ps2] [--kisa]

Sira: kilit ekrani gelir -> Enter ile oturum acilir -> Spotlight'tan Terminal acilir, `sysinfo` calisir ->
fareyle menu acilir -> Terminal'e `shutdown` yazilip onaylanir. Makine kendini kapatirsa deneme GECTI sayilir:
bunun icin goruntu, klavye, fare, uygulamalar ve UEFI hizmetlerinin hepsi calismak zorunda."""
import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time

arch, iso, outdir = sys.argv[1], os.path.abspath(sys.argv[2]), os.path.abspath(sys.argv[3])
USB, PS2, KISA = "--usb" in sys.argv, "--ps2" in sys.argv, "--kisa" in sys.argv
ad = arch + ("-usb" if USB else "") + ("-ps2" if PS2 else "")
os.makedirs(outdir, exist_ok=True)
tmp = tempfile.mkdtemp()
sock, seri = f"{tmp}/qmp", f"{outdir}/{ad}-seri.txt"
baslangic = time.time()


def yaz(*a):
    print(f"[{time.time() - baslangic:6.1f}s]", *a, flush=True)


def ilk(*yollar):
    for y in yollar:
        if os.path.exists(y):
            return y
    sys.exit("aygit yazilimi bulunamadi: " + ", ".join(yollar))


def vars_kopya(kaynak, boyut=None):
    hedef = f"{tmp}/{os.path.basename(kaynak)}"
    shutil.copy(kaynak, hedef)
    os.chmod(hedef, 0o644)
    if boyut:
        os.truncate(hedef, max(boyut, os.path.getsize(hedef)))
    return hedef


def pflash(kod, degisken):
    return ["-drive", f"if=pflash,format=raw,readonly=on,file={kod}", "-drive", f"if=pflash,format=raw,file={degisken}"]


kvm = os.path.exists("/dev/kvm") and os.access("/dev/kvm", os.R_OK | os.W_OK)
ekran = ["-device", "ramfb"]
if arch in ("x86_64", "i686"):
    hiz = "kvm" if kvm else "tcg"
    ekran = ["-vga", "std"]
    if arch == "x86_64":
        q = ["qemu-system-x86_64", "-machine", f"q35,accel={hiz}", "-cpu", "max"]
        q += pflash(ilk("/usr/share/OVMF/OVMF_CODE_4M.fd"), vars_kopya("/usr/share/OVMF/OVMF_VARS_4M.fd"))
    else:
        q = ["qemu-system-i386", "-machine", f"q35,smm=on,accel={hiz}", "-cpu", "max", "-global",
             "driver=cfi.pflash01,property=secure,value=on"]
        q += pflash(ilk("/usr/share/OVMF/OVMF32_CODE_4M.secboot.fd", "/usr/share/OVMF/OVMF32_CODE_4M.fd"),
                    vars_kopya(ilk("/usr/share/OVMF/OVMF32_VARS_4M.fd")))
elif arch == "aarch64":
    q = ["qemu-system-aarch64", "-machine", "virt", "-cpu", "cortex-a57", "-bios",
         ilk("/usr/share/qemu-efi-aarch64/QEMU_EFI.fd")]
elif arch == "arm":
    q = ["qemu-system-arm", "-machine", "virt,highmem=off", "-cpu", "cortex-a15", "-bios",
         ilk("/usr/share/qemu-efi-arm/QEMU_EFI.fd", "/usr/share/AAVMF/AAVMF32_CODE.fd")]
elif arch == "riscv64":
    kod = vars_kopya(ilk("/usr/share/qemu-efi-riscv64/RISCV_VIRT_CODE.fd"), 32 << 20)
    deg = vars_kopya(ilk("/usr/share/qemu-efi-riscv64/RISCV_VIRT_VARS.fd"), 32 << 20)
    q = ["qemu-system-riscv64", "-machine", "virt,pflash0=pf0,pflash1=pf1", "-cpu", "rv64",
         "-blockdev", f"node-name=pf0,driver=file,read-only=on,filename={kod}",
         "-blockdev", f"node-name=pf1,driver=file,filename={deg}"]
elif arch == "loongarch64":
    q = ["qemu-system-loongarch64", "-machine", "virt", "-cpu", "la464", "-bios",
         ilk("/usr/share/qemu-efi-loongarch64/QEMU_EFI.fd")]
else:
    sys.exit("bilinmeyen mimari")

q += ["-m", "1024", "-display", "none", "-no-reboot", "-nic", "none", "-serial", f"file:{seri}",
      "-qmp", f"unix:{sock},server=on,wait=off"] + ekran
if arch in ("x86_64", "i686"):
    q += ["-debugcon", f"file:{outdir}/{ad}-debug.txt", "-global", "isa-debugcon.iobase=0x402"]
if not PS2:
    q += ["-device", "qemu-xhci,id=xhci", "-device", "usb-kbd", "-device", "usb-tablet"]
elif USB:
    q += ["-device", "qemu-xhci,id=xhci"]
q += ["-drive", f"if=none,id=ortam,format=raw,readonly=on,file={iso}"]
q += (["-device", "usb-storage,drive=ortam,removable=on"] if USB
      else ["-device", "virtio-scsi-pci", "-device", "scsi-cd,drive=ortam"])
yaz(" ".join(q))
qemu = subprocess.Popen(q, stderr=subprocess.STDOUT, stdout=open(f"{outdir}/{ad}-qemu.txt", "w"))


class Kapandi(Exception):
    pass


class Qmp:
    def __init__(self):
        for _ in range(100):
            try:
                self.s = socket.socket(socket.AF_UNIX)
                self.s.connect(sock)
                break
            except OSError:
                self.s.close()
                if qemu.poll() is not None:
                    raise Kapandi("QEMU acilamadi: " + open(f"{outdir}/{ad}-qemu.txt").read()[-800:])
                time.sleep(0.1)
        self.s.settimeout(120)
        self.f = self.s.makefile("rw")
        self.olaylar = []
        self.f.readline()
        self("qmp_capabilities")

    def __call__(self, komut, **arg):
        try:
            self.f.write(json.dumps({"execute": komut, "arguments": arg}) + "\n")
            self.f.flush()
            while True:
                satir = self.f.readline()
                if not satir:
                    raise Kapandi("QEMU kapandi")
                y = json.loads(satir)
                if "event" in y:
                    self.olaylar.append(y)
                elif "error" in y:
                    raise RuntimeError(f"{komut}: {y['error']['desc']}")
                else:
                    return y["return"]
        except (BrokenPipeError, ConnectionResetError):
            raise Kapandi("QEMU kapandi")

    def tus(self, *adlar, ms=120):
        self("send-key", keys=[{"type": "qcode", "data": a} for a in adlar], **{"hold-time": ms})
        time.sleep(ms / 1000 + 0.18)

    def yazi(self, metin):
        for c in metin:
            self.tus({" ": "spc"}.get(c, c))

    def git(self, x, y):  # 0..1
        olay = [{"type": "abs", "data": {"axis": e, "value": int(v * 32767)}} for e, v in (("x", x), ("y", y))]
        self("input-send-event", events=olay)
        time.sleep(0.3)

    def kaydir(self, dx, dy):  # goreli fare: kucuk adimlarla
        while dx or dy:
            a, b = max(-60, min(60, dx)), max(-60, min(60, dy))
            self("input-send-event", events=[{"type": "rel", "data": {"axis": e, "value": v}} for e, v in (("x", a), ("y", b))])
            dx, dy = dx - a, dy - b
            time.sleep(0.02)
        time.sleep(0.3)

    def tikla(self):
        for bas in (True, False):
            self("input-send-event", events=[{"type": "btn", "data": {"down": bas, "button": "left"}}])
            time.sleep(0.25)


def goruntu():
    """ekranin (genislik, yukseklik, ham RGB) kopyasi"""
    yol = f"{tmp}/e.ppm"
    qmp("screendump", filename=yol)
    d = open(yol, "rb").read()
    p = d.split(b"\n", 3)
    w, h = map(int, p[1].split())
    return w, h, p[3]


def ornek(g):
    w, h, d = g
    adim = max(1, w * h // 30000) | 1
    return [d[i * 3:i * 3 + 3] for i in range(0, w * h, adim)]


def fark(a, b):
    """farkli piksel orani: 0..1"""
    if a[:2] != b[:2]:
        return 1.0
    x, y = ornek(a), ornek(b)
    return sum(max(abs(p[0] - q[0]), abs(p[1] - q[1]), abs(p[2] - q[2])) > 6 for p, q in zip(x, y)) / len(x)


def kaydet(ek):
    qmp("screendump", filename=f"{outdir}/{ad}-{ek}.png", format="png")


def ascii(g, en=96, boy=30):
    """gunluge kucuk bir onizleme"""
    w, h, d = g
    for y in range(boy):
        satir = ""
        for x in range(en):
            i = ((y * h // boy + h // boy // 2) * w + x * w // en + w // en // 2) * 3
            satir += " .:-=+*#%@"[(d[i] * 3 + d[i + 1] * 6 + d[i + 2]) // 256]
        print("|" + satir + "|")


def acilmadi():
    """aygit yazilimi acilacak program bulamayip kabuga/menuye mi dustu"""
    try:
        s = open(seri, errors="replace").read()
    except OSError:
        return False
    return "UEFI Interactive Shell" in s or "No bootable option" in s


def bekle(ne, kosul, sure, aralik=1.0):
    son = time.time() + sure
    onceki, haber = None, time.time() + 20
    while time.time() < son:
        g = goruntu()
        if acilmadi():
            break
        if time.time() > haber:
            haber = time.time() + 20
            renk = ornek(g)
            yaz(f"  bekleniyor: {ne}; {g[0]}x{g[1]}, {len(set(renk))} renk, "
                f"parlaklik {sum(p[1] for p in renk) // len(renk)}, degisim {fark(onceki, g) if onceki else 1:.3f}")
        if onceki is not None and kosul(g) and fark(onceki, g) < 0.003:
            yaz(ne, f"({g[0]}x{g[1]})")
            return g
        onceki = g
        time.sleep(aralik)
    kaydet("hata")
    ascii(goruntu())
    raise RuntimeError("aygit yazilimi ISO'yu acamadi" if acilmadi() else f"zaman asimi: {ne}")


yaz("KVM:", "var" if kvm else "yok")
yavas = 1 if arch in ("x86_64", "i686") and kvm else 5
hata = None
try:
    qmp = Qmp()
    kilit = bekle("kilit ekrani", lambda g: g[0] >= 1024 and len(set(ornek(g))) > 400, 180 * yavas)
    kaydet("1-kilit")
    if KISA:
        yaz("GECTI (kilit ekranina kadar)")
    else:
        qmp.tus("ret")
        masa = bekle("masaustu", lambda g: fark(kilit, g) > 0.02, 40 * yavas)
        kaydet("2-masaustu")
        qmp.tus("meta_l", "spc")
        spot = bekle("Spotlight", lambda g: fark(masa, g) > 0.005, 30 * yavas)
        qmp.yazi("terminal")
        bekle("arama sonucu", lambda g: fark(spot, g) > 0.002, 30 * yavas)
        qmp.tus("ret")
        bekle("Terminal", lambda g: fark(masa, g) > 0.01, 30 * yavas)
        qmp.yazi("sysinfo")
        qmp.tus("ret")
        qmp.yazi("uname a")
        qmp.tus("ret")
        time.sleep(1.5 * yavas)
        kaydet("3-terminal")
        once = goruntu()
        if PS2:  # goreli fare: once sol ust koseye daya, sonra TALA menusune in (adim basina 1,4 piksel)
            qmp.kaydir(-2400, -2400)
            qmp.kaydir(16, 8)
        else:  # USB tablet: dogrudan sol ustteki TALA menusu
            qmp.git(0.5, 0.9)
            qmp.git(22 / once[0], 12 / once[1])
        qmp.tikla()
        bekle("fareyle acilan menu", lambda g: fark(once, g) > 0.01, 30 * yavas)
        kaydet("4-menu")
        qmp.tus("esc")
        time.sleep(1.0 * yavas)
        qmp.yazi("shutdown")
        qmp.tus("ret")
        time.sleep(1.5 * yavas)
        kaydet("5-kapat")
        qmp.tus("ret")
        try:
            for _ in range(60 * yavas):
                qmp("query-status")
                if any(o["event"] == "SHUTDOWN" and o["data"].get("guest") for o in qmp.olaylar):
                    break
                time.sleep(1)
            else:
                kaydet("hata")
                raise RuntimeError("kapatma komutu makineyi kapatmadi")
        except Kapandi:
            pass
        qemu.wait(30)
        yaz("makine kendini kapatti")
        yaz("GECTI")
except (Kapandi, RuntimeError, OSError, subprocess.TimeoutExpired) as e:
    hata = e
    yaz("KALDI:", e)
finally:
    if qemu.poll() is None:
        qemu.kill()
    shutil.rmtree(tmp, ignore_errors=True)
if hata:
    for ek in ("seri", "debug", "qemu"):
        yol = f"{outdir}/{ad}-{ek}.txt"
        if os.path.exists(yol):
            print(f"--- {ek} (son bolum)")
            print(open(yol, errors="replace").read()[-6000:])
    sys.exit(1)
