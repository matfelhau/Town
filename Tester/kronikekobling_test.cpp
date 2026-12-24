// Ett frø i ett år. Med argumentet full kjøres hele målingen på ti frø.
#include "../Source/Gardsspill/Kjerne/Kronikekobling.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdlib>
#include <iostream>
#include <sstream>
using namespace gard;
namespace k = gard::kronike;

static void Krev(bool ok, const char* hva, int fro = 0, int dag = 0)
{
	if (!ok) { std::cerr << hva << ", fro " << fro << ", dag " << dag << '\n'; std::exit(1); }
}

static void NavnOgVinter()
{
	Bygd g; g.NyDal(91); k::Kronike bok;
	Hendelse h{}; h.slag = Hendelse::Par; h.folk = g.folk[0].id; g.folk[0].partner = g.folk[1].id;
	k::Meld(bok, g, h);
	Krev(bok.Alle().size() == 1 && bok.Alle()[0].hvem == g.folk[0].navn + " and " + g.folk[1].navn, "to navn");
	g.savnede.resize(1); g.graver.resize(3); g.graver[1].hvem.navn = "Ada"; g.graver[2].hvem.navn = "Bo";
	k::Graver(bok, g, 1);
	Krev(bok.Alle().size() == 3 && bok.Alle()[1].hvem == "Ada" && bok.Alle()[2].hvem == "Bo", "bare nye graver");
	g.tikk = 3 * AARSDAGER * DOGN;
	h.slag = Hendelse::Vinter; k::Meld(bok, g, h);
	Krev(bok.Alle().size() == 3, "vanlig vinter");
	h.slag = Hendelse::Kaldt; k::Meld(bok, g, h); ++g.tikk; k::Meld(bok, g, h);
	g.tikk += 4 * AARSDAGER * DOGN; k::Meld(bok, g, h);
	Krev(bok.Alle().size() == 5 && bok.Alle()[3].slag == k::HardVinter && bok.Alle()[4].slag == k::HardVinter, "to harde vintre");
}

static void Spill(int fro, bool full)
{
	Bygd g, uten; g.NyDal(fro * 7919u); uten.NyDal(fro * 7919u);
	Provespiller p, q;
	k::Kronike bok, fasit;
	k::Grunnlegg(bok, g); k::Grunnlegg(fasit, g);
	const int antallAar = full ? (fro == 1 ? 3 : 2) : 1;
	const int dager = antallAar * 4 * AARSDAGER;
	std::vector<int> tomter;
	int fodt = 0, par = 0, dode = 0;
	for (int dag = 1; dag <= dager; ++dag)
	{
		for (int t = 0; t < DOGN; ++t)
		{
			const auto graver = g.graver.size();
			p.Tikk(g, 100); q.Tikk(uten, 100);
			tomter = g.Alle(Slag::Tomt);
			g.Tikk(); uten.Tikk();
			for (const auto& h : g.hendelser)
			{
				k::Meld(bok, g, h); k::Meld(fasit, g, h);
				fodt += h.slag == Hendelse::Fodt; par += h.slag == Hendelse::Par; dode += h.slag == Hendelse::Dod;
			}
			k::Graver(bok, g, graver); k::Graver(fasit, g, graver);
			// I prøven ser vi etter tomter som ble bygg i dette tikket.
			for (int id : tomter) if (auto i = g.ting.find(id); i != g.ting.end() && i->second.slag != Slag::Tomt)
			{
				k::Ferdig(bok, g, i->second); k::Ferdig(fasit, g, i->second);
			}
			g.hendelser.clear(); uten.hendelser.clear();
		}
		Krev(g.Lagre() == uten.Lagre(), "ulik bygd", fro, dag);
		Krev(bok.Alle() == fasit.Alle(), "ulik bok", fro, dag);
		if (dag == dager / 2)
		{
			std::stringstream s; k::Skriv(s, bok); bok = {};
			Krev(k::Les(s, bok) && bok.Alle() == fasit.Alle(), "lesing", fro, dag);
			Krev(g.Last(g.Lagre()), "lasting", fro, dag);
		}
	}
	int n[k::Antall] = {};
	for (const auto& e : bok.Alle()) ++n[e.slag];
	Krev(n[k::Grunnlagt] == 1 && n[k::Fodsel] == fodt && n[k::Bryllup] == par && n[k::Dod] == dode, "antall", fro);
	if (fro == 1) for (int aar = 1; aar <= antallAar; ++aar) std::cout << aar << " | " << bok.Side(aar) << std::endl;
	std::cout << fro << " | " << fodt << " barn, " << par << " par, " << dode << " dode, " << n[k::Bygg] << " bygg" << std::endl;
}

int main(int argc, char**)
{
	const bool full = argc > 1;
	NavnOgVinter();
	for (int i = 1; i <= (full ? 10 : 1); ++i) Spill(i, full);
}
