# Håndverk og farer

Prøvd på `27877f9`. Begge funnene gjelder modulene. Jeg har ikke sett at vanlig spilling lager inngangsverdiene nedenfor.

## 1. Smia godtar en startverdi den selv senere avviser

I en tom smie er neste nummer normalt 1. Setter man det til 0 i prøven, godtar `Smie.cpp:262–268` den første lagringen. Første hakke får da nummer 0. Lagre på nytt og last. Nå svarer leseren nei fordi et redskap må ha nummer minst 1. Dette kan gjøre en skadet lagring vanskeligere å oppdage før neste lagring. Avvis `neste < 1` allerede ved første lesing. Med 1 som startverdi skal resultatet være `1 1 1`.

## 2. Understrek blir til mellomrom i navn

På minnesteinen og i listen over fiender blir `A_B` til `A B`. Spilleren vil i så fall se et annet navn etter lasting. Det er uavklart om navneutvalget tillater understrek. `Krigsfolk.cpp:228,243` og `Hevn.cpp:135,146` bruker samme tegn både som en del av navnet og som erstatning for mellomrom. Bruk lengde og tegn som i Smie ved neste endring av lagringsformatet, med egen leser for eldre data.

## Gjenta fra rota

Prøven skriver `1 0 0`, så `A B` to ganger. De siste kontrollene prøver 120 vinterkvelder uten ulvefare og at bare gods som angriperen tar ut av kartet teller som stjålet. Begge besto. Slagprøven kontrollerer bare opptellingen i Resultat.

```bash
d=$(mktemp -d)
k=Source/Gardsspill/Kjerne
cat > "$d/prov.cpp" <<'CPP'
#include "Smie.h"
#include "Ulv.h"
#include "Herjing.h"
#include "Hevn.h"
#include "Krigsfolk.h"
#include <cassert>
#include <iostream>
#include <sstream>
using namespace gard;
int main(){
  smie::Smie s, kopi;
  s.neste=0;
  std::stringstream a; Skriv(a,s);
  std::cout << Les(a,kopi) << ' ';
  Bestill(kopi,{smie::Bestilling::Smi,smie::Slag::Hakke});
  auto u=Smi(kopi,{1,"Ada",5000},0,{5,1,5,0},1,42);
  std::stringstream b; Skriv(b,kopi);
  std::cout << u.redskap << ' ' << Les(b,s) << '\n';
  krigsfolk::Krigsfolk k,l; k.stein.push_back({"A_B",1,1});
  std::stringstream c; Skriv(c,k); assert(Les(c,l));
  std::cout << l.stein.at(0).navn << '\n';
  hevn::Hevner h,j;
  h.folk[1].fiender.push_back({{1,2},1,"A_B",60,"Ada",60,1});
  std::stringstream d; Skriv(d,h); assert(Les(d,j));
  std::cout << j.folk.at(1).fiender.at(0).navn << '\n';
  ulv::Ulvene flokk;
  for(int dag=1;dag<=120;++dag) assert(!Kommer(flokk,{dag,true,100,0},dag));
  auto slag=herjing::NyttSlag(20,20,42);
  herjing::Kar fiende; fiende.angriper=true; fiende.gods[0]=8;
  slag.folk.push_back(fiende); slag.folk.push_back({});
  assert(Resultat(slag).stjaalet[0]==0);
  slag.folk[0].stand=herjing::Stand::Ute;
  assert(Resultat(slag).stjaalet[0]==8);
}
CPP
timeout 50s nice -n 19 g++ -std=c++20 -O0 -I"$k" "$d/prov.cpp" "$k"/{Smie,Ulv,Herjing,Hevn,Krigsfolk,Person,Familie}.cpp -o "$d/prov" && timeout 5s nice -n 19 "$d/prov"
```

Lokalt brukte jeg Clang 20 med ferdige objektfiler fra samme kildekode på Windows. Bash-kommandoen viser en tilsvarende bygging fra kildefilene.
