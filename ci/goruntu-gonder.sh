#!/bin/bash
# Deneme goruntulerini bir dala koyar; dalda hep tek islem bulunur, eski goruntuler birikmez. Yalnizca CI icinde calisir.
#   ci/goruntu-gonder.sh <klasor> <dal> <ad-onu>     GH_TOKEN ve GITHUB_REPOSITORY ortamdan
# <ad-onu> ile baslayan eski goruntuler yenileriyle degisir; ayni anda yazan baska is varsa yeniden dener
set -uo pipefail
klasor=$(cd "$1" && pwd) dal=$2 on=$3
adres="https://x-access-token:$GH_TOKEN@github.com/$GITHUB_REPOSITORY.git"
for hak in 1 2 3 4 5 6 7 8; do
  is=$(mktemp -d)
  cd "$is"
  git init -q -b yeni
  eski=
  if git fetch -q --depth 1 "$adres" "$dal" 2>/dev/null; then
    eski=$(git rev-parse FETCH_HEAD)
    git checkout -q FETCH_HEAD -- . 2>/dev/null
    git rm -q -r -f --ignore-unmatch --cached . > /dev/null
  fi
  rm -f -- ./"${on:?}"*
  find "$klasor" -maxdepth 1 \( -name '*.png' -o -name '*-seri.txt' \) -exec cp {} . \;
  git add -A
  git -c user.name='github-actions[bot]' -c user.email='41898282+github-actions[bot]@users.noreply.github.com' \
    commit -q -m "Deneme goruntuleri (${GITHUB_SHA:0:7})"
  if git push -q --force-with-lease="refs/heads/$dal:$eski" "$adres" "HEAD:refs/heads/$dal" 2>/dev/null; then echo "goruntuler: $dal dali"; exit 0; fi
  sleep $((RANDOM % 6 + 2))
done
echo "goruntuler gonderilemedi" >&2
