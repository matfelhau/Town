// Lager en lagring slik en ferdig utgave av spillet gjorde det. Bygges mot Kjerne/ fra utgaven, se README.md
#include "Arkiv.h"
#include "Bygd.h"
#include <iostream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
using namespace gard;
// Med -DBYGGER (fra 0.7) er en etasje, et rom og et nytt hus akkurat satt i gang når det lagres
int main()
{
#ifdef _WIN32
	_setmode(1, _O_BINARY); // ellers blir linjeskiftene i hodet endret, og filen er ikke hel
#endif
	Bygd g; g.NyVerden(7, Bygd::STOR);
	const auto sett = [&](Slag s) { const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int r = 2; r < 14; ++r) for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) if (g.KanBygge(s, b.x + x, b.y + y)) return g.Bygg(s, b.x + x, b.y + y); return 0; };
	const int lager = g.Alle(Slag::Lager).empty() ? 0 : g.Alle(Slag::Lager)[0]; if (lager) { g.GiVarer(lager, VED, 60); g.GiVarer(lager, STEIN, 40); g.GiVarer(lager, KAAL, 90); }
	sett(Slag::Hus); sett(Slag::Aaker); sett(Slag::Hus); sett(Slag::Sankerhytte);
	const Jobb j[] = {Jobb::Bygg, Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske}; for (int n = 0; n < 4; ++n) g.GiJobb(g.folk[n].id, j[n]);
	for (int n = 0; n < 9 * DOGN + DOGN / 3; ++n) g.Tikk(); // vinteren har begynt, og det er midt på dagen
#ifdef BYGGER
	{ using husbygg::Del; const std::vector<int> h = g.Alle(Slag::Hus); for (int id : h) g.StansUt(id); /* de reparerte */ const bool a = g.ByggUt(h[0], Del::Etasje), b = g.ByggUt(h[1], Del::RomHoyre) || g.ByggUt(h[1], Del::RomVenstre), c = sett(Slag::Hus) > 0; std::cerr << "bygger: " << a << b << c << '\n'; }
#endif
	arkiv::Fil f; f.hode.navn = f.hode.by = "Fixture"; f.hode.linje = "fixture"; f.hode.selv = true; f.hode.dag = g.Dag(); f.hode.aar = g.Aar(); f.hode.tid = int(g.Tid()); f.hode.folk = int(g.folk.size()); f.hode.naar = 1798070000; f.deler["bygd"] = g.Lagre();
	std::cerr << f.deler["bygd"].substr(0, 40) << " dag " << g.Dag() << ", folk " << g.folk.size() << ", hus " << g.Alle(Slag::Hus).size() << ", trær " << g.Alle(Slag::Tre).size() << '\n';
	std::cout << arkiv::Pakk(f);
}
