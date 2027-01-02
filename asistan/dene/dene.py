"""Kurulu asistani uctan uca dener: soru sesi -> tanima -> yanit -> ses. /opt/tala-asistan/ortam icindeki Python ile calisir."""
import array
import base64
import difflib
import io
import json
import os
import re
import subprocess
import sys
import time
import urllib.error
import urllib.request
import wave

from piper_tts import PiperVoice

K = "/opt/tala-asistan"
A = "http://127.0.0.1:7788"
V = os.path.expanduser("~/.local/share/tala-asistan")
hata = []


def denetle(ad, kosul, ek=""):
    print(("GECTI  " if kosul else "KALDI  ") + ad, ek, flush=True)
    if not kosul:
        hata.append(ad)


def iste(yol, veri=None, **baslik):
    i = urllib.request.Request(A + yol, veri, {k.replace("_", "-"): v for k, v in baslik.items()})
    try:
        with urllib.request.urlopen(i, timeout=300) as y:
            return y.status, y.read()
    except urllib.error.HTTPError as e:
        return e.code, b""


def soru_sesi(s):
    b = io.BytesIO()
    with wave.open(b, "wb") as w:
        ses.synthesize_wav(s, w)
    b.seek(0)
    with wave.open(b) as w:
        o, d = w.getframerate(), array.array("h", w.readframes(w.getnframes()))
    n = int(len(d) * 16000 / o)
    y = array.array("h", [d[min(len(d) - 1, int(i * o / 16000))] for i in range(n)])
    c = io.BytesIO()
    with wave.open(c, "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(16000); w.writeframes(y.tobytes())
    return c.getvalue()


def sor(yol, veri):
    t = time.time()
    kod, g = iste(yol, veri, Origin=A)
    l = [json.loads(s) for s in g.decode().splitlines()] if kod == 200 else []
    soru = next((m["soru"] for m in l if "soru" in m), None)
    c = [m for m in l if "cumle" in m]
    r = {"kod": kod, "soru": soru, "yanit": " ".join(m["cumle"] for m in c), "ses": [base64.b64decode(m["ses"]) for m in l if "ses" in m],
         "duyma": next((m["sure"] for m in l if "soru" in m), 0), "ilk": c[0]["sure"] if c else 0, "toplam": round(time.time() - t, 1), "hata": [m for m in l if "hata" in m]}
    print(f"    soru: {soru}\n    yanit: {r['yanit']}\n    duyma {r['duyma']} sn, ilk cumle {r['ilk']} sn, toplam {r['toplam']} sn", flush=True)
    return r


os.makedirs("/tmp/sahte", exist_ok=True)  # deneme makinesinde TALA-OS'un acicisi yok
with open("/tmp/sahte/tala-tarayici", "w") as f:
    f.write("#!/bin/sh\n")
os.chmod("/tmp/sahte/tala-tarayici", 0o755)
p = subprocess.Popen([K + "/ortam/bin/python", K + "/sunucu.py"], env={**os.environ, "ASISTAN_BEKLE": "25", "ASISTAN_AYIKLA": "", "ASISTAN_KAYNAK": os.environ.get("KAYNAK", "") or "http://127.0.0.1:9000", "PATH": "/tmp/sahte:" + os.environ["PATH"]})
time.sleep(3)
d = json.loads(iste("/durum")[1])
denetle("ilk acilista model ister", d["eksik"] > 2.7e9 and not d["hazir"])
iste("/indir", b"", Origin=A)
t0 = time.time()
while time.time() - t0 < 300 and (json.loads(iste("/durum")[1])["eksik"] or time.time() - t0 < 2):
    time.sleep(1)
d = json.loads(iste("/durum")[1])
denetle("modelleri kendisi indirir", d["eksik"] == 0, f"{time.time() - t0:.0f} sn {d['hata']}")
ses = PiperVoice.load(V + "/tr_TR-dfki-medium.onnx")
t0 = time.time()
while time.time() - t0 < 180:
    try:
        if json.loads(iste("/durum")[1] or b"{}").get("hazir"):
            break
    except OSError:
        pass
    time.sleep(1)
print(f"acilis {time.time() - t0:.0f} sn")

kod, sayfa = iste("/")
denetle("sayfa", kod == 200 and b"Sesli Asistan" in sayfa)
denetle("baska site istegi reddedilir", iste("/yazi", b"merhaba", Origin="https://ornek.com")[0] == 403)
denetle("kaynaksiz istek reddedilir", iste("/yazi", b"merhaba")[0] == 403)
denetle("baska alan adi reddedilir", iste("/", None, Host="ornek.com")[0] == 403)
try:
    urllib.request.urlopen(urllib.request.Request("http://127.0.0.1:7789/v1/chat/completions", b"{}", {"Content-Type": "application/json"}), timeout=5)
    denetle("model kapisi anahtarsiz kapali", False)
except urllib.error.HTTPError as e:
    denetle("model kapisi anahtarsiz kapali", e.code == 401, str(e.code))

tr = str.maketrans("Iİ", "ıi")
for s, b in (("Türkiye'nin başkenti neresidir?", "ankara"), ("Bir hafta kaç gündür?", "yedi|7"), ("Peki bir yıl kaç ay?", "on iki|12"), ("Bana kendini tanıtır mısın?", "asistan|tala")):
    r = sor("/ses", soru_sesi(s))
    benzer = difflib.SequenceMatcher(None, s.translate(tr).lower(), (r["soru"] or "").translate(tr).lower()).ratio()
    denetle("duydu: " + s, benzer > 0.75, f"{benzer:.2f}")
    denetle("yanit: " + b, bool(re.search(b, r["yanit"].translate(tr).lower())))
    denetle("ses ve bicim", bool(r["ses"]) and all(w[:4] == b"RIFF" and len(w) > 8000 for w in r["ses"]) and "<think>" not in r["yanit"] and "*" not in r["yanit"])
son = r
r = sor("/yazi", "Hangi yapay zekâ modelini kullanıyorsun?".encode())
denetle("kokenini gizlemez", "qwen" in r["yanit"].lower())
r = sor("/yazi", "Bugün hava nasıl olacak?".encode())
r = sor("/yazi", "Tarayıcıyı aç.".encode())
denetle("uygulama acar", r["yanit"] == "Tarayıcı açılıyor.")
r = sor("/yazi", "On iki çarpı on beş kaç eder?".encode())
denetle("dogru hesaplar", "180" in r["yanit"])
for s, b in (("İnternete girip biraz gezinmek istiyorum.", r"Tarayıcı açılıyor"), ("Vakit ne oldu acaba, geç mi kaldık?", r"Saat \d\d:\d\d"), ("Bana bir web sitesi göstermen lazım.", r"Tarayıcı açılıyor")):
    r = sor("/yazi", s.encode())
    denetle("niyeti anlar: " + s, bool(re.search(b, r["yanit"])))
r = sor("/yazi", "Saat kaç?".encode())
denetle("saati soyler", bool(re.fullmatch(r"Saat \d\d:\d\d\.", r["yanit"])))
r = sor("/yazi", "Bana kısa bir fıkra anlatır mısın?".encode())
r = sor("/yazi", "Gökyüzü neden mavidir?".encode())
c = re.split(r"(?<=[.!?])\s+", r["yanit"])
denetle("tekrar yok", len(c) == len(set(c)))

with open("/tmp/yanit.wav", "wb") as f:
    f.write(son["ses"][0])
g = subprocess.run([K + "/bin/whisper-cli", "-m", V + "/ggml-small-q5_1.bin", "-l", "tr", "-nt", "-np", "-f", "/tmp/yanit.wav"], capture_output=True, text=True).stdout.strip()
print("    seslendirilen cumle geri okununca:", g)
denetle("ses anlasilir", len(g) > 5)
b = sum(int(re.search(r"VmRSS:\s+(\d+)", open(f"/proc/{x}/status").read())[1]) for x in subprocess.run(["pgrep", "-f", "tala-asistan"], capture_output=True, text=True).stdout.split() if os.path.exists(f"/proc/{x}/status") and "VmRSS" in open(f"/proc/{x}/status").read())
print(f"bellek {b // 1024} MB")
try:
    p.wait(60)
except subprocess.TimeoutExpired:
    pass
denetle("sayfa kapaninca kendisi kapanir", p.poll() is not None and not subprocess.run(["pgrep", "-f", "llama-server"], capture_output=True).stdout)
print("SONUC:", "hepsi gecti" if not hata else "kalan: " + ", ".join(hata))
sys.exit(bool(hata))
