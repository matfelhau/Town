#include "Juks.h"
#include <algorithm>
#include <cstdlib>

// Testpanelets hendelser: besøk og angrep fra andre byer, hus som brenner, og graver. Alt går gjennom de samme reglene som når det skjer av seg selv
namespace gard
{
using nabo::Aerend; using nabo::GODS; using nabo::Nyhet;

static int Naermest(const Bygd& g, int folk) // byen må ha flere voksne enn folk
{
	const nabo::Bygda vi = g.Vi(); int best = -1, bd = 1 << 30;
	for (int i = 0; i < int(g.utland.byer.size()); ++i) { const nabo::By& b = g.utland.byer[size_t(i)]; const int d = std::max(std::abs(b.x - vi.x), std::abs(b.y - vi.y)); if (b.lever && b.Voksne() > folk && d < bd) { bd = d; best = i; } }
	return best;
}
int Juks::NaermesteBy(const Bygd& g) { return Naermest(g, 0); }

int Juks::Besok(Bygd& g, Aerend a, int antall, bool underveis)
{
	if (g.strid.flokk || (a != Aerend::Angrep && a != Aerend::Handel && a != Aerend::Hjelp)) return -1;
	const int by = Naermest(g, antall); if (by < 0) return -1;
	int& tillit = g.utland.byer[size_t(by)].tillit; const int foer = tillit; tillit = a == Aerend::Angrep ? std::min(tillit, -60) : std::max(tillit, 0); // bare fiender angriper, og de kommer ikke med varer
	std::vector<Nyhet> nytt; if (!nabo::Besok(g.utland, g.Vi(), by, a, antall, nytt, underveis)) { tillit = foer; return -1; }
	for (const Nyhet& n : nytt) { if (n.slag == Nyhet::Hjelper) g.Motta(n.gods); g.Fortell(n); if (n.slag == Nyhet::Handler || n.slag == Nyhet::Besok) g.Moter(n.by, n.hvem, {}); }
	g.Slagstart({}); return by;
}

void Juks::Foerhopp(Bygd& g) { if (avskjed::Venter(g.avskjeder)) g.FoelgetGaar(); /* de som tar farvel, går samme dag */ Avslutt(g); }
bool Juks::Avslutt(Bygd& g)
{
	if (!g.strid.flokk && !g.uteslag.flokk) return false;
	for (int i = 0; (g.strid.flokk || g.uteslag.flokk) && i < 4 * herjing::LENGST; ++i) { if (g.strid.flokk) g.Strid(); if (g.uteslag.flokk) g.Uteslagtikk(); }
	return !g.strid.flokk && !g.uteslag.flokk;
}

int Juks::FinnBy(Bygd& g)
{
	const int by = NaermesteBy(g); if (by < 0 || !g.Vokser()) return -1;
	const int x = g.utland.byer[size_t(by)].x + g.HjorneX(), y = g.utland.byer[size_t(by)].y + g.HjorneY(); Avdekk(g, x, y, 40); g.RyddByer();
	if (nabo::Se(g.utland, by, g.Dag())) { Nyhet n; n.by = by; n.dag = g.Dag(); g.Fortell(n); }
	return y * g.B + x;
}

int Juks::Tillit(Bygd& g, int tillit)
{
	const int by = NaermesteBy(g); if (by < 0) return -1;
	nabo::By& b = g.utland.byer[size_t(by)]; b.kjenner = true; b.hat = 0; b.tillit = std::clamp(tillit, -100, 100); if (nabo::Se(g.utland, by, g.Dag())) { Nyhet n; n.by = by; n.dag = g.Dag(); g.Fortell(n); }
	return by;
}

// ------------------------------------------------ brann
int Juks::NaermesteHus(const Bygd& g, int x, int y)
{
	int best = -1, bd = 1 << 30; for (const int id : g.Alle(Slag::Hus)) { const Ting& t = g.ting.at(id); const int d = std::abs(t.x + t.b / 2 - x) + std::abs(t.y + t.h / 2 - y); if (d < bd) { bd = d; best = id; } }
	return best;
}

bool Juks::Tenn(Bygd& g, int hus)
{
	if (!g.strid.flokk) return false;
	for (herjing::Hus& h : g.strid.slag.hus) if (h.id == hus && !h.nede && !h.brenner) { h.brenner = true; h.brann = std::max(h.brann, 60); h.verst = std::max(h.verst, h.brann); g.strid.slag.hendelser.push_back({herjing::Hendelse::Tent, h.id, h.x, h.y}); return true; }
	return false;
}

bool Juks::Brenn(Bygd& g, int hus)
{
	Avslutt(g); const auto i = g.ting.find(hus); if (i == g.ting.end() || i->second.slag != Slag::Hus) return false;
	for (Folk& f : g.folk) if (f.plan.maal == hus) g.Avbryt(f, false);
	g.Nedbrent(hus); return true;
}

bool Juks::Slit(Bygd& g, int hus, int prosent)
{
	const auto i = g.hus.find(hus); if (i == g.hus.end() || !g.ting.count(hus) || g.ting.at(hus).slag != Slag::Hus) return false;
	if (i->second.bygger == husbygg::Del::Reparasjon) return false; // reparasjonen retter det som var slitt da den ble bestilt, så det kan ikke bli mindre imens
	i->second.slitt = husbygg::HELT * std::clamp(prosent, 0, 100) / 100; return true;
}

// ------------------------------------------------ graver
int Juks::Graver(Bygd& g, int antall, person::Dodsfall av)
{
	const Ting* b = g.Alle(Slag::Baal).empty() ? nullptr : &g.ting.at(g.Alle(Slag::Baal)[0]); int n = 0; if (!b) return 0;
	for (; n < antall; ++n)
	{
		const int id = NyVoksen(g, n % 2 == 0, av == person::Dodsfall::Alder, b->x, b->y + 1); if (id < 0) break;
		if (n + 1 < antall) { const auto h = g.hendelser; Do(g, id, av); g.hendelser = h; } else Do(g, id, av); // én beskjed er nok
	}
	return n;
}
}
