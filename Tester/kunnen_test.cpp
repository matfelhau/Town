#include "../Source/Gardsspill/Kjerne/Kunnen.h"
#include <iostream>
#include <random>
#include <set>
#include <sstream>
using namespace gard::kunnen;
using gard::person::Fag;
using gard::person::Person;

static int feil = 0;
static void Krev(bool ok, const char* hva, int fro = 1)
{
	if (!ok && ++feil < 10) std::cerr << "Frø " << fro << " " << hva << "\n";
}

static Kunnen Last(const Kunnen& k, int fro)
{
	std::stringstream fil; Skriv(fil, k); Kunnen t;
	Krev(Les(fil, t) && t == k, "ulik etter lasting", fro);
	return t;
}

static void Oving()
{
	std::set<Slag> sett[gard::person::FAG];
	for (int fro = 1; fro <= 1000; ++fro)
	{
		std::mt19937 rng(fro);
		Person p; Kunnen k;
		for (int& t : p.trekk) t = int(rng()%3)-1;
		for (int f = 1; f < gard::person::FAG; ++f)
		{
			std::set<Slag> valgt; int sum = 0;
			for (int grense : {3000, 6000, 9000})
			{
				p.ferdighet[f] = grense-1;
				Krev(Velg(k, Fag(f), p, rng()) == Slag::Ingen, "bonus før grensen", fro);
				p.ferdighet[f] = grense;
				auto kopi = Last(k, fro); const uint32_t slump = rng();
				const auto s = Velg(k, Fag(f), p, slump);
				Krev(s != Slag::Ingen && valgt.insert(s).second && *Navn(s), "mangler unikt valg", fro);
				Krev(Velg(kopi, Fag(f), p, slump) == s && kopi == k, "ulik fortsettelse", fro);
				Krev(Velg(k, Fag(f), p, rng()) == Slag::Ingen, "valgte to ganger ved samme grense", fro);
				sett[f].insert(s);
				const int n = Bonus(k, s);
				Krev(n > 0 && n <= 15, "prosent utenfor grensen", fro); sum += n;
			}
			Krev(sum <= 30 && valgt.size() == 3, "for mange eller for store bonuser", fro);
			const Kunnen foer = k;
			for (int n : {0, 10000})
			{
				p.ferdighet[f] = n;
				Krev(Velg(k, Fag(f), p, rng()) == Slag::Ingen && k == foer, "bonus ble borte eller kom en fjerde", fro);
			}
			int etter = 0; for (Slag s : valgt) etter += Bonus(k,s);
			Krev(etter == sum, "en tidligere fordel har endret styrke", fro);
		}
		Last(k, fro);
	}
	std::set<Slag> alle;
	for (int f = 1; f < gard::person::FAG; ++f)
	{
		Krev(sett[f].size() >= 3, "for få alternativer i et fag");
		for (Slag s : sett[f]) Krev(alle.insert(s).second, "samme fordel i flere fag");
	}
	Krev(int(alle.size()) == int(Slag::Antall)-1, "fordel ble aldri valgt");
}

static void Trekk()
{
	int forsiktig = 0, modig = 0; std::set<Slag> forste;
	for (int fro = 1; fro <= 1000; ++fro)
	{
		Person p; p.ferdighet[int(Fag::Hogg)] = 3000;
		Kunnen a, b;
		p.trekk[int(gard::person::Akse::Mot)] = -1;
		const Slag s = Velg(a,Fag::Hogg,p,fro);
		forste.insert(s); forsiktig += s == Slag::TryggHogst;
		p.trekk[int(gard::person::Akse::Mot)] = 1;
		modig += Velg(b,Fag::Hogg,p,fro) == Slag::TryggHogst;
	}
	Krev(forste.size() > 1 && forsiktig > modig, "trekk og slump må påvirke første valg");
}

int main()
{
	Oving(); Trekk();
	Kunnen k; Person p;
	Krev(Velg(k,Fag::Ingen,p,1) == Slag::Ingen && Velg(k,Fag::Antall,p,1) == Slag::Ingen, "ugyldig fag");
	Krev(Bonus(k,Slag::Ingen) == 0 && Bonus(k,Slag::Kvalitet) == 0, "bonus uten øving");
	p.ferdighet[int(Fag::Hogg)] = 3000; Velg(k,Fag::Hogg,p,1);
	for (const char* tekst : {"","2 0","1 -1","1 99","1 1 0","1 1 -1","1 1 999","1 2 1","1 2 1 1","1 4 1 2 3 4"})
	{
		const auto foer = k; std::istringstream fil(tekst);
		Krev(!Les(fil,k) && k == foer, "ugyldig lagring skrev over valgene");
	}
	std::cout << "Frø 1–1000, " << gard::person::FAG-1 << " fag, " << feil << " feil\n";
	return feil ? 1 : 0;
}
