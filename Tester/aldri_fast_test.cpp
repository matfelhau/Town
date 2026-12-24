// En som går videre med et arbeid står stille med vilje. Følg resten av samme plan i hele tikk.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <algorithm>
#include <iostream>
#include <map>
#include <tuple>
#include <string>

using namespace gard;
constexpr int GRENSE = DOGN / 2;

static auto Nokkel(const Plan& p)
{
	return std::tie(p.gjor,p.jobb,p.behov,p.hvor,p.maal,p.rute,p.sted,p.vare,p.antall,p.begynt);
}

struct Spor
{
	int tikk = -1, x = -1, y = -1, siden = 0;
	Plan plan;

	bool Staar(const Folk& f, int naa, bool medVilje)
	{
		if (medVilje || tikk != naa-1 || x != f.x || y != f.y || Nokkel(plan) != Nokkel(f.plan) || f.plan.igjen < plan.igjen)
			siden = naa;
		tikk = naa; x = f.x; y = f.y; plan = f.plan;
		return naa-siden == GRENSE+1;
	}
};

static bool Ventet(const Bygd& g, const Folk& f)
{
	if (f.steg || !f.bane.empty()) return false;
	if (f.plan.gjor == Gjor::Sov) return g.Natt() || g.Sengeliggende(f);
	if (f.plan.gjor != Gjor::Ingenting) return false;
	return g.Samlingen(f) || (f.friTid > 0 && f.fritid != Fritid::Staa && !f.antall && !f.gaaDit);
}

static bool Grensen()
{
	Folk f; f.x = 4; f.y = 1; f.plan.gjor = Gjor::Lever; f.plan.maal = 9;
	Spor s;
	for (int t = 0; t <= GRENSE; ++t) if (s.Staar(f,t,false)) return false;
	if (!s.Staar(f,GRENSE+1,false) || s.Staar(f,GRENSE+2,false)) return false;
	for (int t = GRENSE+3; t <= 3*GRENSE; ++t) if (s.Staar(f,t,true)) return false;
	for (int t = 3*GRENSE+1; t < 5*GRENSE; ++t)
	{
		if (t == 4*GRENSE) ++f.plan.maal;
		if (s.Staar(f,t,false)) return false;
	}
	f.plan.igjen = 3*GRENSE;
	for (int t = 5*GRENSE; t < 7*GRENSE; ++t)
	{
		--f.plan.igjen;
		if (s.Staar(f,t,false)) return false;
	}
	return true;
}

int main(int argc, char** argv)
{
	if (!Grensen()) return 1;
	const bool kort = argc == 2 && std::string(argv[1]) == "kort";
	const int dager = kort ? 2 : 8*tall::AARSDAGER;
	int feil = 0, lengst = 0;
	for (int fro = 1; fro <= (kort ? 1 : 10); ++fro)
	{
		Bygd g; g.NyVerden(fro,5);
		Provespiller spiller;
		std::map<int,Spor> spor;
		for (int t = 0; t < DOGN*dager; ++t)
		{
			spiller.Tikk(g,100); g.Tikk();
			for (const auto& f : g.folk)
			{
				auto& s = spor[f.id];
				if (s.Staar(f,g.tikk,Ventet(g,f)))
				{
					++feil;
					std::cerr << "Frø " << fro << ", tikk " << s.siden << "–" << g.tikk << ", " << f.navn << " (" << f.id
						<< ") på " << f.x << ',' << f.y << ", " << (f.grunn == Grunn::Uvaer ? "Uvær" : g.Gjoremaal(f)) << ", mål " << f.plan.maal << ", rute "
						<< f.plan.rute << ", igjen " << f.plan.igjen << ", grunn " << int(f.grunn) << '\n';
				}
				lengst = std::max(lengst,g.tikk-s.siden);
			}
			g.hendelser.clear();
		}
		std::cout << "Frø " << fro << ", " << dager << " døgn, " << spor.size() << " personer\n" << std::flush;
	}
	std::cout << "Lengst uten fremgang " << lengst << " tikk, " << feil << " feil\n";
	return feil != 0;
}
