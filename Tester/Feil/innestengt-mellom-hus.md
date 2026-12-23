# Folk kan bli stengt inne bak hus og sulte med fullt lager

Hus som settes tett inntil hverandre, blir en vegg. Den som er på feil side, kommer ikke til lageret, sulter, og kan dra selv om det er mat nok til alle.

**Sett:** i reglene, med den tenkte spilleren fra `Tester/spiller_test.cpp` før den lot det være en åpen rute rundt hvert hus. Tre ganger på 48 bygder i tre år:
- Dal 9, hvert 30. sekund: Edda sto på 25,10 på dag 27 bak to hus, berg og tett skog. Lageret hadde 142 mat. Edda hogde, sa «No storage I can reach», og dro på dag 29.
- Dal 9, hvert 10. sekund, og dal 11, hvert 30. sekund: et barn lekte seg bak husene og sultet på dag 34, med over 200 mat på lager.

**Gjenskap:** ta bort `Trangt` i `Sett` i `Tester/spiller_test.cpp`, og kjør prøven. Den melder da «noen sultet» i de samme dalene. Ikke prøvd med mus i selve spillet.

**Forventet:** ingen sulter med mat på lager uten at spilleren får vite hva som er galt og kan rette det.

**Årsak:** `KanBygge` i `Bygd.cpp` ser ikke etter om bygget stenger veien. Et ferdig hus kan heller ikke fjernes, så en vei ut finnes bare hvis noen utenfra hogger seg inn.

**Forslag:** la den som er stengt inne, hogge seg mot lageret, eller nekt bygg som stenger noen inne. Vis minst en tydelig beskjed.
