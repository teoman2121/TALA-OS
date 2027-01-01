#!/bin/sh
# Deneme sirasinda sanal makinenin icinde calisir (ci/dene.py yollar): acilmayan uygulama ne yapiyor?
{
  date; uptime; free -m; df -h / /home/tala /tmp /dev/shm
  echo "== surecler"; ps -eo pid,ppid,etimes,pcpu,rss,stat,wchan:20,args --sort=-pcpu | cut -c1-200 | head -45
  echo "== cekirdek"; sudo -n dmesg 2>/dev/null | tail -25
  echo "== gunluk"; tail -n 60 "$HOME/TALA/Onbellek/gunluk.txt" | cut -c1-260
  for f in "$HOME"/.local/share/Steam/logs/*.txt "$HOME"/.local/share/Steam/error.log /tmp/dumps/*.txt; do
    [ -f "$f" ] || continue
    echo "== $f"; tail -n 25 "$f" | cut -c1-260
  done
} > /tmp/teshis.txt 2>&1
curl -s -T /tmp/teshis.txt "$1/teshis-$2"
