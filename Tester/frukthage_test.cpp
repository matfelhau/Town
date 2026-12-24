#include "../Source/Gardsspill/Kjerne/Frukthage.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

using namespace gard::frukthage;
static void Krev(bool ok, const char* hva) { if (!ok) { std::cerr << hva << '\n'; std::exit(1); } }
static std::string Lagre(const Tre& t) { std::ostringstream ut; Skriv(ut, t); return ut.str(); }
static Tre Last(const Tre& t, Tid naa)
{
	std::istringstream inn(Lagre(t)); Tre ny;
	Krev(Les(inn, ny, naa) && ny == t, "lagring endret treet"); return ny;
}
static void Proev(int sort, int vinter)
{
	const Sort& s = SORTER[sort]; const int start = 2 * gard::tall::AARSDAGER + 1;
	Krev(s.senavling > 0 && s.senavling < s.avling && s.gammel > BAERER, "gamle trær skal gi mindre");
	Tre t{sort, start}, annet = t;
	for (int dag = start; dag <= 100 * AAR; ++dag)
	{
		const int aar = (dag - 1) / AAR + 1, dato = (dag - 1) % AAR + 1;
		const Tid naa{dag, aar, dato >= start && dato <= AAR - vinter};
		const int ventet = dato != start || aar <= 2 ? 0 : aar <= s.gammel ? s.avling : s.senavling;
		Krev(Avling(t, naa) == ventet, "feil mengde på treet");
		if (aar == 3 && dato == start) annet = Last(annet, naa);
		Krev(Host(t, naa) == ventet && Host(annet, naa) == ventet, "ulik avling");
		if (aar == 3 && dato == start) t = Last(t, naa);
		Krev(Host(t, naa) == 0 && Avling(t, naa) == 0, "samme tre høstet to ganger");
		Krev(t == annet, "ulik fortsettelse");
	}
}
int main()
{
	for (int i = 0; i < int(std::size(SORTER)); ++i) for (int vinter : gard::tall::VINTERDAGER) Proev(i, vinter);
	const int dag = 2 * gard::tall::AARSDAGER + 2;
	Tre t{0, dag};
	Krev(!Host(t, {dag + 2 * AAR - 1, 3, true}), "mangler én dag på to år");
	const Tid moden{dag + 2 * AAR, 3, true};
	Krev(Host(t, moden) == SORTER[0].avling, "bærer på toårsdagen");
	Krev(Host(t, {moden.dag + 3 * AAR, 6, true}) == SORTER[0].avling, "tapte avlinger skal ikke samle seg");
	const Tre foer = t; const Tid naa{dag + 5 * AAR, 6, true};
	for (const std::string s : {"2 0 1 0", "1 -1 1 0", "1 999 1 0", "1 0 0 0", "1 0 999 0", "1 0 1 -1", "1 0 1 7", "1 0 1 2", "1 0 1"})
	{
		std::istringstream inn(s); Krev(!Les(inn, t, naa) && t == foer, "godtok feil lagring eller endret treet");
	}
	std::cout << "Frukthage OK, " << std::size(SORTER) << " sorter i 100 år\n";
}
