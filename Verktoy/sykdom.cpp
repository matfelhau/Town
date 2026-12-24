// C45. Bygg med g++ -std=c++20 -O2 -pthread Verktoy/sykdom.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/sykdom
// /tmp/sykdom [antall frø] [bare-hus]. Ett utbrudd per frø og oppsett. Her finnes urter, selv om Bygd ennå ikke deler dem ut.
#include "../Source/Gardsspill/Kjerne/Sykdom.h"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <random>
#include <string_view>
using namespace gard;
using namespace gard::sykdom;

struct Tall
{
	long long dager = 0, topp = 0, dode = 0;
	int flest = 0;
};

static bool Spill(int folk, uint32_t fro, bool kald, bool lege, bool urt, bool bareHus, Tall& ut)
{
	// Samme folk, hus, første syke og dagskast i alle åtte oppsett med samme frø.
	std::mt19937 kast(fro);
	std::vector<Syk> syk(folk); std::vector<person::Person> p(folk);
	std::vector<En> alle;
	for (int i = 0; i < folk; ++i)
	{
		p[i].saer = kast();
		Dogn d; d.hus = i / 4; d.barn = i % 10 >= 8;
		d.alder = d.barn ? 0 : i % 10 == 0 ? person::Skropelig(p[i]) : 2 * person::AAR;
		alle.push_back({i, &syk[i], &p[i], d});
	}
	// Legen er en av de voksne. Ved sykdom hviler også legen og ingen andre overtar.
	constexpr int LEGEN = 1;
	Bygda b; b.dag = FRED + 2 * tall::AARSDAGER + 1;
	int start = 0;
	for (; b.dag <= FRED + 100 * person::AAR; ++b.dag)
	{
		const int tid = (b.dag - 1) % person::AAR / tall::AARSDAGER;
		b.host = tid == 2; b.vinter = tid == 3;
		b.lege = lege && !syk[LEGEN].tyngde ? LEGEN : -1;
		for (auto& e : alle)
		{
			auto& d = e.dogn;
			d.kald = kald && start; // fra første natt etter utbruddet
			d.urt = urt && e.syk->tyngde; d.lege = false;
			d.plass = !d.barn && Arbeider(*e.syk, Valg::Hjemme) ? e.id : -1;
			d.naer.clear();
		}
		// Én fast nabo utenfor huset hver, uavhengig av hvor stor bygda er. Ingen ny nabo når noen dør.
		if (!bareHus) for (auto& e : alle) e.dogn.naer.push_back((e.id + folk / 2) % folk);
		if (b.lege >= 0) for (int id : Pasienter(alle, 1)) for (auto& e : alle) if (e.id == id) e.dogn.lege = true;
		const Morgen m = NyMorgen(alle, b, kast());
		if (m.utbrudd) start = b.dag;
		if (!start) continue;
		if (m.dod >= 0)
		{
			++ut.dode;
			std::erase_if(alle, [&](const En& e) { return e.id == m.dod; });
		}
		const int naa = int(std::count_if(alle.begin(), alle.end(), [](const En& e) { return e.syk->tyngde > 0; }));
		if (!naa)
		{
			ut.dager = b.dag - start;
			return true;
		}
		ut.flest = std::max(ut.flest, naa);
	}
	return false;
}

int main(int argc, char** argv)
{
	int antall = 100;
	if (argc >= 2)
	{
		const std::string_view s = argv[1];
		const auto [slutt, feil] = std::from_chars(s.data(), s.data() + s.size(), antall);
		if (feil != std::errc{} || slutt != s.data() + s.size() || antall < 1) return 2;
	}
	if (argc > 3 || (argc == 3 && std::string_view(argv[2]) != "bare-hus")) return 2;
	std::printf("%d utbrudd per rad, %s\n", antall, argc == 3 ? "bare hus" : "én fast nabo hver");
	// Finn vippepunktet med modulens egne regler, også om balansen endres senere.
	person::Person p; Dogn d; d.alder = person::Skropelig(p); Syk s; s.dager = 1;
	for (bool kald : {false, true})
	{
		d.kald = kald; std::printf("Endring for skrøpelig som hviler %s (uten, urt, lege, begge):", kald ? "kaldt" : "varmt");
		for (bool lege : {false, true}) for (bool urt : {false, true})
		{
			d.lege = lege; d.urt = urt; std::printf(" %+d", Endring(s, d, p));
		}
		std::puts("");
	}
	std::puts("Folk  Hjem   Lege Urt   Døgn   Topp  Maks  Døde/100 utbrudd");
	for (int folk : {10, 30, 100}) for (bool kald : {false, true}) for (bool lege : {false, true}) for (bool urt : {false, true})
	{
		Tall sum;
		for (int i = 0; i < antall; ++i)
		{
			Tall en;
			if (!Spill(folk, uint32_t(i + 1), kald, lege, urt, argc == 3, en))
			{
				std::fprintf(stderr, "Ikke avsluttet etter 100 år, frø %d, folk %d, kald %d, lege %d, urt %d\n", i+1, folk, kald, lege, urt);
				return 1;
			}
			sum.dager += en.dager; sum.dode += en.dode; sum.topp += en.flest; sum.flest = std::max(sum.flest, en.flest);
		}
		std::printf("%4d  %-5s  %-3s  %-3s  %5.2f  %5.2f  %4d  %7.2f\n", folk, kald ? "kaldt" : "varmt", lege ? "ja" : "nei", urt ? "ja" : "nei",
			double(sum.dager) / antall, double(sum.topp) / antall, sum.flest, 100.0 * sum.dode / antall);
	}
}
