# Skjermfilene uten Unreal

Unreal kan bare bygges på PC-en til Mathias, og det tar tid. Derfor finnes det en liten uekte motor i `Tester/uekte/`. Den har de samme navnene som Unreal, og nok innhold til at alle filene i `Source/Gardsspill/` lar seg kompilere uten Unreal. Slik finnes de vanligste byggefeilene på GitHub, før koden kommer til PC-en.

I tillegg kan spillets egne selvtester kjøres mot den, med skjermbilder.

**Den erstatter ikke en prøve i Unreal.** Skriv fortsatt «ikke bygget i Unreal» i pull requesten, også når alt her er grønt.

## Slik kjøres den

- Linux: `Tester/uekte.sh`, eller bare noen filer: `Tester/uekte.sh Verden.cpp Flate.cpp`. Den bruker omtrent femten sekunder og trenger `g++` og `node`.
- Windows: `Tester/unreal.ps1`, med flaggene Unreal selv bruker. Den tar også `Kjerne/`, og lenker og kjører `sanne_meldinger_test` med hele `Kjerne/`. Da oppdages navn som MSVC ikke finner (LNK2019), og som g++ godtar.
- På GitHub kjører de ved hver pull request som `skjerm` og `msvc`.

Begge prøver først `Tester/uekte/feil.cpp`, som har ni innlagte feil. Slutter en av dem å bli oppdaget, blir jobben rød.

## Selvtester og skjermbilder

`Tester/skjerm.sh <mappe>` bygger spillet med g++, kjører selvtestene og legger skjermbildene i mappen. Det tar omtrent halvannet minutt og trenger også zlib (`zlib1g-dev`). Vil du bare ha noen, skriv navnene etterpå: `Vanlig`, `Ekstra`, `Vinter`, `Familie`, `Utvikler`, `Forside`, `Byer`, `Krig`, `Allianse` eller `Fanger`. På GitHub heter jobben `selvtest`, og bildene ligger som `skjermbilder` nederst på siden til kjøringen i sju dager.

- Tiden går med faste steg, så samme kode gir nøyaktig de samme bildene. Er et bilde endret, er det koden som har endret det.
- `RENS=1 Tester/skjerm.sh <mappe>` leter også etter lesing utenfor lister, bruk av slettede objekter og tall som sprekker. Slike feil kan ellers gå bra på én maskin og krasje på en annen. Det tar noen minutter.
- Først kjøres en selvtest uten bilder, og den skal bli rød. Slik vet vi at prøven kan feile.
- Prøven `Ytelse` er ikke med, for farten her sier ingenting om farten i Unreal.

Innholdet ligger i `Tester/uekte/Kjor.cpp`. Sier lenkeren «undefined reference» om noe fra Unreal, er det der det mangler.

## Hva den finner

- Skrivefeil, manglende `;`, ukjente navn, og kall med feil antall eller feil slags verdier.
- `%s` med en `FString` uten stjerne, `%d` med et 64-bits tall, og for få eller for mange verdier i `FString::Printf` og `UE_LOG`.
- `FMath::Max`, `Min` og `Clamp` med heltall og desimaltall om hverandre.
- Funksjoner fra `std::vector` og `std::string` brukt på `TArray` og `FString`, og kopiering av `TUniquePtr`.
- `override` på noe som ikke finnes i klassen over.
- Manglende eller feilplassert `*.generated.h`.
- Funksjoner i spillet som er deklarert, men aldri skrevet, og alt selvtestene selv ser etter (jobben `selvtest`).
- Bare i `msvc`: navn som skjuler et annet (C4456, C4458, C4459), og peker eller tall som blir bool (C4800).

## Hva den ikke finner

- Feil fra Unreals eget verktøy for `UCLASS` og `UPROPERTY`. Alt inni parentesene blir hoppet over.
- En modul som mangler i `Gardsspill.Build.cs`.
- Noen manglende `#include`. Overskriftene drar ikke inn akkurat de samme andre filene som i Unreal.
- Funksjoner som er endret eller fjernet i Unreal. Den uekte motoren er skrevet etter hvordan spillet bruker Unreal i dag, ikke etter motoren. Er den feil, er den feil på samme måte som koden.
- Det som avhenger av motoren selv: søppelrydding av objekter som mangler `UPROPERTY`, tegning på skjermkortet, lyd, ekte mus og tastatur, fullskjerm, vinduer i andre størrelser, fart og minne.
- Små forskjeller i farger og kanter. Bildene er tegnet av en enkel etterligning av skjermkortet.

## Når noe mangler

Bruker du noe nytt fra Unreal, sier prøven at navnet er ukjent. Legg det til i [Motor.h](../Tester/uekte/Motor.h) eller i [Kjerne.h](../Tester/uekte/Kjerne.h) for lister, tekst og regning. Finn linjen som begynner med `//@` og navnet på den aktuelle Unreal-filen. Legg koden under den. Slå opp i dokumentasjonen til Unreal hva funksjonen heter og tar imot. Ikke gjett bare for å få grønt.

Skriv alltid for hånd. Repoet er offentlig, og ingenting fra motorens egne filer skal limes inn.

Nye klasser i spillet trenger ingenting. `Tester/uekte.js` leser dem og lager `*.generated.h` selv.
