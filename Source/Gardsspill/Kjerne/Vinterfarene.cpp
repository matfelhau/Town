// Rotter, storm og brann i bygda. Reglene står i Vinterfare.h
#include "Bygd.h"

#include <algorithm>

namespace gard
{
using Fare = vinterfare::Slag;

// Alt trekkes den siste høstdagen, så det kan varsles før vinteren begynner
void Bygd::Faremorgen()
{
	if (DagerTilVinter() == 1 && Aar() >= vinterfare::TIDLIGST) vinterfare::Trekk(farer, Dag() + 1, Vinterdager(), int(vanskelighet), Kast());
	for (const Fare s : {Fare::Rotter, Fare::Storm}) if (vinterfare::Varsles(farer, s, Dag())) Si(Hendelse::Varsel, vinterfare::Varselet(s, int(vanskelighet)), nullptr);
	if (vinterfare::Naa(farer, Fare::Storm, Dag())) for (Folk& f : folk) if (f.plan.gjor == Gjor::Arbeid && Utearbeid(f.plan.jobb)) Avbryt(f, false);
	if (vinterfare::Naa(farer, Fare::Storm, Dag() - 1) && !Storm()) Si(Hendelse::Nytt, vinterfare::Etter(Fare::Storm, 0, 0, false), nullptr);
	if (!vinterfare::Tom(farer) && Tid() != Aarstid::Vinter && DagerTilVinter() != 1) farer = {};
}

bool Bygd::Storm() const { return vinterfare::Naa(farer, Fare::Storm, Dag()); }
bool Bygd::Utearbeid(Jobb j) { return j == Jobb::Hogg || j == Jobb::Gruve || j == Jobb::Fiske || j == Jobb::Dyrk || j == Jobb::Bygg || j == Jobb::Sank || j == Jobb::Skog || j == Jobb::Utforsk; }

int Bygd::Farehjelp(Fare s) const
{
	int n = 0; for (const Folk& f : folk) n += !f.barn && !Sengeliggende(f) && (f.jobb == Jobb::Baer || (s == Fare::Brann && f.jobb == Jobb::Vakt)); return n;
}

int Bygd::Brannlager() const
{
	int best = -1, mest = -1; for (int id : Alle(Slag::Lager)) { const Ting& l = ting.at(id); if (const int n = l.varer[KAAL] + l.varer[FISK] + l.varer[BAER] + l.varer[VED]; n > mest) { mest = n; best = id; } } return best;
}

void Bygd::Faretikk()
{
	const int t = tikk % DOGN; if ((t != vinterfare::ROYK && t != vinterfare::SKJER) || vinterfare::Tom(farer)) return;
	// Uten lager faller dagens brann bort. Et lager bygd etter varseltiden skal ikke brenne uvarslet.
	if (vinterfare::Naa(farer, Fare::Brann, Dag()) && Alle(Slag::Lager).empty()) farer.f[int(Fare::Brann)] = {};
	if (t == vinterfare::ROYK) { if (vinterfare::Varsles(farer, Fare::Brann, Dag())) Si(Hendelse::Varsel, vinterfare::Varselet(Fare::Brann, int(vanskelighet)), nullptr); return; }
	const bool brenner = vinterfare::Naa(farer, Fare::Brann, Dag()); // røyken jager rottene den natten. Kom begge samtidig, tok de fire femdeler av maten midt på vinteren
	for (const Fare s : {Fare::Rotter, Fare::Brann}) if (vinterfare::Naa(farer, s, Dag()) && !(brenner && s == Fare::Rotter))
	{
		const int hjelp = Farehjelp(s), tap = vinterfare::Tap(s, int(vanskelighet), hjelp, int(folk.size())); int mat = 0, ved = 0;
		const auto ta = [&](Ting& l, int v) { const int n = l.varer[v] * tap / 100; l.varer[v] -= n; brukt[v] += n; teller.tapt[v] += n; (v == VED ? ved : mat) += n; };
		std::vector<int> lagre = Alle(Slag::Lager);
		if (s == Fare::Brann && !lagre.empty()) lagre.assign(1, Brannlager());
		for (int id : lagre) for (int v : {int(KAAL), int(FISK), int(BAER), int(VED)}) if (v != VED || s == Fare::Brann) ta(ting.at(id), v);
		if (const std::string u = vinterfare::Etter(s, mat, ved, hjelp > 0); !u.empty()) { Si(Hendelse::Nytt, u, nullptr, mat + ved ? 1 : 0); hendelser.back().tall = mat; }
	}
}
}
