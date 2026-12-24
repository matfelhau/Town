// Prøver at folk sliter stier i bygda mens de går, at stiene er like etter lagring, at de gror igjen, og at en gammel lagring uten dem fortsatt åpnes.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "storbygd.h"
#include <cstdio>
#include <string>
using namespace gard;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b)) { ++feil; printf("  FEIL: %s\n", s); } } while (0)

// Åker, hus og steinvei tar stien bort med en gang, og den kommer ikke igjen under dem
static void Plassene()
{
	Bygd g; g.Start(60, 40); std::fill(g.vann.begin(), g.vann.end(), uint8_t(0)); const auto slit = [&] { for (int d = 0; d < 10; ++d) { for (int i = 0; i < 40; ++i) for (int x = 4; x < 40; ++x) for (int y = 4; y < 20; ++y) if (g.Sporbart(x, y)) g.stier.Gikk(x - g.HjorneX(), y - g.HjorneY()); g.stier.Morgen(); } };
	const auto slitt = [&](int x, int y) { return g.stier.Slitt(x - g.HjorneX(), y - g.HjorneY()); };
	slit(); KREV(slitt(10, 10) && slitt(20, 10) && slitt(30, 10), "det er stier før noe bygges"); KREV(g.Bygg(Slag::Aaker, 10, 10) >= 0 && g.Bygg(Slag::Hus, 20, 9) >= 0, "det er plass til åker og hus"); Juks::Ferdigstill(g); g.LeggVei({{30, 10}}); KREV(slitt(30, 10) && g.veier.bestilt.size() == 1, "en bestilt vei er ikke lagt ennå"); Juks::Veiene(g);
	KREV(!slitt(10, 10) && !slitt(20, 10) && !slitt(30, 10) && slitt(11, 10), "stien er borte under åker, hus og vei, men ikke ved siden av"); slit(); KREV(!slitt(10, 10) && !slitt(20, 10) && !slitt(30, 10), "og kommer ikke igjen der");
}
// Bare de faste rutene blir stier: etter noen dager er det like mange, uansett hvor lenge bygda har stått
static void Fast(int folk)
{
	Bygd g = storbygd::Verden(144, 102, 144, 102, folk); int vei[2] = {}, alt[2] = {}; for (int d = 1; d <= 24; ++d) { for (const Vare v : {KAAL, FISK, VED, STEIN}) Juks::Gi(g, v, folk * 4); for (int i = 0; i < DOGN; ++i) g.Tikk(); if (d == 10 || d == 24) g.stier.Hver([&](int, int, sti::Nivaa n) { vei[d == 24] += n == sti::Nivaa::Vei; alt[d == 24] += n >= sti::Nivaa::Trakk; }); }
	int under = 0; g.stier.Hver([&](int x, int y, sti::Nivaa) { under += !g.Sporbart(x + g.HjorneX(), y + g.HjorneY()); }); KREV(under == 0, "ingen sti ligger under noe");
	printf("%d folk: %d og %d ruter helt slitt etter 10 og 24 dager, %d og %d med spor som synes\n", folk, vei[0], vei[1], alt[0], alt[1]); KREV(vei[1] > 0 && vei[1] < vei[0] * 2 && alt[1] < alt[0] * 3 / 2, "stiene brer seg ikke ut over hele bygda med tiden");
}

int main()
{
	Bygd g; g.NyVerden(7, 41); KREV(g.stier.Antall() == 0, "en ny bygd har ingen stier");
	const std::string tom = g.Lagre(); KREV(tom.find(" DEL STIER ") == std::string::npos, "uten stier er det ingen del, som i lagringer fra før");
	Bygd gammel; KREV(gammel.Last(tom) && gammel.stier.Antall() == 0, "en lagring uten stier åpnes");
	for (int i = 0; i < 4 * DOGN; ++i) g.Tikk();
	int sti = 0, utenfor = 0; g.stier.Hver([&](int x, int y, sti::Nivaa n) { sti += n >= sti::Nivaa::Sti; const int a = x + g.HjorneX(), b = y + g.HjorneY(); utenfor += a < 0 || b < 0 || a >= g.B || b >= g.H; });
	KREV(g.stier.Antall() > 30, "folk setter spor der de går"); KREV(sti > 3, "de mest brukte rutene blir sti på noen dager"); KREV(utenfor == 0, "alle stiene er på kartet");
	const std::string s = g.Lagre(); Bygd n; KREV(s.find(" DEL STIER 1 ") != std::string::npos && n.Last(s) && n.Lagre() == s, "stiene er like etter lagring og lasting");
	for (int i = 0; i < DOGN + 500; ++i) { g.Tikk(); n.Tikk(); } KREV(g.Lagre() == n.Lagre(), "og bygda går likt videre");
	sti::Kart k = g.stier; for (int i = 0; i < 60; ++i) k.Morgen(); KREV(k.Antall() == 0, "går ingen der, gror alt igjen");
	Plassene(); for (const int folk : {10, 40, 100}) Fast(folk);
	printf("%d ruter med spor, %d stier. %d sjekker, %d feil\n", g.stier.Antall(), sti, sjekker, feil); return feil ? 1 : 0;
}
