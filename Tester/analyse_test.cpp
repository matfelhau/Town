// Prøver at forklaringene i statistikken stemmer: hva som sinker arbeidet, årene mot hverandre, og hvor lenge maten og veden varer. Alt telles på nytt her.
// g++ -std=c++20 -O2 -pthread Tester/analyse_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/analyse && /tmp/analyse
#include <cstdlib>
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Prognose.h"
#include <cmath>
#include <cstdio>
#include <random>
#include <set>
using namespace gard; using namespace gard::stat;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

// Årstidene dekker året, og sammenligningen er like lang i begge årene
static void Aarene()
{
	for (int v = 0; v < 3; ++v)
	{
		Bygd g; g.NyDal(1); g.vanskelighet = decltype(g.vanskelighet)(v); g.folk.resize(2);
		for (int i = 0; i < 40; ++i)
		{
			const int dag = g.Dag(), aar = g.Aar(); const std::string hvor = "vinter " + std::to_string(v) + ", dag " + std::to_string(dag); int forrige = Aarstiden(g, aar, -1).fra; int her = -1; KREV(Aarstiden(g, aar, -1).til - forrige + 1 == AARET_ER && forrige <= dag && dag <= Aarstiden(g, aar, -1).til, hvor + ": året");
			for (int a = 0; a < 4; ++a) { const Dager d = Aarstiden(g, aar, a); KREV(d.fra == forrige, hvor + ": hull mellom årstidene"); forrige = d.til + 1; if (d.fra <= dag && dag <= d.til) her = a; } KREV(forrige == Aarstiden(g, aar + 1, -1).fra && her == int(g.Tid()), hvor + ": årstiden");
			for (int a = -1; a < 4; ++a) { const Sammenligning s = Sammenlign(g, a); KREV(s.naa.til <= dag && s.naa.fra == Aarstiden(g, s.aar, a).fra, hvor + ": sammenligningen"); if (s.aar > 1) KREV(s.i_fjor.til - s.i_fjor.fra == s.naa.til - s.naa.fra && s.naa.fra - s.i_fjor.fra == AARET_ER, hvor + ": like lange"); else KREV(s.i_fjor.til < s.i_fjor.fra, hvor + ": ikke noe år før det første"); }
			Juks::Fram(g, 1);
		}
	}
}

static void Bygda(uint32_t fro, int dager)
{
	const std::string hvor = "bygd " + std::to_string(fro); Bygd g, uten; Juks::Lag(g, Juks::Oppsett::Stor, fro, 0); uten.Last(g.Lagre()); g.Last(g.Lagre()); Statistikk s; s.Start(g); std::mt19937 r(fro);
	struct Mine { long long laget = 0, folk = 0, minst = 1 << 30; }; std::map<int, Mine> mine; std::map<int, std::array<long long, 4>> tid; long long foer = 0; for (int v = 0; v < VARER; ++v) if (Mat(v)) foer += g.laget[v]; int turer = 0; const int start = g.tikk;
	for (int i = 0; i < dager * DOGN; ++i)
	{
		if (i % DOGN == 700) for (int id : {0, 1, 2}) if (Folk& f = g.folk[(r() + size_t(id)) % g.folk.size()]; !f.barn) { const Jobb j = Jobb(1 + r() % (JOBBER - 1)); const int hvem = f.id; g.GiJobb(hvem, j); uten.GiJobb(hvem, j); }
		g.Tikk(); uten.Tikk(); s.Folg(g); const int dag = (g.tikk - 1) / DOGN + 1; Mine& m = mine[dag]; long long naa = 0; for (int v = 0; v < VARER; ++v) if (Mat(v)) naa += g.laget[v]; m.laget += naa - foer; foer = naa; if (g.tikk % STEG == 0) { m.folk = (long long)(g.folk.size()); m.minst = std::min(m.minst, (long long)(g.Mat())); }
		auto& t = tid[g.Dag()]; for (const Folk& f : g.folk) if (!f.barn && (f.jobb != Jobb::Ingen || (f.plan.gjor == Gjor::Arbeid && f.plan.jobb != Jobb::Ingen))) { const Plan& p = f.plan; if (p.gjor == Gjor::Arbeid && (p.begynt || p.jobb == Jobb::Utforsk)) ++t[0]; else if (p.gjor == Gjor::Arbeid) ++t[1]; else if (p.gjor == Gjor::Gaa && p.jobb == Jobb::Utforsk) ++t[0]; else if (p.gjor == Gjor::Hent || p.gjor == Gjor::Lever) ++t[2]; else if (p.gjor == Gjor::Ingenting && !g.Natt() && f.grunn != Grunn::Ingen) ++t[3]; }
		if (g.tikk % 2700 == 0)
		{
			const Sinke::Dag q = s.sinke.Sum(); std::array<long long, 4> a{}, k{}; for (const auto& j : q.jobb) for (size_t n = 0; n < 4; ++n) a[n] += j[n]; for (int d = std::max(start / DOGN + 1, g.Dag() - SINKEDAGER); d <= g.Dag(); ++d) for (size_t n = 0; n < 4; ++n) k[n] += tid[d][n]; KREV(a == k, hvor + ": arbeidstiden stemmer ikke"); long long grunner = 0; for (long long v : q.grunn) grunner += v; KREV(grunner == a[3], hvor + ": grunnene er ikke all ventetiden"); for (const auto& [id, v] : q.sted) { KREV(v.turer > 0 && v.tid >= v.turer, hvor + ": turene"); turer += int(v.turer); }
			const std::string L = g.Lagre() + s.Lagre(); Bygd h; Statistikk e; KREV(h.Last(L) && e.Last(L, h) && e.Lagre() == s.Lagre(), hvor + ": ikke lik etter lasting"); if (g.tikk % (5 * 2700) == 0) { s = e; }
			const Prognose p = Spaa(g, s); for (const Spaadd* u : {&p.mat, &p.ved}) { KREV(u->linje.size() == u->uten.size() && u->linje.size() > 1 && u->linje.size() <= size_t(AARET_ER * PR_SPAADAG + 1), hvor + ": lengden på linjene"); for (size_t n = 0; n < u->linje.size(); ++n) KREV(u->linje[n] >= u->uten[n] - 1e-6 && u->uten[n] >= 0.0 && (!n || u->uten[n] <= u->uten[n - 1] + 1e-9), hvor + ": linjene"); KREV(u->tomt < 0.0 || (u->tomtUten >= 0.0 && u->tomtUten <= u->tomt + 1e-9), hvor + ": uten arbeid er det slutt først"); }
			KREV(p.vinter == 0.0 ? g.Tid() == Aarstid::Vinter : g.Tid() != Aarstid::Vinter, hvor + ": vinteren"); if (p.vinter > 0.0 && g.tikk % DOGN == 0) KREV(std::abs(p.vinter - g.DagerTilVinter()) < 1e-9, hvor + ": dager til vinteren");
			// uten mer arbeid er regnestykket enkelt: like mye spises hver dag
			if (const double igjen = p.mat.naa / p.mat.trengs; g.tikk % DOGN == 0 && igjen < p.vaar) KREV(p.mat.tomtUten >= 0.0 && std::abs(p.mat.tomtUten - igjen) < 0.35, hvor + ": maten varer"); if (g.tikk % DOGN == 0) KREV(std::abs(p.ved.uten.back() - std::max(0.0, p.ved.naa - p.ved.trengs * g.Vinterdager() * (p.vinter > 0.0) - p.ved.trengs * (p.vaar) * (p.vinter == 0.0))) < 1e-6, hvor + ": veden til våren");
		}
	}
	for (const auto& [d, m] : mine) { double v; if (d == g.Dag()) continue; KREV(s.aarbok.Tallet(A_MAT, d, d, v) && v == double(m.laget), hvor + ": maten dag " + std::to_string(d)); KREV(s.aarbok.Tallet(A_FOLK, d, d, v) && v == double(m.folk), hvor + ": folkene"); KREV(s.aarbok.Tallet(A_MATMINST, d, d, v) && v == double(m.minst), hvor + ": minst mat"); }
	double v; KREV(!s.aarbok.Tallet(A_FOLK, g.Dag() + 1, g.Dag() + 9, v) && s.aarbok.Dager().size() <= size_t(AARSDAGER_HUSKET), hvor + ": dager som ikke er kommet"); KREV(turer > 0, hvor + ": ingen gikk noe sted"); KREV(g.Lagre() == uten.Lagre(), hvor + ": bygda ble endret");
	const std::string L = s.Lagre(); printf("  %s: %d dager, sinke og årbok %zu kB\n", hvor.c_str(), int(mine.size()), (s.sinke.Lagre().size() + s.aarbok.Lagre().size()) / 1024);
	{ Statistikk e; Bygd h; h.Last(g.Lagre()); std::string X = g.Lagre() + L; const size_t a = X.find("\nSINKE1 "), b = X.find("\nTALL2 "); X.erase(a, b - a); KREV(e.Last(X, h) && e.aarbok.Dager().empty() && e.sinke.Sum().dag == 0 && e.Alt(R_MAALTID) == s.Alt(R_MAALTID), hvor + ": en fil fra før dette"); }
	for (size_t n : {5u, 60u, 400u}) { Aarbok b; Sinke k; Bygd h; h.Last(g.Lagre()); const std::string x = s.aarbok.Lagre(), y = s.sinke.Lagre(); KREV(!b.Last(std::string_view(x).substr(0, std::min(n, x.size() - 3))) && b.Dager().empty() && !k.Last(std::string_view(y).substr(0, std::min(n, y.size() - 3)), h) && k.Sum().dag == 0, hvor + ": en halv del"); }
}

// Hva folk dør av, talt på nytt fra det prøven selv gjorde. De som drar, er ikke med
static void Doedsfall()
{
	for (int v = 0; v < 3; ++v)
	{
		Bygd g; g.NyDal(7); g.vanskelighet = decltype(g.vanskelighet)(v); while (g.folk.size() < 40) g.NyFolk("Test", 20, 20); Statistikk s; s.Start(g); std::mt19937 r{unsigned(v)}; Doeden m; std::set<int> talt; /* de prøven har tatt med */ KREV(Doedsfallene(g, s.bok).antall == 0 && Doedsfallene(g, s.bok).Mest() == -1, "ingen er døde");
		for (int i = 0; i < 30; ++i)
		{
			const Folk f = g.folk[r() % g.folk.size()]; const int av = int(r() % Doeden::SLAG); const auto dode = [&] { int n = 0; for (long long d : g.dode) n += int(d); return n; }; const int alder = s.bok.Finn(f.id)->Alder(g.Dag());
			if (i % 7 == 6) Juks::Reis(g, f.id); else { KREV(Juks::Do(g, f.id, person::Dodsfall(av)), "døde ikke"); talt.insert(f.id); ++m.av[size_t(av)].antall; m.av[size_t(av)].alder += alder; m.av[size_t(av)].sist = g.Dag(); ++m.antall; ++m.tid[size_t(g.Tid())]; ++m.hvem[size_t(f.barn ? Doeden::BARN : f.gammel ? Doeden::GAMLE : Doeden::VOKSNE)]; ++m.aar[g.Aar()][size_t(av)]; } s.Folg(g);
			const Doeden d = Doedsfallene(g, s.bok); KREV(d.antall == m.antall && d.antall == dode() && d.tid == m.tid && d.hvem == m.hvem && d.aar == m.aar, "dødsfallene"); int mest = 0, like = 0; for (const auto& q : m.av) mest = std::max(mest, q.antall); for (int k = 0; k < Doeden::SLAG; ++k) { const auto &a = d.av[size_t(k)], &b = m.av[size_t(k)]; KREV(a.antall == b.antall && a.alder == b.alder && a.sist == b.sist, "årsaken"); like += b.antall == mest; } KREV(like == 1 ? d.Mest() >= 0 && m.av[size_t(d.Mest())].antall == mest : d.Mest() == -1, "den vanligste");
			while (g.folk.size() < 12) g.NyFolk("Test", 20, 20); for (int k = 0; k < DOGN; ++k) { for (Folk& q : g.folk) { q.sult = tall::METT; q.liv = {}; } g.Tikk(); s.Folg(g); /* i hvert tikk, for ulver dreper før datoen skifter */ for (const auto& gr : g.graver) if (gr.hvem.id && talt.insert(gr.hvem.id).second) { const auto* a = s.bok.Finn(gr.hvem.id); auto& q = m.av[size_t(gr.av)]; ++q.antall; q.alder += a->Alder(a->slutt); q.sist = gr.dag; ++m.antall; ++m.tid[size_t(g.Tid(gr.dag))]; ++m.hvem[size_t(a->barn ? Doeden::BARN : a->gammel ? Doeden::GAMLE : Doeden::VOKSNE)]; ++m.aar[g.Aar(gr.dag)][size_t(gr.av)]; } }
		}
		KREV(m.aar.size() > 1 && s.Alt(R_DRO) >= 4, "prøven skal vare i mer enn ett år");
	}
}

int main()
{
	Aarene(); Doedsfall(); { Aarbok b; std::array<long long, AARSTALL> t{}; for (int d = 1; d <= 900; ++d) b.Legg(d, t); KREV(b.Dager().size() == size_t(AARSDAGER_HUSKET) && b.Dager().front().dag == 900 - AARSDAGER_HUSKET + 1, "boken vokser"); }
	Bygda(1, 27); Bygda(2, 27);
	if (std::getenv("GARD_ALLE_FRO")) Bygda(3, 27);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
