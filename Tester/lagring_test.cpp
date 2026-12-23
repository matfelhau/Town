// Kjør fra prosjektroten eller oppgi mappen med GARD*.txt som første argument.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
using namespace gard;

static void Krev(bool ok, const char* hva)
{
	if (!ok) throw std::runtime_error(hva);
}

static void Regnskap(const Bygd& g)
{
	long long sum[VARER] = {};
	for (const auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v)
	{
		Krev(t.varer[v] >= 0, "negativ beholdning"); sum[v] += t.varer[v];
	}
	for (const Folk& f : g.folk) if (f.antall)
	{
		Krev(f.antall > 0 && f.vare >= 0 && f.vare < VARER, "ugyldig last"); sum[f.vare] += f.antall;
	}
	for (int v = 0; v < VARER; ++v) Krev(sum[v] == g.laget[v] - g.brukt[v], "regnskapet stemmer ikke");
}

static void Prov(const std::string& mappe, const std::string& merke)
{
	std::ifstream fil(mappe + "/" + merke + ".txt", std::ios::binary);
	Krev(fil.is_open(), "mangler fil");
	const std::string s((std::istreambuf_iterator<char>(fil)), {});
	Krev(s.starts_with(merke + " "), "feil merke i filen");
	Bygd g; Krev(g.Last(s), "kan ikke laste");
	Krev(g.Dag() == 1 && g.tikk == 180, "feil starttid");
	Krev(g.folk.size() == 2 && g.folk[0].navn == "Ida" && g.folk[1].navn == "Bo", "feil folk");
	auto bygg = [&](int x, int y, Slag slag, int b, int h) {
		const Ting* t = g.Paa(x, y);
		Krev(t && t->slag == slag && t->x == x && t->y == y && t->b == b && t->h == h, "feil bygning");
	};
	bygg(8, 6, Slag::Baal, 1, 1); bygg(2, 2, Slag::Hus, 4, 3); bygg(10, 3, Slag::Lager, 3, 2);
	Krev(g.Antall(VED) == 11 && g.Antall(STEIN) == 7 && g.Antall(FISK) == 9 && g.Antall(KAAL) == 15, "feil varer");
	Regnskap(g);
	for (int dag = 0; dag < 3; ++dag)
	{
		for (int i = 0; i < DOGN; ++i) g.Tikk();
		Krev(g.Dag() == dag + 2, "feil dag"); Regnskap(g);
	}
	const std::string ny = g.Lagre(); Bygd kopi;
	Krev(kopi.Last(ny) && kopi.Lagre() == ny, "lagring og lasting endrer bygda");
	for (int i = 0; i < DOGN; ++i) { g.Tikk(); kopi.Tikk(); }
	Regnskap(kopi); Krev(g.Lagre() == kopi.Lagre(), "ulik utvikling etter lasting");

	const std::string forrige = g.Lagre();
	Krev(!g.Last(s.substr(0, s.size() / 2)) && g.Lagre() == forrige, "avkortet fil ble godtatt eller endret bygda");
	std::string skadet = s; skadet[s.find(' ') + 1] = 'X'; // ugyldig kartbredde
	Krev(!g.Last(skadet) && g.Lagre() == forrige, "ødelagt fil ble godtatt eller endret bygda");
}

int main(int n, char** arg)
{
	int feil = 0;
	for (int v = 2; v <= 6; ++v)
	{
		const std::string merke = "GARD" + std::to_string(v);
		try { Prov(n > 1 ? arg[1] : "Tester/lagringer", merke); std::cout << merke << " OK\n"; }
		catch (const std::exception& e) { std::cerr << merke << " FEIL: " << e.what() << '\n'; ++feil; }
	}
	return feil ? 1 : 0;
}
