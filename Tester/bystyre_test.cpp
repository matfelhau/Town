// Det folkene gjør selv når byggingen, handelen eller maten er deres: brygga, brua, båten ved kaia og avlingene. Se Bystyre.cpp. At en hel by klarer seg, prøves i selvstyre_test
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <string>
using namespace gard; using selvstyre::Omraade;
static int feil = 0, sjekker = 0;
#define KREV(k, hva) do { ++sjekker; if (!(k)) { if (++feil <= 20) std::printf("  FEIL: %s\n", std::string(hva).c_str()); } } while (0)

static void Regnskap(const Bygd& g)
{
	for (int v = 0; v < VARER; ++v) { long long n = 0; for (const auto& [id, t] : g.ting) n += t.varer[v]; for (const Folk& f : g.folk) n += f.vare == v ? f.antall : 0; KREV(n == g.laget[v] - g.brukt[v], "regnskapet for vare " + std::to_string(v)); }
}
static bool Sagt(Bygd& g, const char* hva) { bool ja = false; for (const Hendelse& h : g.hendelser) ja |= h.tekst.find(hva) != std::string::npos; g.hendelser.clear(); return ja; }
static bool Dagene(Bygd& g, int dager, const char* hva) { bool ja = false; for (int i = 0; i < dager * DOGN; ++i) { g.Tikk(); ja |= Sagt(g, hva); if (i % 397 == 0) Regnskap(g); } return ja; }

// Land over y 20 og vann under
static Bygd Vann(int folk, int ved)
{
	Bygd g; g.Start(48, 48); g.fare = 0; for (int y = 20; y < 48; ++y) for (int x = 0; x < 48; ++x) g.vann[size_t(y * 48 + x)] = 1; { const std::string a = g.Lagre(); KREV(g.Last(a), "landet"); }
	g.NyTing(Slag::Baal, 18, 12); for (int i = 0; i < 4; ++i) { const int l = g.NyTing(Slag::Lager, 6 + 5 * i, 6, 3, 2); g.GiVarer(l, KAAL, 100); g.GiVarer(l, VED, ved); } for (int i = 0; i < 8; ++i) g.NyTing(Slag::Hus, 2 + 5 * i, 1, 4, 3);
	for (int i = 0; i < folk; ++i) g.NyFolk("Folk" + std::to_string(i), 12 + i % 8, 15 + i / 8); return g;
}

static void Brygga()
{
	for (const bool selv : {true, false})
	{
		Bygd g = Vann(14, 100); g.selvstyre[size_t(Omraade::Bygging)] = selv; for (size_t i = 0; i < 4; ++i) g.GiOppgave(g.folk[i].id, 19, 20); g.GiJobb(g.folk[5].id, Jobb::Bygg); g.GiJobb(g.folk[6].id, Jobb::Bygg);
		for (Slag s : {Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Legehytte, Slag::Gruvehus, Slag::Kro, Slag::Skole, Slag::Smie}) { int b, h; Bygd::Storrelse(s, b, h); static int x; x = s == Slag::Sankerhytte ? 24 : x + 1; g.NyTing(s, x, s < Slag::Kro ? 10 : 14, b, h); x += b; } // alt det andre står der
		const bool sagt = Dagene(g, 4, "planned a dock"); int n = int(g.Alle(Slag::Brygge).size()); for (const int id : g.Alle(Slag::Tomt)) n += Bygd::ErBrygge(g.ting.at(id));
		KREV(sagt == selv && (n > 0) == selv, selv ? "folkene bygger ikke brygga selv" : "de bygget brygga uten å få lov");
	}
}

static void Brua()
{
	int lagt = 0;
	for (uint32_t fro = 1; fro <= 16; ++fro) for (const bool selv : {true, false})
	{
		Bygd g; g.NyVerden(fro * 7919u, 41); g.fare = 0; g.selvstyre[size_t(Omraade::Bygging)] = selv; g.Tikk(); if (!g.Bruforslag().spart) continue;
		bool sagt = false; for (int d = 0; d < 5 && !sagt; ++d) { Juks::Ferdigstill(g); Juks::Gi(g, VED, 100); Juks::Gi(g, KAAL, 60); sagt |= Dagene(g, 1, "planned a bridge"); }
		KREV(selv || (!sagt && g.veier.bestilt.empty()), "de la brua uten å få lov"); lagt += sagt; if (sagt) { int bru = 0; for (const auto& [r, p] : g.veier.bestilt) bru += p.slag == veinett::Slag::Bru; for (const auto& [r, p] : g.veier.lagt) bru += p == veinett::Slag::Bru; KREV(bru > 0, "brua ble ikke bestilt"); }
	}
	KREV(lagt > 0, "folkene legger aldri ei bru"); std::printf("Bruer: %d\n", lagt);
}

static void Baaten()
{
	int byttet = 0, latt = 0;
	for (uint32_t fro = 1; fro <= 24; ++fro) for (const bool selv : {true, false})
	{
		Bygd g; g.NyVerden(fro * 7919u, 41); g.fare = 0; const Ting* b = &g.ting.at(g.Alle(Slag::Baal)[0]); int bx = -1, by = -1;
		for (int a = 4; a < 45 && bx < 0; ++a) for (int y = -a; y <= a && bx < 0; ++y) for (int x = -a; x <= a && bx < 0; ++x) if (std::max(std::abs(x), std::abs(y)) == a && g.Bryggeside(b->x + x, b->y + y)) { bx = b->x + x; by = b->y + y; }
		if (bx < 0 || Juks::Sett(g, Slag::Brygge, bx, by) <= 0) continue;
		for (nabo::By& q : g.utland.byer) { q.kjenner = true; q.tillit = 20; } for (nabo::Vet& v : g.utland.vet) v.dag = 0; if (!Juks::Baat(g)) continue;
		g.selvstyre[size_t(Omraade::Handel)] = selv; Juks::Gi(g, KAAL, fro % 3 ? 90 : 1); Juks::Gi(g, VED, fro % 2 ? 60 : 10); const auto h = g.baat.handel; const nabo::Bygda foer = g.Vi(); const int kan = g.Baatpartier(); const long long handler = g.teller.handler; g.hendelser.clear();
		bool sagt = false; for (int i = 0; i < DOGN && g.tikk % DOGN != 700; ++i) { g.Tikk(); sagt |= Sagt(g, "traded with the boat"); } Regnskap(g);
		KREV(!sagt || (selv && kan > 0), "de byttet uten lov eller uten varer"); KREV(sagt == (g.teller.handler > handler), "handelen meldes ikke"); byttet += sagt; latt += selv && !sagt;
		if (sagt) KREV(nabo::Vanlig(nabo::Gods(h.selger)) * h.antall * 2 >= nabo::Vanlig(nabo::Gods(h.vil)) * h.pris && foer.lager[h.vil] > 0, "de lot seg lure");
	}
	KREV(byttet >= 3 && latt >= 1, "båten: byttet " + std::to_string(byttet) + " ganger og lot være " + std::to_string(latt)); std::printf("Båten: %d byttet, %d lot være\n", byttet, latt);
}

static void Avlingene()
{
	Bygd g = Vann(6, 30); for (int i = 0; i < 6; ++i) g.Bygg(Slag::Aaker, 20 + i, 14); const int id = g.Alle(Slag::Aaker)[0]; KREV(g.Velgavling(id, avling::GULROT) == 6 && g.Saavalg(g.ting.at(id)) == avling::GULROT, "spilleren velger når maten er hens");
	g.selvstyre[size_t(Omraade::Mat)] = true; std::set<int> slag; for (int i = 0; i < 6; ++i) { Ting& t = g.ting.at(g.Alle(Slag::Aaker)[size_t(i)]); t.avling = avling::GULROT; t.saadd = i < 5; } slag.insert(g.Saavalg(g.ting.at(g.Alle(Slag::Aaker)[5])));
	for (const int k : g.Alle(Slag::Aaker)) KREV(g.ting.at(k).onske == avling::GULROT, "ønsket til spilleren skal ikke glemmes"); for (const int k : g.Alle(Slag::Aaker)) { g.ting.at(k).saadd = 0; } for (const int k : g.Alle(Slag::Aaker)) slag.insert(g.Saavalg(g.ting.at(k)));
	KREV(!slag.empty(), "folkene sår noe"); g.selvstyre[size_t(Omraade::Mat)] = false; KREV(g.Saavalg(g.ting.at(id)) == avling::GULROT, "og gjelder igjen når spilleren tar over");
}

int main() { Brygga(); Brua(); Baaten(); Avlingene(); std::printf("%d sjekker, %d feil\n", sjekker, feil); return feil != 0; }
