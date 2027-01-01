#!/usr/bin/env python3
"""Java kaynaklarindaki ekranda gorunen metinlerden Ingilizce karsiligi olmayanlari listeler (uygulama/assets/dil/en-mobil.tsv'ye eklenmeli)."""
import re
from pathlib import Path
K = Path(__file__).resolve().parent.parent
def coz(s): return s.replace('\\n', '\n').replace('\\"', '"').replace('\\\\', '\\')
var = {coz(s.split('\t')[0]) for d in ('masaustu/tools/dil/en.tsv', 'uygulama/assets/dil/en-mobil.tsv') for s in (K / d).read_text(encoding='utf-8').splitlines() if '\t' in s}
atla = {'TALA-OS', 'Android', 'Wi-Fi', 'Bluetooth', 'Mail', 'Terminal', 'Alarm', 'Video', 'Model'}
eksik = {}
for f in sorted((K / 'uygulama/src').rglob('*.java')):
    t = re.sub(r'/\*.*?\*/', '', f.read_text(encoding='utf-8'), flags=re.S)
    t = re.sub(r'(?m)^\s*//.*$', '', t)
    for m in re.finditer(r'"((?:[^"\\\n]|\\.)*)"', t):
        x = coz(m.group(1))
        if x in var or x in atla or x in eksik or len(x) < 2: continue
        if f.name == 'Dil.java' or f.name == 'Masa.java' and ' ' not in x: continue
        if not re.search(r'[A-Za-zÇĞİÖŞÜçğıöşü]{2}', x): continue
        # anahtar, kimlik, yol, bicim, paket adi
        if re.fullmatch(r'[a-z0-9_:.,|#/+*-]+', x) and not re.search(r'[çğıöşü]', x): continue
        if re.search(r'https?:|content:|tala:|android\.|com\.|/system|\\|\.tsv|\.TXT|\.ttc|=%|&|yyyy|sans-serif|[A-Za-z]/[A-Z]\w+$', x) or re.fullmatch(r'FF[0-9A-F]{6}|[A-Z_]{3,}|[a-z]+[A-Z]\w*', x): continue
        satir = t[t.rfind('\n', 0, m.start()) + 1:m.start()]
        if re.search(r'(put|get|opt|has|is)\w*(Extra|String|Int|Boolean|Long|JSON\w*)?\($', satir) or 'setRequestProperty' in satir[-60:] or 'MERHABA' in satir: continue
        eksik[x] = f.name
for x, f in eksik.items(): print(f + '\t' + x.replace('\n', '\\n'))
