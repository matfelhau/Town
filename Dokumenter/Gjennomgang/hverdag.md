# Hverdagen i bygda

Gjennomgang på samlegrenen 27877f9, med frø 1. Én kort prøve nedenfor gjenskaper alle tre funnene. Ingen spillregler er endret.

## 1. Ved matmangel om vinteren foreslår veilederen jordbruk eller tier

En dal med 5 matvarer og ingen som skaffer mat får rådet «Only 5 food left. Let someone fish or farm». Gi én person jobben som bonde, så forsvinner matrådet helt. Lageret er fortsatt like lite. Bygda teller 0 voksne i matarbeid i begge tilfeller.

[Veiledning.cpp, linje 26 og 71](../../Source/Gardsspill/Kjerne/Veiledning.cpp#L26-L72) teller både bønder og sankere om vinteren. Teksten nevner jordbruk så lenge det ligger mat igjen. [Livsgang.cpp, linje 162](../../Source/Gardsspill/Kjerne/Livsgang.cpp#L162) teller bare fiskere om vinteren. Spilleren kan følge rådet uten å få noen ny avling. Det separate rådet om kulde kan fortsatt vises.

**Forslag.** Bruk bygdas egen telling i begge matrådene. Når det er vinter og ingen fisker, foreslå fiske alene. Prøv med og uten en bonde og med både 0 og 5 matvarer.

## 2. Et toalettuhell kan skjule utmattelse

Når søvn og toalettbehov går tomme i samme tikk, får spilleren bare melding om uhellet. Etter 5 tikk står søvn fortsatt på 0, og personen har ikke lagt seg. I kontrollen med samme søvn og fullt toalettbehov utløses søvn med én gang. Etter 5 tikk har søvn steget til 2 220 av 1 000 000.

[Behov.cpp, linje 28–34](../../Source/Gardsspill/Kjerne/Behov.cpp#L28-L34) trekker fra begge behovene, men går ut av funksjonen ved uhell. Neste tikk er søvnen allerede på 0. Dermed er overgangen fra våken til utslitt borte. [Dagligliv.cpp, linje 53–60](../../Source/Gardsspill/Kjerne/Dagligliv.cpp#L53-L60) avbryter bare oppgaven og legger personen ned ved søvnhendelsen.

**Forslag.** La ett tikk melde begge hendelser. Behold virkningen på hygiene, og legg personen ned etter uhellet. Prøv at begge meldingene kommer én gang, og at søvnen stiger i neste tikk.

## 3. En avvist spiseordre fjerner en gyldig gåordre

Den første innbyggeren er mett. Personen får ordre om å gå til rute (23, 17). Ordren godtas. En påfølgende spiseordre blir avvist, men den opprinnelige gåordren er nå borte. Den som ber personen spise, må altså be vedkommende gå på nytt. Jeg fant bare dette i reglene. Jeg fant ingen knapp som gir disse to ordrene i dagens skjermkode.

[Dagligliv.cpp, linje 225–236](../../Source/Gardsspill/Kjerne/Dagligliv.cpp#L225-L236) avbryter planen før [linje 215–221](../../Source/Gardsspill/Kjerne/Dagligliv.cpp#L215-L221) sjekker om personen er sulten nok.

**Forslag.** Sjekk mettheten før den gamle planen avbrytes, slik det allerede gjøres for toalettbehovet. Prøv at en avvist ordre bevarer både forrige mål og veien dit.

## Kontroller uten funn

- **Arbeidsplass.** Sammenlignet skogtellingen for sankerhytte og skogvokterhytte på (20, 15) med en gjennomgang av alle rutene innenfor samme rekkevidde. Begge ga 10 trær. Denne kontrollen prøver hvilke ruter som blir besøkt, og bruker samme avstandsregel som spillet.
- **Husbygg.** Lagret et hus med ett arbeidspoeng igjen på et rom. Etter lasting ble rommet ferdig med det siste poenget. Et nytt rom på samme side ble avvist. Huset fikk 4 senger og brukte 15 ved per vinternatt.

## Gjenskap fra prosjektroten

Prøven setter årstid og matlager direkte for å isolere veiledningen. De 31 sekundene sendes til veilederen samlet. For å isolere utmattelse settes begge behovene rett over null. Dette viser hva som skjer når grensene treffes samtidig, ikke hvor ofte det skjer i vanlig spill.

```bash
set -eu
k=Source/Gardsspill/Kjerne
bygg=$(mktemp -d)
cat > "$bygg/hverdag.cpp" <<'CPP'
#include "Veiledning.h"
#include <iostream>
#include <sstream>
#include <cassert>
using namespace gard;
int main(){
 using O = behov::Ordre;
 using S = behov::Slag;
 for (bool bonde : {false,true}) {
  Bygd b; b.NyDal(1); b.tikk=9*DOGN;
  b.GiVarer(b.Alle(Slag::Lager).front(),KAAL,5-b.Mat());
  if (bonde) b.GiJobb(b.folk[0].id,Jobb::Dyrk);
  veiledning::Veileder v; v.Folg(b,31);
  std::cout<<"mat "<<b.Mat()<<' '<<b.Matfolk()<<' '<<(v.Naa()?v.Naa()->tekst:"-")<<"\n";
 }
 {
  Bygd b; b.NyDal(1); Folk& f=b.folk[0];
  std::cout<<"ordre "<<b.GiOrdre(f.id,O::Gaa,17*b.B+23)<<' '<<(f.ordre==O::Gaa)<<' '<<b.GiOrdre(f.id,O::Spis)<<' '<<(f.ordre==O::Gaa)<<"\n";
 }
 for (int doverdi : {1,behov::FULLT}) {
  Bygd b; b.NyDal(1); Folk& f=b.folk[0];
  f.behov.tall[int(S::Sovn)]=1; f.behov.tall[int(S::Do)]=doverdi;
  b.GiOrdre(f.id,O::Gaa,17*b.B+23);
  for(int i=0;i<5;++i)b.Tikk();
  int u=0,s=0;for(auto& h:b.hendelser){u+=h.slag==Hendelse::Uhell;s+=h.slag==Hendelse::Sovnet;}
  std::cout<<"sovn "<<u<<' '<<s<<' '<<f.behov.tall[int(S::Sovn)]<<' '<<(f.plan.gjor==Gjor::Sov)<<"\n";
 }
 {
  Bygd b; b.NyDal(1);
  for(auto s:{Slag::Sankerhytte,Slag::Skogvokterhytte}){
   int n=0;
   for(int y=0;y<b.H;++y)for(int x=0;x<b.B;++x){
    auto t=b.Paa(x,y);if(t&&t->slag==Slag::Tre&&Bygd::Rekker(s,20,15,x,y))++n;
   }
   std::cout<<"trær "<<n<<' '<<b.Skogen(s,20,15).gamle<<"\n";
   assert(n==b.Skogen(s,20,15).gamle);
  }
 }
 {
  using namespace husbygg; Hus h;assert(Start(h,Del::RomHoyre));
  int n=h.igjen;assert(!Bygg(h,n-1,1));
  std::stringstream fil;Skriv(fil,h);Hus k;assert(Les(fil,k)&&k.igjen==1);
  assert(Bygg(k,1,2)&&!Start(k,Del::RomHoyre)&&Senger(k)==4&&VedPerNatt(k)==15);
  std::cout<<"hus ok\n";
 }
}
CPP
timeout 600s nice -n 15 g++ -std=c++20 -O2 -pthread -I"$k" "$bygg/hverdag.cpp" "$k"/*.cpp -o "$bygg/hverdag"
timeout 8s nice -n 15 "$bygg/hverdag"
```

Målt med Clang på Windows og gjenbruk av ferdige kjernefiler. I matlinjene står lager, antall matarbeidere og tipset. Ordrelinjen viser om gåordren ble godtatt, om den er aktiv, om spiseordren ble godtatt og om gåordren fortsatt er aktiv. Søvnlinjene viser antall uhell, antall søvnhendelser, søvnverdi og om personen sover.

```text
mat 5 0 Only 5 food left. Let someone fish or farm
mat 5 0 -
ordre 1 1 0 0
sovn 1 0 0 0
sovn 0 1 2220 1
trær 10 10
trær 10 10
hus ok
```
