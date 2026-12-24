// navnevalgkobling_test [antall frø] [første frø]
#include "../Source/Gardsspill/Kjerne/Navnevalgkobling.h"
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>

using namespace gard;
using namespace gard::navnevalgkobling;
#define PROV(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

static Bok LastBok(const Bok& bok)
{
	std::stringstream fil;
	Skriv(fil, bok);
	Bok lest;
	PROV(Les(fil, lest) && lest == bok);
	return lest;
}

static void Kontroll()
{
	Bygd g; g.NyDal(1);
	auto& a = g.folk.at(0); auto& b = g.folk.at(1);
	int venn = g.folk.at(2).id;
	a.person.kjente[venn].tall = person::VENN;
	Folk barn; barn.id = 100000; barn.barn = true; barn.mor = a.id; barn.far = b.id; barn.navn = a.navn;
	livslop::Grav grav; grav.hvem.id = 200000; grav.hvem.navn = "Liv Ann"; a.mor = grav.hvem.id;
	g.graver.push_back(grav); g.folk.push_back(barn);
	Bok bok;
	PROV(Fodte(g, bok, 1).size() == 1);
	const auto& v = bok.barn.at(barn.id);
	PROV(v.navn == "Liv Ann" && v.barn.fadder == venn);
	Bok lest = LastBok(bok);
	++barn.id;
	g.folk.push_back(barn);
	PROV(Fodte(g, bok, 1) == Fodte(g, lest, 1) && bok == lest);
	PROV(bok.barn.at(barn.id).navn != v.navn && Fodte(g, bok, 1).empty());
}

struct Tall
{
	int fodt = 0, fadder = 0, lik = 0, start = 0, endret = 0;
	std::set<std::string> navn;
};

static void Spill(int fro, Tall& tall)
{
	Bygd g, uten; g.NyDal(fro); uten.NyDal(fro);
	Provespiller med, vanlig;
	Bok bok, lest;
	std::cout << "Frø " << fro;
	constexpr int AAR = 4 * AARSDAGER;
	for (int dag = 1; dag <= 2 * AAR; ++dag)
	{
		for (int t = 0; t < DOGN; ++t) {
			if (dag <= 5) { med.Tikk(g, 100); vanlig.Tikk(uten, 100); }
			g.Tikk(); uten.Tikk();
		}
		const auto nye = Fodte(g, bok, fro);
		if (dag > AAR) PROV(Fodte(g, lest, fro) == nye && lest == bok);
		for (int id : nye)
		{
			const auto& v = bok.barn.at(id);
			const Folk* k = g.Finn(id);
			PROV(k && !v.navn.empty());
			const Folk* f = g.Finn(v.barn.fadder);
			PROV(v.barn.fadder < 0 || (f && !f->barn && f->id != k->mor && f->id != k->far));
			bool lik = false, start = false;
			for (const auto& p : g.folk) if (p.id != id)
			{
				const auto& navn = bok.barn.contains(p.id) ? bok.barn.at(p.id).navn : p.navn;
				lik |= navn == v.navn;
				start |= navn.substr(0, 2) == v.navn.substr(0, 2);
			}
			++tall.fodt; tall.fadder += f != nullptr; tall.lik += lik; tall.start += start;
			tall.endret += k->navn != v.navn; tall.navn.insert(v.navn);
			std::cout << " " << g.Dag() << ":" << v.navn << "/" << (f ? f->navn : "-");
		}
		PROV(g.Lagre() == uten.Lagre());
		g.hendelser.clear(); uten.hendelser.clear();
		if (dag == AAR) { lest = LastBok(bok); PROV(g.Last(g.Lagre())); }
	}
	std::cout << std::endl;
}

int main(int argc, char** argv)
{
	try
	{
		int n = argc > 1 ? std::stoi(argv[1]) : 10, fra = argc > 2 ? std::stoi(argv[2]) : 1;
		if (n <= 0 || n > 1000 || fra < 1 || fra > 1000000) return 2;
		Kontroll();
		Bok b; std::istringstream feil("99 1"), kortFil("1 1");
		PROV(!Les(feil, b) && !Les(kortFil, b));
		Tall tall;
		for (int i = 0; i < n; ++i) Spill(i + fra, tall);
		if (n == 10 && fra == 1) PROV(tall.fodt > 0);
		std::cout << "Fødte " << tall.fodt << ", ulike navn " << tall.navn.size() << ", fadder " << tall.fadder
			<< ", like " << tall.lik << ", lik start " << tall.start << ", endret " << tall.endret << '\n';
	}
	catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
