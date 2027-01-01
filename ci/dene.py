#!/usr/bin/env python3
"""ISO'yu bir sanal makinede acar ve gercekten calistigini dener.

Kullanim: dene.py <mimari> <dosya.iso> <goruntu klasoru> [secenekler]
  --usb      ISO'yu CD yerine yazilabilir USB bellek olarak tak; olusturulan klasor bellekte kalmali
  --ps2      USB aygiti yok, yalnizca PS/2 klavye ve fare (x86)
  --virtio   virtio ekran karti (dogrudan kare tamponu yok, 1920x1080)
  --vbox=K   QEMU yerine VirtualBox; K ekran denetleyicisi: vboxvga | vboxsvga | vmsvga
  --kisa     yalnizca kilit ekranina kadar
  --olc      -DTALA_BENCH ile derlenmis surum: sonuc tablosunu bekler ve goruntusunu alir
  --linux=A.AppImage,B.AppImage
             Linux katmanli ISO: tarayici yerel bir sayfayi acar, AppImage'lari indirir, ikisi de calistirilir
  --disk     Linux katmanli ISO, bos bir diskle: dosyalar diske alinir, yeniden baslatinca yerinde olmali
  --ayar     Arch tabanli ISO, kalici diskle: Sistem Ayarlari saat dilimini, bilgisayar adini ve paketleri gercekten
             degistirmeli; sistem bozulursa bilgisayar degisiklikler olmadan acilmali
  --oyun=A.exe  Arch tabanli ISO: Gorev Yoneticisi, pacman, Wine, Proton, Heroic ve Steam denenir
  --donanim=D  Linux katmanli ISO, baska bir donanimla masaustune kadar: bios | biosusb | efi32 | eski | kartsiz | nvme
             surucu (ekran karti surucusu ekrani devralip basarisiz olur: TALA basit surucuyle yeniden baslamali) |
             takildi (masaustune ulasmadan sifirlanir: sonraki acilis basit surucuyle) | gec (kartin surucusu sonradan yuklenir) |
             rufus (dosyalar FAT32 bellege kopyalanir) | ntfs (NTFS bellege) | ventoy (exFAT bellekte ISO dosyasi)
  --hafif    Linux katmanli ISO, 768 MB bellekle: hafif kip (Linux'suz masaustu) acilmali

Sira: kilit ekrani gelir -> Enter ile oturum acilir -> Sistem Ayarlari'ndan cozunurluk degistirilir ->
Spotlight'tan Terminal acilir, `sysinfo` calisir -> fareyle menu acilir -> Terminal'e `shutdown` yazilip onaylanir.
Makine kendini kapatirsa deneme GECTI sayilir: bunun icin goruntu, klavye, fare, uygulamalar ve UEFI
hizmetlerinin hepsi calismak zorunda."""
import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time

arch, iso, outdir = sys.argv[1], os.path.abspath(sys.argv[2]), os.path.abspath(sys.argv[3])
SEC = sys.argv[4:]
USB, PS2, VIRTIO, KISA, OLC, DISK, HAFIF, AYAR = ("--" + s in SEC for s in ("usb", "ps2", "virtio", "kisa", "olc", "disk", "hafif", "ayar"))
VBOX = next((s.split("=")[1] for s in SEC if s.startswith("--vbox=")), None)
OYUN = next((s.split("=")[1] for s in SEC if s.startswith("--oyun=")), None)
DONANIM = next((s.split("=")[1] for s in SEC if s.startswith("--donanim=")), None)
LINUX = next(([y for y in s.split("=")[1].split(",") if y] for s in SEC if s.startswith("--linux=")), [] if DISK or AYAR or DONANIM or OYUN is not None else None)
ad = arch + "".join("-" + s.lstrip("-").replace("=", "-") for s in SEC if s != "--kisa" and not s.startswith(("--linux", "--oyun"))) + ("-oyun" if OYUN is not None else "") + ("-linux" if LINUX is not None else "")
os.makedirs(outdir, exist_ok=True)
tmp = tempfile.mkdtemp()
seri = f"{outdir}/{ad}-seri.txt"
baslangic = time.time()


def yaz(*a):
    print(f"[{time.time() - baslangic:6.1f}s]", *a, flush=True)


class Kapandi(Exception):
    pass


if USB:  # bellek yazilabilir olmali: kopyasi uzerinde calis
    shutil.copy(iso, f"{tmp}/bellek.iso")
    iso = f"{tmp}/bellek.iso"
    if LINUX is not None:  # gercek bellek ISO'dan buyuktur: bos alan kullanici dosyalarina ayrilmali
        os.truncate(iso, (os.path.getsize(iso) + (4 << 30)) // 512 * 512)


# ---------------------------------------------------------------- QEMU
def ilk(*yollar):
    for y in yollar:
        if os.path.exists(y):
            return y
    sys.exit("aygit yazilimi bulunamadi: " + ", ".join(yollar))


def kopya(kaynak, boyut=0):
    hedef = f"{tmp}/{os.path.basename(kaynak)}"
    shutil.copy(kaynak, hedef)
    os.chmod(hedef, 0o644)
    os.truncate(hedef, max(boyut, os.path.getsize(hedef)))
    return hedef


def efi_yeri(yol):
    """ISO'daki EFI bolumunun bayt olarak yeri"""
    r = subprocess.run(["xorriso", "-indev", yol, "-report_el_torito", "plain"], capture_output=True, text=True).stdout
    return 2048 * next(int(s.split()[-1]) for s in r.splitlines() if s.startswith("El Torito boot img") and "UEFI" in s)


def mcopy(yol, kaynak, hedef):
    subprocess.run(["mcopy", "-o", "-i", f"{yol}@@{efi_yeri(yol)}", kaynak, hedef], check=True)


def bellek_hazirla(d):
    """USB bellegi Rufus'un dosya kopyalama kipi ya da Ventoy gibi hazirlar (kok kullanici ve dongu aygiti ister)"""
    f = f"{tmp}/bellek.img"
    kabuk = f"""set -e
truncate -s 6G {f}
printf 'label: dos\\nstart=2048, type={"c" if d == "rufus" else "7"}, bootable\\n' | sfdisk -q {f}
mkdir -p {tmp}/b {tmp}/ic
L=$(losetup -f --show -o 1048576 {f})
case {d} in
  rufus) mkfs.vfat -F 32 -n TALAOS $L ;;
  ntfs) mkfs.ntfs -Q -F -L TALAOS $L ;;
  ventoy) mkfs.exfat -n Ventoy $L ;;
esac > /dev/null
case {d} in ntfs) mount -t ntfs-3g $L {tmp}/b ;; ventoy) mount -t exfat $L {tmp}/b || mount.exfat-fuse $L {tmp}/b ;; *) mount $L {tmp}/b ;; esac
if [ {d} = ventoy ]; then mkdir {tmp}/b/iso; cp {iso} {tmp}/b/iso/TALA-OS-x86_64.iso
else xorriso -osirrox on -indev {iso} -extract / {tmp}/ic > /dev/null 2>&1; cp -r {tmp}/ic/* {tmp}/b/; chmod -R u+w {tmp}/ic; rm -rf {tmp}/ic; fi
umount {tmp}/b
losetup -d $L"""
    subprocess.run(["bash", "-c", kabuk], check=True)
    return f


def pflash(kod, degisken):
    return ["-drive", f"if=pflash,format=raw,readonly=on,file={kod}", "-drive", f"if=pflash,format=raw,file={degisken}"]


class Qemu:
    def __init__(self):
        kvm = os.access("/dev/kvm", os.R_OK | os.W_OK)
        x86 = arch in ("x86_64", "i686")
        self.yavas = 1 if x86 and kvm else 5
        hiz = "kvm" if kvm else "tcg"
        fw = "/usr/share"
        if arch == "x86_64":
            q = ["qemu-system-x86_64", "-machine", f"q35,accel={hiz}", "-cpu", "max"]
            q += pflash(ilk(f"{fw}/OVMF/OVMF_CODE_4M.fd"), kopya(f"{fw}/OVMF/OVMF_VARS_4M.fd"))
        elif arch == "i686":
            q = ["qemu-system-i386", "-machine", f"q35,smm=on,accel={hiz}", "-cpu", "max", "-global",
                 "driver=cfi.pflash01,property=secure,value=on"]
            q += pflash(ilk(f"{fw}/OVMF/OVMF32_CODE_4M.secboot.fd"), kopya(f"{fw}/OVMF/OVMF32_VARS_4M.fd"))
        elif arch == "aarch64":
            q = ["qemu-system-aarch64", "-machine", "virt", "-cpu", "neoverse-n1" if LINUX is not None else "cortex-a57", "-bios",
                 ilk(f"{fw}/qemu-efi-aarch64/QEMU_EFI.fd")]
        elif arch == "arm":
            q = ["qemu-system-arm", "-machine", "virt,highmem=off", "-cpu", "cortex-a15", "-bios",
                 ilk(f"{fw}/qemu-efi-arm/QEMU_EFI.fd", f"{fw}/AAVMF/AAVMF32_CODE.fd")]
        elif arch == "riscv64":
            kod = kopya(f"{fw}/qemu-efi-riscv64/RISCV_VIRT_CODE.fd", 32 << 20)
            deg = kopya(f"{fw}/qemu-efi-riscv64/RISCV_VIRT_VARS.fd", 32 << 20)
            q = ["qemu-system-riscv64", "-machine", "virt,pflash0=pf0,pflash1=pf1", "-cpu", "rv64",
                 "-blockdev", f"node-name=pf0,driver=file,read-only=on,filename={kod}",
                 "-blockdev", f"node-name=pf1,driver=file,filename={deg}"]
        elif arch == "loongarch64":
            q = ["qemu-system-loongarch64", "-machine", "virt", "-cpu", "la464", "-bios",
                 ilk(f"{fw}/qemu-efi-loongarch64/QEMU_EFI.fd")]
        else:
            sys.exit("bilinmeyen mimari")
        self.gunluk = f"{outdir}/{ad}-qemu.txt"
        ag = ["-nic", "user,model=virtio-net-pci", "-smp", "4"] if LINUX is not None else ["-nic", "none"]
        q += ["-m", "768" if HAFIF else "1024" if LINUX is None else "6144" if OYUN is not None else "3072", "-display", "none", *([] if DISK or AYAR else ["-no-reboot"]), *ag, "-serial", f"file:{seri}",
              "-qmp", f"unix:{tmp}/qmp,server=on,wait=off"]
        if VIRTIO:
            q += (["-vga", "none"] if x86 else []) + ["-device", "virtio-gpu-pci,xres=1920,yres=1080"]
        else:
            q += ["-vga", "std"] if x86 else ["-device", "ramfb"]
        if not PS2:
            q += ["-device", "qemu-xhci,id=xhci", "-device", "usb-kbd", "-device", "usb-tablet"]
        if AYAR:
            q += ["-audiodev", "none,id=ses", "-device", "intel-hda", "-device", "hda-duplex,audiodev=ses"]
        if USB:
            q += ["-drive", f"if=none,id=ortam,format=raw,file={iso}", "-device", "usb-storage,drive=ortam,removable=on"]
        else:
            q += ["-drive", f"if=none,id=ortam,format=raw,readonly=on,file={iso}",
                  "-device", "virtio-scsi-pci", "-device", "scsi-cd,drive=ortam"]
        if DISK or AYAR or OYUN is not None:
            boy = (24 if OYUN is not None else 8) << 30
            self.disk = f"{tmp}/bos.img"
            with open(self.disk, "wb") as f:
                f.truncate(boy)
            if not DISK:  # TALA'nin daha once hazirladigi disk
                subprocess.run(["sfdisk", "-q", "--label", "gpt", self.disk], check=True, text=True,
                               input='start=2048, type=0FC63DAF-8483-4772-8E79-3D69D8477DE4, name="TALA-VERI"\n')
                subprocess.run(["mkfs.ext4", "-q", "-F", "-L", "TALA-VERI", "-E", f"offset={1 << 20}", self.disk, str((boy - (2 << 20)) // 1024) + "k"], check=True)
            q += ["-drive", f"if=none,id=bos,format=raw,file={self.disk}", "-device", "virtio-blk-pci,drive=bos"]
        if DONANIM:
            q = self.donanim(DONANIM, hiz, fw)
        yaz("hizlandirma:", hiz if x86 else "yok (ceviri)")
        self.p = subprocess.Popen(q, stderr=subprocess.STDOUT, stdout=open(self.gunluk, "w"))
        self.olaylar = []
        for _ in range(100):
            try:
                self.s = socket.socket(socket.AF_UNIX)
                self.s.connect(f"{tmp}/qmp")
                break
            except OSError:
                self.s.close()
                if self.p.poll() is not None:
                    raise Kapandi("QEMU acilamadi: " + open(self.gunluk).read()[-800:])
                time.sleep(0.1)
        self.s.settimeout(120)
        self.f = self.s.makefile("rw")
        self.f.readline()
        self.komut("qmp_capabilities")

    def donanim(self, d, hiz, fw):
        """gercek bilgisayarlarda rastlanan duzenler; hepsi ayni ISO'yu acmali"""
        ortak = ["-display", "none", "-no-reboot", "-serial", f"file:{seri}", "-qmp", f"unix:{tmp}/qmp,server=on,wait=off"]
        usb = ["-device", "qemu-xhci,id=xhci", "-device", "usb-kbd", "-device", "usb-tablet"]
        cd = ["-drive", f"if=none,id=ortam,format=raw,readonly=on,file={iso}"]
        bellek = ["-drive", f"if=none,id=ortam,format=raw,file={iso}", "-device", "usb-storage,drive=ortam,removable=on,bootindex=0"]
        if d in ("biosusb", "nvme") or arch == "aarch64":
            shutil.copy(iso, f"{tmp}/ortam.iso")
            os.truncate(f"{tmp}/ortam.iso", (os.path.getsize(iso) + (4 << 30)) // 512 * 512)
            cd = ["-drive", f"if=none,id=ortam,format=raw,file={tmp}/ortam.iso"]
            bellek = cd + bellek[2:]
        nvme = cd + ["-device", "nvme,serial=tala,drive=ortam,bootindex=0"]
        cekirdek = []
        if d in ("rufus", "ntfs", "ventoy"):
            f = bellek_hazirla(d)
            cd = ["-drive", f"if=none,id=ortam,format=raw,file={f}"]
            bellek = cd + bellek[2:]
            if d != "rufus":  # aygit yazilimi NTFS ve exFAT okuyamaz; Rufus ile Ventoy'un kendi yukleyicisinin yerine
                mcopy(iso, "::/TALA/LINUX/CEKIRDEK", f"{tmp}/CEKIRDEK")
                mcopy(iso, "::/TALA/LINUX/INITRD", f"{tmp}/INITRD")
                mcopy(iso, "::/TALA/LINUX/KOMUT.TXT", f"{tmp}/KOMUT.TXT")
                komut = open(f"{tmp}/KOMUT.TXT").read().strip() + " drm_kms_helper.fbdev_emulation=0"
                cekirdek = ["-kernel", f"{tmp}/CEKIRDEK", "-initrd", f"{tmp}/INITRD", "-append", komut]
        if d == "gec":
            shutil.copy(iso, f"{tmp}/ortam.iso")
            mcopy(iso, "::/TALA/LINUX/KOMUT.TXT", f"{tmp}/KOMUT.TXT")
            with open(f"{tmp}/KOMUT.TXT") as g:
                komut = g.read().strip() + " modprobe.blacklist=bochs"
            with open(f"{tmp}/KOMUT.TXT", "w") as g:
                g.write(komut)
            subprocess.run(["mcopy", "-o", "-i", f"{tmp}/ortam.iso@@{efi_yeri(iso)}", f"{tmp}/KOMUT.TXT", "::/TALA/LINUX/KOMUT.TXT"], check=True)
            cd = ["-drive", f"if=none,id=ortam,format=raw,readonly=on,file={tmp}/ortam.iso"]
        if arch == "aarch64":
            q = ["qemu-system-aarch64", "-machine", "virt", "-bios", ilk(f"{fw}/qemu-efi-aarch64/QEMU_EFI.fd"), "-smp", "4", "-m", "3072"]
            if d == "kartsiz":  # en eski ARMv8 islemci, yalnizca aygit yaziliminin kare tamponu
                return q + ["-cpu", "cortex-a57", "-device", "ramfb", "-nic", "user,model=e1000e", *usb, *cd, "-device", "usb-storage,drive=ortam", *ortak]
            return q + ["-cpu", "neoverse-n1", "-device", "virtio-gpu-pci", "-nic", "user,model=virtio-net-pci", *usb, *nvme, *ortak]
        x = ["qemu-system-x86_64", "-cpu", "qemu64" if d == "eski" else "max"]
        q35 = ["-machine", f"q35,accel={hiz}"]
        efi = pflash(ilk(f"{fw}/OVMF/OVMF_CODE_4M.fd"), kopya(f"{fw}/OVMF/OVMF_VARS_4M.fd"))
        ahci = cd + ["-device", "ide-cd,drive=ortam,bootindex=0"]
        if d == "bios":  # UEFI yok, IDE CD surucusu, PS/2 klavye
            return x + ["-machine", f"pc,accel={hiz}", "-m", "3072", "-smp", "2", "-vga", "std", "-nic", "user,model=e1000", "-usb", "-device", "usb-tablet", *ahci, *ortak]
        if d == "biosusb":
            return x + q35 + ["-m", "3072", "-smp", "2", "-vga", "virtio", "-nic", "user,model=rtl8139", *usb, *bellek, *ortak]
        if d == "efi32":
            return x + ["-machine", f"q35,smm=on,accel={hiz}", "-global", "driver=cfi.pflash01,property=secure,value=on",
                        *pflash(ilk(f"{fw}/OVMF/OVMF32_CODE_4M.secboot.fd"), kopya(f"{fw}/OVMF/OVMF32_VARS_4M.fd")), "-m", "3072", "-smp", "2", "-vga", "std", "-nic", "user,model=e1000e", *usb, *ahci, *ortak]
        if d == "eski":  # yalnizca SSE2, tek cekirdek, 2 GB
            return x + q35 + efi + ["-m", "2048", "-smp", "1", "-vga", "std", "-nic", "user,model=e1000e", *usb, *ahci, *ortak]
        if d in ("surucu", "takildi", "gec", "rufus", "ntfs", "ventoy"):
            ortak.remove("-no-reboot")
            return x + q35 + efi + ["-m", "3072", "-smp", "4", "-vga", "vmware" if d == "surucu" else "std", "-nic", "user,model=e1000e", *usb,
                                    *(bellek if d in ("rufus", "ntfs", "ventoy") else ahci), *cekirdek, *ortak]
        if d == "kartsiz":
            return x + q35 + efi + ["-m", "3072", "-smp", "2", "-vga", "none", "-device", "ramfb", "-nic", "user,model=e1000e", *usb, *ahci, *ortak]
        return x + q35 + efi + ["-m", "3072", "-smp", "4", "-vga", "virtio", "-nic", "user,model=igb", *usb, *nvme, *ortak]

    def komut(self, ad_, **arg):
        try:
            self.f.write(json.dumps({"execute": ad_, "arguments": arg}) + "\n")
            self.f.flush()
            while True:
                satir = self.f.readline()
                if not satir:
                    raise Kapandi("QEMU kapandi")
                y = json.loads(satir)
                if "event" in y:
                    self.olaylar.append(y)
                elif "error" in y:
                    raise RuntimeError(f"{ad_}: {y['error']['desc']}")
                else:
                    return y["return"]
        except (BrokenPipeError, ConnectionResetError):
            raise Kapandi("QEMU kapandi")

    def tus(self, *adlar, ms=120):
        self.komut("send-key", keys=[{"type": "qcode", "data": a} for a in adlar], **{"hold-time": ms})
        time.sleep(ms / 1000 + 0.18)

    def olay(self, *olaylar):
        self.komut("input-send-event", events=[{"type": t, "data": d} for t, d in olaylar])

    def git(self, x, y):  # 0..1
        self.olay(("abs", {"axis": "x", "value": int(x * 32767)}), ("abs", {"axis": "y", "value": int(y * 32767)}))

    def kay(self, dx, dy):
        self.olay(("rel", {"axis": "x", "value": dx}), ("rel", {"axis": "y", "value": dy}))

    def dugme(self, bas):
        self.olay(("btn", {"down": bas, "button": "left"}))

    def goruntu(self):
        yol = f"{tmp}/e.ppm"
        self.komut("screendump", filename=yol)
        p = open(yol, "rb").read().split(b"\n", 3)
        w, h = map(int, p[1].split())
        return w, h, p[3]

    def kaydet(self, yol):
        self.komut("screendump", filename=yol, format="png")

    def kapandi_mi(self):
        try:
            self.komut("query-status")
        except Kapandi:
            return True
        return any(o["event"] == "SHUTDOWN" and o["data"].get("guest") for o in self.olaylar)

    def bitir(self):
        if self.p.poll() is None:
            self.p.kill()
        self.p.wait()


# ---------------------------------------------------------------- VirtualBox
KOD = {"esc": 1, "ret": 28, "spc": 57, "tab": 15, "ctrl": 29, "alt": 56, "shift": 42}
for sira, ilkkod in (("1234567890", 2), ("qwertyuiop", 16), ("asdfghjkl", 30), ("zxcvbnm", 44)):
    KOD.update({c: ilkkod + i for i, c in enumerate(sira)})
KOD.update({"slash": 53, "apostrophe": 40, "equal": 13, "minus": 12, "f3": 61, "f4": 62, "f11": 87, "f12": 88})


class VBox:
    yavas = 2

    def __init__(self):
        self.gunluk = f"{outdir}/{ad}-vbox.txt"
        self.ad = "tala-" + ad
        bit64 = arch == "x86_64"
        self.vb("createvm", "--name", self.ad, "--ostype", "Other_64" if bit64 else "Other", "--basefolder", tmp, "--register")
        lx = LINUX is not None
        self.vb("modifyvm", self.ad, "--memory", "3072" if lx else "768" if HAFIF else "1024", "--firmware", "efi64" if bit64 else "efi32",
                "--graphicscontroller", VBOX, "--vram", "64", "--nic1", "nat" if lx else "none", "--cpus", "3" if lx else "1",
                *(["--ioapic", "on", "--pae", "on", "--nat-localhostreachable1", "on"] if lx else []), "--audio-enabled", "off",
                "--uart1", "0x3F8", "4", "--uartmode1", "file", seri, "--mouse", "ps2" if PS2 else "usbtablet",
                *([] if PS2 else ["--usb-xhci", "on"]))
        if not PS2:  # --ps2: arayuzden acilan yeni bir makinenin varsayilanlari
            self.vb("setextradata", self.ad, "VBoxInternal2/EfiGraphicsResolution", "1920x1080")
        self.vb("storagectl", self.ad, "--name", "SATA", "--add", "sata", "--bootable", "on")
        self.vb("storageattach", self.ad, "--storagectl", "SATA", "--port", "0", "--device", "0", "--type", "dvddrive",
                "--medium", iso)
        self.vb("startvm", self.ad, "--type", "headless")
        self.fare = None
        try:  # fare olaylari icin VirtualBox'in Python arayuzu
            from vboxapi import VirtualBoxManager
            self.yon = VirtualBoxManager(None, None)
            self.oturum = self.yon.openMachineSession(self.yon.getVirtualBox().findMachine(self.ad), fPermitSharing=True)
            self.fare = self.oturum.console.mouse
        except Exception as e:  # noqa: BLE001
            yaz("fare arayuzu yok:", repr(e)[:200])
        self.x = self.y = 0

    def vb(self, *a, sessiz=False):
        r = subprocess.run(["VBoxManage", *a], capture_output=True, text=True)
        with open(self.gunluk, "a") as f:
            f.write(f"$ VBoxManage {' '.join(a)}\n{r.stdout}{r.stderr}")
        if r.returncode and not sessiz:
            raise RuntimeError(f"VBoxManage {a[0]}: {r.stderr.strip()[-300:]}")
        return r.stdout

    def tus(self, *adlar, ms=60):
        kodlar = [KOD["ctrl" if a == "meta_l" else a] for a in adlar]  # sol ⌘ yerine Ctrl
        bas, birak = [f"{k:02x}" for k in kodlar], [f"{k | 0x80:02x}" for k in reversed(kodlar)]
        if LINUX is not None:  # tek komutla: VBoxManage yavas calisinca tus basili kalip yinelenmesin
            self.vb("controlvm", self.ad, "keyboardputscancode", *bas, *birak)
        else:
            self.vb("controlvm", self.ad, "keyboardputscancode", *bas)
            time.sleep(ms / 1000)
            self.vb("controlvm", self.ad, "keyboardputscancode", *birak)
        time.sleep(0.12)

    def git(self, x, y):
        """USB tablet calisiyorsa mutlak konum; yoksa sol ust koseden goreli gidis (adim basina 1,4 piksel)"""
        w, h, _ = self.goruntu()
        self.x, self.y = int(x * w) + 1, int(y * h) + 1
        if self.fare.absoluteSupported:
            self.fare.putMouseEventAbsolute(self.x, self.y, 0, 0, 0)
            return
        for _ in range(60):
            self.kay(-60, -60)
            time.sleep(0.012)
        dx, dy = round(x * w / 1.4), round(y * h / 1.4)
        while dx or dy:
            a, b = min(dx, 40), min(dy, 40)
            self.kay(a, b)
            dx, dy = dx - a, dy - b
            time.sleep(0.012)

    def kay(self, dx, dy):
        self.fare.putMouseEvent(dx, dy, 0, 0, 0)

    def dugme(self, bas):
        if PS2 or not self.fare.absoluteSupported:
            self.fare.putMouseEvent(0, 0, 0, 0, int(bas))
        else:
            self.fare.putMouseEventAbsolute(self.x, self.y, 0, 0, int(bas))

    def goruntu(self):
        from PIL import Image
        yol = f"{tmp}/e.png"
        self.kaydet(yol)
        im = Image.open(yol).convert("RGB")
        return im.width, im.height, im.tobytes()

    def kaydet(self, yol):
        for i in range(60):  # ekran daha acilmadiysa ya da modu degisiyorsa goruntu alinamaz
            self.vb("controlvm", self.ad, "screenshotpng", yol, sessiz=i < 59)
            if os.path.exists(yol) and os.path.getsize(yol):
                return
            if self.durum() != "running":
                raise Kapandi("sanal makine durdu: " + self.durum())
            time.sleep(0.5)

    def durum(self):
        s = self.vb("showvminfo", self.ad, "--machinereadable", sessiz=True)  # kapanirken kisa sure "kilitli" der
        return s.split('VMState="')[1].split('"')[0] if 'VMState="' in s else "geciste"

    def kapandi_mi(self):
        return self.durum() == "poweroff"

    def bitir(self):
        if self.fare:
            try:
                self.oturum.unlockMachine()
            except Exception:  # noqa: BLE001
                pass
        self.vb("controlvm", self.ad, "poweroff", sessiz=True)
        time.sleep(2)
        g = f"{tmp}/{self.ad}/Logs/VBox.log"
        if os.path.exists(g):
            shutil.copy(g, f"{outdir}/{ad}-vboxlog.txt")
            if hata:
                ilgili = [s for s in open(g, errors="replace") if any(
                    k in s.lower() for k in ("usb", "hid", "mouse", "tablet", "ps2", "xhci", "reset", "pm1", "poweroff", "efi:"))
                    and "/PDM/" not in s and "ticks" not in s]
                print("--- VBox.log (girdi ve guc satirlari)\n" + "".join(x[:200] for x in ilgili[-70:]))
        self.vb("unregistervm", self.ad, "--delete", sessiz=True)


# ---------------------------------------------------------------- goruntu olcutleri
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


def mavi(g, x, y):
    """(x, y) vurgu renginde mi: varsayilan dugme ya da ustunde durulan dugme"""
    w, h, d = g
    r, ye, b = d[(int(y) * w + int(x)) * 3:][:3]
    return r < 70 and 80 < ye < 170 and b > 190


def ascii_(g, en=96, boy=30):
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


def bekle(ne, kosul, sure, aralik=0.7, sart=True):
    """kosulu saglayan ve artik degismeyen bir goruntu gelene kadar bekler; sart degilse sure dolunca None"""
    son = time.time() + sure * m.yavas
    onceki, haber = None, time.time() + 20
    while time.time() < son:
        g = m.goruntu()
        if onceki is not None and kosul(g) and fark(onceki, g) < 0.003:
            yaz(ne, f"({g[0]}x{g[1]})")
            return g
        if acilmadi():
            break
        if time.time() > haber:
            haber = time.time() + 20
            renk = ornek(g)
            yaz(f"  bekleniyor: {ne}; {g[0]}x{g[1]}, {len(set(renk))} renk, "
                f"parlaklik {sum(p[1] for p in renk) // len(renk)}, degisim {fark(onceki, g) if onceki else 1:.3f}")
        onceki = g
        time.sleep(aralik)
    if not sart and not acilmadi():
        return None
    kaydet("hata")
    ascii_(m.goruntu())
    raise RuntimeError("aygit yazilimi ISO'yu acamadi" if acilmadi() else f"zaman asimi: {ne}")


def kaydet(ek):
    m.kaydet(f"{outdir}/{ad}-{ek}.png")


# Turkce Q'da US dizilimindeki yeri farkli olan tuslar
TRQ = {" ": ("spc",), ".": ("slash",), ":": ("shift", "slash"), "/": ("shift", "7"), "-": ("equal",), "_": ("shift", "equal"), "i": ("apostrophe",)}


def yazi(metin, trq=False):
    for c in metin:
        if c.isascii() and c.isupper():
            m.tus("shift", c.lower())
            continue
        if trq and c in TRQ:
            m.tus(*TRQ[c])
        else:
            m.tus({" ": "spc"}.get(c, c))


def tikla(x=None, y=None):
    """x, y: piksel; bos ise bulundugu yere"""
    if x is not None:
        w, h = m.goruntu()[:2]
        m.git(x / w, y / h)
        time.sleep(0.4)
    for bas in (True, False):
        m.dugme(bas)
        time.sleep(0.25)


def spotlight(ne):
    for hak in range(3, 0, -1):
        masa = m.goruntu()
        m.tus("meta_l", "spc")
        acik = bekle("Spotlight", lambda g: fark(masa, g) > 0.005, 30)
        yazi(ne)
        son = hak == 1 or m.yavas < 3  # yalnizca ceviriyle (cok yavas) calisan makinede yeniden denenir
        if bekle("arama sonucu", lambda g: fark(acik, g) > 0.002, 30 if son else 8, sart=son):
            break
        yaz("arama yeniden deneniyor")
        m.tus("esc")
        time.sleep(3)
    m.tus("ret")
    return bekle(ne, lambda g: fark(masa, g) > 0.01, 30)


# ---------------------------------------------------------------- Linux katmani
class Sunucu:
    """sanal makineye deneme sayfasini ve AppImage'lari veren yerel web sunucusu (10.0.2.2:8000)"""
    SAYFA = """<!doctype html><html lang=tr><meta charset=utf-8><title>TALA-OS deneme sayfasi</title>
<body style="font:22px sans-serif;margin:60px"><h1>Tarayıcı çalışıyor</h1><p>Türkçe: ĞÜŞİÖÇ ğüşıöç · 日本語 · emoji 🙂</p>
<p id=js>JavaScript kapalı</p><canvas id=c width=600 height=200></canvas>
<script>js.textContent='JavaScript çalışıyor: '+navigator.userAgent;let x=c.getContext('2d');for(let i=0;i<60;i++){x.fillStyle=`hsl(${i*6} 80% 60%)`;
x.fillRect(i*10,100-80*Math.sin(i/6),9,100)};fetch('/js-tamam')
// kaydirma olcumu: 3 saniye boyunca sayfayi kaydirir, kare sayisini bildirir
let d='';for(let i=0;i<120;i++)d+=`<div style="display:flex;gap:12px;margin:14px 0"><div style="width:120px;height:80px;border-radius:12px;background:linear-gradient(${i*7}deg,#48f,#f84)"></div><p>Satır ${i}: kaydırma akıcılığı ölçülüyor, lorem ipsum dolor sit amet, consectetur adipiscing elit.</p></div>`;
js.parentNode.insertAdjacentHTML('beforeend',d);
setTimeout(()=>{let n=0,t0=performance.now(),e=0,s=t0;(function f(t){n++;e=Math.max(e,t-s);s=t;scrollTo(0,(t-t0)*1.2);if(t-t0<3000)requestAnimationFrame(f);else{scrollTo(0,0);fetch(`/kaydirma-${(n*1000/(t-t0)).toFixed(1)}-kare-sn-en-uzun-${e.toFixed(0)}-ms`)}})(t0)},1500)</script>"""

    def __init__(self, dosyalar):
        import http.server
        import threading
        dosyalar = {"teshis.sh": os.path.join(os.path.dirname(os.path.abspath(__file__)), "teshis.sh"), **dosyalar}
        istekler = self.istekler = []
        gelen = self.gelen = {}

        class El(http.server.BaseHTTPRequestHandler):
            def do_GET(self):  # noqa: N802
                yol = self.path.lstrip("/")
                istekler.append(yol)
                if yol in dosyalar:
                    self.send_response(200)
                    self.send_header("Content-Type", "application/octet-stream")
                    self.send_header("Content-Length", str(os.path.getsize(dosyalar[yol])))
                    self.end_headers()
                    with open(dosyalar[yol], "rb") as f:
                        shutil.copyfileobj(f, self.wfile, 1 << 20)
                    istekler.append(yol + " bitti")
                    return
                veri = Sunucu.SAYFA.encode() if not yol else b"tamam"
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(veri)))
                self.end_headers()
                self.wfile.write(veri)

            def do_PUT(self):  # noqa: N802 -- sanal makineden gelen dosya (curl -T)
                veri = self.rfile.read(int(self.headers.get("Content-Length", 0)))
                self.send_response(200)
                self.send_header("Content-Length", "0")
                self.end_headers()
                gelen[self.path.lstrip("/")] = veri.decode("utf-8", "replace")

            def log_message(self, *a):
                pass

        s = http.server.ThreadingHTTPServer(("127.0.0.1", 8000), El)
        threading.Thread(target=s.serve_forever, daemon=True).start()

    def bekle(self, istek, sure):
        son = time.time() + sure * m.yavas
        while time.time() < son:
            if istek in self.istekler:
                yaz("sunucu:", istek)
                return
            time.sleep(0.5)
        kaydet("hata")
        raise RuntimeError(f"tarayici istemedi: {istek} (gelenler: {self.istekler})")


def adrese_git(adres):
    m.tus("ctrl", "l")
    time.sleep(0.5 * m.yavas)
    yazi(adres, trq=True)
    m.tus("ret")


def teshis(sunucu, ad_):
    """acik Terminal'de ci/teshis.sh calistirilir; yazdiklari gunluge gecer"""
    yazi("curl -o /tmp/t.sh 10.0.2.2:8000/teshis.sh", trq=True)
    m.tus("ret")
    time.sleep(2 * m.yavas)
    yazi("sh /tmp/t.sh 10.0.2.2:8000 " + ad_, trq=True)
    m.tus("ret")
    son = time.time() + 30 * m.yavas
    while "teshis-" + ad_ not in sunucu.gelen and time.time() < son:
        time.sleep(1)
    print(sunucu.gelen.get("teshis-" + ad_, "(teshis alinamadi)"), flush=True)


def linux_akisi():
    adlar = [f"uyg{i + 1}.appimage" for i in range(len(LINUX))]  # kucuk harf: klavyeyle yazilabilsin
    sunucu = Sunucu(dict(zip(adlar, LINUX)))
    once = m.goruntu()
    spotlight("tarayici")
    if not bekle("tarayici penceresi", lambda g: fark(once, g) > 0.25, 120, sart=False):
        kaydet("hata")
        if acilmadi():
            raise RuntimeError("aygit yazilimi ISO'yu acamadi")
        spotlight("terminal")  # nedeni ekrana yazdir
        time.sleep(3 * m.yavas)
        teshis(sunucu, "tarayici")
        kaydet("hata-gunluk")
        raise RuntimeError("zaman asimi: tarayici penceresi")
    time.sleep(3 * m.yavas)
    kaydet("4-tarayici")
    adrese_git("10.0.2.2:8000/")
    sunucu.bekle("js-tamam", 80)
    kaydet("5-sayfa")
    for _ in range(40 * m.yavas):
        olcum = next((x for x in sunucu.istekler if x.startswith("kaydirma-")), None)
        if olcum:
            yaz("tarayici", olcum)
            break
        time.sleep(0.5)
    time.sleep(2 * m.yavas)
    ilk = m.goruntu()
    m.tus("ctrl", "alt", "f")  # Pencereyi Buyut; ikincisinde eski boyuna doner
    bekle("tarayici buyudu", lambda g: fark(ilk, g) > 0.08, 40)
    time.sleep(2 * m.yavas)
    kaydet("5-buyuk")
    m.tus("ctrl", "alt", "f")
    if not bekle("tarayici eski boyunda", lambda g: fark(ilk, g) < 0.02, 40, sart=False):
        kaydet("hata")
        raise RuntimeError("pencere eski boyuna donunce bozuk cizildi")
    for i, dosya in enumerate(adlar):
        if i:
            spotlight("tarayici")
            time.sleep(1 * m.yavas)
        for _ in range(3):  # cok yavas makinede adres yanlis yazilabilir
            adrese_git("10.0.2.2:8000/" + dosya)
            son = time.time() + 15 * m.yavas
            while dosya not in sunucu.istekler and time.time() < son:
                time.sleep(0.5)
            if dosya in sunucu.istekler:
                break
            yaz("adres yeniden yaziliyor")
        sunucu.bekle(dosya + " bitti", 60)
        time.sleep(3 * m.yavas)
        if not i:
            kaydet("6-indirme")
        once = spotlight(f"uyg{i + 1}")  # dosya bulunur, Enter ile acilir: onay penceresi
        kaydet(f"7-onay{i + 1}")
        m.tus("ret")
        bekle(f"uygulama {i + 1}", lambda g: fark(once, g) > 0.12, 60)
        time.sleep(4 * m.yavas)
        kaydet(f"8-uygulama{i + 1}")
    spotlight("magaza")
    time.sleep(7 * m.yavas)
    kaydet("9-magaza")
    time.sleep(6 * m.yavas)
    kaydet("10-magaza-ikonlar")
    m.tus("f4")
    time.sleep(1.5 * m.yavas)
    kaydet("11-launchpad")
    m.tus("esc")
    time.sleep(1 * m.yavas)
    for _ in range(4 + len(LINUX)):  # hepsinden cik: sonraki adimlar pencere yerlerine bagli
        m.tus("meta_l", "q")
        time.sleep(0.9 * m.yavas)
    kaydet("12-bos")
    if LINUX:
        magaza_akisi("xournal")
    spotlight("terminal")


def magaza_akisi(ad_):
    """magazadan uygulama yukler (internetten iner, ozeti denetlenir), acar, kapatir, kaldirir. Yerler 1920x1080 icin."""
    spotlight("magaza")
    yazi(ad_)
    time.sleep(1 * m.yavas)
    tikla(800, 300)  # listenin ilk satiri: ayrinti sayfasi
    time.sleep(0.6 * m.yavas)
    kaydet("13-ayrinti")
    tikla(822, 322)  # AL; fare dugmenin ustunde kalir, yukleme bitince dugme yine mavi olur
    time.sleep(1.5)
    bekle("magazadan yuklendi", lambda g: mavi(g, 846, 311), 150)
    time.sleep(0.6 * m.yavas)
    kaydet("14-yuklendi")
    once = m.goruntu()
    tikla(822, 322)  # AC
    bekle("magazadan yuklenen uygulama", lambda g: fark(once, g) > 0.12, 60)
    time.sleep(4 * m.yavas)
    kaydet("15-magaza-uygulamasi")
    m.tus("meta_l", "q")
    time.sleep(2 * m.yavas)
    tikla(908, 322)  # Kaldir
    bekle("kaldirma onayi", lambda g: fark(once, g) > 0.2, 20)
    m.tus("ret")
    time.sleep(1.5 * m.yavas)
    kaydet("16-kaldirildi")
    m.tus("meta_l", "q")
    time.sleep(1 * m.yavas)


def oyun_akisi():
    """Arch katmani: Gorev Yoneticisi, pacman ile kurulum, Windows programi (Wine ve Proton), Heroic, Steam. Yerler 1920x1080 icin"""
    hatalar = []

    def dene(ad_, is_):  # biri kalsa da digerleri denensin
        try:
            is_()
            yaz("tamam:", ad_)
        except RuntimeError as e:
            yaz("KALDI:", ad_, e)
            hatalar.append(ad_)
            kaydet("oyun-hata-" + ad_)
            for _ in range(2):
                m.tus("esc")
                time.sleep(0.5)

    def bitir():
        for _ in range(3):
            m.tus("meta_l", "q")
            time.sleep(1)

    def gorev():
        masa = m.goruntu()
        m.tus("ctrl", "shift", "esc")
        bekle("gorev yoneticisi", lambda g: fark(masa, g) > 0.05, 20, sart=True)
        time.sleep(2)
        kaydet("g1-uygulamalar")
        tikla(920, 210)
        time.sleep(3)
        kaydet("g2-surecler")
        tikla(1030, 210)
        time.sleep(8)
        kaydet("g3-basarim")
        bitir()

    def paket():
        spotlight("terminal")
        yazi("bash")
        m.tus("ret")
        time.sleep(2)
        for k in ("cat /etc/os-release", "pacman -Q linux steam wine umu-launcher"):
            yazi(k, trq=True)
            m.tus("ret")
            time.sleep(1.5)
        kaydet("p1-arch")
        once = m.goruntu()
        yazi("sudo pacman -S --noconfirm htop", trq=True)
        m.tus("ret")
        time.sleep(45)
        kaydet("p2-kurulum")
        yazi("htop")
        m.tus("ret")
        bekle("htop", lambda g: fark(once, g) > 0.01, 20, aralik=0.2, sart=False)
        time.sleep(3)
        kaydet("p3-htop")
        yazi("q")
        time.sleep(1)
        bitir()

    def windows(proton):
        def f():
            once = spotlight("oyun")  # indirilen dosya: uc dugmeli soru
            kaydet("w1-soru")
            if proton:
                y = next(y for y in range(300, 800) if mavi(once, 840, y))  # ilk dugme mavi, ikincisi 36 piksel altta
                tikla(960, y + 15 + 36)
            else:
                m.tus("ret")
            time.sleep(4)
            onceki = m.goruntu()
            bekle("windows penceresi", lambda g: fark(onceki, g) > 0.06, 240 if proton else 120)
            time.sleep(4)
            kaydet("w3-proton" if proton else "w2-wine")
            w, h, d = m.goruntu()
            alt = [d[(y * w + x) * 3:(y * w + x) * 3 + 3] for y in range(560, 700, 3) for x in range(750, 1140, 3)]
            tek = max(alt.count(r) for r in set(alt)) / len(alt)  # PuTTY'nin alt yarisi: agac ve kutular; bos ya da bozuksa tek renk
            yaz(f"pencerenin alt yarisinda en yaygin renk: %{tek * 100:.0f}")
            if tek > 0.96:
                raise RuntimeError("pencerenin icerigi cizilmedi")
            bitir()
        return f

    def magaza_(ad_, sure, oran):
        def f():
            masa = m.goruntu()
            spotlight(ad_)
            son = time.time() + sure
            while time.time() < son:
                time.sleep(10)
                g = m.goruntu()
                if fark(masa, g) > oran:
                    time.sleep(8)
                    kaydet("o-" + ad_)
                    break
            else:
                spotlight("terminal")  # baslatilamayan uygulamanin yazdiklari
                teshis(sunucu, ad_)
                raise RuntimeError("pencere gelmedi")
            bitir()
        return f

    sunucu = Sunucu({"oyun.exe": OYUN} if OYUN else {})
    dene("gorev", gorev)
    dene("pacman", paket)
    if OYUN:
        once = m.goruntu()
        spotlight("tarayici")
        bekle("tarayici penceresi", lambda g: fark(once, g) > 0.25, 120)
        time.sleep(3)
        adrese_git("10.0.2.2:8000/oyun.exe")
        sunucu.bekle("oyun.exe bitti", 60)
        time.sleep(3)
        bitir()
        dene("wine", windows(False))
        dene("proton", windows(True))
    dene("heroic", magaza_("heroic", 120, 0.2))
    dene("steam", magaza_("steam", 800, 0.03))
    if hatalar:
        raise RuntimeError("calismayanlar: " + ", ".join(hatalar))


def ayar_akisi():
    """Sistem Ayarlari Arch'i gercekten degistiriyor mu. Yerler 1920x1080 icin"""
    sunucu = Sunucu({})

    def al(dosya, ad_, sure=20):  # sanal makinedeki dosyanin icerigi; once calisan komut surerse sure uzatilir
        sunucu.gelen.pop(ad_, None)
        yazi(f"curl -T {dosya} 10.0.2.2:8000/{ad_}", trq=True)
        m.tus("ret")
        for _ in range(sure * 2):
            if ad_ in sunucu.gelen:
                time.sleep(0.5)
                return sunucu.gelen[ad_]
            time.sleep(0.5)
        kaydet("a-hata")
        raise RuntimeError("dosya alinamadi: " + dosya)

    m.tus("meta_l", "q")  # Terminal: Ayarlar ilk pencerenin yerine acilsin
    time.sleep(1.5)
    spotlight("tarih ve saat")
    time.sleep(2)
    tikla(1299, 254)  # saat dilimi: UTC+4
    time.sleep(2)
    kaydet("a1-saat")
    spotlight("paylasma")
    time.sleep(1)
    tikla(1276, 294)  # Degistir
    time.sleep(1)
    yazi("deneme")
    time.sleep(0.5)
    m.tus("ret")
    time.sleep(2)
    for p in ("hakkinda", "gizlilik", "klavye", "bildirimler"):
        spotlight(p)
        time.sleep(1.5)
        kaydet(f"a2-{p}")
    m.tus("down")  # kenar cubugunda Bildirimler'den sonraki bolum: Ses
    time.sleep(1)
    kaydet("a2-ses")
    spotlight("destek")
    time.sleep(18)
    kaydet("a2-destek")
    m.tus("meta_l", "w")
    time.sleep(1)
    spotlight("dil ve bolge")
    time.sleep(1.5)
    kaydet("a2-dil-tr")
    for ad_, y_ in (("en", 285), ("ar", 659), ("ja", 761), ("tr", 251)):  # listedeki satirlar; sonunda Turkceye donulur
        tikla(900, y_)
        time.sleep(1.5)
        kaydet(f"a2-dil-{ad_}")
    spotlight("terminal")
    bilgi = al("TALA/Onbellek/sistem.tsv", "sistem")
    print(bilgi)
    b = dict(s.split("\t", 1) for s in bilgi.splitlines() if "\t" in s)
    ad_ = al("/etc/hostname", "ad").strip()
    yaz("bilgisayar adi:", ad_)
    eksik = [k for k in ("dagitim", "paket", "ekran", "gecit", "dns", "ad", "dilim", "cikis", "giris") if not b.get(k)]
    if eksik or not b["dagitim"].startswith("Arch Linux"):
        raise RuntimeError(f"Ayarlar'in bilgileri eksik: {eksik} {b.get('dagitim')}")
    if b["dilim"] != "Etc/GMT-4" or "deneme" not in ad_:
        raise RuntimeError(f"ayar sisteme yazilmadi: {b['dilim']} {ad_}")
    # eski bir paket kurulur, Ayarlar'dan guncellenir
    yazi("sudo pacman -U --noconfirm https://archive.archlinux.org/packages/n/nano/nano-8.3-1-x86_64.pkg.tar.zst", trq=True)
    m.tus("ret")
    bos = 0
    for _ in range(60):  # pacman bitene kadar: o surerken yazilanlarin bir bolumunu yutuyor
        time.sleep(2)
        a_ = m.goruntu()
        time.sleep(1)
        bos = bos + 1 if fark(a_, m.goruntu()) < 0.0005 else 0
        if bos == 4:
            break
    if "downgraded nano" not in al("/var/log/pacman.log", "gunluk", 60):
        kaydet("a-hata")
        raise RuntimeError("pacman eski paketi kurmadi")
    yaz("eski paket kuruldu")
    once = spotlight("yazilim guncelleme")
    time.sleep(1)
    tikla(1274, 459)  # Denetle
    time.sleep(12)
    kaydet("a3-denetlendi")
    tikla(1274, 499)  # Guncelle…
    bekle("guncelleme onayi", lambda g: mavi(g, 1005, 495), 30)
    kaydet("a4-onay")
    m.tus("ret")
    time.sleep(3)
    kaydet("a5-kuruluyor")
    bekle("guncelleme bitti", lambda g: mavi(g, 970, 491), 200)
    kaydet("a6-bitti")
    m.tus("esc")
    time.sleep(1)
    spotlight("terminal")
    g_ = al("/var/log/pacman.log", "gunluk2")
    print("\n".join(g_.splitlines()[-12:]))
    if "upgraded nano" not in g_:
        raise RuntimeError("Ayarlar paketi guncellemedi")
    yaz("Ayarlar paketi guncelledi")
    # masaustunun kitapligi silinir: bilgisayar kendini kurtarmali
    yazi("sudo rm /usr/lib/libwlroots-0.20.so", trq=True)
    m.tus("ret")
    time.sleep(2)
    yazi("reboot")
    m.tus("ret")
    time.sleep(1.5)
    m.tus("ret")
    time.sleep(8)
    yaz("bozuk sistemle yeniden basladi")
    kilit2 = bekle("kurtarma acilisi", lambda g: g[0] >= 1024 and len(set(ornek(g))) > 400, 150)
    m.tus("ret")
    bekle("masaustu", lambda g: fark(kilit2, g) > 0.02, 40)
    time.sleep(3)
    kaydet("a7-kurtarma")
    m.tus("esc")
    time.sleep(1)
    spotlight("terminal")
    b = dict(s.split("\t", 1) for s in al("TALA/Onbellek/sistem.tsv", "sistem2").splitlines() if "\t" in s)
    if b.get("temiz") != "1":
        raise RuntimeError("kurtarma acilisi isaretlenmemis")
    yaz("bozuk sistem atlandi, masaustu acildi")


def ext4_klasorleri(disk):
    """disk goruntusundeki TALA-VERI bolumunde kullanicinin klasorleri"""
    cikti = subprocess.run(["sfdisk", "-J", disk], capture_output=True, text=True).stdout
    for b in json.loads(cikti)["partitiontable"]["partitions"]:
        if b["type"].startswith("0FC63DAF"):
            # kapanista bolum kok katmani yuzunden mesgul kalabilir: once gunluk isletilir
            subprocess.run(["e2fsck", "-fy", f"{disk}?offset={b['start'] * 512}"], capture_output=True)
            r = subprocess.run(["debugfs", "-R", "ls -p /ev", f"{disk}?offset={b['start'] * 512}"], capture_output=True, text=True)
            return [s.split("/")[5] for s in r.stdout.splitlines() if s.count("/") > 5]
    print(cikti)
    return []


def disk_akisi():
    """oturum acilinca bos disk onerisi gelir; kabul edilir, makine yeniden baslar, klasor yerinde olmali"""
    oneri = bekle("bos disk onerisi", lambda g: mavi(g, g[0] / 2 + 15, g[1] / 2 - 15), 20)
    kaydet("3-oneri")
    m.tus("esc")  # once bir klasor olustur, sonra Ayarlar'dan kabul et
    time.sleep(1 * m.yavas)
    spotlight("terminal")
    yazi("mkdir kalici", trq=True)
    m.tus("ret")
    time.sleep(0.6 * m.yavas)
    spotlight("depolama")
    time.sleep(1.5 * m.yavas)
    kaydet("4-depolama")
    w, h = oneri[:2]
    tikla(int(w / 2 + 315), int(h / 2 - 136))  # "Bu Diski Kullan…"
    bekle("disk onayi", lambda g: mavi(g, w / 2 + 15, h / 2 - 15), 20)
    kaydet("5-onay")
    m.tus("ret")
    bekle("disk hazir", lambda g: mavi(g, w / 2 + 15, h / 2 - 49) and not mavi(g, w / 2 + 15, h / 2 - 15), 60)
    kaydet("6-hazir")
    m.tus("ret")  # yeniden baslat
    time.sleep(6 * m.yavas)
    kilit2 = bekle("yeniden acilis", lambda g: g[0] >= 1024 and len(set(ornek(g))) > 400, 150)
    m.tus("ret")
    bekle("masaustu", lambda g: fark(kilit2, g) > 0.02, 40)
    time.sleep(3 * m.yavas)
    spotlight("terminal")
    yazi("ls kalici", trq=True)
    m.tus("ret")
    time.sleep(1 * m.yavas)
    kaydet("7-kalici")
    yazi("mkdir ikinci", trq=True)
    m.tus("ret")
    time.sleep(0.6 * m.yavas)
    yazi("shutdown")
    m.tus("ret")
    time.sleep(1.2 * m.yavas)
    m.tus("ret")
    for _ in range(40 * m.yavas):
        if m.kapandi_mi():
            return
        time.sleep(1)
    kaydet("hata")
    raise RuntimeError("kapatma komutu makineyi kapatmadi")


# ---------------------------------------------------------------- deneme
hata = m = None
try:
    m = VBox() if VBOX else Qemu()
    if OLC:
        zemin = bytes((0x10, 0x10, 0x14))
        bekle("olcum", lambda g: g[2][:3] == zemin and g[2][-3:] == zemin and len(set(ornek(g))) > 8, 180, 3)
        kaydet("olcum")
        raise SystemExit(0)
    if DONANIM == "takildi":  # Linux acilirken, masaustu gorunmeden bilgisayar sifirlanir
        for _ in range(60):
            time.sleep(1)
            if os.path.exists(seri) and "systemd" in open(seri, errors="replace").read():
                break
        m.komut("system_reset")
        yaz("sifirlandi")
        time.sleep(3)
    kilit = bekle("kilit ekrani", lambda g: g[0] >= 1024 and len(set(ornek(g))) > 400, 240 if DONANIM else 150)
    kaydet("1-kilit")
    if LINUX is not None and not VBOX and not any(k in open(seri, errors="replace").read() for k in ("tala.service", "tala-disk", "TALA-OS kullanici", "TALA-OS masaustu")):
        raise RuntimeError("Linux katmani acilmadi, hafif kip calisiyor")
    if KISA:
        yaz("GECTI (kilit ekranina kadar)")
        raise SystemExit(0)
    sayfa = 4 if LINUX is None or HAFIF else 5  # kurulum ekrani: dil, bolge, kullanici, (hesap), bitti
    for i in range(sayfa):
        if i:
            kaydet(f"1-kurulum{i + 1}")
        m.tus("ret")
        time.sleep(1.5 * m.yavas)
    bekle("masaustu", lambda g: fark(kilit, g) > 0.02, 40)
    kaydet("2-masaustu")
    fareli = not VBOX or m.fare
    if DISK:
        disk_akisi()
        m.bitir()
        klasorler = ext4_klasorleri(m.disk)
        print(klasorler)
        if not {"kalici", "ikinci"} <= set(klasorler):
            raise RuntimeError("klasorler diske yazilmamis")
        yaz("klasorler diskte kalici")
        yaz("GECTI")
        raise SystemExit(0)

    spotlight("terminal")
    yazi("sysinfo")
    m.tus("ret")
    yazi("uname a")
    m.tus("ret")
    yazi("lsusb")
    m.tus("ret")
    if USB:
        yazi("mkdir deneme")
        m.tus("ret")
    time.sleep(1.2 * m.yavas)
    kaydet("3-terminal")

    if DONANIM in ("surucu", "takildi", "gec"):
        sunucu = Sunucu({})
        yazi("cp /proc/cmdline c", trq=True)
        m.tus("ret")
        time.sleep(1)
        yazi("curl -T c 10.0.2.2:8000/komut", trq=True)
        m.tus("ret")
        for _ in range(40):
            if "komut" in sunucu.gelen:
                break
            time.sleep(0.5)
        k = sunucu.gelen.get("komut", "")
        yaz("cekirdek komutu:", k.strip()[-90:])
        beklenen = "tala.ekran=D" if DONANIM == "gec" else "tala.ekran=B nomodeset"
        if beklenen not in k:
            raise RuntimeError("beklenen ekran surucusu degil: " + beklenen)
        if DONANIM == "gec":
            yazi("sudo modprobe bochs", trq=True)
            m.tus("ret")
            time.sleep(6)
            kilit2 = bekle("kartin surucusuyle kilit ekrani", lambda g: g[0] >= 1024 and len(set(ornek(g))) > 400 and fark(kilit, g) < 0.05, 60)
            kaydet("8-gec")
            m.tus("ret")
            bekle("masaustu", lambda g: fark(kilit2, g) > 0.02, 40)
            time.sleep(2)
    if AYAR:
        ayar_akisi()
    elif OYUN is not None:
        oyun_akisi()
    elif LINUX is not None and not DONANIM:
        linux_akisi()

    if kilit[:2] == (1920, 1080) and fareli and OYUN is None and not AYAR and not DONANIM and not (PS2 and not VBOX) and (LINUX is None or VIRTIO or VBOX):
        spotlight("ekranlar")
        kaydet("4-ekranlar")
        tikla(812, 470)  # listenin ilk satiri: en buyuk cozunurluk
        yeni = bekle("yeni cozunurluk", lambda g: g[:2] != kilit[:2] and len(set(ornek(g))) > 400, 40)
        kaydet("5-cozunurluk")
        m.tus("ret")  # bu cozunurluk kalsin
        time.sleep(17)  # onaylanmasaydi 15 saniyede eskisine donerdi
        if m.goruntu()[:2] != yeni[:2]:
            raise RuntimeError("cozunurluk onaylandigi halde geri dondu")
        yaz("cozunurluk kalici")
        m.tus("meta_l", "w")
        time.sleep(1.5 * m.yavas)

    if LINUX is not None:
        spotlight("terminal")
    once = m.goruntu()
    if fareli:
        if PS2 and not VBOX:  # goreli fare: once sol ust koseye daya, sonra TALA menusune in
            for adim in [(-60, -60)] * 40 + [(8, 4)] * 2:
                m.kay(*adim)
                time.sleep(0.02)
            time.sleep(0.4)
            tikla()
        else:
            tikla(22, 12)
        bekle("fareyle acilan menu", lambda g: fark(once, g) > 0.005, 30)
        kaydet("6-menu")
        m.tus("esc")
        time.sleep(0.8 * m.yavas)
    yazi("shutdown")
    m.tus("ret")
    time.sleep(1.2 * m.yavas)
    kaydet("7-kapat")
    m.tus("ret")
    for _ in range(60 * m.yavas):
        if m.kapandi_mi():
            break
        time.sleep(1)
    else:
        kaydet("hata")
        raise RuntimeError("kapatma komutu makineyi kapatmadi")
    yaz("makine kendini kapatti")
    if USB and LINUX is not None:
        klasorler = ext4_klasorleri(iso)
        print(klasorler)
        if "deneme" not in klasorler:
            raise RuntimeError("olusturulan klasor bellege yazilmamis")
        yaz("klasor bellekte kalici")
    elif USB:  # olusturulan klasor bellekte duruyor mu
        rapor = subprocess.run(["xorriso", "-indev", iso, "-report_el_torito", "plain"], capture_output=True, text=True).stdout
        lba = next(int(s.split()[-1]) for s in rapor.splitlines() if s.startswith("El Torito boot img") and "UEFI" in s)
        liste = subprocess.run(["mdir", "-b", "-i", f"{iso}@@{lba * 2048}", "::/"], capture_output=True, text=True).stdout
        print(liste)
        if "deneme" not in liste:
            raise RuntimeError("olusturulan klasor bellege yazilmamis")
        yaz("klasor bellekte kalici")
    yaz("GECTI")
except (Kapandi, RuntimeError, OSError, subprocess.TimeoutExpired) as e:
    hata = e
    yaz("KALDI:", e)
finally:
    if m:
        m.bitir()
    shutil.rmtree(tmp, ignore_errors=True)
if hata:
    if os.path.exists(seri):
        import re
        onemli = [s for s in open(seri, errors="replace").read().splitlines()
                  if re.search(r"fail|error|panick|assert|warn|cannot|denied|bulunamadi|dumped core", s, re.I) and not re.search(r"^#\d|wireplumber|polkitd", s)]
        print(f"--- onemli satirlar ({len(onemli)})")
        print("\n".join(s[:300] for s in onemli[:60]))
    for ek in ("seri", "qemu", "vbox"):
        yol = f"{outdir}/{ad}-{ek}.txt"
        if os.path.exists(yol):
            print(f"--- {ek} (son bolum)")
            print(open(yol, errors="replace").read()[-6000:])
    sys.exit(1)
