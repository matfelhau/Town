#include "Selvstyre.h"

#include <istream>
#include <ostream>

namespace gard::selvstyre
{
struct Rad { const char *navn, *hva; Nivaa fra; }; // folkene bestemmer fra og med dette nivået
constexpr Rad RADER[OMRAADER] = {
	{"Needs", "Eating, sleeping, washing", Nivaa::Lite},
	{"Friends and family", "Friends, couples, children", Nivaa::Vanlig},
	{"Jobs", "Who does what", Nivaa::Mye},
	{"Building", "What to build, and where", Nivaa::Mye},
	{"Food and supplies", "Rations, fields, firewood", Nivaa::Mye},
	{"Trade", "What to swap with other towns", Nivaa::Film},
	{"Defence and war", "Guards, war and peace", Nivaa::Vanlig},
	{"Exploring", "Where to go next", Nivaa::Film},
};
constexpr const char* NIVAAER[int(Nivaa::Antall)][2] = {
	{"Off", "You decide everything, even when folk eat and sleep"},
	{"Low", "Folk look after themselves. You decide the rest"},
	{"Normal", "Folk live their own lives. You run the town"},
	{"High", "Folk run the town. You trade and explore"},
	{"Film", "Folk decide everything. Sit back and watch"},
	{"Custom", "Your own mix. Pick who decides, one by one"},
};

Valg Oppsett(Nivaa n)
{
	if (n < Nivaa::Av || n >= Nivaa::Eget) n = Nivaa::Vanlig;
	Valg v{}; for (int i = 0; i < OMRAADER; ++i) v[size_t(i)] = n >= RADER[i].fra; return v;
}

Nivaa Nivaaet(const Valg& v) { for (int n = 0; n < int(Nivaa::Eget); ++n) if (Oppsett(Nivaa(n)) == v) return Nivaa(n); return Nivaa::Eget; }
const char* Raad(const Valg& v, int folk) { return !v[size_t(Omraade::Behov)] && folk >= MANGE ? "That is a lot of folk to feed. Try Low" : nullptr; }

const char* Navn(Omraade o) { return RADER[int(o)].navn; }
const char* Hva(Omraade o) { return RADER[int(o)].hva; }
const char* Navn(Nivaa n) { return NIVAAER[int(n)][0]; }
const char* Hva(Nivaa n) { return NIVAAER[int(n)][1]; }

void Skriv(std::ostream& o, const Valg& v) { o << OMRAADER; for (const bool b : v) o << ' ' << int(b); }
bool Les(std::istream& i, Valg& v)
{
	int n = 0; if (!(i >> n) || n < 1 || n > OMRAADER) return false;
	v = Vanlig(); for (int k = 0; k < n; ++k) { int b = 0; if (!(i >> b) || b < 0 || b > 1) return false; v[size_t(k)] = b != 0; }
	return true;
}
}
