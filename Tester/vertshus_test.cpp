// Én kveld på kroa, uten bygda: plassene, maten, hvem som blir kjent, fortellingene og lagringen.
#include "../Source/Gardsspill/Kjerne/Vertshus.h"
#include <algorithm>
#include <cstdio>
#include <random>
#include <set>
#include <sstream>
using namespace gard::vertshus;

static long long sjekker = 0; static int feil = 0;
static void Krev(bool ok, const char* hva) { ++sjekker; if (!ok && ++feil <= 30) printf("  FEIL: %s\n", hva); }

static void Grenser()
{
	const std::vector<Gjest> alene{{0, true, true}, {0, true, true}};
	Krev(Kveld(alene, 2, 0, 1) == Utfall{} && Kveld(alene, 2, -1, 1) == Utfall{}, "en stengt kro");
	auto u = Kveld(alene, -1, 2, 1); Krev(u.inne.size() == 1 && u.spiser.empty() && u.gladere.empty() && u.kjent.empty(), "alene uten mat"); Krev(u.overnatter == u.inne && u.forteller == 0 && *Historie(u.historie), "den reisende forteller");
	u = Kveld({{1, false, true}}, 2, 3, 1); Krev(u.gladere == u.inne && u.spiser.size() == 1 && u.historie == -1 && u.forteller == -1, "én sulten gjest");
	u = Kveld({{1, false, false}}, 9, 3, 1); Krev(u.spiser.empty() && u.gladere.empty(), "den mette får ikke mat");
	u = Kveld({{1, false, true}, {1, true, false}, {2, false, false}}, 9, 9, 1); Krev(u.inne.size() == 3 && u.kjent.size() == 2 && u.gladere.size() == 3 && u.spiser == std::vector<int>{0}, "reisende har egne numre");
	Krev(Historier() >= 30 && !*Historie(-1) && !*Historie(Historier()), "fortellingene");
}

static void Kvelder(uint32_t fro, std::set<int>& historier)
{
	std::mt19937 r(fro);
	for (int kveld = 0; kveld < 20; ++kveld)
	{
		const int mat = int(r() % 25), plasser = int(r() % 35), n = int(r() % 40); const uint32_t slump = uint32_t(r()); std::vector<Gjest> l; for (int j = 0; j < n; ++j) l.push_back({j / 2, j % 2 == 0, r() % 2 == 0}); if (n) l.push_back(l.front());
		const Utfall u = Kveld(l, mat, plasser, slump); Krev(Kveld(l, mat, plasser, slump) == u, "samme start gir samme kveld");
		const std::set<int> inne(u.inne.begin(), u.inne.end()); int sultne = 0; std::set<int> reisende, prat; for (const int g : inne) { Krev(g >= 0 && g < n, "ukjent gjest"); sultne += l[size_t(g)].sulten; if (l[size_t(g)].reisende) reisende.insert(g); }
		Krev(inne.size() == u.inne.size() && int(inne.size()) == std::min(n, plasser), "aldri flere enn det er plass til, og ingen to ganger");
		Krev(int(u.spiser.size()) == std::min(sultne, mat) && std::set<int>(u.spiser.begin(), u.spiser.end()).size() == u.spiser.size(), "ett måltid til hver sulten, så lenge det er mat"); for (const int g : u.spiser) Krev(inne.count(g) && l[size_t(g)].sulten, "bare de sultne spiser");
		for (const auto& [a, b] : u.kjent) { Krev(a != b && inne.count(a) && inne.count(b), "ingen møter seg selv eller en utenfor"); prat.insert(a); prat.insert(b); } Krev(inne.size() < 2 || prat == inne, "alle har noen å snakke med");
		Krev(u.gladere.size() == (inne.size() > 1 ? inne.size() : u.spiser.size()), "mat eller selskap gjør en glad");
		Krev(std::set<int>(u.overnatter.begin(), u.overnatter.end()) == reisende && u.overnatter.size() == reisende.size(), "de reisende sover der"); Krev(reisende.empty() ? u.forteller == -1 && u.historie == -1 : reisende.count(u.forteller) == 1 && u.historie >= 0, "bare reisende forteller"); if (u.historie >= 0) historier.insert(u.historie);
	}
}

static void Lagring()
{
	Kroer k; k.hus[7].gjester = {3, 1, 9}; k.hus[7].sist = {4, 6, 2, 3, 5, "Ada \"Red\" Moe", "Oakrest"}; k.hus[12]; k.glad = {{1, 4}, {3, 3}};
	std::stringstream f; Skriv(f, k); Kroer ny; Krev(Les(f, ny) && ny == k, "lagringen gir det samme"); { std::stringstream t; Skriv(t, {}); Kroer x = k; Krev(Les(t, x) && x.Tom(), "tom"); }
	for (const char* s : {"", "-1 0", "1 7 13 0", "1 7 2 3 3 -1 0 0 0 -1 \"\" \"\" 0", "1 0 0 -1 0 0 0 -1 \"\" \"\" 0", "1 7 0 4 2 3 0 -1 \"\" \"\" 0", "1 7 0 4 2 1 0 999 \"\" \"\" 0", "1 7 0 4 2 1 0 -1 \"\" \"\"", "0 1 -4 2", "0 2 4 2 4 3"}) { std::istringstream i(s); Kroer x = k; Krev(!Les(i, x) && x == k, s); }
}

int main()
{
	Grenser(); Lagring(); std::set<int> historier; for (uint32_t fro = 1; fro <= 100; ++fro) Kvelder(fro, historier); Krev(int(historier.size()) == Historier(), "alle fortellingene blir brukt");
	printf("vertshus: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
