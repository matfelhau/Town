#!/bin/bash
# Bygger prøven av utviklerverktøyets endringer og kjører den i flere prosesser samtidig, i rundt et halvt minutt
cd "$(dirname "$0")/.." || exit 1
cmd //c "Tester\\juks.bat bygg" > Saved/juks.log 2>&1 || { grep -E "error|warning" Saved/juks.log | head; exit 1; }
grep -E "warning" Saved/juks.log; N=12; F=0; P=(); for ((I = 0; I < N; ++I)); do Saved/Test/juks/juks_test.exe $I $N & P+=($!); done; for A in "${P[@]}"; do wait $A || F=1; done; exit $F
