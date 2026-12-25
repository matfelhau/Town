#pragma once
// Folk oppgraderer veiene sine selv: en sti som er mye brukt, blir grusvei, og en grusvei som er mye brukt, blir steinvei. I en by blir de travleste steinveiene brolagte gater, og plassen rundt bålet får et torg. Koblingen til bygda står i Veivekst.cpp.
// Spilleren kan fortsatt bestille en steinvei selv, og angre det folk har bestemt. En vei går aldri ned et trinn.
#include "Bytrinn.h"
#include "Sti.h"
#include "Veinett.h"
#include <cstdlib>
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
	int naer;                                    // så langt fra bålet det kan være, eller 0 for hvor som helst
	bool bred;                                   // to ruter bred der det er plass, og helt inn til husene
	const char* nytt;                            // beskjeden den første gangen. Spilleren ser den
};
// Det gjeveste først. Tallene kan endres fritt, og ingenting annet kjenner dem
inline constexpr Trinn TRINN[] = {
	{veinett::Slag::Gate, 20, bytrinn::Trinn::By, 40, 120, 18, true, "People are turning their busiest road into a paved street"},
	{veinett::Slag::Vei, 16, bytrinn::Trinn::Landsby, 16, 60, 0, false, "People are paving their busiest road with stone"},
	{veinett::Slag::Grus, 8, bytrinn::Trinn::Leir, 8, 30, 0, false, "People are laying gravel on their busiest path"},
};
// Torget: brostein rundt bålet, lagt før gatene og på de samme vilkårene som TRINN[0]. Det er en oval, og der det står hus litt lenger ute, går det helt inn til veggene, så formen følger husene. Midten er plassen byen alt har, se FPlassbilde
constexpr int TORG_B = 6, TORG_H = 4;            // ruter ut til hver side av bålet, der det er åpent
constexpr int TORG_LANGT_B = 10, TORG_LANGT_H = 7; // så langt ut det kan gå mot et hus
constexpr int PLASS_B = 4, PLASS_H = 3;          // plassen i midten, der det ikke trengs stein
constexpr int GLIPE = 2;                         // er det så få ruter eller færre mellom en gate og et hus, brolegges de også. Det samme gjelder torget
constexpr const char* TORGNYTT = "People are paving a town square around the fire";
constexpr bool Oval(int dx, int dy, int b, int h) { return dx * dx * h * h + dy * dy * b * b < b * b * h * h; }
struct Tilstand
{
	sti::Kart trafikk;                           // hvor mange som går på veiene om dagen, regnet som slitasjen i Sti.h
	int neste = 0;                               // den første dagen de kan velge igjen
	bool Tom() const { return !trafikk.Antall() && !neste; }
};
void Skriv(std::ostream& ut, const Tilstand& t);
bool Les(std::istream& inn, Tilstand& t);
}
