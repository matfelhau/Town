#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <random>
#include <stdexcept>
using namespace gard;

static void Start(Bygd& g, int fro)
{
	g.NyDal(fro);
	g.Bygg(Slag::Hus, 23, 18);
	const Jobb jobb[] = {Jobb::Bygg, Jobb::Hogg, Jobb::Gruve, Jobb::Baer};
	for (int i = 0; i < 4; ++i) g.GiJobb(g.folk.at(i).id, jobb[i]);
}

int main(int argc, char**)
{
	for (int fro : {11, 29, 47})
	{
		Bygd a, b;
		try
		{
			Start(a, fro); Start(b, fro);
			std::mt19937 rng(fro);
			bool arbeid = false, frakt = false, sovn = false;
			for (int i = 1; i <= DOGN * 4; ++i)
			{
				a.Tikk(); b.Tikk();
				bool last = rng() % 733 == 0;
				for (const auto& f : a.folk)
				{
					auto treff = [&](bool vilkaar, bool& sett) {
						if (vilkaar && !sett && rng() % 7 == 0) last = sett = true;
					};
					treff(f.plan.gjor == Gjor::Arbeid && f.plan.igjen > 0 && !f.steg, arbeid);
					treff(f.antall > 0 && f.steg > 0, frakt);
					treff(f.plan.gjor == Gjor::Sov && !f.steg && a.Natt(), sovn);
				}
				if (!last && i % DOGN) continue;
				const auto s = a.Lagre();
				if (s != b.Lagre()) throw std::runtime_error("ulik utvikling");
				if (argc > 1) std::cout << s << '\n';
				if (last)
				{
					Bygd ny;
					if (!ny.Last(s) || ny.Lagre() != s) throw std::runtime_error("ulik etter lasting");
					b = std::move(ny);
				}
			}
			if (!arbeid || !frakt || !sovn) throw std::runtime_error("mangler arbeid, frakt eller søvn");
			std::cout << "Frø " << fro << " OK\n";
		}
		catch (const std::exception& e) { std::cerr << "Frø " << fro << ", tikk " << a.tikk << ": " << e.what() << "\n"; return 1; }
	}
}
