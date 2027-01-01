#!/bin/bash
# Bir mimarinin UEFI programini derler.
# Kullanim: ci/derle.sh <mimari> <cikti.efi> [ek clang/gcc bayraklari]
#   aarch64 | x86_64 | i686        clang (COFF) + tools/pelink.py    (macOS'ta da calisir)
#   arm | riscv64 | loongarch64    GCC capraz derleyici (ELF) + tools/elf2efi.py
set -euo pipefail
cd "$(dirname "$0")/.."
arch=$1 out=$2
shift 2
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

warn=(-Wall -Wno-unused-function -Wno-unused-const-variable -Wno-unused-variable -Wno-missing-braces)
ortak=(-ffreestanding -fno-strict-aliasing -fno-stack-protector -fshort-wchar -fno-builtin -fno-math-errno -Isrc "${warn[@]}" "$@")

coff() { # clang hedefi, sonra mimari bayraklari
  clang -target "$1" -mno-stack-arg-probe "${ortak[@]}" "${@:2}" -c src/os.c -o "$tmp/os.obj"
  python3 tools/pelink.py "$tmp/os.obj" "$out"
}

elf() { # GCC onadi, kayan nokta yazmaci deseni, sonra mimari bayraklari
  # -fno-tree-loop-distribute-patterns: memset dongusu yine memset cagrisina donusmesin
  "$1-gcc" -O2 -fPIE -fvisibility=hidden -fno-tree-loop-distribute-patterns -fno-asynchronous-unwind-tables \
    -fno-unwind-tables -Wno-pointer-sign "${ortak[@]}" "${@:3}" \
    -nostdlib -static -Wl,-pie,--no-dynamic-linker,-z,text,--build-id=none,-z,max-page-size=4096,-z,noexecstack \
    -Wl,-T,ci/efi.ld src/os.c -lgcc -o "$tmp/os.elf"
  "$1-nm" -n "$tmp/os.elf" > "$out.map"
  # Kesme sirasinda calisan fare geri cagrisi kayan nokta yazmaclarina dokunmamali: aygit yazilimi
  # bu mimarilerde onlari saklamaz, dokunursa ana programin hesaplari bozulur.
  "$1-objdump" -d --no-show-raw-insn --disassemble=mouse_report "$tmp/os.elf" > "$tmp/fare.txt"
  grep -q '<mouse_report>:' "$tmp/fare.txt" || { echo "HATA: mouse_report bulunamadi" >&2; exit 1; }
  if grep -E "$2" "$tmp/fare.txt"; then
    echo "HATA: mouse_report kayan nokta yazmaci kullaniyor" >&2
    exit 1
  fi
  python3 tools/elf2efi.py "$tmp/os.elf" "$out"
}

case $arch in
  aarch64) coff aarch64-pc-windows-msvc -O3 -mstrict-align ;;
  x86_64)  coff x86_64-pc-windows-msvc -O3 ;;
  i686)    coff i386-unknown-windows-gnu -O2 -march=i686 -mno-sse -mno-mmx ;;
  arm)     elf arm-linux-gnueabihf '\bs[0-9]+\b|\bd([0-9]|[123][0-9])\b' -march=armv7-a -mfpu=vfpv3-d16 -mfloat-abi=hard -marm -mno-unaligned-access -Wl,--no-wchar-size-warning ;;
  riscv64) elf riscv64-linux-gnu '\bf[ats]([0-9]|1[01])\b' -march=rv64gc -mabi=lp64d -mcmodel=medany -fno-section-anchors -mno-relax -msmall-data-limit=0 -mstrict-align ;;
  loongarch64) elf loongarch64-linux-gnu '[$]f[ats][0-9]+\b' -march=loongarch64 -mabi=lp64d -mstrict-align ;;
  *) echo "bilinmeyen mimari: $arch" >&2; exit 2 ;;
esac
