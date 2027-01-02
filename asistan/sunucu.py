#!/usr/bin/env python3
"""TALA-OS Sesli Asistan: ses -> yazi (whisper.cpp) -> yanit (llama.cpp, Qwen3-4B) -> ses (Piper).
Her sey bu bilgisayarda calisir; yalnizca 127.0.0.1 dinlenir. Sayfa kapaninca program da kapanir ve bellegi bosaltir."""
import ast
import base64
import hashlib
import io
import json
import os
import re
import secrets
import shutil
import signal
import subprocess
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
import wave
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

KOK = Path(os.environ.get("ASISTAN_KOK", "/opt/tala-asistan"))
KAPI = int(os.environ.get("ASISTAN_KAPI", "7788"))
LLM = KAPI + 1
VERI = Path(os.environ.get("ASISTAN_VERI") or Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share") / "tala-asistan")
MODEL = VERI / "Qwen3-4B-Q4_K_M.gguf"
DUYMA = VERI / "ggml-small-q5_1.bin"
SES = VERI / "tr_TR-dfki-medium.onnx"
GH = os.environ.get("ASISTAN_KAYNAK", "https://github.com/teoman2121/TALA-OS/releases/download/asistan-v1.0")
HF = "https://huggingface.co"
PIPER = HF + "/rhasspy/piper-voices/resolve/8d2c956a41f53fda9e69322732b123196795ab29/tr/tr_TR/dfki/medium/"
# (dosya, boy, ozet, [adresler]); buyuk dosyalar parca parca iner, sirayla birlesir
DOSYALAR = [
    (DUYMA, 190085487, "ae85e4a935d7a567bd102fe55afc16bb595bdb618e11b2fc7591bc08120411bb",
     [HF + "/ggerganov/whisper.cpp/resolve/5359861c739e955e79d9a303bcbc70fb988958b1/ggml-small-q5_1.bin"]),
    (SES.with_suffix(".onnx.json"), 6240, None, [PIPER + "tr_TR-dfki-medium.onnx.json"]),
    (SES, 63221984, "2a1eeca0c95bbd0b941544c78f2e70403c12498f6f19a6b61c3f95aa2fed8e25", [PIPER + "tr_TR-dfki-medium.onnx"]),
    (MODEL, 2497280256, "7485fe6f11af29433bc51cab58009521f205840f5b4ae3a32fa7f92e8534fdf5",
     [GH + "/Qwen3-4B-Q4_K_M.gguf.parca1", GH + "/Qwen3-4B-Q4_K_M.gguf.parca2"])]
TOPLAM = sum(d[1] for d in DOSYALAR)
BEKLE = int(os.environ.get("ASISTAN_BEKLE", "90"))  # sayfadan bu kadar saniye haber gelmezse kapan
ANAHTAR = secrets.token_hex(16)
CEKIRDEK = str(max(2, min(8, (os.cpu_count() or 4) // 2 if (os.cpu_count() or 4) > 4 else os.cpu_count() or 2)))
GUN = ["Pazartesi", "Salı", "Çarşamba", "Perşembe", "Cuma", "Cumartesi", "Pazar"]
AY = ["Ocak", "Şubat", "Mart", "Nisan", "Mayıs", "Haziran", "Temmuz", "Ağustos", "Eylül", "Ekim", "Kasım", "Aralık"]

son_haber = time.time()
mesgul = threading.Lock()
gecmis = []
ses_motoru = None
ses_kilidi = threading.Lock()


def sistem_metni():
    """degismeyen bas kisim (yonerge ve ornekler) + bugunun tarihi"""
    t = datetime.now()
    u = sorted({a for a, _ in uygulamalar().values()})[:30]
    return ((KOK / "sistem.txt").read_text(encoding="utf-8").replace("{uygulamalar}", ", ".join(u))
            + f"<|im_start|>system\nBugün {t.day} {AY[t.month - 1]} {t.year} {GUN[t.weekday()]}.<|im_end|>\n")


def engel():
    """bu bilgisayarda calisamayacaksa nedeni"""
    c = Path("/proc/cpuinfo").read_text()
    b = int(re.search(r"MemTotal:\s+(\d+)", Path("/proc/meminfo").read_text())[1]) >> 10
    if not (" avx2" in c and " fma" in c if os.uname().machine == "x86_64" else " asimddp" in c):
        return "Bu işlemci asistan için yeterli değil: 2013 sonrası (AVX2 destekli) bir Intel ya da AMD işlemci gerekiyor." if os.uname().machine == "x86_64" else "Bu işlemci asistan için yeterli değil: ARMv8.2 ya da üstü gerekiyor."
    if b < 5500:
        return f"Yeterli bellek yok: bu bilgisayarda {b / 1024:.1f} GB var, asistan için en az 6 GB gerekiyor."
    return ""


class Kurulum:
    """modelleri indirir; yarim kalan indirme kaldigi yerden surer, ozeti tutmayan dosya silinir"""
    suruyor = False
    inen = 0
    hata = ""

    @staticmethod
    def eksik():
        return [d for d in DOSYALAR if not d[0].exists() or d[0].stat().st_size != d[1]]

    @classmethod
    def basla(cls):
        if cls.suruyor or not cls.eksik():
            return
        cls.hata = engel()
        if cls.hata:
            return
        gerek = sum(d[1] for d in cls.eksik()) + (600 << 20)
        VERI.mkdir(parents=True, exist_ok=True)
        if shutil.disk_usage(VERI).free < gerek:
            cls.hata = f"Yeterli yer yok: {gerek / 1e9:.1f} GB boş alan gerekiyor. ISO'dan açtıysanız önce TALA-OS'u bir diske kurun."
            return
        cls.suruyor, cls.hata = True, ""
        threading.Thread(target=cls.indir, daemon=True).start()

    @classmethod
    def indir(cls):
        global son_haber
        try:
            cls.inen = TOPLAM - sum(d[1] for d in cls.eksik())
            for yol, boy, ozet, adresler in cls.eksik():
                g = yol.with_name(yol.name + ".indiriliyor")
                isaret = yol.with_name(yol.name + ".yer")  # hangi parcanin neresinde kaldi
                bas = cls.inen
                p, baslangic = (int(x) for x in isaret.read_text().split()) if isaret.exists() and g.exists() else (0, 0)
                with open(g, "r+b" if g.exists() else "w+b") as f:
                    for n in range(p, len(adresler)):
                        baslangic = baslangic if n == p and isaret.exists() else f.seek(0, 2)
                        isaret.write_text(f"{n} {baslangic}")
                        for deneme in range(8):
                            var = f.seek(0, 2) - baslangic
                            try:
                                i = urllib.request.Request(adresler[n], headers={"User-Agent": "TALA-OS", **({"Range": f"bytes={var}-"} if var else {})})
                                with urllib.request.urlopen(i, timeout=30) as y:
                                    if var and y.status != 206:
                                        f.truncate(baslangic)
                                        f.seek(baslangic)
                                    while b := y.read(1 << 18):
                                        f.write(b)
                                        cls.inen = bas + f.tell()
                                        son_haber = time.time()
                                break
                            except urllib.error.HTTPError as e:
                                if e.code == 416:  # parca zaten eksiksiz
                                    break
                                if deneme == 7:
                                    raise
                            except OSError:
                                if deneme == 7:
                                    raise
                            time.sleep(2 + deneme * 2)
                h = hashlib.sha256()
                with open(g, "rb") as f:
                    while b := f.read(1 << 20):
                        h.update(b)
                isaret.unlink()
                if g.stat().st_size != boy or (ozet and h.hexdigest() != ozet):
                    g.unlink()
                    raise ValueError("bozuk dosya: " + yol.name)
                g.rename(yol)
                cls.inen = bas + boy
            motor_ac()
        except (OSError, ValueError) as e:
            print("indirme:", repr(e), file=sys.stderr, flush=True)
            cls.hata = "İndirilemedi. Bağlantınızı kontrol edip yeniden deneyin; kaldığı yerden sürer."
        cls.suruyor = False


def temizle(s):
    """model bicimlendirme isareti yazarsa sese ve ekrana gecmesin"""
    s = re.sub(r"<think>.*?</think>", "", s, flags=re.S)
    return re.sub(r"[*_#`]+", "", s)


def duy(wav):
    # pencere 30 saniyeliktir; kisa kayitta bos kalan kismi hesaplamaya gerek yok
    baglam = max(448, min(1500, len(wav) // 640 + 160))
    with tempfile.NamedTemporaryFile(suffix=".wav") as f:
        f.write(wav)
        f.flush()
        r = subprocess.run([str(KOK / "bin/whisper-cli"), "-m", str(DUYMA), "-l", "tr", "-t", CEKIRDEK, "-nt", "-np", "-sns", "-ac", str(baglam), "-f", f.name],
                           capture_output=True, text=True, timeout=120)
    if r.returncode:
        raise RuntimeError("konuşma tanıma çalışmadı: " + r.stderr[-300:])
    return re.sub(r"\s+", " ", re.sub(r"[\[(][^\])]*[\])]", "", r.stdout)).strip()


def seslendir(s):
    global ses_motoru
    from piper_tts import PiperVoice
    with ses_kilidi:
        if ses_motoru is None:
            ses_motoru = PiperVoice.load(str(SES))
        b = io.BytesIO()
        with wave.open(b, "wb") as w:
            ses_motoru.synthesize_wav(s, w)
    return b.getvalue()


def yanitla(soru):
    """yaniti parca parca uretir; metin duzeni modelin kendi sohbet bicimidir (sistem.txt de oyle yazilidir)"""
    m = sistem_metni()
    for g in [*gecmis[-8:], {"role": "user", "content": soru.replace("<|", "")}]:
        m += f"<|im_start|>{g['role']}\n" + ("<think>\n\n</think>\n\n" if g["role"] == "assistant" else "") + g["content"] + "<|im_end|>\n"
    m += "<|im_start|>assistant\n<think>\n\n</think>\n\n"
    govde = {"prompt": m, "stream": True, "n_predict": 320, "temperature": 0.3, "top_p": 0.9, "top_k": 20, "stop": ["<|im_end|>"], "cache_prompt": True}
    i = urllib.request.Request(f"http://127.0.0.1:{LLM}/completion", json.dumps(govde).encode(),
                               {"Content-Type": "application/json", "Authorization": "Bearer " + ANAHTAR})
    with urllib.request.urlopen(i, timeout=180) as y:
        for satir in y:
            satir = satir.decode("utf-8", "replace").strip()
            if satir.startswith("data:") and satir != "data: [DONE]":
                d = json.loads(satir[5:]).get("content")
                if d:
                    yield d


def arac(metin):
    """yapay zekanin cagirdigi arac -> yapilan isin yaniti"""
    try:
        o = json.loads(metin.split("<tool_call>")[1].split("</tool_call>")[0])
        ad, g = o["name"], o.get("arguments") or {}
        if ad == "uygulama_ac":
            return komut(str(g["ad"]) + " aç") or f"{g['ad']} bu bilgisayarda yüklü değil."
        if ad == "saat_tarih":
            return komut("günlerden ne" if g.get("hangisi") == "tarih" else "saat kaç")
        if ad == "internette_ara":
            subprocess.Popen(["tala-tarayici", "https://duckduckgo.com/?" + urllib.parse.urlencode({"q": str(g["sorgu"])})], start_new_session=True)
            return f"İnternette arıyorum: {g['sorgu']}."
        if ad == "hesapla":
            x = hesapla(str(g["islem"]))
            return "Sonuç " + f"{x:,.6f}".rstrip("0").rstrip(".").translate(str.maketrans(",.", ".,")) + "."
    except (KeyError, IndexError, ValueError, TypeError, ArithmeticError, SyntaxError, OSError):
        pass
    return "Bunu yapamadım."


def hesapla(s):
    """+ - * / ^ % ve parantez; baska hicbir sey calistirilmaz"""
    s = re.sub(r"(?<=\d),(?=\d)", ".", s).translate(str.maketrans({"×": "*", "x": "*", "÷": "/", ":": "/", "=": None, "?": None, " ": None}))
    s = re.sub(r"(\d+(?:\.\d+)?)%", r"(\1/100)", s).replace("^", "**")
    if not re.fullmatch(r"[-+*/().\d]{1,120}", s):
        raise ValueError(s)

    def d(n):
        if isinstance(n, ast.Expression):
            return d(n.body)
        if isinstance(n, ast.Constant) and isinstance(n.value, (int, float)):
            return n.value
        if isinstance(n, ast.UnaryOp) and isinstance(n.op, (ast.USub, ast.UAdd)):
            return -d(n.operand) if isinstance(n.op, ast.USub) else d(n.operand)
        if isinstance(n, ast.BinOp):
            a, b = d(n.left), d(n.right)
            if isinstance(n.op, ast.Pow) and (abs(b) > 64 or abs(a) > 1e6):
                raise ValueError("cok buyuk")
            for t, f in ((ast.Add, lambda: a + b), (ast.Sub, lambda: a - b), (ast.Mult, lambda: a * b), (ast.Div, lambda: a / b), (ast.Pow, lambda: a ** b)):
                if isinstance(n.op, t):
                    return f()
        raise ValueError("gecersiz")
    return d(ast.parse(s, mode="eval"))


def cumlele(parcalar):
    """parcalari cumle cumle birlestirir: ilk cumle biter bitmez okunabilsin"""
    t = ""
    for p in parcalar:
        t += p
        while True:
            m = re.search(r"[.!?…]+[\"')]*(?:\s+(?=\S)|(?=[A-ZÇĞİÖŞÜ][a-zçğıöşü]))", t)
            if not m or (len(t[:m.end()]) < 12) or re.search(r"\d\.\s*$", t[:m.end()]):
                break
            yield t[:m.end()].strip()
            t = t[m.end():]
    if t.strip():
        yield t.strip()


def duz(s):
    s = s.replace("I", "ı").replace("İ", "i").lower()
    return s.translate(str.maketrans("çğıöşüâîû", "cgiosuaiu"))


def uygulamalar():
    """kurulu uygulamalar: okunacak ad -> (gosterilecek ad, komut)"""
    r = {"tarayici": ("Tarayıcı", ["tala-tarayici"]), "internet": ("Tarayıcı", ["tala-tarayici"]), "firefox": ("Tarayıcı", ["tala-tarayici"])}
    for d in (Path.home() / ".local/share/applications", Path("/usr/local/share/applications"), Path("/usr/share/applications")):
        for f in d.glob("*.desktop") if d.is_dir() else ():
            a = re.split(r"^\[", f.read_text(errors="replace"), flags=re.M)
            b = dict(s.split("=", 1) for s in (a[1] if len(a) > 1 else "").splitlines() if "=" in s)
            if b.get("Type") != "Application" or "true" in (b.get("NoDisplay"), b.get("Hidden"), b.get("Terminal")) or f.name == "sesli-asistan.desktop":
                continue
            for ad in {b.get("Name[tr]"), b.get("Name")} - {None}:
                r.setdefault(duz(ad).replace("'", ""), (ad, ["tala-uyg", "ac", f.name]))
    return r


def komut(soru):
    """bilgisayarda yapilabilen isler: uygulama ac, saat, tarih. Degilse None"""
    s = re.sub(r"\s+", " ", re.sub(r"[.!?,;]", " ", duz(soru))).strip()
    t = datetime.now()
    if re.fullmatch(r"(su an |simdi )?saat(in)? kac.*", s):
        return f"Saat {t:%H:%M}."
    if re.fullmatch(r"(bugun )?(gunlerden ne|ayin kaci|hangi gun|tarih ne).*", s):
        return f"Bugün {t.day} {AY[t.month - 1]} {t.year}, {GUN[t.weekday()]}."
    m = re.fullmatch(r"(.+?)(?: uygulamasini)? (?:ac|acar misin|baslat)", s)
    if not m:
        return None
    q = m[1].replace("'", "")
    u = uygulamalar()
    for ad in sorted(u, key=len, reverse=True):
        for k in (ad, ad[:-1] + "g" if ad.endswith("k") else ad):
            if q.startswith(k) and re.fullmatch(r"([yns]?[ieu](n[ieu])?)?", q[len(k):]):
                try:
                    subprocess.Popen(u[ad][1], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
                except OSError:
                    return f"{u[ad][0]} açılamadı."
                return f"{u[ad][0]} açılıyor."
    return None


def hazir():
    try:
        with urllib.request.urlopen(f"http://127.0.0.1:{LLM}/health", timeout=2) as y:
            return y.status == 200
    except (urllib.error.URLError, OSError):
        return False


class Istek(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.0"

    def log_message(self, *a):
        pass

    def guvenli(self):
        """baska siteler bu kapiya istek atamasin: yalnizca kendi sayfamiz"""
        ben = (f"127.0.0.1:{KAPI}", f"localhost:{KAPI}")
        k = self.headers.get("Origin")
        return self.headers.get("Host") in ben and (k is None or k in ["http://" + b for b in ben])

    def yolla(self, kod, tur, veri, ek=()):
        self.send_response(kod)
        self.send_header("Content-Type", tur)
        self.send_header("Cache-Control", "no-store")
        self.send_header("X-Content-Type-Options", "nosniff")
        for a, b in ek:
            self.send_header(a, b)
        self.end_headers()
        self.wfile.write(veri)

    def do_GET(self):
        global son_haber
        if not self.guvenli():
            return self.yolla(403, "text/plain", b"")
        yol = self.path.split("?")[0]
        if yol == "/":
            return self.yolla(200, "text/html; charset=utf-8", (KOK / "sayfa.html").read_bytes(), [
                ("Content-Security-Policy", "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; "
                                            "media-src blob: data:; img-src data:; base-uri 'none'; form-action 'none'; frame-ancestors 'none'")])
        if yol == "/durum":
            son_haber = time.time()
            return self.yolla(200, "application/json", json.dumps({"hazir": hazir(), "eksik": sum(d[1] for d in Kurulum.eksik()), "indiriliyor": Kurulum.suruyor, "inen": Kurulum.inen, "toplam": TOPLAM, "hata": Kurulum.hata}).encode())
        self.yolla(404, "text/plain", b"")

    def do_POST(self):
        global son_haber
        if not self.guvenli() or self.headers.get("Origin") is None:
            return self.yolla(403, "text/plain", b"")
        son_haber = time.time()
        if self.path == "/temizle":
            gecmis.clear()
            return self.yolla(200, "application/json", b"{}")
        if self.path == "/indir":
            Kurulum.basla()
            return self.yolla(200, "application/json", b"{}")
        if self.path not in ("/ses", "/yazi"):
            return self.yolla(404, "text/plain", b"")
        n = int(self.headers.get("Content-Length") or 0)
        if not 0 < n <= 6_000_000:
            return self.yolla(413, "text/plain", b"")
        veri = self.rfile.read(n)
        if not mesgul.acquire(blocking=False):
            return self.yolla(409, "application/json", b"{}")
        try:
            self.konus(veri)
        except (BrokenPipeError, ConnectionResetError):
            pass
        finally:
            mesgul.release()
            son_haber = time.time()

    def konus(self, veri):
        self.send_response(200)
        self.send_header("Content-Type", "application/x-ndjson; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.end_headers()

        def de(**k):
            self.wfile.write((json.dumps(k, ensure_ascii=False) + "\n").encode())
            self.wfile.flush()
        try:
            t0 = time.time()
            soru = duy(veri) if self.path == "/ses" else veri.decode("utf-8", "replace").strip()[:1000]
            de(soru=soru, sure=round(time.time() - t0, 1))
            if not soru:
                return
            tum = []
            k = komut(soru)
            ham = ""
            for c in ([k] if k else cumlele(yanitla(soru))):
                if "<tool_call>" in ham + c:  # yapay zeka bir is istendigini anladi: aracin tamami beklenir
                    ham += c
                    continue
                c = temizle(c).strip()
                if not c:
                    continue
                if c in tum:  # model kendini tekrarlamaya basladi
                    break
                tum.append(c)
                de(cumle=c, sure=round(time.time() - t0, 1))
                de(ses=base64.b64encode(seslendir(c)).decode())
            if ham:
                tum = [arac(ham)]
                de(cumle=tum[0], sure=round(time.time() - t0, 1))
                de(ses=base64.b64encode(seslendir(tum[0])).decode())
            if tum:
                gecmis.extend([{"role": "user", "content": soru}, {"role": "assistant", "content": ham.strip() or " ".join(tum)}])
                del gecmis[:-8]
            de(bitti=True, sure=round(time.time() - t0, 1))
        except (BrokenPipeError, ConnectionResetError):
            raise
        except Exception as e:  # kullaniciya gosterilir, program acik kalir
            print("hata:", repr(e), file=sys.stderr, flush=True)
            de(hata="Yanıt üretilemedi. Yeniden deneyin.")


motor = None


def motor_ac():
    """dil modelini yukler"""
    global motor
    if motor is None and not Kurulum.eksik() and not engel():
        motor = subprocess.Popen([str(KOK / "bin/llama-server"), "-m", str(MODEL), "--host", "127.0.0.1", "--port", str(LLM), "-c", "4096", "-np", "1",
                                  "-t", CEKIRDEK, "-lm", "none", "--cache-ram", "0", "-ctk", "q8_0", "-ctv", "q8_0", "--api-key", ANAHTAR],
                                 stdout=subprocess.DEVNULL, stderr=None if os.environ.get("ASISTAN_AYIKLA") else subprocess.DEVNULL)
        threading.Thread(target=isit, daemon=True).start()


def isit():
    """degismeyen yonergeyi model acilir acilmaz okutur; ilk soru beklemez"""
    for _ in range(120):
        time.sleep(1)
        if hazir():
            try:
                i = urllib.request.Request(f"http://127.0.0.1:{LLM}/completion", json.dumps({"prompt": sistem_metni(), "n_predict": 1, "cache_prompt": True}).encode(),
                                           {"Content-Type": "application/json", "Authorization": "Bearer " + ANAHTAR})
                urllib.request.urlopen(i, timeout=180).read()
            except OSError:
                pass
            return


def kapat(*_):
    if motor:
        motor.terminate()
        try:
            motor.wait(4)
        except subprocess.TimeoutExpired:
            motor.kill()
            motor.wait(2)
    os._exit(0)


def main():
    signal.signal(signal.SIGTERM, kapat)
    signal.signal(signal.SIGINT, kapat)
    sunucu = ThreadingHTTPServer(("127.0.0.1", KAPI), Istek)
    sunucu.daemon_threads = True
    threading.Thread(target=sunucu.serve_forever, daemon=True).start()
    motor_ac()
    while True:
        time.sleep(2)
        if motor and motor.poll() is not None:
            print("model motoru kapandı, kod", motor.returncode, file=sys.stderr)
            os._exit(1)
        if time.time() - son_haber > BEKLE and not mesgul.locked() and not Kurulum.suruyor:
            kapat()


if __name__ == "__main__":
    main()
