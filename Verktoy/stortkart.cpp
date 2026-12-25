// g++ -std=c++20 -O2 -pthread Verktoy/stortkart.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/stortkart
// Uten argumenter: ett frø, ett år. /tmp/stortkart 20 spiller ti år på hvert av frøene 1 til 20, ett om gangen.
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <charconv>
#include <cstdio>
#include <climits>
#include <string_view>
using namespace gard;

static int Folketall(const Bygd& g)
{
	int n = int(g.folk.size());
	for (const auto& ferd : g.ferder) n += int(ferd.folk.size());
	return n;
}

static void Spill(int fro, int aar)
{
	Bygd g; g.NyVerden(fro, Bygd::STOR); Provespiller p;
	int dro = 0, minst = Folketall(g), tomDag = 0;
	constexpr int TIKK_PER_AAR = 4 * AARSDAGER * DOGN, HVER = 100;
	for (int a = 1; a <= aar; ++a)
	{
		for (int t = 0; t < TIKK_PER_AAR; ++t)
		{
			if (t % HVER == 0) p.Tikk(g, HVER - 1); // Styr bygger flere sengeplasser når det er én igjen
			g.Tikk();
			for (const auto& h : g.hendelser) dro += h.slag == Hendelse::Dro;
			g.hendelser.clear();
			minst = std::min(minst, Folketall(g));
			if (!minst && !tomDag) tomDag = g.Dag();
		}
		std::printf("%d,%d,%d,%d,%d,%d,%d,%d,%lld,%d,%d", fro, a, Folketall(g), minst, g.Sengene(), g.Mat(), g.Antall(VED), dro, g.Sett(), tomDag, p.mal);
		for (auto av : {person::Dodsfall::Alder, person::Dodsfall::Sult, person::Dodsfall::Kulde, person::Dodsfall::Sykdom,
			person::Dodsfall::Angrep, person::Dodsfall::Drap, person::Dodsfall::Torst, person::Dodsfall::Bitt}) std::printf(",%lld", g.dode[int(av)]);
		std::puts(""); std::fflush(stdout);
	}
}

int main(int argc, char** argv)
{
	int antall = 1, aar = argc == 1 ? 1 : 10, forste = 1;
	const auto tallvalg = [](std::string_view s, int& n) {
		const auto [slutt, feil] = std::from_chars(s.data(), s.data() + s.size(), n);
		return feil == std::errc{} && slutt == s.data() + s.size() && n > 0;
	};
	if (argc > 4 || (argc > 1 && !tallvalg(argv[1], antall)) || (argc > 2 && !tallvalg(argv[2], aar)) || aar > 10 ||
		(argc > 3 && !tallvalg(argv[3], forste)) || forste > INT_MAX - (antall - 1))
	{
		std::fputs("Bruk: stortkart [antall frø [år 1-10 [første frø]]]\n", stderr);
		return 2;
	}
	// Lager og folk ved årsslutt. Minst, første tomme dag (0 hvis ingen), utflyttinger og dødsfall gjelder fra start.
	std::puts("fro,aar,folk,minst,senger,mat,ved,dro,sett,tomDag,maal,alder,sult,kulde,sykdom,angrep,drap,torst,bitt");
	for (int i = 0; i < antall; ++i) Spill(forste + i, aar);
}
