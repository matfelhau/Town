// Prøver båtene: ingen dør uten varsel, mat og fisk stemmer, alle kommer hjem eller er gjort rede for, erfaring og sjøkart hjelper, og lagring endrer ingenting.
#include "../Source/Gardsspill/Kjerne/Seilas.h"
#include <cstdio>
#include <sstream>
using namespace gard; using namespace gard::seilas;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 12) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static std::string Tekst(const Flaate& f) { std::ostringstream o; f.Skriv(o); return o.str(); }
static const Vaer IDAG[8] = {Vaer::Stille, Vaer::Stille, Vaer::Vind, Vaer::Stille, Vaer::Vind, Vaer::Storm, Vaer::Vind, Vaer::Stille};

struct Tall { int turer = 0, hjem = 0, forlis = 0, druknet = 0, oyer = 0, hval = 0, sent = 0, syk = 0, tidlig = 0; long long fisk = 0; };
static void Aar(uint32_t fro, bool uvaer, bool vern, Tall& a)
{
	const std::string hvor = "flåte " + std::to_string(fro); uint32_t r = fro * 7919u + 3; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 9) % uint32_t(n)); };
	Flaate f; f.fro = fro; int baat = f.NyBaat("Sea Swallow"); std::set<int> alle, levende; for (int i = 1; i <= 8; ++i) levende.insert(i); if (vern) alle = levende;
	std::set<int> varslet; std::map<int, int> foerMat;
	for (int dag = 1; dag <= 400; ++dag)
	{
		const Vaer v = uvaer ? IDAG[slump(8)] : Vaer(slump(2)); const uint32_t kast = uint32_t(slump(1 << 20)); if (dag % 37 == 0) { const std::string s = Tekst(f); Flaate g; std::istringstream i(s); KREV(g.Les(i) && Tekst(g) == s, hvor + ": lagring endrer noe"); g.Morgen(dag, v, kast, alle); Flaate h = f; h.Morgen(dag, v, kast, alle); KREV(Tekst(g) == Tekst(h), hvor + ": går annerledes etter lasting"); std::istringstream halv(s.substr(0, s.size() / 2)); KREV(!g.Les(halv), hvor + ": halv fil skal avvises"); }
		for (auto& [nr, t] : f.turer) foerMat[nr] = t.mat; const auto hjemme = f.Morgen(dag, v, kast, alle); std::set<int> naa;
		for (const Nyhet& n : f.nyheter) { a.hval += n.slag == Nyhet::Hval; a.sent += n.slag == Nyhet::Sent; a.syk += n.slag == Nyhet::Syk; a.oyer += n.slag == Nyhet::Oy; if (n.slag == Nyhet::Lekk) naa.insert(n.tur); if (n.slag == Nyhet::Druknet || n.slag == Nyhet::Forlis) KREV(varslet.count(n.tur) && !naa.count(n.tur), hvor + ": forlis uten varsel"); }
		f.nyheter.clear(); varslet.insert(naa.begin(), naa.end());
		for (const Hjemkomst& h : hjemme)
		{
			++a.hjem; a.fisk += h.tur.fisk; KREV(h.tur.fisk >= 0 && h.tur.fisk <= LAST && h.tur.mat >= 0 && h.tur.mat <= foerMat[h.tur.nr], hvor + ": feil last"); a.tidlig += dag < h.tur.ventet;
			if (!h.baat) { ++a.forlis; KREV(!f.baater.count(h.tur.baat) && !h.tur.fisk && !h.tur.mat, hvor + ": forliset skal ta båten og lasten"); baat = f.NyBaat("New Hope"); } else KREV(!f.baater.at(h.tur.baat).ute, hvor + ": båten er fortsatt ute");
			if (h.druknet >= 0) { ++a.druknet; KREV(!vern && !alle.count(h.druknet) && levende.erase(h.druknet) == 1, hvor + ": feil person druknet"); levende.insert(100 + dag); }
			for (const Deltaker& d : h.tur.folk) KREV(f.Paa(d.id) == 0, hvor + ": er fortsatt på sjøen");
		}
		for (auto& [nr, t] : f.turer) KREV(dag - t.ut < 60, hvor + ": en tur tar aldri slutt");
		if (!f.turer.empty()) continue;
		f.Lapp(baat, 15); std::vector<Deltaker> folk; for (int id : levende) if (folk.size() < size_t(2 + slump(4))) folk.push_back({id, slump(101)});
		const Maal m = slump(2) ? Maal::Oy : Maal::Fiske; const int x = slump(1600) - 800, y = slump(1600) - 800, mat = f.Trengs(int(folk.size()), f.Tar(m, 0, 0, x, y)); const Nei n = f.Kan(baat, m, 0, 0, x, y, folk, mat, mat, v); KREV((f.LaUt(baat, m, 0, 0, x, y, folk, mat, mat, dag, v) > 0) == (n == Nei::Ok), hvor + ": Kan og LaUt er ikke enige"); a.turer += n == Nei::Ok; if (n != Nei::Ok) KREV(*seilas::Tekst(n), hvor + ": nei uten grunn");
		if (n == Nei::Ok) KREV(f.Kan(baat, m, 0, 0, x, y, folk, mat, mat, v) == Nei::Ute, hvor + ": samme båt to ganger");
	}
}

int main()
{
	const std::vector<Deltaker> to{{1, 50}, {2, 50}};
	{ Flaate f; const int b = f.NyBaat("A b"); KREV(f.Kan(b, Maal::Fiske, 0, 0, 100, 0, {{1, 50}}, 99, 99, Vaer::Stille) == Nei::ForFaa, "nei: én person"); KREV(f.Kan(b, Maal::Fiske, 0, 0, 100, 0, {{1, 50}, {1, 50}}, 99, 99, Vaer::Stille) == Nei::Opptatt, "nei: samme person to ganger"); KREV(f.Kan(b, Maal::Fiske, 0, 0, 100, 0, to, 5, 99, Vaer::Stille) == Nei::ForLite, "nei: for lite mat"); KREV(f.Kan(b, Maal::Fiske, 0, 0, 9000, 0, to, 9999, 9999, Vaer::Stille) == Nei::ForLangt, "nei: for langt"); KREV(f.Kan(b, Maal::Fiske, 0, 0, 100, 0, to, 99, 99, Vaer::Storm) == Nei::Storm, "nei: storm"); KREV(f.Kan(99, Maal::Fiske, 0, 0, 100, 0, to, 99, 99, Vaer::Stille) == Nei::Baaten, "nei: ingen båt"); }
	{ // en øy gir det den har én gang, og alltid det samme
		Flaate f; f.fro = 5; const int b = f.NyBaat("Gull"); KREV(f.LaUt(b, Maal::Oy, 0, 0, 200, 0, to, 99, 99, 1, Vaer::Stille) > 0, "øy: kom ikke av gårde"); int skatt = 0, mat = 0; for (int d = 2; d < 9; ++d) for (auto& h : f.Morgen(d, Vaer::Stille, uint32_t(d), {})) { for (int s = 0; s < SKATTER; ++s) if (h.tur.skatt[s]) { KREV(s == Oyskatt(5, 200, 0), "øy: feil ting"); skatt += h.tur.skatt[s]; } mat = h.tur.mat; } KREV(skatt > 0, "øy: fant ingenting"); KREV(mat == 99 - 3 * 2 * PORSJON, "øy: feil mat igjen, " + std::to_string(mat)); KREV(f.Kan(b, Maal::Oy, 0, 0, 200, 0, to, 99, 99, Vaer::Stille) == Nei::Besokt, "øy: kan ikke tømmes to ganger"); }
	{ // sjøkartet gjør turen kortere
		Flaate f; const int b = f.NyBaat("Tern"), foer = f.Dager(0, 0, 640, 0); int dag = 1; for (int i = 0; i < KJENT; ++i) { f.Lapp(b, 100); KREV(f.LaUt(b, Maal::Fiske, 0, 0, 640, 0, to, 200, 200, dag, Vaer::Stille) > 0, "sjøkart: kom ikke av gårde"); while (!f.turer.empty()) { ++dag; f.Morgen(dag, Vaer::Stille, uint32_t(dag), {}); } } KREV(f.Dager(0, 0, 640, 0) < foer, "sjøkart: turen ble ikke kortere"); }
	{ int syke = 0; Flaate f; f.fro = 9; for (int i = 1; i <= 400; ++i) syke += f.Sjosyk(i); KREV(syke > 60 && syke < 140, "sjøsyk: skal være omtrent hver fjerde"); for (int i = 1; i <= 400; ++i) f.menn[i].turer = SJOBEIN; for (int i = 1; i <= 400; ++i) KREV(!f.Sjosyk(i), "sjøsyk: skal gå over"); }
	Tall rolig, vaer, trygg; for (uint32_t k = 1; k <= 60; ++k) { Aar(k, false, false, rolig); Aar(k, true, false, vaer); Aar(k, true, true, trygg); }
	for (const auto& [navn, a] : {std::pair{"rolig vær", &rolig}, {"med uvær", &vaer}, {"alle vernet", &trygg}}) printf("%s: %d turer, %.1f fisk per tur, %d øyer, %d hvaler, %d sene, %d forlis, %d druknet\n", navn, a->turer, double(a->fisk) / a->turer, a->oyer, a->hval, a->sent, a->forlis, a->druknet);
	KREV(rolig.forlis == 0 && trygg.druknet == 0, "forlis i rolig vær, eller noen vernet druknet"); KREV(vaer.forlis * 20 < vaer.turer && vaer.forlis > 0, "for mange eller ingen forlis"); KREV(vaer.oyer > 100 && vaer.hval > 20 && vaer.sent > 20 && vaer.syk > 20, "for lite skjer på sjøen");
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
