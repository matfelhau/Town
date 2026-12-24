// Ett frø i ett år. Med argumentet full kjøres hele målingen på ti frø.
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include "../Source/Gardsspill/Kjerne/Verdikobling.h"
#include <cstdio>
#include <cstdlib>
#include <sstream>
using namespace gard;
using namespace gard::verdikobling;

static constexpr int AAR = 4 * AARSDAGER;

static void Krev(bool ok, const char* hva)
{
	if (!ok) { std::fprintf(stderr, "Verdikobling: %s\n", hva); std::exit(1); }
}

struct Maal
{
	int n = 0, ved = 0, naboved = 0, mat = 0, nabomat = 0, samlet = 0, hus = 0, dyrest = 0;
	void Tell(const Bygd& g, const Oversikt& v)
	{
		// Samme folk, hus og varer hos begge. Nabobyen regner alle tre matvarene som ett slag.
		nabo::By by;
		for (const auto& f : g.folk) by.folk.push_back({0, f.id, f.barn ? 0 : nabo::VOKSEN});
		by.hus = int(g.Alle(Slag::Hus).size());
		by.lager[nabo::Mat] = g.Mat(); by.lager[nabo::Ved] = g.Antall(VED); by.lager[nabo::Stein] = g.Antall(STEIN);
		const auto pris = [&](nabo::Gods vare) { return nabo::Verdi(by, vare, g.Vinterdager()); };
		const auto& l = v.felles;
		const int dager = AAR - (g.Dag() - 1) % AAR;
		for (int j = 0; j < VARER; ++j) Krev(l[j] == verdi::Lager{g.Antall(Vare(j)), by.Folk(), dager}, "felleslager");
		Krev(verdi::Verdi(STEIN, l[STEIN]) == pris(nabo::Stein), "ulik steinpris");
		++n; ved += verdi::Verdi(VED, l[VED]); naboved += pris(nabo::Ved);
		for (Vare j : {FISK, KAAL, BAER}) mat += verdi::Verdi(j, l[j]);
		nabomat += pris(nabo::Mat); samlet += verdi::Verdi(FISK, {g.Mat(), by.Folk(), dager});

		std::map<int, int> bor;
		for (const auto& f : g.folk) if (const int id = g.Hjem(f); id >= 0) ++bor[id];
		Krev(v.hus.size() == bor.size(), "antall husstander");
		for (auto [id, folk] : bor)
		{
			const auto& varer = v.hus.at(id); ++hus;
			for (int j = 0; j < VARER; ++j)
			{
				Krev(varer[j] == verdi::Lager{0, folk, dager}, "husstand");
				dyrest += verdi::Verdi(j, varer[j]) == verdi::Verdi(j, {0,0,0});
			}
		}
	}
};

struct Spill
{
	Bygd g; Provespiller p;
	void Dogn() { for (int t = 0; t < DOGN; ++t) { p.Tikk(g, 100); g.Tikk(); g.hendelser.clear(); } }
};

int main(int argc, char**)
{
	const bool full = argc > 1;
	const int halvveis = full ? AAR : AAR / 2;
	Maal aar[4];
	for (unsigned i = 1; i <= (full ? 10u : 1u); ++i)
	{
		Spill med, uten, lastet;
		med.g.NyDal(7919u * i); uten.g.NyDal(7919u * i);
		Oversikt kopi;
		for (int d = 0; d < 2 * halvveis; ++d)
		{
			const auto v = Morgen(med.g);
			aar[int(med.g.Tid())].Tell(med.g, v);
			if (d == halvveis)
			{
				Krev(lastet.g.Last(med.g.Lagre()), "last bygda"); lastet.p = med.p;
				std::ostringstream o; Skriv(o, v);
				std::istringstream inn(o.str()); Krev(Les(inn, kopi) && kopi == v, "last verdiene");
				std::istringstream kortDel(o.str().substr(0, o.str().size() / 2));
				Krev(!Les(kortDel, kopi) && kopi == v, "avbrutt del endret verdiene");
			}
			if (d >= halvveis)
			{
				if (d > halvveis) kopi = Morgen(lastet.g);
				Krev(kopi == v, "andre verdier etter lasting");
				lastet.Dogn();
			}
			med.Dogn(); uten.Dogn();
			const auto fasit = uten.g.Lagre();
			Krev(med.g.Lagre() == fasit, "koblingen endret bygda");
			if (d >= halvveis) Krev(lastet.g.Lagre() == fasit, "annen fortsettelse etter lasting");
		}
	}
	int hus = 0;
	for (const auto& a : aar)
	{
		Krev(a.n > 0, "mangler årstid"); hus += a.hus;
		std::printf("%d morgener: ved %.1f mot %.1f, mat per slag %.1f, samlet %.1f mot %.1f, %d husstander, %d/%d maksimumspriser\n",
			a.n, double(a.ved)/a.n, double(a.naboved)/a.n, double(a.mat)/(3*a.n), double(a.samlet)/a.n, double(a.nabomat)/a.n, a.hus, a.dyrest, a.hus*VARER);
	}
	Krev(hus > 0, "ingen bebodde hus");
}
