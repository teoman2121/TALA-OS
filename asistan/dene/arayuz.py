"""Arayuzu gercek tarayicida dener: mikrofona onceden kaydedilmis bir soru verilir, yanit balonu beklenir."""
import subprocess
import sys
import time
import urllib.request

from playwright.sync_api import sync_playwright

SORU, CIKTI = sys.argv[1], sys.argv[2]
A = "http://127.0.0.1:7788/"
p = subprocess.Popen(["/opt/tala-asistan/ortam/bin/python", "/opt/tala-asistan/sunucu.py"])
for _ in range(60):
    try:
        urllib.request.urlopen(A + "durum", timeout=2)
        break
    except OSError:
        time.sleep(1)
sorun = []
with sync_playwright() as w:
    t = w.firefox.launch()
    s = t.new_page(viewport={"width": 900, "height": 700})
    s.goto(A)
    s.wait_for_selector("#kur:not([hidden])", timeout=20000)
    s.screenshot(path=f"{CIKTI}/0-kurulum.png")
    s.click("#indir")
    s.wait_for_timeout(6000)
    s.screenshot(path=f"{CIKTI}/0-indiriyor.png")
    s.wait_for_selector("#kur[hidden]", state="attached", timeout=300000)
    t.close()
    for ad in ("chromium", "firefox"):
        if ad == "chromium":
            t = w.chromium.launch(args=["--use-fake-ui-for-media-stream", "--use-fake-device-for-media-stream", f"--use-file-for-fake-audio-capture={SORU}%noloop", "--autoplay-policy=no-user-gesture-required"])
        else:
            t = w.firefox.launch(firefox_user_prefs={"media.navigator.streams.fake": True, "media.navigator.permission.disabled": True, "media.autoplay.default": 0})
        s = t.new_page(viewport={"width": 900, "height": 700}, color_scheme="light" if ad == "chromium" else "dark")
        konsol = []
        s.on("console", lambda m: konsol.append(m.text) if m.type == "error" else None)
        s.on("pageerror", lambda e: konsol.append(str(e)))
        s.goto(A)
        s.wait_for_function("document.getElementById('durum').textContent === 'Hazır'", timeout=180000)
        s.screenshot(path=f"{CIKTI}/{ad}-1-bos.png")
        s.click("#mik")
        s.wait_for_timeout(900)
        s.screenshot(path=f"{CIKTI}/{ad}-2-dinliyor.png")
        if ad == "chromium":
            s.wait_for_selector(".o", timeout=180000)
            s.wait_for_timeout(1200)
            s.screenshot(path=f"{CIKTI}/{ad}-3-yanit.png")
            b = s.locator(".m").all_inner_texts()
            print(ad, b)
            if not any("nkara" in x for x in b):
                sorun.append(ad + ": yanit")
        else:  # Firefox'un sahte mikrofonu duz bir ses verir: kayit ve gonderme yolu denenir, sonra yazili soru
            s.wait_for_timeout(1500)
            s.click("#mik")
            s.wait_for_function("document.querySelectorAll('.m').length > 0", timeout=120000)
            print(ad, s.locator(".m").all_inner_texts())
            s.wait_for_function("!document.getElementById('yazi').disabled", timeout=180000)
            s.fill("#yazi", "Güneş sisteminde kaç gezegen var?")
            s.keyboard.press("Enter")
            s.wait_for_function("[...document.querySelectorAll('.o')].some(e => /sekiz|8/i.test(e.textContent))", timeout=180000)
            s.screenshot(path=f"{CIKTI}/{ad}-3-yanit.png")
            print(ad, s.locator(".m").all_inner_texts())
        if konsol:
            sorun.append(f"{ad}: {konsol}")
        t.close()
p.terminate()
print("SONUC:", sorun or "hepsi gecti")
sys.exit(bool(sorun))
