#!/bin/sh
# Baut dinput8.dll (ApidyaAccess) mit clang + lld, ohne Windows-SDK.
set -e
SRC="${SRC:-$(cd "$(dirname "$0")" && pwd)/src/dll}"
OUT="${OUT:-$(cd "$(dirname "$0")" && pwd)/build}"
mkdir -p "$OUT/obj"
for d in kernel32 user32 shell32 ole32 ntdll; do
  llvm-dlltool -m i386:x86-64 -d "$SRC/defs/$d.def" -l "$OUT/obj/$d.lib"
done
CFLAGS="--target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-exceptions -fno-rtti -fms-extensions -fno-math-errno -mno-stack-arg-probe -fno-builtin -Wall -Wno-unused-function -Wno-unused-variable -Wno-missing-braces -Wno-unused-but-set-variable"
OBJS=""
for f in rt core input speech duck menu game; do
  clang++ $CFLAGS -c "$SRC/$f.cpp" -o "$OUT/obj/$f.o"
  OBJS="$OBJS $OUT/obj/$f.o"
done
lld-link /dll /nodefaultlib /entry:DllMain /subsystem:windows /machine:x64 /def:"$SRC/defs/dinput8.def" \
  /out:"$OUT/dinput8.dll" /map:"$OUT/dinput8.map" $OBJS \
  "$OUT/obj/kernel32.lib" "$OUT/obj/user32.lib" "$OUT/obj/shell32.lib" "$OUT/obj/ole32.lib" "$OUT/obj/ntdll.lib"
echo "dinput8.dll gebaut."
