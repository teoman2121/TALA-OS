#!/bin/bash
# TALA-OS Mobil APK'sini derler: cikti/TALA-OS-Mobil.apk   (gerekenler: Android SDK 36, derleme araclari, NDK, Java 17)
set -euo pipefail
cd "$(dirname "$0")"
SDK=${ANDROID_HOME:-$HOME/Library/Android/sdk}
export JAVA_HOME=${JAVA_HOME:-$HOME/Library/Android/jdk17/Contents/Home}
BT=$SDK/build-tools/36.0.0; NDK=$(ls -d "$SDK"/ndk/* | sort -V | tail -1); JAR=$SDK/platforms/android-36/android.jar
CC=$(ls -d "$NDK"/toolchains/llvm/prebuilt/*/bin | head -1)
y=yapim; rm -rf $y/{res,java,sinif,dex,varlik,apk}; mkdir -p $y/{java,sinif,dex,varlik,apk/lib,c} cikti
MIMARI=${MIMARI:-arm64-v8a:aarch64 x86_64:x86_64}

yerel() { # $1 abi, $2 uclu: C yalnizca kaynaklar degisince yeniden derlenir
  local abi=$1 cc=$CC/$2-linux-android26-clang d=$y/c/$1 is=()
  mkdir -p $d
  [ -f $d/libtala.so ] && [ -z "$(find uygulama/jni masaustu/src derle.sh -newer $d/libtala.so -type f | head -1)" ] && return 0
  "$cc" -fPIC -DTALA_LINUX -O3 -fno-strict-aliasing -fno-builtin -Wall -Wno-macro-redefined -Wno-unused-function -Wno-unused-const-variable -Wno-unused-variable \
    -Wno-missing-braces -Wno-pointer-sign -Wno-array-bounds -Imasaustu/src -c uygulama/jni/yerel.c -o $d/yerel.o & is+=($!)
  "$cc" -fPIC -O2 -Wall -Dk_baslat=posix_baslat -Dk_baslat_girdi=posix_baslat_girdi -Imasaustu/src/linux -c masaustu/src/linux/posix.c -o $d/posix.o & is+=($!)
  "$cc" -fPIC -O3 -Wall -Wextra -Imasaustu/src/linux -c uygulama/jni/konak_android.c -o $d/konak.o & is+=($!)
  for i in "${is[@]}"; do wait "$i"; done
  "$cc" -shared -Wl,-z,max-page-size=16384 -Wl,--no-undefined -s $d/{yerel,posix,konak}.o -o $d/libtala.so -landroid -llog -lm
}
java_() {
  cp -R uygulama/assets/. $y/varlik/; mkdir -p $y/varlik/sys $y/varlik/dil
  [ -f uygulama/asistan/tr_TR-dfki-medium.onnx ] && { mkdir -p $y/varlik/ses; cp uygulama/asistan/tr_TR-dfki-medium.onnx uygulama/asistan/LISANSLAR.md uygulama/asistan/LICENSE* $y/varlik/ses/; }
  cp masaustu/assets/ASSETS.BIN $y/varlik/sys/; cp masaustu/tools/dil/*.tsv $y/varlik/dil/; cp masaustu/assets/*.txt $y/varlik/yazi/
  # HAFIF=1: bildirim erisimi olmayan surum (bildirim dinleyici hizmeti manifestten cikar)
  if [ -n "${HAFIF:-}" ]; then perl -0pe 's{\s*<service android:name="\.Bildirimler".*?</service>}{}s' uygulama/AndroidManifest.xml > $y/AndroidManifest.xml; else cp uygulama/AndroidManifest.xml $y/; fi
  "$BT/aapt2" compile --dir uygulama/res -o $y/res.zip
  "$BT/aapt2" link -I "$JAR" --manifest $y/AndroidManifest.xml -A $y/varlik -0 ttc -0 onnx --java $y/java -o $y/a.apk $y/res.zip
  find uygulama/src ${EK_KAYNAK:-} $y/java -name '*.java' > $y/kaynak.txt
  "$JAVA_HOME/bin/javac" -encoding UTF-8 --release 11 -Xlint:-options -nowarn -cp "$JAR" -d $y/sinif @$y/kaynak.txt
  find $y/sinif -name '*.class' > $y/siniflar.txt
  "$BT/d8" --release --min-api 26 --lib "$JAR" --output $y/dex @$y/siniflar.txt
}
isler=()
for m in $MIMARI; do yerel ${m%%:*} ${m##*:} & isler+=($!); done
java_ & isler+=($!)
for i in "${isler[@]}"; do wait "$i"; done
for m in $MIMARI; do mkdir -p $y/apk/lib/${m%%:*}; cp $y/c/${m%%:*}/libtala.so $y/apk/lib/${m%%:*}/; done
# Sesli Asistan kitapliklari (jni-asistan/derle.sh, .github/workflows/mobil-asistan.yml) yalnizca arm64
case "$MIMARI" in *arm64*) [ -d uygulama/asistan/arm64-v8a ] && cp uygulama/asistan/arm64-v8a/*.so $y/apk/lib/arm64-v8a/;; esac
cp $y/dex/classes.dex $y/apk/; (cd $y/apk && zip -q ../a.apk classes.dex && zip -q -0 ../a.apk $(find lib -name '*.so'))
"$BT/zipalign" -P 16 -f 4 $y/a.apk $y/b.apk
# imza: ilk derlemede uretilir, sonraki surumlerin ustune kurulabilmesi icin saklanmali
K=anahtar/tala-mobil.p12
if [ ! -f $K ]; then
  mkdir -p anahtar; chmod 700 anahtar; head -c 24 /dev/urandom | base64 | tr -d '/+=\n' > anahtar/parola.txt; chmod 600 anahtar/parola.txt
  "$JAVA_HOME/bin/keytool" -genkeypair -storetype PKCS12 -keystore $K -storepass:file anahtar/parola.txt -alias tala -keyalg RSA -keysize 3072 -validity 12000 -dname "CN=TALA-OS" 2>/dev/null
fi
"$BT/apksigner" sign --ks $K --ks-pass file:anahtar/parola.txt --ks-key-alias tala --out cikti/TALA-OS-Mobil${HAFIF:+-Hafif}.apk $y/b.apk
rm -f cikti/*.idsig
ls -l cikti
