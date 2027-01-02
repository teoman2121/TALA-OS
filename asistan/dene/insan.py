"""Gercek insan kayitlarinda (FLEURS tr_tr, Google, CC BY 4.0) konusma tanima hatasi.   insan.py <kayit klasoru> <dev.tsv> <whisper-cli> <model>..."""
import os
import re
import subprocess
import sys
import time

kl, tsv, cli, *modeller = sys.argv[1:]
T = str.maketrans("Iİ", "ıi")


def kelime(s):
    return re.sub(r"[^\w\s]", "", s.translate(T).lower()).split()


def fark(a, b):
    o = list(range(len(b) + 1))
    for i, x in enumerate(a, 1):
        y = [i]
        for j, z in enumerate(b, 1):
            y.append(min(o[j] + 1, y[-1] + 1, o[j - 1] + (x != z)))
        o = y
    return o[-1]


l = [s.rstrip("\n").split("\t") for s in open(tsv, encoding="utf-8")]
l = [s for s in l if os.path.exists(f"{kl}/{s[1]}")][::max(1, len(l) // 15)][:15]
for m in modeller:
    e = n = 0
    t = time.time()
    for s in l:
        y = subprocess.run([cli, "-m", m, "-l", "tr", "-nt", "-np", "-t", "4", "-f", f"{kl}/{s[1]}"], capture_output=True, text=True).stdout
        a, b = kelime(s[2]), kelime(y)
        e += fark(a, b)
        n += len(a)
        if s is l[0]:
            print("  ornek:", s[2], "->", y.strip())
    print(f"{os.path.basename(m)}: {len(l)} kayit, kelime hatasi %{100 * e / n:.1f}, kayit basina {(time.time() - t) / len(l):.1f} sn", flush=True)
