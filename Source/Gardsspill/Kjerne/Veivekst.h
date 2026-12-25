#pragma once
// Folk oppgraderer veiene sine selv: en sti som er mye brukt, blir grusvei, og en grusvei som er mye brukt, blir steinvei. Koblingen til bygda står i Veivekst.cpp.
// Spilleren kan fortsatt bestille en steinvei selv, og angre det folk har bestemt. En vei går aldri ned et trinn.
#include "Bytrinn.h"
#include "Sti.h"
#include "Veinett.h"
#include <iosfwd>

namespace gard::veivekst
{
constexpr int VERSJON = 1;
constexpr int PAUSE = 2;                         // dager fra de er ferdige med en strekning til de kan velge den neste
constexpr int MATDAGER = 3;                      // mat på lageret for så mange dager, ellers har de annet å tenke på
constexpr int NEI = 12;                          // dager de lar være når spilleren har angret noe
struct Trinn
{
	veinett::Slag slag;                          // det det blir
	int skritt;                                  // så mange går der om dagen, minst
	bytrinn::Trinn by; int folk;                 // bygda må ha kommet så langt, og være så mange
	int spar;                                    // stein som skal ligge igjen på lageret, i tillegg til det byggeplassene mangler
	const char* nytt;                            // beskjeden den første gangen. Spilleren ser den
};
// Det gjeveste først. Tallene kan endres fritt, og ingenting annet kjenner dem
inline constexpr Trinn TRINN[] = {
	{veinett::Slag::Vei, 16, bytrinn::Trinn::Landsby, 16, 60, "People are paving their busiest road with stone"},
	{veinett::Slag::Grus, 8, bytrinn::Trinn::Leir, 8, 30, "People are laying gravel on their busiest path"},
};
struct Tilstand
{
	sti::Kart trafikk;                           // hvor mange som går på veiene om dagen, regnet som slitasjen i Sti.h
	int neste = 0;                               // den første dagen de kan velge igjen
	bool Tom() const { return !trafikk.Antall() && !neste; }
};
void Skriv(std::ostream& ut, const Tilstand& t);
bool Les(std::istream& inn, Tilstand& t);
}
