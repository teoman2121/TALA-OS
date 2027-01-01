# arch-taban.sh ve arch-kok.sh'nin ortak islevleri. Onceden: mimari, is, gpg ve linux/arch/<mimari>.sh degiskenleri
# ---- pacman ayarlari: belge ve yabanci dil dosyalari alinmaz, lisanslar kalir ----
yaz_conf() { # $1: dosya, $2: ek satirlar
  {
    printf '[options]\nArchitecture = %s\nSigLevel = %s\nLocalFileSigLevel = Optional\nParallelDownloads = 8\n' "$mimari" "${imza:-Required DatabaseOptional}"
    printf 'NoExtract = usr/share/man/* usr/share/doc/* usr/share/gtk-doc/* usr/share/info/* usr/share/help/* usr/share/gir-1.0/*\n'
    printf 'NoExtract = usr/share/locale/* !usr/share/locale/tr* !usr/share/locale/en* !usr/share/locale/locale.alias\n%s' "$2"
    for d in $depolar; do
      printf '\n[%s]\n' "$d"
      for s in "${sunucular[@]}"; do printf 'Server = %s\n' "$s"; done
    done
  } > "$1"
}
# ---- imza anahtarlari: $gpg klasorunde ----
anahtarlari_hazirla() {
  if [ "$anahtarlik" = archlinux ]; then
    pacman-key --gpgdir "$gpg" --init > /dev/null 2>&1
    pacman-key --gpgdir "$gpg" --populate archlinux > /dev/null 2>&1
  else # anahtarlik paketi depodan alinir; icindeki anahtar bilinen parmak izini tasimali
    mkdir -p "$gpg" "$is/al"
    depo=${depolar%% *}
    sunucu=${sunucular[0]//\$repo/$depo}; sunucu=${sunucu//\$arch/$mimari}
    curl -fsSL "$sunucu/$depo.db" -o "$is/al/depo.db"
    p=$(bsdtar -xOf "$is/al/depo.db" "$anahtarlik-keyring-*/desc" | awk '/%FILENAME%/ {getline; print; exit}')
    curl -fsSL "$sunucu/$p" -o "$is/al/$p"
    bsdtar -xf "$is/al/$p" -C "$is/al" usr/share/pacman/keyrings
    gpg --show-keys --with-colons "$is/al/usr/share/pacman/keyrings/$anahtarlik.gpg" | grep -q "^fpr:.*:$parmakizi:" || { echo "anahtarlik beklenen anahtari icermiyor" >&2; exit 1; }
    mkdir -p /usr/share/pacman/keyrings
    cp "$is/al/usr/share/pacman/keyrings/$anahtarlik"* /usr/share/pacman/keyrings/
    pacman-key --gpgdir "$gpg" --init > /dev/null 2>&1
    pacman-key --gpgdir "$gpg" --populate "$anahtarlik" > /dev/null 2>&1
  fi
}
