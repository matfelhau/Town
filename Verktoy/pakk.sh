#!/bin/bash
# Pakker spillet til Ferdig/Windows, sjekker at bildene er med og kjører selvtesten i den pakkede utgaven. Lukk spillet først.
cd "$(dirname "$0")/.." || exit 1
P=$(pwd -W); mkdir -p Saved/PakkeBilder
"C:/Users/mathi/Epic Games/UE_5.9/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun -project="$P/Gardsspill.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory="$P/Ferdig" -unattended -utf8output > Saved/pakk.log 2>&1
grep -q "BUILD SUCCESSFUL" Saved/pakk.log || { echo "Pakkingen feilet, se Saved/pakk.log"; grep -E "error|ERROR" Saved/pakk.log | cut -c1-260 | head; exit 1; }
for B in Content/Bilder/*; do cmp -s "$B" "Ferdig/Windows/Gardsspill/Content/Bilder/$(basename "$B")" || { echo "Mangler eller er gammelt: $B"; exit 1; }; done
echo "Pakket, alle bildefilene er med: $(du -sh Ferdig/Windows | cut -f1)"
# Den ferdige utgaven skriver ingen logg, så svaret er avslutningskoden (0 = ingen feil) og bildene
timeout 280 Ferdig/Windows/Gardsspill.exe -windowed -ResX=1920 -ResY=1080 -ForceRes -Selvtest -Bildemappe="$P/Saved/PakkeBilder" -unattended; K=$?
echo "Selvtest i pakken: exit $K, $(ls Saved/PakkeBilder | wc -l) bilder"; exit $K
