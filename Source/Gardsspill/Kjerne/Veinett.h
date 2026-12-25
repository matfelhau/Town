#pragma once
// Steinveier og bruer: hva som er lagt, hva som er bestilt, og hva det koster. Kjenner ikke bygda. Koblingen står i Veiarbeid.cpp.
// Rutene regnes fra HjorneX og HjorneY, som i Sti.h. Det som er lagt, slites ikke og tas ikke bort.
#include "Vare.h"
#include <iosfwd>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace gard::veinett
{
constexpr int VERSJON = 1, MAKS_RUTER = 20000, MAKS_BESTILT = 400;
constexpr int MAKS_BRU = 9;                      // ruter vann ei bru kan gå over
constexpr int MAKS_FORSLAG = 24;                 // ruter i ett forslag til en vei
constexpr int MIN_FORSLAG = 4;                   // kortere veier er ikke verdt det
constexpr int MIN_OMVEI = 60;                    // så mye kortere må veien bli før noen ønsker seg ei bru. Ett skritt er 5
constexpr int INGEN_VEI = 400;                   // det ei bru er verdt når den andre siden ikke kan nås i det hele tatt
constexpr int LETER = 40;                        // så langt fra bålet det letes etter steder for ei bru
constexpr int RETT = 5, SKRAA = 7, SPARER = 1;   // prisen for et skritt når noen velger vei, og det et skritt på vei sparer, både i pris og i tikk

enum class Slag : int { Vei, Bru, Grus, Gate, Antall }; // tallene står i lagringen. Et nytt slag kommer sist, og under 8, se NED i Veinett.cpp
struct Pris { Vare vare; int antall, arbeid, spart; };  // for én rute. arbeid er i samme mål som i Tall.h: 100 er ett tikk for en vanlig voksen. spart er hundredels tikk et skritt går fortere
inline constexpr Pris priser[] = {{STEIN, 3, 24000, 100}, {VED, 4, 30000, 100}, {STEIN, 1, 9000, 50}, {STEIN, 4, 32000, 100}}; // målt: billigere veier tar nesten ikke av den ledige tiden, og dyrere gir færre ruter uten å gi mer arbeid
constexpr const Pris& Koster(Slag s) { return priser[size_t(s)]; }
constexpr int Rang(Slag s) { return s == Slag::Grus ? 0 : s == Slag::Vei ? 1 : s == Slag::Gate ? 2 : 3; } // det med høyere rang kan legges over det med lavere. Ei bru blir aldri noe annet

using Rute = std::pair<int, int>;
struct Post { Slag slag = Slag::Vei; int igjen = 0; bool ned = false; bool operator==(const Post&) const = default; }; // igjen er arbeidet som gjenstår. ned er sann for ei bru som går nord og sør, så to bruer ved siden av hverandre ikke blandes

struct Nett
{
	std::map<Rute, Slag> lagt;
	std::map<Rute, Post> bestilt;
	bool Tom() const { return lagt.empty() && bestilt.empty(); }
	bool Bestill(Rute r, Slag s, bool ned = false); // false når det alt er noe der, eller når listen er full. En grusvei kan bli steinvei, og begge kan bli gate
	bool Kan(Rute r, Slag s) const { const auto i = lagt.find(r); return !bestilt.count(r) && (i == lagt.end() || (s != Slag::Bru && Rang(i->second) < Rang(s))); }
	int Angre(Rute r);                           // ruten, og for ei bru alt av den som ikke er lagt. Gir antallet
	void Ferdig(Rute r);                         // det som var bestilt her, er lagt
	bool operator==(const Nett&) const = default;
};
void Skriv(std::ostream& ut, const Nett& n);
bool Les(std::istream& inn, Nett& n);

// Hvor en vei trengs mest: én rute bred, langs den mest slitte stien, og helst videre fra en vei som finnes. slitt er rutene det kan legges på, fra 1 til MEST_SLITT.
// vei er det som er lagt eller bestilt. Rutene står i den rekkefølgen man går. Tom når ingen er lang nok
constexpr int MEST_SLITT = 3;
std::vector<Rute> Forslag(const std::map<Rute, int>& slitt, const std::set<Rute>& vei);
}
