// Prøver folk fra andre byer slik spilleren møter dem: at de er de samme hele tiden, kledd etter det de gjør, og klare til å flytte inn. Kjør fra roten av repoet, for den leser Content/Bilder/folk.txt
#include "../Source/Gardsspill/Kjerne/Gjester.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>
using namespace gard; using namespace gard::gjester; using nabo::Aerend; using nabo::Flokk; using nabo::Verden;

static int feil = 0;
#define KREV(ok, hva) do { if (!(ok) && ++feil <= 20) std::cout << "FEIL: " << (hva) << "\n"; } while (0)

static nabo::Bygda Vi(const Kart& k) { nabo::Bygda b; b.x = k.sx; b.y = k.sy; b.folk = 18; b.voksne = 12; b.vakter = 2; b.lager[nabo::Mat] = 400; b.lager[nabo::Ved] = 300; return b; }

int main()
{
	std::ifstream inn("Content/Bilder/folk.txt", std::ios::binary); const std::string tekst((std::istreambuf_iterator<char>(inn)), {}); auto deler = std::make_shared<katalog::Katalog>();
	if (!deler->Les(tekst)) { std::cout << "FEIL: " << deler->feil << "\n"; return 1; }
	const katalog::Katalog& K = *deler; const Hjem hjemme{99, Biom::Skog}; int sett = 0, handlere = 0, flyktninger = 0, flyttet = 0; std::set<std::string> navnene;
	for (uint32_t fro = 1; fro <= 3; ++fro)
	{
		const Kart k = LagKart(fro); nabo::Bygda vi = Vi(k); Verden v = nabo::NyeByer(k, fro, vi); Gjestebok bok(deler); bok.Oppdater(v, hjemme);
		std::vector<int> farger; for (int i = -1; i < std::min(6, int(v.byer.size())); ++i) farger.push_back(bok.Merke(i));
		KREV(std::set<int>(farger.begin(), farger.end()).size() == farger.size(), "bygda og de nærmeste byene skal ha hver sin farge");
		for (int dag = 1; dag <= 200; ++dag)
		{
			vi.dag = dag; const auto nytt = nabo::NyMorgen(v, vi); bok.Oppdater(v, hjemme);
			for (int i = -1; i + 1 < int(farger.size()); ++i) KREV(bok.Merke(i) == farger[size_t(i + 1)], "en by skal beholde fargen");
			for (const Flokk& f : v.flokker) if (f.fra != nabo::VI) for (size_t i = 0; i < f.hvem.size(); ++i)
			{
				const Innbygger& q = f.hvem[i]; const Gjest g = bok.Finn(q, false), igjen = bok.Finn(q, false); ++sett; navnene.insert(g.navn);
				KREV(g.navn == igjen.navn && g.drakt == igjen.drakt && g.bakgrunn == igjen.bakgrunn, "samme person skal være lik hver gang");
				KREV(g.navn == folkelag::Innbygger(K, {q.fro, q.biom}, q.nr, nabo::Levd(q.alder)).navn, "navnet skal følge personen"); KREV(g.by == f.fra && g.rolle != Rolle::Hjemme, "de er på reise fra byen flokken kommer fra");
				if (g.rolle == Rolle::Handler) { ++handlere; KREV(f.aerend == Aerend::Handel && i == 0, "bare den første i en handelsflokk er handler"); }
				KREV(g.drakt.farge[int(drakt::Plass::Skjerf)] == bok.Merke(f.fra), "de reisende skal bære fargen til byen");
				const auto b = std::find_if(v.byer.begin(), v.byer.end(), [&](const nabo::By& s) { return s.fro == q.fro; }); if (b != v.byer.end()) KREV(g.bakgrunn.find(b->navn) != std::string::npos, "bakgrunnen skal nevne byen: " + g.bakgrunn);
				KREV(g.bakgrunn.find('*') == std::string::npos && g.bakgrunn.size() < 200, "bakgrunnen er feil: " + g.bakgrunn);
			}
			for (const nabo::Nyhet& n : nytt) if (n.slag == nabo::Nyhet::Flyktninger) { folkelag::Navneliste tatt; for (const Innbygger& q : n.hvem)
			{
				const Gjest g = bok.Finn(q, true, Rolle::Flyktning, n.by); ++flyktninger; KREV(g.by == n.by && g.rolle == Rolle::Flyktning, "en flyktning kommer fra byen i nyheten");
				const Menneske m = bok.Innflytter(q, tatt); KREV(std::find(tatt.begin(), tatt.end(), m.navn) == tatt.end(), "to i bygda skal ikke hete det samme"); tatt.push_back(m.navn);
				KREV(m.alder == nabo::Levd(q.alder) && m.bakgrunn == g.bakgrunn, "den som flytter inn, er den samme som kom");
			} }
		}
		for (size_t b = 0; b < v.byer.size(); ++b) for (const Innbygger& q : v.byer[b].folk) if (q.fro != v.byer[b].fro) { const Gjest& g = bok.Finn(q, false); ++flyttet; KREV(g.by == int(b) && g.rolle == Rolle::Hjemme, "en som har flyttet, bor i den nye byen"); }
		// en fange går i grått, også om vinteren, og er ellers den samme
		for (const nabo::By& b : v.byer) for (const Innbygger& q : b.folk) for (const bool vinter : {false, true})
		{
			const Gjest hjem = bok.Finn(q, vinter), g = bok.Finn(q, vinter, Rolle::Fange, nabo::VI); KREV(g.navn == hjem.navn, "en fange beholder navnet"); KREV(g.drakt.pynt.empty(), "en fange har ikke pynt");
			for (const drakt::Plass p : {drakt::Plass::Topp, drakt::Plass::Arm, drakt::Plass::Lag, drakt::Plass::Bunn}) KREV(g.drakt.farge[int(p)] == drakt::Graatre, "en fange går i grått");
		}
		// en som heter det samme som en i bygda, får et annet navn, men er ellers den samme
		for (const nabo::By& b : v.byer) if (!b.folk.empty())
		{
			const Innbygger& q = b.folk[0]; const Menneske a = bok.Innflytter(q, {}); Menneske c = bok.Innflytter(q, {a.navn}); KREV(c.navn != a.navn, "navnet var opptatt"); c.navn = a.navn; KREV(c == a, "bare navnet skal endres"); break;
		}
		// den samme verdenen fra en bygd med en annen farge, som når en annen lagring lastes
		for (uint32_t h = 1; h <= 8; ++h)
		{
			const Hjem annen{h, Biom::Eng}; Gjestebok ny(deler); ny.Oppdater(v, annen); bok.Oppdater(v, hjemme); std::vector<Innbygger> ute; for (const Flokk& f : v.flokker) ute.insert(ute.end(), f.hvem.begin(), f.hvem.end());
			for (const Innbygger& q : ute) { bok.Finn(q, false); bok.Finn(q, false, Rolle::Reisende, nabo::VI); }
			bok.Oppdater(v, annen); for (const Innbygger& q : ute) KREV(bok.Finn(q, false).drakt == ny.Finn(q, false).drakt && bok.Finn(q, false, Rolle::Reisende, nabo::VI).drakt == ny.Finn(q, false, Rolle::Reisende, nabo::VI).drakt, "klærne har fargene fra den forrige bygda");
		}
		// en annen verden med den samme boka skal gi det samme som en ny bok
		const Kart k2 = LagKart(fro + 50); const Verden w = nabo::NyeByer(k2, fro + 50, Vi(k2)); bok.Oppdater(w, hjemme); Gjestebok ny(deler); ny.Oppdater(w, hjemme);
		for (size_t b = 0; b < w.byer.size(); ++b) { KREV(bok.Merke(int(b)) == ny.Merke(int(b)), "fargene henger igjen etter lasting"); for (const Innbygger& q : w.byer[b].folk) { const Gjest x = bok.Finn(q, true); KREV(x.drakt == ny.Finn(q, true).drakt, "klærne henger igjen etter lasting"); } }
	}
	KREV(sett > 0 && handlere > 0 && flyktninger > 0, "prøven så ikke alle slags gjester");
	std::cout << sett << " ganger noen var på reise, " << navnene.size() << " navn, " << handlere << " handlere, " << flyktninger << " flyktninger, " << flyttet << " bor i en annen by enn de er født i\n" << (feil ? "gjester_test feilet" : "gjester_test OK") << "\n"; return feil != 0;
}
