# C277 – Fem hus vegg i vegg og én port

**Alle de 20 fiskerne gikk ut, bar fisk og kom tilbake første døgn.** Det gjaldt på alle tre frø, både med port midt i sørmuren og med port ved vesthjørnet. Ni personer sto samtidig på de to portrutene på frø 1234. Rutevalget fungerte også da, men her kan det bli vanskelig å skille figurene på skjermen.

## Hva skjedde på tre år?

| Frø | Port | Ut | Inn | Flest i porten | Tikk uten mat på lager | Dødsfall | Folk til slutt |
| ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 7919 | Midt på | 1 990 | 1 988 | 8 | 0 | 3 | 20 |
| 1234 | Midt på | 1 959 | 1 957 | 9 | 0 | 3 | 19 |
| 4567 | Midt på | 1 910 | 1 910 | 8 | 0 | 3 | 19 |
| 7919 | Ved hjørnet | 2 132 | 2 130 | 7 | 2 372 | 3 | 19 |
| 1234 | Ved hjørnet | 2 367 | 2 365 | 7 | 0 | 6 | 18 |
| 4567 | Ved hjørnet | 2 332 | 2 330 | 7 | 0 | 3 | 20 |

1. **Det gikk an å bo tett.** Alle fem hus ble valgt til søvn første døgn. Ingen hadde grunnen `Innestengt` i noen av de 1 166 400 undersøkte tikkene. Alle seks ringene hadde fortsatt 62 murruter og én port etter tre år.
2. **En port ved hjørnet ga færre turer første døgn.** I alle tre par gikk folk ut og inn 102 ganger mot 106 med port midt på. Etter tre år var det flere utpasseringer i hjørnevarianten. Over så lang tid er folk, lager og behov forskjellige. Flere turer sier lite om hvor mye de fikk gjort.
3. **På frø 7919 var lageret tomt i til sammen 44 % av et døgn med hjørneport.** Første og andre år hadde ingen tomme tikk. Dette er en måling av lageret. Ingen ble registrert innestengt da det gikk tomt, og det er ikke grunnlag for å tilskrive dødsfallene porten.
4. **Ingen varer kom bort.** Ved alle 216 døgnslutt stemte regnskapet for hver vare.

## Gjenskaping

Kjør kjernen i tre `184bee12` (#557 sammen med `a15d7e41`) på en håndlaget slette med `Start(60,50)`, vanlig vanskelighet. Bruk samme frøstart som for kartet, `rng = fro * 7919u + 17u`, før innbyggerne opprettes. Jeg brukte en lokal prøvedriver med Clangs `-fno-access-control` for å sette startverdien. Spillfilene er uendret.

- Bål på (30,25). Lager på (23,25) og (34,25) med 140 kål og 150 ved hver. Fem ferdige 4 × 3-hus fra (20,20) langs samme rad.
- Mur fra (19,18) til (40,29) rundt hele kanten. Bytt to murruter i sør med én port på (29,29) eller (20,29). Legg vann fra (10,36) til (50,36).
- Sett 20 voksne F0–F19 på to rader fra (21,23), ti på hver rad. Gi alle fiske. Lagre og last før første tikk. La bygda gå 36 døgn uten flere ordre.
- Tell ved hvert tikk hvem som er nord og sør for rad 29. Behold forrige side på selve raden. Ut og inn er skifter av side for hele bygda, inkludert nye innbyggere. En som først dukker opp i sør, teller også som ut. Tell de opprinnelige 20 særskilt for å bekrefte returen. Mål toppbelegg med de faktiske rutene, uten å regne med målruten for neste skritt.

Dette prøver adkomsten i en ferdig bygd. Byggerekkefølge, kamp ved porten og visningen i Unreal er ikke prøvd.
