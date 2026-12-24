# C83 · Tre feil i skole og innflytelse

Jeg sammenliknet `1649790` med samlegrenen for 0.9. Funnene er prøvd på `0091a61`, `ac0d9eb` og `dd0f2bf`. På den siste følger elevens alder grensen `skole::SKOLE_FRA` i `Skole.h`. Linjene under gjelder `Source/Gardsspill/Kjerne` på `ac0d9eb`. Ingen regler er endret i pull requesten.

## Kjør prøvene

```bash
g++ -std=c++20 -O2 -pthread Tester/feiljakt_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/feiljakt
/tmp/feiljakt
/tmp/feiljakt krav
```

Vanlig kjøring skriver «KJENT FEIL» så lenge feilen finnes. Den feiler hvis oppsettet, vareregnskapet eller lasting svikter. Med `krav` gir også kjente feil utgangskode 1. Etter rettelse skal begge kjøringer gi 0. Alle tre prøvene bruker frø 1. Diffene er korte utdrag fra forslagene jeg prøvde i en kopi.

## 1. En elev får ingen plass på skolekortet · #337

`ToKlasser` setter opp to skoler i en ny dal. Gi dem hver sin lærer og send ni barn som akkurat har nådd skolealderen på skolen. Velg læreren fra den minste klassen til den største. Da går elevtallene fra 8 og 1 til **9 og 0**. Skolekortet har bare åtte elevplasser.

`Skoledag.cpp` linje 37–38 knytter alle elever av den gamle læreren til den nye uten å telle elevene som allerede følger med. `Skole.h` linje 14 setter grensen til åtte. Avvis byttet før noen mister jobben når klassene ikke får plass. I kopien beholdt skolene 8 og 1.

```diff
+	if (f->jobb == Jobb::Laerer && f->hytte != id && Elever(f->hytte).size() + Elever(id).size() > skole::PLASSER) return false;
```

## 2. Barnet venter på en død lærer · #338

`NyLaerer` gir én skole en lærer og ett barn. La læreren dø, velg en ny voksen og be barnet gå på skole på nytt samme dag. Begge valgene godtas. Likevel er det **null elever** hos den nye læreren. Barnet peker fortsatt på den døde. Det får ikke undervisning hos den nye læreren selv om det er ledig plass.

`Skoledag.cpp` linje 148 godtar barnets gamle plan bare fordi den gjelder skole. Når barnet skal gå dit, finner `VelgSkole` ingen lærer. Sjekk at læreren fortsatt finnes og har skolen før den gamle planen beholdes. Ellers kan det vanlige søket velge en ledig plass. I kopien kom eleven til den nye læreren med en gang.

```diff
-	if (d.gjor == skole::Gjor::Skole) { d.hvorfor = p.hvorfor; return true; }
+	const Folk* l0 = Finn(d.hos);
+	if (d.gjor == skole::Gjor::Skole && l0 && l0->jobb == Jobb::Laerer && l0->hytte >= 0) { d.hvorfor = p.hvorfor; return true; }
```

## 3. Dødsfall første døgn gir likevel innflytelse · #339

`EtterDodsfall` starter `Juks::Oppsett::Stor` i liten dal. La den første voksne dø av et angrep ett tikk før første morgen. Spilleren får **ett poeng** med en ny grav. Gjør det samme ett døgn senere i en ny bygd, og spilleren får null. Begge utfallene gjentok seg på frø 1–6.

`Aand.h` linje 23 begynner med −1 graver som tegn på at ingen telling er gjort. `Aand.cpp` linje 76 setter da antall døde til null, selv om noen nettopp ble gravlagt. `Innflytelse.cpp` linje 17 sjekker bare om noen døde. Se etter en fersk grav også første gang, slik at gamle graver fra tidligere utgaver alene ikke stopper opptjening. I kopien ga begge døgn null. Eldre lagringer med forsinket funn av savnede er ikke prøvd.

```diff
-	d.dode = aand.graver < 0 ? 0 : n - aand.graver;
+	d.dode = aand.graver < 0 ? int(n && graver.back().dag >= d.dag - 1) : n - aand.graver;
```

## Hva jeg ellers prøvde

På `0091a61` brukte jeg en midlertidig prøve med `Juks::Lag`, stort oppsett og `std::mt19937` med samme frø som dalen. Jeg blandet avreise, dødsfall, sår, feber, drapsforsøk, ulver, nye voksne og barn, kål, angrepsforsøk og partnervalg. Noen valg avvises naturlig, blant annet når det mangler en naboby.

- Frø 1–30 i liten dal, 30 valg per frø og 0–1 999 tikk mellom valg. Før start og etter hvert valg og tidssteg sjekket jeg alle varer med `Juks::Avvik` og at lagring, lasting og ny lagring ga samme tekst.
- Frø 1–12 i en verden med ramme 7, 18 valg per frø. I tillegg kjørte jeg original og lastet kopi 111 tikk videre etter hver kontroll og sammenliknet lagringene.

Ingen avvik i de to seriene. De dekker ikke alle tilstander i krig, handel eller ferder. På `ac0d9eb` med forslagene i en separat kopi besto også `aand_test` med 389 669 sjekker og `skoledag_test` med 6 950. Jeg kjørte Clang med C++20 og `-O2` på Windows.
