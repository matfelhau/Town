// Prøver at en ødelagt lagring enten avvises eller gir en bygd som kan gå videre. Kjør fra prosjektroten.
// Uten argument prøves faste skader i toppen av filen. Med et tall, for eksempel 20000, prøves også så mange tilfeldige skader i hele filen.
// De tilfeldige finner fortsatt feil: Last() sjekker ikke alle tall, og lagringen har ingen kontrollsum. Når den har det, skal de være med hver gang.
// Feil i minnet synes best med -fsanitize=address,undefined -fno-sanitize-recover=all.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <stdexcept>
using namespace gard;

static const int NYESTE = 12; // nyeste fil i Tester/lagringer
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

// Bytter ett til tre tall hvor som helst i filen. Samme nummer gir alltid samme skade
static void Tilfeldig(const std::vector<std::string>& alle, int nr)
{
	static const char* TALL[] = {"-1", "0", "1", "2", "7", "40", "999", "100000", "2147483647", "-2147483648", "x"};
	std::mt19937 r(nr); std::string s = alle[r() % alle.size()], navn = "skade " + std::to_string(nr) + " i " + s.substr(0, s.find(' '));
	for (int k = 1 + int(r() % 3); k--;)
	{
		size_t p = s.find_first_of(" \n", r() % s.size()); if (p == s.npos || ++p >= s.size()) continue;
		const size_t til = std::min(s.find_first_of(" \n", p), s.size()); const std::string ny = TALL[r() % std::size(TALL)];
		navn += ", byte " + std::to_string(p) + ": " + s.substr(p, til - p) + " til " + ny; s.replace(p, til - p, ny);
	}
	tilfelle = navn; Bygd g; if (!g.Last(s)) { ++avvist; return; }
	for (int i = 0; i < DOGN; ++i) g.Tikk();
	Bygd k; if (!k.Last(g.Lagre())) throw std::runtime_error("godtok filen, men kan ikke laste sin egen lagring etterpå");
	++godtatt;
}

int main(int n, char** arg)
{
	std::vector<std::string> alle; int feil = 0;
	try
	{
		for (int v = 2; v <= NYESTE; ++v)
		{
			const auto merke = "GARD" + std::to_string(v);
			std::ifstream fil("Tester/lagringer/" + merke + ".txt", std::ios::binary);
			const std::string s((std::istreambuf_iterator<char>(fil)), {});
			Skad(s, merke, v); alle.push_back(s);
			if (v == NYESTE)
			{
				Bygd ny;
				if (!ny.Last(s)) throw std::runtime_error("kan ikke lage ny lagring");
				for (int i = 0; i < DOGN; ++i) ny.Tikk();
				Skad(ny.Lagre(), "ny", NYESTE);
			}
		}
		for (int i = 1, til = n > 1 ? std::stoi(arg[1]) : 0; i <= til; ++i)
			try { Tilfeldig(alle, i); } catch (const std::exception& e) { ++feil; std::cerr << tilfelle << " FEIL: " << e.what() << '\n'; }
		if (!avvist || !godtatt) throw std::runtime_error("ventet både avviste og kjørbare lagringer");
		std::cout << avvist << " avvist, " << godtatt << " skadde lagringer gikk videre, " << feil << " feil\n";
		return feil ? 1 : 0;
	}
	catch (const std::exception& e) { std::cerr << tilfelle << " FEIL: " << e.what() << '\n'; return 1; }
}
