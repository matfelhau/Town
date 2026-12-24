// Bygg sammen med Kjerne/*.cpp. Se Dokumenter/Gjennomgang/fart200.md for målere i kopier.
#define VEKST_DEL
#include "vekst.cpp"
#include "../Tester/storbygd.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>

// Samme avtrykk og tikkrekkefølge som Prov i Tester/ytelse_test.cpp.
static uint32_t Avtrykk(const std::string& s)
{
	uint32_t h = 2166136261u;
	for (unsigned char c : s) h = (h ^ c) * 16777619u;
	return h;
}

int main(int argc, char** argv)
{
	using namespace vekst;
	for (int n : {50,100,200,300})
	{
		if (argc > 1 && n != std::atoi(argv[1])) continue;
		auto g = storbygd::Verden(432,306,432,306,n);
		if (int(g.folk.size()) != n) return 1;
		for (auto& a : tid) a.second = 0;
		std::vector<double> ms; ms.reserve(gard::DOGN);
		double sum = 0;
		for (int i = 0; i < gard::DOGN; ++i)
		{
			const auto start = Klokke::now();
			g.Tikk();
			ms.push_back(std::chrono::duration<double,std::milli>(Klokke::now()-start).count());
			sum += ms.back(); g.hendelser.clear();
		}
		std::sort(ms.begin(),ms.end());
		std::vector<std::pair<double,std::string>> deler;
		for (const auto& [navn,t] : tid) if (t > 0) deler.emplace_back(t/1000,navn);
		std::sort(deler.rbegin(),deler.rend());
		printf("%d folk, %.2f ms/døgn, %.4f ms/tikk, p99 %.3f ms, verst %.3f ms, avtrykk %08x\n",
			n,sum,sum/ms.size(),ms[ms.size()*99/100],ms.back(),Avtrykk(g.Lagre()));
		for (const auto& [t,navn] : deler) printf("  %6.2f%% %10.2f ms %s\n",100*t/sum,t,navn.c_str());
		fflush(stdout);
	}
}
