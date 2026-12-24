// Samme prøve på begge revisjoner. Se Dokumenter/Gjennomgang/fart-bolk-2.md.
#include "../Tester/storbygd.h"
#include <chrono>
#include <cstdio>
#include <cstring>

static bool Maal(int folk, int tikk)
{
	using Klokke = std::chrono::steady_clock;
	auto g = storbygd::Verden(432,306,432,306,folk,7);
	if (int(g.folk.size()) != folk) return false;
	const auto start = g.Lagre().size();
	double tid = 0;
	for (int j = 0; j < tikk; ++j)
	{
		const auto a = Klokke::now();
		g.Tikk();
		tid += std::chrono::duration<double,std::micro>(Klokke::now()-a).count();
		g.hendelser.clear();
	}
	const auto fil = g.Lagre();
	std::printf("%d %zu %d %.3f %zu %zu\n",folk,g.folk.size(),tikk,tid/tikk,start,fil.size());
	std::fflush(stdout);
	return true;
}

int main(int argc, char** argv)
{
	const bool kort = argc == 2 && !std::strcmp(argv[1],"kort");
	if (argc != 1 && !kort) return 2;
	std::puts("folk_start folk_slutt tikk us_per_tikk byte_start byte_slutt");
	for (int folk : {30,100}) if (!Maal(folk,kort ? 300 : gard::DOGN)) return 1;
}
