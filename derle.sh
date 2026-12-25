#!/bin/bash
# Linux'ta MinGW ile derler. Çıktı: cikti/AXG.exe (oyuncu) ve cikti/AXG-Host.exe (host)
set -e; cd "$(dirname "$0")"; X=x86_64-w64-mingw32
g++ -std=c++17 -Wall -O1 test/hiz_test.cpp -o /tmp/hiz_test && /tmp/hiz_test; g++ -std=c++17 -Wall -O1 test/motor_test.cpp -o /tmp/motor_test && /tmp/motor_test; node test/puan.test.js; node test/emir.test.js; python3 ui/birlestir.py >/dev/null
B="-std=c++17 -O2 -Wall -Wno-unknown-pragmas -DUNICODE -D_UNICODE -Isdk"; K="-static -s -municode -Wl,--no-insert-timestamp"; L="-lwinhttp -liphlpapi -lws2_32 -lpdh -lpsapi -lpowrprof -ldwmapi -lole32 -lshell32 -lcomdlg32 -luuid -lgdi32 -lversion -ladvapi32"
for t in '' -DAXG_HOST; do
  $X-windres $t src/axg.rc -O coff -o /tmp/axg.res
  $X-g++-posix $B $K $t -mwindows src/main.cpp src/sistem.cpp src/internet.cpp src/islemci.cpp src/oyun.cpp src/duzelt.cpp /tmp/axg.res -o "cikti/AXG${t:+-Host}.exe" $L
done
if [ "$1" = test ]; then $X-g++-posix $B -static -mconsole '-DAXG_HEDEF={"127.0.0.1","127.0.0.1","127.0.0.1"}' '-DAXG_SUNUCU=L"127.0.0.1"' -DPowerGetActiveScheme=sahteGet -DPowerSetActiveScheme=sahteSet -DPowerReadFriendlyName=sahteAd -DAXG_KAPI=8377 -DAXG_BAYRAK=0 test/konsol.cpp src/sistem.cpp src/internet.cpp src/islemci.cpp src/oyun.cpp src/duzelt.cpp -o cikti/konsol.exe $L; $X-g++-posix -O1 -static test/sahte_hoi4.cpp -o cikti/hoi4.exe; $X-g++-posix -O1 -static -mwindows test/sahte_onedrive.cpp -o cikti/OneDrive.exe; fi
ls -la cikti
