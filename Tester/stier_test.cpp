// Prøver at folk sliter stier i bygda mens de går, at stiene er like etter lagring, at de gror igjen, og at en gammel lagring uten dem fortsatt åpnes.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <cstdio>
#include <string>
using namespace gard;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b)) { ++feil; printf("  FEIL: %s\n", s); } } while (0)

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
	sti::Kart k = g.stier; for (int i = 0; i <= sti::MAKS_SLITASJE + 1; ++i) k.Morgen(); KREV(k.Antall() == 0, "går ingen der, gror alt igjen");
	printf("%d ruter med spor, %d stier. %d sjekker, %d feil\n", g.stier.Antall(), sti, sjekker, feil); return feil ? 1 : 0;
}
