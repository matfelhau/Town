// C49. g++ -std=c++20 -O2 -pthread Verktoy/rasjoner.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/rasjoner
// /tmp/rasjoner [antall frø]. Som i rasjon_test får folk spise hver 20. tikk om dagen, uten gangtid eller ny mat.
#include "../Source/Gardsspill/Kjerne/Livslop.h"
#include "../Source/Gardsspill/Kjerne/Rasjon.h"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <random>
#include <string_view>
using namespace gard;
using namespace gard::rasjon;

constexpr int VOKSNE = 6, BARN = 4, VINTER = tall::VINTERDAGER[2], AAR = person::AAR;
struct Folk
{
	int id = 0, mett = 0, tom = 0, spist = 0;
	bool barn = false, svak = false, kritisk = false;
	livslop::Liv liv; person::Person hvem;
};
struct Tall
{
	int dag = -2; Porsjon forslag = Porsjon::Full;
	long long varte = 0, svakeV = 0, svakeB = 0, kritiske = 0, dode = 0, berget = 0;
};

static void Vinter(unsigned fro, int mat, Porsjon valg, bool raad, int fra, int vent, Tall& sum)
{
	std::mt19937 kast(fro);
	std::vector<Folk> folk(VOKSNE + BARN);
	int id = 0;
	for (auto& f : folk)
	{
		f.id = ++id; f.barn = f.id > VOKSNE;
		f.mett = tall::SULT_SPISER + int(kast() % tall::MAALTID);
	}
	Bygda b{VOKSNE, BARN, mat, AAR - VINTER + 1 + fra};
	Rasjon r;
	if (!raad) Velg(r, valg, b.dag);
	int varte = VINTER * DOGN, dode = 0;
	for (int dag = fra; dag < VINTER; ++dag, ++b.dag)
	{
		b.tilVaar = dag < 0 ? 0 : VINTER - dag; b.overVinter = VINTER - dag;
		if (raad && dag >= fra + vent && Raadet(r, b) == Raad::Spar)
		{
			const auto p = Forslag(b);
			if (Velg(r, p, b.dag))
			{
				if (sum.dag == -2) { sum.dag = dag; sum.forslag = p; }
				else if (sum.dag != dag || sum.forslag != p) sum.dag = -3;
			}
		}
		for (int t = 0; t < DOGN; ++t)
		{
			if (raad && t % (DOGN / TRYGT) == 0) SeEtter(r, b);
			const bool natt = t >= NATT;
			for (auto& f : folk)
			{
				f.mett = std::max(0, f.mett - (natt ? tall::SULT_NATT : tall::SULT_DAG) * (f.barn ? familie::BARN_PORSJON : 100) / 100);
				f.tom += !f.mett;
				if (!f.svak && f.mett < tall::SULT_SVAK) { f.svak = true; ++(f.barn ? sum.svakeB : sum.svakeV); }
				if (natt || t % 20 || f.mett >= tall::SULT_SPISER || !b.mat) continue;
				const bool kritisk = livslop::Trinn(f.liv, person::Dodsfall::Sult) >= livslop::KRITISK;
				if (!FaarSpise(r, b, f.barn, f.id, f.spist, kritisk)) continue;
				f.mett = std::min(tall::METT, f.mett + tall::MAALTID); ++f.spist;
				if (!--b.mat) varte = dag * DOGN + t + 1;
			}
		}
		std::vector<livslop::En> alle;
		for (auto& f : folk) alle.push_back({f.id, &f.liv, &f.hvem, {f.barn, f.barn ? 0 : familie::ALDER_VOKSEN, f.spist, f.tom, 0}});
		const auto m = livslop::NyMorgen(alle, kast());
		for (auto& f : folk)
		{
			f.tom = f.spist = 0;
			if (!f.kritisk && f.liv.sult >= livslop::KRITISK) { f.kritisk = true; ++sum.kritiske; }
			if (f.id == m.dod) { --(f.barn ? b.barn : b.voksne); ++dode; }
		}
		if (m.dod >= 0) std::erase_if(folk, [&](const Folk& f) { return f.id == m.dod; });
	}
	sum.varte += varte; sum.dode += dode; sum.berget += !dode;
}

int main(int argc, char** argv)
{
	int antall = 50;
	if (argc > 2) return 2;
	if (argc == 2)
	{
		const std::string_view s = argv[1];
		const auto [slutt, feil] = std::from_chars(s.data(), s.data() + s.size(), antall);
		if (feil != std::errc{} || slutt != s.data() + s.size() || antall < 1) return 2;
	}
	std::printf("%d frø. %d voksne og %d barn. %d vinterdager. Høst tar med siste høstdag, varighet regnes fra vinterstart.\n", antall, VOKSNE, BARN, VINTER);
	std::puts("Dag 0 er siste høstdag.\nStart   Mat Valg          Døgn  Svake V   Barn  Kritiske   Døde   Alle lever %  Valgt etter råd");
	const auto rad = [&](int mat, const char* navn, Porsjon valg, bool raad = false, int fra = 0, int vent = 0) {
		Tall s;
		for (int i = 0; i < antall; ++i) Vinter(unsigned(i + 1), mat, valg, raad, fra, vent, s);
		const double n = antall;
		std::printf("%-7s %3d %-12s %5.2f %8.2f %6.2f %9.2f %6.2f %10.1f", fra ? "Høst" : "Vinter", mat, navn,
			s.varte / (n * DOGN), s.svakeV / n, s.svakeB / n, s.kritiske / n, s.dode / n, 100 * s.berget / n);
		if (s.dag == -3) std::printf("  Varierer");
		else if (s.dag >= -1) std::printf("  Dag %d %s", s.dag + 1, Navn(s.forslag));
		std::puts("");
	};
	for (int mat : {30, 40, 50, 65, 75, 95})
	{
		rad(mat, "Full", Porsjon::Full); rad(mat, "Halv", Porsjon::Halv); rad(mat, "Barn", Porsjon::BarnaForst);
		rad(mat, "Råd", Porsjon::Full, true); rad(mat, "Vent ett", Porsjon::Full, true, 0, 1);
	}
	for (int mat : {55, 71, 72})
	{
		rad(mat, "Halv", Porsjon::Halv, false, -1); rad(mat, "Råd", Porsjon::Full, true, -1);
	}
}
