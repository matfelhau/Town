# C82 · Hva skjer med maten mens husene bygges?

Med fire sengeplasser som mål og en spiller som holder folk i byggearbeid til siste hus står, gikk **69 av 240** tomme for mat på `539ee93` og **90 av 240** på `dece754`. Økningen kommer ved `17a4a08`. To nye småhus binder folk lenger, og fisket kommer for sent. Med gammel arbeidstid per hus falt 90 til **66**. Med minst én av fire på fiske falt 90 til **49**. Oppveksten ga ingen endring.

**Avgrensning.** Jeg fant verken valgsekvensen, frølisten eller definisjonen av «tom» bak 25 og 148 i oppgaven, kildekoden eller kommentarene på PR 145. Jeg kan derfor ikke tilskrive hele den meldte økningen på 123 bygder denne mekanismen. Her er en ny, parvis måling. Tom betyr at `Mat() == 0` etter minst ett tikk. Det teller kål, fisk og bær på lager (`Bygd.h:191`, `Bygd.cpp:109` på `dece754`). Kveld krever null ved døgnslutt. Sult krever at minst én faktisk fikk `sultet > 0` (`Bygd.cpp:892`). Ingen av de 240 bygdene ble folketomme på noen av endepunktene, verken med byggeplanen eller med helt tilfeldige jobber.

## Hvor i historikken?

Grenene skiller lag ved `29b3b49`. Jeg delte søket ved flettingene, sammenliknet `866876f` med den andre forelderen `27298f4` og snevret inn til `17a4a08` og den direkte forelderen. Radene er kontrollpunkter på flere grener. Hver rad gjelder 240 nye daler spilt i tre år (36 døgn).

| Commit | Hva som sammenliknes | Hus | Tom | Kveld | Sult | Siste hus ferdig, snittdag |
|---|---|---:|---:|---:|---:|---:|
| `539ee93` | Gammelt endepunkt | 1 | 69 | 63 | 59 | 1,71 |
| `29b3b49` | Felles grunnlag | 1 | 69 | 63 | 59 | 1,71 |
| `27298f4` | Før fletting med hus | 1 | 69 | 63 | 59 | 1,71 |
| `866876f` | Med hus | 2 | 92 | 86 | 79 | 2,68 |
| `a0e217f` | Rett før tilkobling | 1 | 69 | 63 | 59 | 1,71 |
| `17a4a08` | Husutbygging koblet inn | 2 | 92 | 86 | 79 | 2,68 |
| `6dea4df` | Etter fletting med livsløp og rasjoner | 2 | 90 | 85 | 79 | 2,69 |
| `6ccb419` | Før lengre oppvekst | 2 | 90 | 85 | 79 | 2,69 |
| `dece754` | Lengre oppvekst | 2 | 90 | 85 | 79 | 2,69 |

Mellom endepunktene fikk 26 nye frø tomt lager og fem slapp. Alle 26 fikk endret ferdigdag. På dag 1 var 120 bygder ferdige før og sju etter. På dag 2 gikk henholdsvis 28 og 50 tomme for første gang. Alle første tilfeller kom innen dag 12. I den nye varianten så jeg ingen barn de første tolv dagene. Aldersgrensen flyttes fra 12 til 24 dager i `Familie.h:10`. Resultatfilene før og etter den endringen var byte for byte like for alle 240 frø gjennom tre år.

## Hva utløser forskjellen?

I `539ee93`, `Kjerne/Tall.h:42–45`, gir ett hus fire senger for 16 ved, 6 stein og 80 000 arbeid. Fra `17a4a08` bruker `Kjerne/Bygd.cpp:21–22` tallene i `Husbygg.h:15,20`. To småhus gir fire senger for 60 ved, 20 stein og 400 000 arbeid. Spilleren velger to småhus og venter med å flytte hogger og gruvearbeider til fiske. Spillet pålegger ingen slik venting.

Jeg endret bare pris eller arbeid i midlertidige kopier av `dece754`. Samme valg og frø, første 12 døgn. For gammel pris byttet jeg `husbygg::HUS_VED` og `husbygg::HUS_STEIN` til tilsvarende `tall::` i `Bygd.cpp`. For gammelt arbeid gjorde jeg det samme med `husbygg::ARBEID_HUS`.

| Småhus | Ved og stein per hus | Arbeid per hus | Tom | Sult | Ferdigdag |
|---:|---:|---:|---:|---:|---:|
| 2 | 30 og 10 | 200 000 | 90 | 79 | 2,69 |
| 2 | 16 og 6 | 200 000 | 85 | 75 | 2,48 |
| 2 | 30 og 10 | 80 000 | 66 | 57 | 1,71 |
| 2 | 16 og 6 | 80 000 | 67 | 58 | 1,71 |
| 1 | 30 og 10 | 200 000 | 66 | 58 | 1,71 |
| 1 | 16 og 6 | 80 000 | 69 | 60 | 1,71 |

Ett nytt hus gir bare to senger. For å holde både sengetall og pris fast prøvde jeg derfor også to uendrede nye hus og lot jobbene skifte dagen etter at det gamle huset ble ferdig på samme frø. Da gikk **63** tomme (28 reddet, ett nytt tilfelle), og 54 opplevde sult. Ved slutten av dag 2 hadde 109 bygder ennå ikke fått fisk, mot 171 uten dette grepet. 20 bygder hadde fortsatt uferdige hus dag 12. Dette isolerer virkningen av jobbskiftet, men er en dårlig byggeplan.

På **frø 2** hadde begge 10 mat etter første dag. Før var huset ferdig, to fisket dag 2, fangsten ble 28 og lageret endte på 22. Etterpå jobbet to med ved og to i gruva dag 2. Lageret gikk i null, noen sultet, siste hus sto dag 4 og første fisk kom dag 5. Med minst en firedel på fiske lå det 24 mat på lager etter dag 2.

## Hva kan spilleren gjøre?

| Valg i tre år | Tom før → etter | Sult før → etter |
|---|---:|---:|
| Alle jobber trekkes uniformt hver dag | 96 → 97 | 82 → 86 |
| Bygg først, 25 % sjanse for nytt trekk per voksen og dag | 69 → 90 | 59 → 79 |
| Samme spiller, minst en firedel fisker | 53 → 49 | 52 → 46 |

På `dece754` fikk alle 49 som gikk tomme med fiskekrav, `Grunn::IngenVann` senest samme dag. Fiske trenger en ledig, tilgjengelig strandrute (`Bygd.cpp:481–502`). Jeg ryddet derfor bare trærne som `Provespiller::Vei` pekte ut før første tikk, uten tidskostnad. Det berørte 125 kart. Over 12 dager gikk **48** tomme med ryddet vei alene og **0** med både vei og fiskekrav. Tilsvarende sulttall var 38 og 0. På frø 8 ga fiskekrav alene null fisk innen dag 2, med ryddet vei 34. Gratis rydding er en kontroll, og sier ikke hvor raskt en vanlig hogger klarer det.

**Forslag.** Vis om fiskeren når vann før spilleren bestiller hus nummer to. Ved stengt vei, pek ut første tre som må hogges. La prøvespilleren sikre én aktiv fisker per fire voksne og fortsette å bygge med resten. Mål sult og ferdigdag med vanlig hogst før huspris eller oppvekst justeres.

## Gjenta

Jeg brukte Clang 20 med C++20 og `-O2` på Windows. Her er tilsvarende kommandoer i Bash fra repoet med begge revisjonene hentet. Bruk husantallet fra tabellen for andre revisjoner. Trekkene kommer fra prøven, og spillet bruker sin vanlige tilfeldighetskilde.

```bash
d=$(mktemp -d)
k=Source/Gardsspill/Kjerne
awk '/^```cpp/{p=1;next} /^```/{p=0} p' Dokumenter/Gjennomgang/tomme-bygder.md > "$d/prov.cpp"
for c in 539ee93 dece754; do
  mkdir "$d/$c"
  git archive "$c" "$k" | tar -x -C "$d/$c"
  src="$d/$c/$k"
  clang++ -std=c++20 -O2 -pthread -I "$src" "$d/prov.cpp" "$src"/*.cpp -o "$d/$c/spill"
  h=1
  if [ "$c" = dece754 ]; then h=2; fi
  for v in 0 1; do "$d/$c/spill" "$h" "$v" 36 > "$d/$c-$v.csv"; done
done
for v in 2 3; do "$d/dece754/spill" 2 "$v" 12 > "$d/vei-$v.csv"; done
tail -n +2 "$d/539ee93-0.csv" | cut -d, -f4 | "$d/dece754/spill" 2 4 12 > "$d/skifte.csv"
for f in "$d"/*.csv; do
  awk -F, 'NR>1{t+=($2>0); k+=($12>0); s+=($3>0)} END{print FILENAME,NR-1,t,k,s}' "$f"
done
```

For helt tilfeldige jobber, bytt `u<25` til `u<100` og bygg på nytt. Fjerde argument velger ett frø og skriver dag, mat, samlet fisk og kål, første tomdag, første sultdag, ferdigdag og første dag uten vei til vann. Null i en dagkolonne betyr at hendelsen uteble.

```cpp
#include "Bygd.h"
#if __has_include("Provespiller.h")
#include "Provespiller.h"
#endif
#include "Juks.h"
#include <cstdio>
#include <random>
#include <thread>
#include <atomic>
#include <cstdlib>
using namespace gard;
int slutt[241]{};
struct Rad { int kveld=0,tomt=0,tom=0,sult=0,hjem=0,stengt=0,fisk=0,uten=0,barn=0,traer=0,ved=0,stein=0; };
Rad spill(int fro,int hus,int vern,int dager,int vis){
 Bygd g; g.NyDal(fro); std::mt19937 r(fro); Rad a;
 auto bygg=[&](Slag s){
  for(int y=12;y<=22;++y)for(int x=17;x<=25;++x)if(g.Bygg(s,x,y)>=0)return;
  std::abort();
 };
 for(int i=0;i<hus;++i)bygg(Slag::Hus);
 for(int i=0;i<6;++i)bygg(Slag::Aaker);
#if __has_include("Provespiller.h")
 if(vern&2)for(;;){
  int x,y,id=Provespiller::Vei(g,x,y); if(id<0)break;
  const auto t=g.ting.at(id); if(!Juks::Rydd(g,t.x,t.y))std::abort(); ++a.traer;
 }
#else
 if(vern&2)std::abort();
#endif
 int p[]={0,1,2,3};
 for(int i=3;i>0;--i)std::swap(p[i],p[r()%(i+1)]);
 for(int d=1;d<=dager;++d){
  bool b=slutt[fro]?d<=slutt[fro]:!g.Alle(Slag::Tomt).empty();
  Jobb rolle[]={b?Jobb::Hogg:Jobb::Fiske,b?Jobb::Gruve:Jobb::Fiske,
   b?Jobb::Bygg:Jobb::Hogg,g.Tid()==Aarstid::Vinter?Jobb::Fiske:Jobb::Dyrk};
  Jobb valg[]={Jobb::Hogg,Jobb::Gruve,Jobb::Bygg,Jobb::Dyrk,Jobb::Fiske};
  std::vector<Jobb> jobb;int n=0;
  for(const auto& f:g.folk)if(!f.barn){
   int i=int(jobb.size()),u=r()%100;
   Jobb j=u<25?valg[u%5]:i<4?rolle[p[i]]:Jobb::Fiske;
   jobb.push_back(j);n+=j==Jobb::Fiske;
  }
  if(vern&1)for(auto& j:jobb)if(4*n<int(jobb.size())&&j!=Jobb::Fiske){j=Jobb::Fiske;++n;}
  int i=0;for(auto& f:g.folk)if(!f.barn){auto j=jobb[i++];if(f.jobb!=j)g.GiJobb(f.id,j);}
  for(int k=0;k<DOGN;++k){
   g.Tikk();
   if(!a.tomt&&g.folk.empty())a.tomt=d;
   if(!a.tom&&!g.Mat())a.tom=d;
   if(!a.hjem&&g.Alle(Slag::Tomt).empty())a.hjem=d;
   for(auto& f:g.folk){
    if(!a.sult&&f.sultet)a.sult=d;
    if(!a.stengt&&f.jobb==Jobb::Fiske&&f.grunn==Grunn::IngenVann)a.stengt=d;
    if(!a.barn&&f.barn)a.barn=d;
   }
  }
  if(!a.kveld&&!g.Mat())a.kveld=d;
  if(d==2){a.fisk=g.laget[FISK];a.uten=n==0;a.ved=g.laget[VED];a.stein=g.laget[STEIN];}
  if(vis)printf("%d %d %lld %lld %d %d %d %d\n",d,g.Mat(),g.laget[FISK],g.laget[KAAL],a.tom,a.sult,a.hjem,a.stengt);
  g.hendelser.clear();
 }
 return a;
}
int main(int argc,char**argv){
 int hus=atoi(argv[1]),vern=atoi(argv[2]),dager=atoi(argv[3]),vis=argc>4?atoi(argv[4]):0;
 if(vern&4)for(int f=1;f<=240;++f)if(scanf("%d",&slutt[f])!=1)return 2;
 std::atomic<int> neste=1;Rad r[241];std::vector<std::thread> t;
 for(int i=0;i<6;++i)t.emplace_back([&]{for(int f;(f=neste++)<=240;)if(!vis||vis==f)r[f]=spill(f,hus,vern,dager,vis);});
 for(auto& x:t)x.join();
 puts("fro,tom,sult,hus,stengt,fisk,uten,barn,traer,ved,stein,kveld,folketom");
 for(int f=1;f<=240;++f)if(!vis||vis==f){auto a=r[f];printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",f,a.tom,a.sult,a.hjem,a.stengt,a.fisk,a.uten,a.barn,a.traer,a.ved,a.stein,a.kveld,a.tomt);}
}
```
