#!/bin/sh
# Paket bauen: PRISM=<entpacktes prism-windows-x64> ./package.sh <version>
set -e
V=$1; R=$(cd "$(dirname "$0")" && pwd); P=$R/dist/pkg; PR="${PRISM:-$R/thirdparty/prism}"
rm -rf "$P" && mkdir -p "$P/ApidyaAccess/licenses/prism"
cp "$R/build/dinput8.dll" "$P/"
cp "$R/build/ApidyaAccessSpeech.exe" "$R/build/ApidyaAccessSpeech64.exe" "$PR/dynamic/release/bin/prism.dll" "$P/ApidyaAccess/"
cp -r "$PR/LICENSES" "$PR/NOTICE" "$P/ApidyaAccess/licenses/prism/"
python3 - "$R" "$P" <<'PY'
import sys
R,P=sys.argv[1],sys.argv[2]
def w(src,dst,bom):
    s=open(src,encoding='utf-8-sig').read().replace('\r\n','\n').replace('\n','\r\n')
    open(dst,'w',encoding='utf-8-sig' if bom else 'utf-8',newline='').write(s)
for f in ['ApidyaAccess_LIESMICH.txt','ApidyaAccess_README.txt']: w(R+'/dist_src/'+f,P+'/'+f,True)
w(R+'/LICENSE',P+'/ApidyaAccess/LICENSE.txt',False)
w(R+'/dist_src/THIRD_PARTY_NOTICES.txt',P+'/ApidyaAccess/THIRD_PARTY_NOTICES.txt',False)
open(P+'/ApidyaAccess_Daten_sammeln.bat','wb').write(open(R+'/dist_src/ApidyaAccess_Daten_sammeln.bat','rb').read())
PY
cd "$P" && rm -f "$R/dist/ApidyaAccess_$V.zip" && zip -qr9 "$R/dist/ApidyaAccess_$V.zip" dinput8.dll ApidyaAccess_LIESMICH.txt ApidyaAccess_README.txt ApidyaAccess_Daten_sammeln.bat ApidyaAccess
cd "$R" && rm -f "dist/ApidyaAccess_${V}_Quellcode.zip" && zip -qr9 "dist/ApidyaAccess_${V}_Quellcode.zip" src build.sh build_dll.sh package.sh dist_src LICENSE $(ls README.md 2>/dev/null) -x "*/__pycache__/*"
echo "Paket: dist/ApidyaAccess_$V.zip"
