#!/bin/bash
# Pakker spillet til Ferdig/Windows, sjekker at bildene er med og kjører selvtesten i den pakkede utgaven. Lukk spillet først.
# Med et navn bak, for eksempel Saved/Provepakke, havner alt der i stedet, og Ferdig står urørt
cd "$(dirname "$0")/.." || exit 1; source Verktoy/laas.sh
# versjonshistorikken spilleren ser, må være riktig skrevet. Se om den nye utgaven er kommet med
cmd //c "Tester\\en.bat nyheter" || { echo "Rett Content/Bilder/whatsnew.txt først"; exit 1; }
P=$(pwd -W); Ut=${1:-Ferdig}; mkdir -p Saved/PakkeBilder Saved/PakkeBilderFamilie Saved/PakkeBilderForside
"C:/Users/mathi/Epic Games/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun -project="$P/Gardsspill.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory="$P/$Ut" -unattended -utf8output > Saved/pakk.log 2>&1
grep -q "BUILD SUCCESSFUL" Saved/pakk.log || { echo "Pakkingen feilet, se Saved/pakk.log"; grep -E "error|ERROR" Saved/pakk.log | cut -c1-260 | head; exit 1; }
for B in Content/Bilder/*; do cmp -s "$B" "$Ut/Windows/Gardsspill/Content/Bilder/$(basename "$B")" || { echo "Mangler eller er gammelt: $B"; exit 1; }; done
echo "$(git rev-parse --short HEAD) $(git branch --show-current)$(git diff --quiet HEAD || echo " with local changes")" > "$Ut/Windows/Gardsspill/versjon.txt" # står i testdata og feilrapporter
echo "Pakket, alle bildefilene er med: $(du -sh "$Ut/Windows" | cut -f1)"
# Den ferdige utgaven skriver ingen logg, og avslutningskoden er 0 også når sjekker feiler uten vindu. Svaret står i selvtest.txt ved siden av bildene
Spill() { rm -f "$P/Saved/$1/selvtest.txt"; timeout 280 "$Ut/Windows/Gardsspill.exe" -windowed -ResX=1920 -ResY=1080 -ForceRes -Selvtest -Bildemappe="$P/Saved/$1" $STILLE $2; local K=$? R="$P/Saved/$1/selvtest.txt"; echo "Selvtest i pakken $2: exit $K, $(ls Saved/$1/*.png | wc -l) bilder"; [ -f "$R" ] || { echo "Selvtesten ble ikke ferdig"; return 1; }; cat "$R"; echo; grep -q "^0 errors" "$R" || return 1; return $K; }
TaLaas "${TRAAD:-$(basename "$P")}"; Spill PakkeBilder; K=$?; SlippLaas; sleep 4; TaLaas "${TRAAD:-$(basename "$P")}"; Spill PakkeBilderFamilie -Familie || K=1; SlippLaas; sleep 4; TaLaas "${TRAAD:-$(basename "$P")}"; Spill PakkeBilderForside -Forside || K=1; exit $K
