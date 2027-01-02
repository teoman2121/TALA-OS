#!/bin/bash
# Sesli Asistan'in Android kitapliklari.   derle.sh <ndk> <mimari> <llama.cpp> <whisper.cpp> <acilmis onnxruntime aar> <cikti> [cmake ekleri]
# Iki kitaplik ayri tutulur: llama.cpp ve whisper.cpp kendi ggml surumlerini kullanir, simgeleri disari acilmaz.
set -euo pipefail
N=$1 M=$2 L=$3 W=$4 O=$5 C=$6/$2 E=${7:-}
B=$(cd "$(dirname "$0")" && pwd); mkdir -p "$C"
T=$(echo "$N"/toolchains/llvm/prebuilt/*/bin); U=aarch64; [ "$M" = x86_64 ] && U=x86_64
A="-DCMAKE_TOOLCHAIN_FILE=$N/build/cmake/android.toolchain.cmake -DANDROID_ABI=$M -DANDROID_PLATFORM=android-28 -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DGGML_NATIVE=OFF -DGGML_OPENMP=OFF -DGGML_LLAMAFILE=OFF $E"
cmake -S "$L" -B yl $A -DLLAMA_BUILD_COMMON=OFF -DLLAMA_BUILD_TESTS=OFF -DLLAMA_BUILD_EXAMPLES=OFF -DLLAMA_BUILD_TOOLS=OFF -DLLAMA_BUILD_SERVER=OFF > /dev/null
cmake --build yl -j"$(nproc)" --target llama > /dev/null
cmake -S "$W" -B yw $A -DWHISPER_BUILD_TESTS=OFF -DWHISPER_BUILD_EXAMPLES=OFF > /dev/null
cmake --build yw -j"$(nproc)" --target whisper > /dev/null
X="$T/$U-linux-android28-clang++ -std=c++17 -O2 -fPIC -fvisibility=hidden -shared -static-libstdc++ -Wall -Wl,-z,max-page-size=16384 -Wl,--no-undefined -Wl,--exclude-libs,ALL -Wl,--gc-sections -s"
$X -I"$L/include" -I"$L/ggml/include" "$B/beyin.cpp" -Wl,--start-group $(find yl -name '*.a') -Wl,--end-group -o "$C/libtala_beyin.so" -llog -lm
$X -I"$W/include" -I"$W/ggml/include" -I"$O/headers" "$B/ses.cpp" -Wl,--start-group $(find yw -name '*.a') -Wl,--end-group -L"$O/jni/$M" -lonnxruntime -o "$C/libtala_ses.so" -llog -lm
cp "$O/jni/$M/libonnxruntime.so" "$C/"
for l in "$C"/*.so; do echo "== $l"; "$T/llvm-readelf" -d "$l" | grep NEEDED; "$T/llvm-nm" -D --defined-only "$l" | grep -c Java_ || true; done
cp "$L/LICENSE" "$6/LICENSE.llama.cpp"; cp "$W/LICENSE" "$6/LICENSE.whisper.cpp"; find "$O" -maxdepth 2 -iname 'LICENSE*' -o -maxdepth 2 -iname 'ThirdParty*' | head -2 | xargs -I{} cp {} "$6/"
