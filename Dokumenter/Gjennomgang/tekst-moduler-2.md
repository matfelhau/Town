# C249 – Engelsk tekst i modulene #493–505

Jeg fant ni engelske tekster i tre av de tretten modulene. Én replikk trenger en endring, og én livsdrøm bør bruke samme ord som byggemenyen. De sju andre kan stå. Ingen gjentatte setninger, ingen utropstegn og ingen avvik fra britisk skrivemåte. Gjennomgangen følger [Sprak.md](../Sprak.md).

## Første hoste

| Nå | Forslag | Sted |
|---|---|---|
| It's just dust. | Just dust, I think | [Smitte.cpp, linje 13](https://github.com/matfelhau/Town/blob/6a6ea057aa06850837f232f0a5bee0b1e60f05bf/Source/Gardsspill/Kjerne/Smitte.cpp#L13) |

Den som hoster, tror det er støv. Spillet har ikke fastslått årsaken. Forslaget beholder forklaringen fra [r16-001](../Godkjent-fra-idebanken-2.md#L662), fjerner sluttpunktumet og er 18 tegn, innenfor grensen på 22. La den første som hoster si det når `Dagen::forst` angir en person. I en melding fra bygda holder det med «Ida coughed». Bruk det virkelige navnet. Vent med å nevne en ny bølge til noen faktisk hoster igjen.

[Prøven på linje 27](https://github.com/matfelhau/Town/blob/6a6ea057aa06850837f232f0a5bee0b1e60f05bf/Tester/smitte_test.cpp#L27) krever dagens ordlyd. Oppdater forventningen sammen med replikken.

## Livsdrømmer

[Livsdrom.h, linje 16–17](https://github.com/matfelhau/Town/blob/10c1a21bc71c63170ceedfb89c9f82a1634fc837/Source/Gardsspill/Kjerne/Livsdrom.h#L16) gir navn til to ønsker.

| Nå | Forslag | Begrunnelse |
|---|---|---|
| A forge of my own | My own smithy | Bygningen heter «Smithy» i [Arbeidsplass.cpp](../../Source/Gardsspill/Kjerne/Arbeidsplass.cpp#L12). Den korte formen passer som personens eget ønske. |
| To see the sea | Behold | En kort og naturlig drøm. Den lover ingen avreise. |

En ny eller endret drøm kan være hemmelig. [Morgen](https://github.com/matfelhau/Town/blob/10c1a21bc71c63170ceedfb89c9f82a1634fc837/Source/Gardsspill/Kjerne/Livsdrom.cpp#L21) kan også gi `pakker` uten at personen får reist. Så lenge `Liv::hemmelig` er sann, hold ønsket unna både personkort og dagbok. Ser noen at Ida pakker, kan det stå «Ida is packing». Å skrive at hun skal til havet røper målet og foregriper utfallet.

## Legeboka

[Legebok.h, linje 19–23](https://github.com/matfelhau/Town/blob/0aa4a808e2c3fcf26364cc772d68944eba84c185/Source/Gardsspill/Kjerne/Legebok.h#L19) har seks oppdiktede navn. Jeg ville beholdt alle seks.

| Tekst | Bruk |
|---|---|
| Moon jitters, Sprite chills, Shadow dreams | Korte navn på tre forskjellige plager. Bruk som navn i boka. |
| Sun frill, Star down, Glowleaf | Urtenavn som skiller seg fra hverandre. De sier ingenting om hva som hjelper. |

Det er sammenstillingen som kan røpe noe. Ikke vis fasiten fra `PLAGE[p].hjelper` på en blank side. [Natt](https://github.com/matfelhau/Town/blob/0aa4a808e2c3fcf26364cc772d68944eba84c185/Source/Gardsspill/Kjerne/Legebok.cpp#L25) kan velge feil urt eller mangle den riktige. Når `brukt` er én, kan det stå «Ida used glowleaf» hvis Ida brukte nettopp den. «Glowleaf helped Bo» krever også `hjalp`. Et notat i boka krever `skrev`.

## Kontrollerte revisjoner

Jeg leste tekstverdier og bruken av dem i modulenes 26 kildefiler. Den tomme verdien for `Maal::Ingen`, filnavn i inkluderingslinjer og prøvenes egne feilmeldinger er utelatt. Gjeld i #498 og Isolasjon i #504 var uendret fra samlegrenen `6eeac9f8`.

| PR | Modul | Revisjon | Tekster |
|---|---|---|---:|
| #493 | Rykte | `9d1e1a79` | 0 |
| #494 | Tyveri | `5f12523c` | 0 |
| #495 | Svindel | `f3574243` | 0 |
| #496 | Vitne | `aef28be0` | 0 |
| #497 | Spor | `c18145fc` | 0 |
| #498 | Kausjon | `782e4577` | 0 |
| #499 | Rettssak | `ab56edb0` | 0 |
| #500 | Livsdrom | `10c1a21b` | 2 |
| #501 | Soning | `c8254c1b` | 0 |
| #502 | Svik | `84b54604` | 0 |
| #503 | Spion | `1680daf9` | 0 |
| #504 | Smitte | `6a6ea057` | 1 |
| #505 | Legebok | `0aa4a808` | 6 |
