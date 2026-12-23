# Nådde mål kommer tilbake etter lasting

Målene øverst til venstre lagres ikke. Når spillet lastes, telles de på nytt fra begynnelsen ut fra det som finnes akkurat nå. Har spilleren fjernet et jorde etter at målet var nådd, kommer det gamle målet tilbake og sperrer for de neste.

**Gjenskap**
1. Nå målet om seks jorder, og gå videre til hus og fisk.
2. Fjern ett jorde med høyreklikk.
3. Lagre og avslutt, og start igjen.
4. Målet er igjen «Drag a Field onto open ground 5/6», selv om huset står og det er fisk på lager.

**Forventet:** et nådd mål forblir nådd.

**Årsak:** `Malnr` i `Spill.cpp` er ikke med i `Bygd::Lagre`. Merk at lagringsformatet eies av R1 (`GARD3`) i utviklingsplanen.

**Prøvd:** i selve spillet på `klikk-paa-folk`, med en lagring som har 5 jorder, ett hus, 50 ved, 10 stein og 8 fisk.
