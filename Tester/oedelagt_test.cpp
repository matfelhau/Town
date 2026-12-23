// Kjør fra prosjektroten. Bruk -fsanitize=address,undefined -fno-sanitize-recover=all.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
using namespace gard;

static int avvist = 0, godtatt = 0;
static std::string tilfelle;

static void Prov(const std::string& s, const std::string& navn, bool original = false)
{
	tilfelle = navn;
	std::cerr << navn << '\n'; // siste linje viser inngangen ved krasj eller heng
	Bygd g;
	if (!g.Last(s))
	{
		if (original) throw std::runtime_error("kan ikke laste originalen");
		++avvist; return;
	}
	const int dag = g.Dag();
	for (int i = 0; i < 3 * DOGN; ++i) g.Tikk();
	if (g.Dag() != dag + 3) throw std::runtime_error("tre døgn gikk ikke");
	if (!original) ++godtatt;
}

static void Skad(const std::string& s, const std::string& merke, int versjon)
{
	const size_t n = s.find_last_not_of(" \t\r\n") + 1;
	if (n < 16 || !s.starts_with("GARD")) throw std::runtime_error("mangler lagring " + merke);
	const int tid = versjon < 7 ? 3 : 6;
	auto felt = [&](int nr) {
		size_t p = 0;
		while (nr--) p = s.find_first_not_of(" \t\r\n", s.find_first_of(" \t\r\n", p));
		return p;
	};
	const auto navn = merke + " frø " + s.substr(felt(tid + 2), felt(tid + 3) - felt(tid + 2) - 1);
	Prov(s, navn + " original", true);
	for (size_t k : {size_t(0), size_t(4), felt(tid), n / 5, n / 2, n * 4 / 5, n - 1})
		Prov(s.substr(0, k), navn + " kutt ved byte " + std::to_string(k));
	auto bytt = [&](int nr, const std::string& tall) {
		const auto p = felt(nr);
		Prov(std::string(s).replace(p, s.find_first_of(" \t\r\n", p) - p, tall),
			navn + " felt " + std::to_string(nr) + " = " + tall);
	};
	bytt(1, "0"); bytt(2, "4097"); bytt(tid, "-1"); bytt(tid, "2147483648");
	if (tid == 6) { bytt(3, "1"); bytt(4, "0"); bytt(5, "1001"); }
	bytt(tid + 2, "42");
}

int main()
{
	try
	{
		for (int v = 2; v <= 9; ++v)
		{
			const auto merke = "GARD" + std::to_string(v);
			std::ifstream fil("Tester/lagringer/" + merke + ".txt", std::ios::binary);
			const std::string s((std::istreambuf_iterator<char>(fil)), {});
			Skad(s, merke, v);
			if (v == 9)
			{
				Bygd ny;
				if (!ny.Last(s)) throw std::runtime_error("kan ikke lage ny lagring");
				for (int i = 0; i < DOGN; ++i) ny.Tikk();
				Skad(ny.Lagre(), "ny", 9);
			}
		}
		if (!avvist || !godtatt) throw std::runtime_error("ventet både avviste og kjørbare lagringer");
		std::cout << avvist << " avvist, " << godtatt << " skadde lagringer kjørte tre døgn\n";
	}
	catch (const std::exception& e) { std::cerr << tilfelle << " FEIL: " << e.what() << '\n'; return 1; }
}
