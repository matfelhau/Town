#pragma once
// Det statistikken ikke kan se ved å sammenligne bygda før og etter et tikk: hvorfor noen er borte, og hva som kom og gikk med andre byer.
// Tallene bare vokser. Den som kobler inn reglene, øker dem der det skjer, lagrer dem med Skriv og Les, og gir dem til Statistikk::Folg. Nye tall legges alltid bakerst.
#include "Person.h"
#include "Vare.h"
#include <istream>
#include <ostream>
#include <utility>

namespace gard
{
enum class Vaer : int { Klart, Regn, Uvaer, Snoe, Antall };

struct Tellere
{
	long long dode[int(person::Dodsfall::Antall)] = {};           // de bodde her, og er borte fra Bygd::folk i samme tikk
	long long kjopt[VARER] = {}, solgt[VARER] = {}, tapt[VARER] = {}; // kjopt føres også i Bygd::laget, og solgt og tapt (stjålet, brent eller tatt av ulver) i Bygd::brukt, ellers går ikke regnskapet opp
	long long venner = 0, uvenner = 0, forsont = 0;               // brukes ikke lenger, for statistikken ser det selv. Står igjen så filene ikke endres
	long long drapsforsok = 0, oppklart = 0, uoppklart = 0;       // drapene selv står i dode. Et forsøk er et angrep noen overlevde
	long long handler = 0, angrep = 0, vunnet = 0, fiender = 0, husbrent = 0; // handler med andre byer, angrep på bygda, angrep som ble slått tilbake, fiender som falt, og hus som brant ned
	long long lyn = 0;
	Vaer vaer = Vaer::Klart;                                      // slik været er nå, det eneste som ikke vokser

	template <class T> static void Alle(T& t, auto f)
	{
		for (auto& v : t.dode) f(v); for (auto* a : {&t.kjopt, &t.solgt, &t.tapt}) for (auto& v : *a) f(v);
		for (auto* v : {&t.venner, &t.uvenner, &t.forsont, &t.drapsforsok, &t.oppklart, &t.uoppklart, &t.handler, &t.angrep, &t.vunnet, &t.fiender, &t.husbrent, &t.lyn}) f(*v);
	}
	// Filen sier hvor mange dødsårsaker, varer og tall den har, så det kan bli flere
	void Skriv(std::ostream& o) const { int n = 0; Alle(*this, [&](const long long&) { ++n; }); o << int(person::Dodsfall::Antall) << ' ' << int(VARER) << ' ' << n << ' ' << int(vaer) << ' '; Alle(*this, [&](const long long& v) { o << v << ' '; }); }
	bool Les(std::istream& i)
	{
		Tellere n; int d = 0, v = 0, alt = 0, w = 0, her = 0; Alle(n, [&](long long&) { ++her; }); if (!(i >> d >> v >> alt >> w) || d < 0 || d > int(person::Dodsfall::Antall) || v < 0 || v > VARER || w < 0 || w >= int(Vaer::Antall)) return false;
		const int egne = alt - d - 3 * v, mine = her - int(person::Dodsfall::Antall) - 3 * VARER; if (egne < 0 || egne > mine) return false;
		int nr = 0; bool ok = true; Alle(n, [&](long long& t)
		{
			const int a = nr++, b = a - int(person::Dodsfall::Antall), c = b - 3 * VARER; const bool med = b < 0 ? a < d : c < 0 ? b % VARER < v : c < egne; if (med && (!(i >> t) || t < 0)) ok = false;
		});
		if (!ok || !i) return false;
		n.vaer = Vaer(w); *this = n; return true;
	}
};
}
