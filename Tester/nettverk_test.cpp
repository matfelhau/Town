// Prøver Nettverk: at båndene stemmer med det folk føler, at alle får plass eller telles, og at de som hører sammen, står sammen.
#include "../Source/Gardsspill/Kjerne/Nettverk.h"
#include "../Source/Gardsspill/Kjerne/Statistikk.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <set>
using namespace gard; using namespace gard::nett;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static void Endre(Bygd& g, int a, int b, int poeng, person::Aarsak hvorfor) { person::Endre(g.Finn(a)->person, b, g.Finn(b)->navn, poeng, hvorfor, g.Dag()); }

static void Stemmer(const Bygd& g, const std::string& hvor)
{
	for (int plass : {0, 1, 5, 18, 1000})
	{
		const Nett n = Nettverket(g, plass); const size_t alle = slekt::Bosatte(g).size(); KREV(n.folk.size() + size_t(n.utelatt) == alle && n.folk.size() <= size_t(plass), hvor + ": ikke alle er talt"); KREV(std::set<int>(n.folk.begin(), n.folk.end()).size() == n.folk.size(), hvor + ": noen står to ganger");
		for (const auto& [q, r] : n.baand) { KREV(q.first == r.a && q.second == r.b && r.a < r.b, hvor + ": feil nøkkel"); KREV(!(r.Godt() && r.Vondt()), hvor + ": både godt og vondt"); KREV(n.Mellom(r.b, r.a) == n.Mellom(r.a, r.b), hvor + ": ikke likt begge veier"); }
		for (size_t i = 1; i < n.vennskap.size(); ++i) KREV(n.vennskap[i - 1].tall >= n.vennskap[i].tall, hvor + ": vennskapene er ikke sortert"); for (size_t i = 1; i < n.uvennskap.size(); ++i) KREV(n.uvennskap[i - 1].tall <= n.uvennskap[i].tall, hvor + ": uvennskapene er ikke sortert");
	}
}

int main()
{
	{
		Bygd g; g.NyDal(3); for (int i = 0; i < 4; ++i) Juks::NyVoksen(g, i % 2, false, 12, 12); for (Folk& f : g.folk) { f.person.kjente.clear(); f.partner = f.mor = f.far = -1; } std::vector<int> id; for (const Folk& f : g.folk) id.push_back(f.id); KREV(id.size() >= 7, "for få folk i prøven");
		{ const Nett n = Nettverket(g, 18); KREV(n.baand.empty() && n.alene.size() == id.size(), "ingen kjenner noen"); }
		Endre(g, id[0], id[1], 50, person::Aarsak::Arbeid); KREV(Nettverket(g, 18).baand.empty(), "det holder ikke at én kaller det vennskap");
		Endre(g, id[1], id[0], 45, person::Aarsak::Arbeid); { const Nett n = Nettverket(g, 18); const Baand* q = n.Mellom(id[1], id[0]); KREV(q && q->slag == Slags::Venn && q->tall == 95 && !q->bare && Hvorfor(*q) == "After working together", "vennskap"); KREV(n.alene.size() == id.size() - 2, "to er ikke alene lenger"); }
		Endre(g, id[2], id[3], -50, person::Aarsak::Sjalusi); { const Nett n = Nettverket(g, 18); const Baand* q = n.Mellom(id[2], id[3]); KREV(q && q->slag == Slags::Uvenn && q->bare == id[2] && Hvorfor(*q) == "Out of jealousy" && n.uvennskap.size() == 1, "uvennskap holder det at én føler"); }
		Endre(g, id[3], id[2], -90, person::Aarsak::Krig); { const Baand q = *Nettverket(g, 18).Mellom(id[2], id[3]); KREV(q.slag == Slags::Fiende && !q.bare && q.aarsak == person::Aarsak::Krig, "den som hater mest, gir grunnen"); }
		g.Finn(id[4])->partner = id[5]; g.Finn(id[5])->partner = id[4]; { const Nett n = Nettverket(g, 18); const Baand* q = n.Mellom(id[4], id[5]); KREV(q && q->slag == Slags::Par && n.vennskap.size() == 1, "par"); const auto hvor = [&](int x) { return std::find(n.folk.begin(), n.folk.end(), x) - n.folk.begin(); }; KREV(std::abs(hvor(id[4]) - hvor(id[5])) == 1 && std::abs(hvor(id[0]) - hvor(id[1])) == 1, "de som hører sammen, står ikke sammen"); KREV(std::abs(hvor(id[2]) - hvor(id[3])) > 1, "fiender står ved siden av hverandre"); }
		Endre(g, id[4], id[5], -60, person::Aarsak::Svik); { const Baand q = *Nettverket(g, 18).Mellom(id[4], id[5]); KREV(q.slag == Slags::Uvenn && q.par, "et par kan være uvenner"); }
		g.Finn(id[6])->mor = id[4]; { const Nett n = Nettverket(g, 18); const Baand* q = n.Mellom(id[6], id[4]); KREV(q && q->slag == Slags::Slekt && q->slekt && !n.Mellom(id[6], id[5]), "mor og barn"); KREV(std::count(n.alene.begin(), n.alene.end(), id[6]) == 1, "familie er ikke det samme som en venn"); }
		Stemmer(g, "laget");
	}
	// i en bygd som lever, skal tallene være de samme som i statistikken
	int venner = 0, uvenner = 0; for (uint32_t fro : {3u, 11u, 27u, 41u, 52u})
	{
		Bygd g; g.NyDal(fro); gard::stat::Statistikk s; s.Start(g); const std::string For = g.Lagre(); Nettverket(g, 18); KREV(g.Lagre() == For, "nettverket endrer bygda");
		for (int d = 0; d < 24; ++d) { if (d == 23) for (size_t i = 1; i + 2 < g.folk.size(); i += 3) { const int a = g.folk[i].id, b = g.folk[i + 1].id, c = g.folk[i + 2].id; Endre(g, a, b, 200, person::Aarsak::Hjelp); Endre(g, b, a, 200, person::Aarsak::Hjelp); Endre(g, b, c, -200, person::Aarsak::Krangel); } /* noen rekker det av seg selv, men ikke i alle bygder */ for (int i = 0; i < DOGN; ++i) { g.Tikk(); s.Folg(g); } if (g.Mat() < 40) for (int id : g.Alle(Slag::Lager)) { g.GiVarer(id, KAAL, 40); break; } Stemmer(g, "frø " + std::to_string(fro) + ", dag " + std::to_string(d)); }
		const Nett n = Nettverket(g, 1000); int gode = 0, vonde = 0; for (const auto& [id, f] : s.folk) { int v = 0, u = 0; for (const auto& [q, r] : n.baand) if (q.first == id || q.second == id) { v += !r.Vondt() && person::Til(g.Finn(id)->person, q.first == id ? q.second : q.first) >= person::Forhold::Venn && person::Til(g.Finn(q.first == id ? q.second : q.first)->person, id) >= person::Forhold::Venn; u += r.Vondt(); } KREV(v == f.venner && u == f.uvenner, "ikke det samme som i statistikken"); gode += v; vonde += u; } venner += gode; uvenner += vonde;
	}
	KREV(venner > 0 && uvenner > 0, "ingen ble venner eller uvenner i prøven"); printf("  %d venner og %d uvenner i fem bygder\n%lld sjekker, %d feil\n", venner, uvenner, sjekker, feil); return feil != 0;
}
