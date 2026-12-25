// Prøver at byene kan stå på kartet: ingenting ligger oppå noe annet eller i vann, husene står stille når byen vokser, og folk følger gatene uten å hoppe eller gå gjennom vegger.
#include "../Source/Gardsspill/Kjerne/Byplan.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <string>
using namespace gard; using namespace gard::byplan;
static long long sjekker = 0; static int feil = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 12) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

static int Slump(uint32_t& r, int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return int(r % uint32_t(n)); }
static int Dekar(const Plan& p, int x, int y) { int n = 0; for (const Sted& s : p.steder) n += x >= s.x && y >= s.y && x < s.x + s.b && y < s.y + s.h; return n; }
static bool Vegg(const Plan& p, double x, double y) { for (const Sted& s : p.steder) if (s.slag != Slag::Aaker && s.slag != Slag::Skilt && x > s.x && y > s.y && x < s.x + s.b && y < s.y + s.h) return true; return false; }

int main()
{
	// alle bildene husene er satt sammen av, finnes på arket, også når det er vinter
	{
		std::set<std::string> ark; std::ifstream f("Content/Bilder/ark.txt"); std::string l; while (std::getline(f, l)) ark.insert(l.substr(0, l.find(' '))); KREV(ark.size() > 100, "fant ikke arket. Kjør fra roten av repoet");
		for (int b = 0; b < ALLE_BIOMER; ++b) for (uint32_t i = 0; i < 200; ++i) { Sted s; s.fro = i * 7919 + 3; const Husstil h = Stil(s, Biom(b)); for (int k = 0; k < 4; ++k) for (const Bit& q : Husbiter(h, k & 1, k & 2)) KREV(ark.count(q.navn), "mangler på arket: " + q.navn); }
	}
	uint32_t rng = 77; int minst = 999, flest = 0, gaar = 0, ute = 0;
	for (int by = 0; by < 120; ++by)
	{
		// terreng med vann i flekker. Selve midten er tørr, slik Nabo velger stedene
		const uint32_t fro = uint32_t(Slump(rng, 1 << 30)); const int cx = Slump(rng, 4000) - 2000, cy = Slump(rng, 4000) - 2000, vaatt = by % 4; struct Dam { int x, y, r; }; std::vector<Dam> dammer; for (int i = 0; i < vaatt * 3; ++i) { const Dam d{cx + Slump(rng, 80) - 40, cy + Slump(rng, 90) - 45, 2 + Slump(rng, 6)}; if (std::hypot(d.x - cx, d.y - cy) > d.r + 9) dammer.push_back(d); }
		const Fri fri = [&](int x, int y) { for (const Dam& d : dammer) if (std::hypot(x - d.x, y - d.y) < d.r) return false; return true; };
		Grunnlag g{cx, cy, fro, Biom(by % ALLE_BIOMER)}; g.lever = true; g.alder = by % 23; g.taarn = by % 2; std::map<int, Sted> foer, aaker;
		for (int hus = 1; hus <= 40; ++hus)
		{
			g.hus = hus; g.folk = hus * 4; const Plan p = Lag(g, fri); if (!vaatt) KREV(p.hus == hus, "ikke plass til " + std::to_string(hus) + " hus på tørt land"); minst = std::min(minst, p.hus); flest = std::max(flest, p.hus);
			for (const Sted& s : p.steder)
			{
				for (int y = s.y; y < s.y + s.h; ++y) for (int x = s.x; x < s.x + s.b; ++x) { KREV(fri(x, y), "noe står i vannet"); KREV(Dekar(p, x, y) == 1, "to ting på samme rute"); KREV(!p.Gate(x, y) , "noe står i gaten"); KREV(p.Ryddet(x, y), "ikke ryddet der det står noe"); KREV(x >= p.x0 && x <= p.x1 && y >= p.y0 && y <= p.y1, "utenfor rammen"); }
				if (s.slag == Slag::Hus) { auto i = foer.find(s.nr); if (i == foer.end()) foer[s.nr] = s; else KREV(i->second.x == s.x && i->second.y == s.y && i->second.b == s.b && i->second.fro == s.fro, "et hus flyttet seg"); KREV(p.Gate(s.dor, s.gate), "døra vender ikke mot en gate"); }
				if (s.slag == Slag::Aaker) { auto i = aaker.find(s.nr); if (i == aaker.end()) aaker[s.nr] = s; else KREV(i->second.x == s.x && i->second.y == s.y, "et jorde flyttet seg"); }
			}
			KREV(p.Finn(Slag::Baal, 0) && p.Finn(Slag::Lager, 0), "torget mangler noe");
			for (int y = p.y0; y <= p.y1; ++y) for (int x = p.x0; x <= p.x1; ++x) if (p.Gate(x, y)) { KREV(fri(x, y), "gaten går i vannet"); if (hus % 10 == 1) for (const Flekk& f : Sti(p, x, y)) KREV(f.x >= 0 && f.y >= 0 && f.b > 0 && f.h > 0 && f.x + f.b <= 32 && f.y + f.h <= 32, "tråkket går ut av ruten"); }
			if (hus % 13 == 6 && by % 6 < 1 + (hus == 6))
			{
				nabo::Folkeflokk folk; for (int i = 0; i < g.folk; ++i) folk.push_back({fro, i + 1, Slump(rng, 120), g.biom});
				std::vector<Figur> sist; int spor = 0;
				for (int dag = 5; dag < 7; ++dag) for (int t = 0; t < DOGN; ++t)
				{
					const auto naa = Folk(p, folk, dag, t, by % 5 == 0); KREV(naa.size() == folk.size(), "noen mangler");
					for (size_t i = 0; i < naa.size(); ++i)
					{
						const Figur& f = naa[i]; if (!sist.empty()) KREV(std::abs(f.x - sist[i].x) + std::abs(f.y - sist[i].y) < 1.0 / TAKT + 1e-6, "noen hoppet");
						if (f.gjor == Gjor::Inne) continue; ++ute; gaar += f.gjor == Gjor::Gaar; if (t % 7) continue;
						KREV(!Vegg(p, f.x, f.y) || f.gjor == Gjor::Gaar, "noen står i en vegg"); KREV(fri(int(std::floor(f.x)), int(std::floor(f.y))), "noen går i vannet"); if (f.gjor == Gjor::Gaar && Vegg(p, f.x, f.y)) ++spor;
					}
					if (t % ((NATT - 400) / 5) == 700) for (size_t i = 0; i < naa.size(); ++i) for (size_t j = 0; j < i; ++j) if (const Figur &f = naa[i], &h = naa[j]; f.gjor == Gjor::Baerer && (h.gjor == Gjor::Baerer || h.gjor == Gjor::Leker)) KREV(std::abs(f.x - h.x) >= 0.5 || std::abs(f.y - h.y) >= 0.4, "to står oppå hverandre ved lageret");
					if (t == DOGN - 1) for (const Figur& f : naa) KREV(f.gjor == Gjor::Inne || f.gjor == Gjor::Vakt, "noen er ute når det blir morgen");
					sist = naa;
				}
				KREV(spor == 0, "noen gikk gjennom noe");
				const auto en = Folk(p, folk, 9, 2000, false), to = Folk(p, folk, 9, 2000, false); for (size_t i = 0; i < en.size(); ++i) KREV(en[i].x == to[i].x && en[i].y == to[i].y && en[i].gjor == to[i].gjor, "ikke likt hver gang");
			}
		}
		// en forlatt by har ruiner på de samme stedene
		g.hus = 9; g.lever = false; const Plan d = Lag(g, fri); for (const Sted& s : d.steder) if (s.slag == Slag::Ruin) KREV(foer.count(s.nr) && foer[s.nr].x == s.x, "ruinen står ikke der huset var"); else KREV(s.slag != Slag::Hus && s.slag != Slag::Baal, "noen bor i en forlatt by"); KREV(Folk(d, {{fro, 1, 30, g.biom}}, 5, 2000, false).empty(), "folk i en forlatt by");
		// besøk og flokker på vei
		nabo::Flokk f; for (int i = 0; i < 1 + by % 14; ++i) f.hvem.push_back({fro, i + 1, 30, g.biom}); const Leir l = Besok(f, cx, cy, fri); KREV(l.folk.size() == f.hvem.size(), "noen på besøk mangler");
		for (size_t i = 0; i < l.folk.size(); ++i) for (size_t j = 0; j < i; ++j) KREV(std::hypot(l.folk[i].x - l.folk[j].x, l.folk[i].y - l.folk[j].y) > 0.5, "to på besøk står oppå hverandre");
		const double vx = by % 3 - 1, vy = by % 5 - 2, vl = std::max(1.0, std::hypot(vx, vy)); const auto r = Rekke(f, [&](double bak) { return ferdsel::Punkt{cx - vx / vl * bak, cy - (vx || vy ? vy : 1.0) / vl * bak}; }, [](int, int) { return false; }, [](int, int) { return false; }); KREV(r.size() == f.hvem.size(), "noen i flokken mangler"); for (size_t i = 0; i < r.size(); ++i) for (size_t j = 0; j < i; ++j) KREV(std::hypot(r[i].x - r[j].x, r[i].y - r[j].y) > 0.5, "to i flokken går oppå hverandre");
	}
	printf("byplan: %lld sjekker, %d feil. Hus: %d til %d, og %.0f %% av folkene ute er på vei et sted\n", sjekker, feil, minst, flest, 100.0 * gaar / std::max(1, ute)); return feil ? 1 : 0;
}
