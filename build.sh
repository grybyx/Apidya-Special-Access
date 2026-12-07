#!/bin/sh
# ApidyaAccess komplett bauen: dinput8.dll (clang/lld, x64, ohne SDK),
# ApidyaAccessSpeech.exe (Go, 386, SAPI) und ApidyaAccessSpeech64.exe (Go, amd64, Prism).
# Benoetigt: clang, lld-link, llvm-dlltool (LLVM 18+), Go 1.22+.
# Umgebungsvariablen: OUT (Ausgabeordner, Standard ./build), GO (Go-Binary, Standard go)
set -e
ROOT="$(cd "$(dirname "$0")" && pwd)"
OUT="${OUT:-$ROOT/build}"
GO="${GO:-go}"
SRC="$ROOT/src/dll" OUT="$OUT" sh "$ROOT/build_dll.sh"
( cd "$ROOT/src/speech" && GOOS=windows GOARCH=386 CGO_ENABLED=0 "$GO" build -trimpath -ldflags "-s -w -H windowsgui" -o "$OUT/ApidyaAccessSpeech.exe" . )
( cd "$ROOT/src/speech" && GOOS=windows GOARCH=amd64 CGO_ENABLED=0 "$GO" build -trimpath -ldflags "-s -w -H windowsgui" -o "$OUT/ApidyaAccessSpeech64.exe" . )
echo "Fertig: $OUT/dinput8.dll, ApidyaAccessSpeech.exe, ApidyaAccessSpeech64.exe"
echo "prism.dll (x64) aus https://github.com/ethindp/prism/releases (v0.18.4, prism-windows-x64.zip, dynamic/release/bin) daneben legen."
