"""Telefondaki asistanin yonergesiyle modelin niyeti dogru anlayip anlamadigi.   niyet.py <llama-server> <model> <sistem.txt>"""
import json
import re
import subprocess
import sys
import time
import urllib.request

S = [("Yumurta koydum, altı dakika sonra haber ver.", r"^KOMUT: 6 dakika sayaç kur"), ("Yarım saat kestireceğim, beni kaldır.", r"^KOMUT: (30 dakika|yarım saat) sayaç kur|alarm kur"),
     ("Sabah altı buçukta uçağım var, kalkmam lazım.", r"^KOMUT: 0?\d[:.]\d\d alarm kur"), ("Hiçbir şey göremiyorum, ışık lazım.", r"^KOMUT: el fenerini aç"), ("Işığı söndürebilirsin artık.", r"^KOMUT: el fenerini kapat"),
     ("Selfie çekelim mi?", r"^KOMUT: kamera aç"), ("Hesap yapmam gerekiyor, şu makineyi getir.", r"^KOMUT: hesap makinesi aç"), ("Galerideki resimlere bakmak istiyorum.", r"^KOMUT: (fotoğraflar|galeri) aç"),
     ("Hiç duyamıyorum şarkıyı.", r"^KOMUT: sesi (yükselt|aç)"), ("Bu şarkıyı sevmedim.", r"^KOMUT: sonraki şarkı"), ("Şemsiye alayım mı yanıma?", r"^KOMUT: hava durumu"),
     ("Saat dokuzda toplantım olduğunu unutmayayım.", r"^KOMUT: saat 0?9[:.]00 .*hatırlat"), ("Alışverişte peynir ve zeytin alınacak, bir kenara yaz.", r"^KOMUT: not al .*peynir.*zeytin"),
     ("Dün akşamki maç kaç kaç bitti?", r"^KOMUT: internette .* ara"), ("Ayarlara gir.", r"^KOMUT: ayarlar aç"), ("Bugün ayın kaçıydı?", r"^KOMUT: (günlerden ne|ayın kaçı)|Ocak"),
     ("Türkiye'nin en yüksek dağı hangisi?", r"^(?!KOMUT).*Ağrı"), ("Canım çok sıkılıyor.", r"^(?!KOMUT)"), ("Nasılsın?", r"^(?!KOMUT)"), ("Suyun kimyasal formülü nedir?", r"^(?!KOMUT).*(H2O|H₂O|hidrojen)"),
     ("Bana bir çocuk masalı anlat.", r"^(?!KOMUT)"), ("On iki çarpı on beş kaç eder?", r"^(?!KOMUT).*(180|yüz seksen)")]
p = subprocess.Popen([sys.argv[1], "-m", sys.argv[2], "--port", "7999", "-c", "2048", "-np", "1", "-t", "4", "--jinja"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
for _ in range(120):
    try:
        if urllib.request.urlopen("http://127.0.0.1:7999/health", timeout=2).status == 200:
            break
    except OSError:
        time.sleep(1)
sistem = open(sys.argv[3], encoding="utf-8").read() + "\nBugün 2 Ocak 2027 Cumartesi."
k = 0
for s, b in S:
    t = time.time()
    g = {"messages": [{"role": "system", "content": sistem}, {"role": "user", "content": s}], "max_tokens": 120, "temperature": 0.3, "top_p": 0.9, "top_k": 20, "chat_template_kwargs": {"enable_thinking": False}}
    y = json.load(urllib.request.urlopen(urllib.request.Request("http://127.0.0.1:7999/v1/chat/completions", json.dumps(g).encode(), {"Content-Type": "application/json"}), timeout=300))["choices"][0]["message"]["content"].strip()
    d = bool(re.search(b, y, re.S))
    k += d
    print("dogru " if d else "YANLIS", f"{time.time() - t:4.1f} sn |", s, "->", y.replace("\n", " "), flush=True)
p.terminate()
print(f"SONUC: {k}/{len(S)}")
sys.exit(k < len(S) * 0.8)
