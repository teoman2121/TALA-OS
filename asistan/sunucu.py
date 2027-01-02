#!/usr/bin/env python3
"""TALA-OS Sesli Asistan: ses -> yazi (whisper.cpp) -> yanit (llama.cpp, Qwen3-4B) -> ses (Piper).
Her sey bu bilgisayarda calisir; yalnizca 127.0.0.1 dinlenir. Sayfa kapaninca program da kapanir ve bellegi bosaltir."""
import base64
import io
import json
import os
import re
import secrets
import signal
import subprocess
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.request
import wave
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

KOK = Path(os.environ.get("ASISTAN_KOK", "/opt/tala-asistan"))
KAPI = int(os.environ.get("ASISTAN_KAPI", "7788"))
LLM = KAPI + 1
MODEL = KOK / "model/Qwen3-4B-Q4_K_M.gguf"
DUYMA = KOK / "model/ggml-small-q5_1.bin"
SES = KOK / "model/tr_TR-dfki-medium.onnx"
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
    t = datetime.now()
    return (
        "Sen TALA-OS Sesli Asistan'sın. TALA-OS, Arch Linux tabanlı Türkçe bir masaüstü işletim sistemidir. "
        "Yanıtların sesli okunur: her zaman Türkçe, en çok üç kısa cümleyle, liste, başlık, emoji ve biçimlendirme kullanmadan yanıt ver. "
        "Bilmediğin şeyi uydurma; bilmediğini söyle. İnternete bağlı değilsin, güncel haber, hava durumu ve fiyat bilemezsin. "
        "Bilgisayarda uygulama açamaz, ayar değiştiremezsin. "
        "Hangi yapay zekâ modeli olduğun sorulursa Qwen ekibinin açık kaynaklı Qwen3-4B modeliyle çalıştığını söyle. "
        f"Şu an {t.day} {AY[t.month - 1]} {t.year} {GUN[t.weekday()]}, saat {t:%H:%M}.")


def temizle(s):
    """model bicimlendirme isareti yazarsa sese ve ekrana gecmesin"""
    s = re.sub(r"<think>.*?</think>", "", s, flags=re.S)
    return re.sub(r"[*_#`]+", "", s)


def duy(wav):
    with tempfile.NamedTemporaryFile(suffix=".wav") as f:
        f.write(wav)
        f.flush()
        r = subprocess.run([str(KOK / "bin/whisper-cli"), "-m", str(DUYMA), "-l", "tr", "-t", CEKIRDEK, "-nt", "-np", "-sns", "-f", f.name],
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
    """yaniti parca parca uretir"""
    govde = {"messages": [{"role": "system", "content": sistem_metni()}, *gecmis[-8:], {"role": "user", "content": soru}],
             "stream": True, "max_tokens": 320, "temperature": 0.6, "top_p": 0.9, "top_k": 20, "presence_penalty": 0.6,
             "chat_template_kwargs": {"enable_thinking": False}}
    i = urllib.request.Request(f"http://127.0.0.1:{LLM}/v1/chat/completions", json.dumps(govde).encode(),
                               {"Content-Type": "application/json", "Authorization": "Bearer " + ANAHTAR})
    with urllib.request.urlopen(i, timeout=180) as y:
        for satir in y:
            satir = satir.decode("utf-8", "replace").strip()
            if not satir.startswith("data:") or satir == "data: [DONE]":
                continue
            p = json.loads(satir[5:])
            if p.get("choices"):
                d = p["choices"][0]["delta"].get("content")
                if d:
                    yield d


def cumlele(parcalar):
    """parcalari cumle cumle birlestirir: ilk cumle biter bitmez okunabilsin"""
    t = ""
    for p in parcalar:
        t += p
        while True:
            m = re.search(r"[.!?…]+[\"')]*\s+(?=\S)", t)
            if not m or (len(t[:m.end()]) < 12) or re.search(r"\d\.\s*$", t[:m.end()]):
                break
            yield t[:m.end()].strip()
            t = t[m.end():]
    if t.strip():
        yield t.strip()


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
            return self.yolla(200, "application/json", json.dumps({"hazir": hazir()}).encode())
        self.yolla(404, "text/plain", b"")

    def do_POST(self):
        global son_haber
        if not self.guvenli() or self.headers.get("Origin") is None:
            return self.yolla(403, "text/plain", b"")
        son_haber = time.time()
        if self.path == "/temizle":
            gecmis.clear()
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
            for c in cumlele(yanitla(soru)):
                c = temizle(c).strip()
                if not c:
                    continue
                tum.append(c)
                de(cumle=c, sure=round(time.time() - t0, 1))
                de(ses=base64.b64encode(seslendir(c)).decode())
            if tum:
                gecmis.extend([{"role": "user", "content": soru}, {"role": "assistant", "content": " ".join(tum)}])
                del gecmis[:-8]
            de(bitti=True, sure=round(time.time() - t0, 1))
        except (BrokenPipeError, ConnectionResetError):
            raise
        except Exception as e:  # kullaniciya gosterilir, program acik kalir
            print("hata:", repr(e), file=sys.stderr, flush=True)
            de(hata="Yanıt üretilemedi. Yeniden deneyin.")


def main():
    for d in (MODEL, DUYMA, SES):
        if not d.exists():
            sys.exit(f"eksik dosya: {d}")
    sunucu = ThreadingHTTPServer(("127.0.0.1", KAPI), Istek)
    sunucu.daemon_threads = True
    llm = subprocess.Popen([str(KOK / "bin/llama-server"), "-m", str(MODEL), "--host", "127.0.0.1", "--port", str(LLM), "-c", "4096", "-np", "1",
                            "-t", CEKIRDEK, "--jinja", "--api-key", ANAHTAR], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

    def kapat(*_):
        llm.terminate()
        os._exit(0)
    signal.signal(signal.SIGTERM, kapat)
    signal.signal(signal.SIGINT, kapat)
    threading.Thread(target=sunucu.serve_forever, daemon=True).start()
    while True:
        time.sleep(2)
        if llm.poll() is not None:
            print("model motoru kapandı, kod", llm.returncode, file=sys.stderr)
            os._exit(1)
        if time.time() - son_haber > BEKLE and not mesgul.locked():
            kapat()


if __name__ == "__main__":
    main()
