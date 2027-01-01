#!/usr/bin/env python3
"""Simge tanimlarinin yazimini ve koddaki simge adlarinin var oldugunu denetler."""
import re, glob, sys
N = {'Z': 0, 'M': 2, 'L': 2, 'O': 3, 'Q': 4, 'C': 6, 'R': 5, 'A': 5, 'G': 5}
ad, hata = set(), 0
for d in ('uygulama/assets/simgeler.txt', 'uygulama/assets/simgeler-mobil.txt'):
    for s in open(d, encoding='utf-8'):
        if '\t' not in s: continue
        a, t = s.rstrip('\n').split('\t', 1); ad.add(a)
        for k in t.split('|'):
            p = k[1:].split(); i = 0
            if k[0] not in 'sfck': print('kip', a, k); hata = 1
            while i < len(p):
                n = N.get(p[i])
                if n is None or len(p) < i + 1 + n or any(not re.fullmatch(r'-?[\d.]+', x) for x in p[i + 1:i + 1 + n]): print('bozuk', a, k, p[i]); hata = 1; break
                i += 1 + n
for d in glob.glob('uygulama/src/**/*.java', recursive=True):
    s = open(d, encoding='utf-8').read()
    for m in re.finditer(r'(?:Ui\.simge|simgeDugme|new Simge|bos|Ui\.satir|Ui\.anahtarli|[^a-zA-Z]sag|[^a-zA-Z]simge)\((?:a, |ev, |c, |e\.a, |this, |null, )?"([a-z]+)"', s):
        if m.group(1) not in ad: print('yok', d.split('/')[-1], m.group(1)); hata = 1
    for m in re.finditer(r'new Menu\.S\((?:"[^"]*"|[^,"]*), "([a-z]+)"', s):
        if m.group(1) not in ad: print('yok', d.split('/')[-1], m.group(1)); hata = 1
sys.exit(hata)
