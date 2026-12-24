# Slik går ett tikk i bygda

Start i [Bygd.cpp](../Source/Gardsspill/Kjerne/Bygd.cpp), `Bygd::Tikk()` rundt linje 1002 på `c1202333`. Alle filnavn her viser til [Kjerne](../Source/Gardsspill/Kjerne/). `Tall.h` setter `DOGN = 5400` og `NATT = 4500`. Tidene under er `tikk % DOGN` **etter** at telleren har økt. En ny bygd starter på tikk 0. Første kall går til 1, så første døgnskifte kommer på tikk 5400.

## Rekkefølgen i Tikk

1. **Vekst.** Nullstill vanningen ved døgnskifte. Utenom vinteren vokser våte, sådde åkre og plantede trær. Fjern gamle stubber (`Bygd.cpp`, `Vei.cpp`).
2. **Døgnskifte ved 0.** `Skolekveld` (`Skoledag.cpp`), rydd og oppdater stier (`Sti.h`, `Sti.cpp`), `NyMorgen` (se under), `Utland` (`Naboskap.cpp`) og `Skolemorgen` (`Skoledag.cpp`).
3. **Vinterfare.** Ved nattstart, 4500, kjøres `Skumring` (`Vakthold.cpp`). Deretter kalles `Faretikk` **hver tikk**. Den sjekker røyk ved 3600 og tap ved 4800 (`Vinterfarene.cpp`, `Vinterfare.h`).
4. **Kontakt og mat.** `Byvegger` (`Naboskap.cpp`), `SeHverandre` (`Livsgang.cpp`), ved 40 `Minnemorgen` (`Husker.cpp`), hver 600. tikk `Matvakt` (`Livsgang.cpp`), hver 20. tikk `SeByer` hvis det finnes nabobyer (`Naboskap.cpp`).
5. **Land og fare.** I voksende verdener får `Stedene` i `Utferd.cpp` resultatet av `Voks` i `Land.cpp`. Så følger `Villmarken` (`Villmarken.cpp`), `Varm` på vinternetter (`Bygd.cpp`) og `Strid` ved angrep (`Slagene.cpp`).
6. **Folk.** Gå gjennom `folk` som beskrevet under. Hopp over personer i et pågående slagområde.
7. **Ulver.** Til slutt kjøres `Ulvetikk` i `Vakthold.cpp` hvis ulvene er ute og det ikke pågår slag.

### Hva personen gjør

1. `Lev` oppdaterer blant annet behov (`Dagligliv.cpp`). Så faller mettheten. En sperret målrute kan tvinge fram flytting og avbrudd. Et uferdig steg avslutter personens tikk. Når steget er ferdig, kan det sette spor. I voksende verdener oppdaterer `Se` synet (`Land.cpp`).
2. Sengetid, mat eller pause kan avbryte planen. Når personen er ledig og klar for et nytt valg, kalles `Velg`. Vann, ordre, søvn, mat og andre behov vurderes før vanlig arbeid. Se `Villmarken.cpp` for vann, `Dagligliv.cpp` for ordre og behov og `Bygd.cpp` for prioriteringen.
3. Uten plan kjøres `HaFri`. Med plan og tom bane kjøres `Utfor`. Ellers prøves `Skritt`. Blir veien stengt, prøver `Bane` i `Vei.cpp` å finne ny vei før `Avbryt` gir opp målet midlertidig.

## Inne i NyMorgen

Følg `Bygd.cpp` fra linje 966. Funksjoner uten annet filnavn ligger der.

1. `Kulde`, eventuelt `NyAarstid`, `Faremorgen` (`Vinterfarene.cpp`), `Husmorgen` (`Husarbeid.cpp`). Slukk faklene.
2. `Natten` tar vare på nattens tall (`Livsgang.cpp`). Så kommer `SmieMorgen` (`Haandverk.cpp`), `NyttDoegn` (`Dagligliv.cpp`), `steder.Morgen` (`Steder.cpp`) og `Oppvekst`.
3. `LivOgDod` og `Feberen` (`Livsgang.cpp`), `Saarene` (`Legevakt.cpp`), `Villmorgen` (`Villmarken.cpp`), `Uvennskap` (`Livsgang.cpp`) og `Aandsmorgen` (`Aand.cpp`).
4. `Samfunn.cpp` håndterer bytrinn, eierskap, meninger, marked, samling og rykte i den rekkefølgen.
5. `Naboer` lar folk som sover i samme hus bli kjent. Så kommer `Vaarfolk` (`Livsgang.cpp`) og `Fodsel`. Ved fødsel avsluttes `NyMorgen` her. Ellers kan bygda vurdere vanlig innflytting (`Flytting.cpp`, `Innbyggere.cpp`). `Tikk` fortsetter med `Utland` og `Skolemorgen` uansett.

## Hvor kobler du på en regel?

- **Én gang per døgn.** Trenger du nattens tall, bruk `natt` etter `Natten()`. Trenger du også dagens nyfødte og innflyttere, legg kallet i døgnskiftet i `Tikk`, rett etter `NyMorgen()`. Da unngår du tidlige returer.
- **En oppgave folk kan velge.** Legg prioriteringen i `Velg`, jobbvalget i `VelgJobb` og utførelsen i `Utfor`. Se `Arbeidsplass.cpp` for hyttejobber og `Paafunn.cpp` for hjelp når egen jobb står stille. Sjekk hva `Avbryt` må bevare.
- **Tilstand som varer.** Ha reglene i en egen modul, feltet i `Bygd.h` og en navngitt, versjonert del i `Deler::Alle()` i `Deler.cpp`. Gi gamle lagringer en gyldig startverdi. Bruk bygdas `Slump` eller `Kast` til tilfeldighet. Prøv samme frø med og uten lasting midt i hendelsen og sjekk at hver vare fortsatt tilsvarer `laget` minus `brukt`.
