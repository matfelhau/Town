#include "Kronikekobling.h"
#include "Bygd.h"

namespace gard::kronike
{
void Grunnlegg(Kronike& bok, const Bygd& g)
{
	bok.Legg({Grunnlagt, g.Dag(), 3, {}, {}});
}

static std::string Paret(const Bygd& g, const gard::Hendelse& h)
{
	for (const Folk& a : g.folk) if (a.id == h.folk && a.partner >= 0)
		for (const Folk& b : g.folk) if (b.id == a.partner) return a.navn + " and " + b.navn;
	return {};
}

void Meld(Kronike& bok, const Bygd& g, const gard::Hendelse& h)
{
	using H = gard::Hendelse;
	const int dag = g.Dag();
	switch (h.slag)
	{
	case H::Par: bok.Legg({Bryllup, dag, 2, Paret(g, h), {}}); break;
	case H::Fodt: bok.Legg({Fodsel, dag, 2, h.navn, {}}); break;
	case H::Kaldt:
		// Første natt noen frøs denne vinteren. Vanlig årstidsskifte er ingen ulykke.
		if (g.Tid() != Aarstid::Vinter) break;
		for (const auto& e : bok.Alle()) if (e.slag == HardVinter && dag >= e.dag && dag - e.dag < g.Vinterdager()) return;
		bok.Legg({HardVinter, dag, 1, {}, {}});
		break;
	default: break;
	}
}

// Bare offentlig kjente dødsfall, også når flere blir kjent i samme tikk.
void Graver(Kronike& bok, const Bygd& g, std::size_t fra)
{
	for (; fra < g.graver.size(); ++fra) bok.Legg({Dod, g.Dag(), 2, g.graver[fra].hvem.navn, {}});
}

void Ferdig(Kronike& bok, const Bygd& g, const Ting& t)
{
	using S = gard::Slag;
	const char* navn;
	switch (t.slag)
	{
	case S::Hus: navn = "a house"; break;
	case S::Lager: navn = "a storehouse"; break;
	case S::Sankerhytte: navn = "a gatherer's hut"; break;
	case S::Skogvokterhytte: navn = "a forester's hut"; break;
	case S::Skole: navn = "a school"; break;
	case S::Gruvehus: navn = "a mine"; break;
	case S::Smie: navn = "a smithy"; break;
	case S::Vakttaarn: navn = "a watchtower"; break;
	case S::Legehytte: navn = "a healer's hut"; break;
	case S::Brygge: navn = "a dock"; break;
	default: return;
	}
	bok.Legg({Bygg, g.Dag(), 0, navn, {}});
}
}
