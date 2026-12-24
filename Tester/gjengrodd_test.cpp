#include "../Source/Gardsspill/Kjerne/Gjengrodd.h"
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <sstream>

using namespace gard::gjengrodd;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Gjengroing: %s\n", hva); std::exit(1); }
}

static Tomt Last(const Tomt& t)
{
	std::stringstream s; Skriv(s, t); Tomt ny;
	Krev(Les(s, ny) && ny == t, "ulik tomt etter lasting");
	return ny;
}

static void Riving(Materialer pris)
{
	Tomt t; Materialer sist = pris;
	for (int dag = 0; dag <= 5 * AAR; ++dag)
	{
		Tomt kopi = Last(t);
		const auto igjen = Riv(kopi, pris);
		Krev(igjen.ved >= 0 && igjen.ved <= sist.ved && igjen.stein >= 0 && igjen.stein <= sist.stein, "mer tilbake enn før");
		if (pris.ved == 30 && dag % AAR == 0)
		{
			Krev(igjen.ved < sist.ved && igjen.stein < sist.stein, "ingen nedgang ved nytt steg");
			if (!dag) Krev(igjen == Materialer{24, 8}, "feil gjenbruk ved riving");
		}
		sist = igjen;
		kopi = Last(kopi);
		const Steg slutt = dag < 5 * AAR ? Steg::Revet : Steg::Skog;
		Krev(Riv(kopi, pris) == Materialer{} && Morgen(kopi, false) == slutt && !KanBo(kopi), "riving to ganger");
		Morgen(t, false);
	}
	Krev(sist == Materialer{}, "materialer fra skog");
}

int main()
{
	Tomt t, lik;
	constexpr Steg ventet[] = {Steg::Hus, Steg::Mose, Steg::Efoey, Steg::Smaatraer, Steg::Ruin, Steg::Skog};
	for (int dag = 0; dag < 6 * AAR; ++dag)
	{
		Krev(Naa(t).steg == ventet[dag / AAR] && KanBo(t) == (dag < 4 * AAR), "feil steg eller innflytting");
		if (KanBo(t))
		{
			Tomt hjem = t;
			for (int d = 0; d < 6 * AAR; ++d) Morgen(hjem, true);
			Krev(hjem == t, "bebodd hus gror");
			Krev(Morgen(hjem, false) == Morgen(lik, false) && hjem == lik, "ny fraflytting");
		}
		else Morgen(lik, true); // en feilaktig beboer på en ruin kan ikke stoppe skogen
		if (dag == 2 * AAR + 1) lik = Last(lik);
		Morgen(t, false); Krev(t == lik, "ulik fortsettelse");
	}
	Krev(t.tommeDager == 5 * AAR, "skog fortsetter å eldes");
	Riving({30, 10}); Riving({}); Riving({1, 0}); Riving({0, 1}); Riving({INT_MAX, INT_MAX});
	Tomt ny;
	Krev(Riv(ny, {-1, 20}) == Materialer{} && ny == Tomt{}, "negativ pris");
	for (const char* feil : {"2 0 0", "1 -1 0", "1 99999 0", "1 60 1", "1 0 2", "1 0"})
	{
		std::istringstream s(feil); Krev(!Les(s, t) && t == lik, "ødelagt lagring");
	}
	std::puts("Gjengroing: steg, innflytting, riving og lagring OK.");
}
