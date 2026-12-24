// Kort: forbildekobling. Fem år på ti frø: forbildekobling 10. Bare frø nummer i: forbildekobling 1 i.
#include "../Source/Gardsspill/Kjerne/Forbildekobling.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
using namespace gard;
using namespace gard::forbildekobling;
#define PROV(x) do { if (!(x)) throw std::runtime_error(std::string("Linje ") + std::to_string(__LINE__) + ": " #x); } while (false)

static Bok Last(const Bok& b)
{
	std::stringstream fil; Skriv(fil, b); Bok kopi; PROV(Les(fil, kopi) && kopi == b); return kopi;
}

static void Kontroll()
{
	Bygd g; g.NyDal(1); Bok bok; PROV(Last(bok) == bok);
	const int a = g.folk[0].id, b = g.folk[1].id, barn = Juks::NyttBarn(g, a, g.folk[0].x, g.folk[0].y); PROV(barn >= 0);
	for (auto& f : g.folk) f.jobb = Jobb::Ingen;
	g.Finn(a)->jobb = Jobb::Hogg; g.Finn(b)->jobb = Jobb::Bygg;
	auto& f = *g.Finn(barn); f.person.kjente[a].tall = f.person.kjente[b].tall = 50;
	f.alder = familie::NESTEN_VOKSEN - 1; PROV(Morgen(bok, g).empty());
	++f.alder; g.tikk += DOGN; const int valgt = std::min(a, b);
	const auto foer = g.Lagre(); PROV(Morgen(bok, g).count(barn) && g.Lagre() == foer);
	PROV(bok.unge.at(barn).forbilde == valgt && Morgen(bok, g).empty()); Bok lest = Last(bok);
	PROV(Juks::Do(g, valgt, person::Dodsfall::Alder));
	for (int n = 1; n < forbilde::DAGER; ++n)
	{
		++g.Finn(barn)->alder; g.tikk += DOGN;
		PROV(Morgen(bok, g) == Morgen(lest, g) && bok == lest && bok.unge.at(barn).savnet);
	}
	PROV(Last(bok).unge.at(barn).yrke != person::Fag::Ingen);
	Bok gammel; Morgen(gammel, g); PROV(gammel.unge.at(barn).dager == forbilde::DAGER);
	g.Finn(barn)->barn = false; g.tikk += DOGN; PROV(Morgen(bok, g).empty() && bok.unge.empty());
	for (const char* feil : {"2 1 0", "1 3 1 12 1", "1 -1 0", "1 3 65537", "1 2 1 -1"})
	{
		std::istringstream fil(feil); Bok u = lest; PROV(!Les(fil, u) && u == lest);
	}
}

struct Valg { int hvem = -1; std::string barn, navn; bool forelder = false, ferdig = false, savnet = false; };
static int Spill(int nr, int dager)
{
	Bygd g, uten; const uint32_t fro = 7919u * nr; g.NyVerden(fro); uten.NyVerden(fro);
	Provespiller p, q; Bok bok, lest; std::map<int, Valg> valg;
	for (int dag = 1; dag <= dager; ++dag)
	{
		for (int t = 0; t < DOGN; ++t) { p.Tikk(g, 100); q.Tikk(uten, 100); g.Tikk(); uten.Tikk(); }
		const auto iDag = Morgen(bok, g);
		if (dag > dager / 2) PROV(iDag == Morgen(lest, g) && bok == lest);
		PROV(g.Lagre() == uten.Lagre()); g.hendelser.clear(); uten.hendelser.clear();
		for (const auto& [id, u] : bok.unge)
		{
			const Folk* f = g.Finn(id); PROV(f && f->barn && iDag.count(id));
			auto& v = valg[id]; v.barn = f->navn; v.ferdig = u.dager == forbilde::DAGER; v.savnet = u.savnet;
			if (v.hvem >= 0) PROV(v.hvem == u.forbilde);
			else if (u.forbilde >= 0)
			{
				const Folk* a = g.Finn(u.forbilde); PROV(a && !a->barn && f->person.kjente.at(a->id).tall > 0);
				v.hvem = a->id; v.navn = a->navn; v.forelder = a->id == f->mor || a->id == f->far;
			}
		}
		if (dag == dager / 2) { lest = Last(bok); PROV(g.Last(g.Lagre())); }
	}
	int med = 0, foreldre = 0, ferdig = 0, savnet = 0, flest = 0; std::map<int, int> antall;
	std::cout << "Fro " << fro;
	for (const auto& [id, v] : valg)
	{
		std::cout << " " << v.barn << "#" << id << (bok.unge.count(id) ? "*=" : "=") << (v.hvem < 0 ? "-" : v.navn + "#" + std::to_string(v.hvem));
		ferdig += v.ferdig; savnet += v.savnet; foreldre += v.forelder;
		if (v.hvem >= 0) { ++med; flest = std::max(flest, ++antall[v.hvem]); }
	}
	std::cout << " unge " << valg.size() << " ferdig " << ferdig << " med " << med << " ulike " << antall.size()
		<< " flest " << flest << " foreldre " << foreldre << " savnet " << savnet << " aktive " << bok.unge.size() << std::endl;
	return int(valg.size());
}

int main(int argc, char** argv)
{
	try
	{
		const int n = argc > 1 ? std::stoi(argv[1]) : 1, fra = argc > 2 ? std::stoi(argv[2]) : 1;
		if (n < 1 || n > 100 || fra < 1 || fra > 1000000) return 2;
		Kontroll(); int barn = 0;
		for (int i = 0; i < n; ++i) barn += Spill(fra + i, argc > 1 ? 5 * person::AAR : 2);
		if (n == 10 && fra == 1) PROV(barn > 0);
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
