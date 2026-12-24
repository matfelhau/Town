// Prøver fangene slik skjermen viser dem: at alle får hver sin plass, at de såre ligger, og at teksten stemmer med hvordan de har det. Kjør fra roten av repoet
#include "../Source/Gardsspill/Kjerne/Fangeleir.h"
#include <cstdio>
#include <cmath>
#include <set>
using namespace gard; using byplan::Gjor; using krigsfolk::Fange;
static int sjekker = 0, feil = 0;
#define KREV(b, s) do { ++sjekker; if (!(b)) { ++feil; printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } } while (0)

int main()
{
	nabo::Folkeflokk hvem; krigsfolk::Krigsfolk k; KREV(fangeleir::Folk(hvem, k, 0, 0, false).empty(), "ingen fanger, ingen figurer");
	for (int i = 1; i <= 12; ++i) { nabo::Innbygger q; q.fro = 7; q.nr = i; q.alder = 30; hvem.push_back(q); krigsfolk::NyFange(k, {7u, i}, "Ivar", 2, i == 1 || i == 2, 10); }
	k.fanger[1].hjulpet = true; k.fanger[3].trives = krigsfolk::TRIVES;
	const auto dag = fangeleir::Folk(hvem, k, 20.5, 30.4, false), natt = fangeleir::Folk(hvem, k, 20.5, 30.4, true); KREV(dag.size() == 12 && natt.size() == 12, "alle er med");
	for (size_t i = 0; i < dag.size(); ++i) { KREV(byplan::Ligger(natt[i].gjor), "alle ligger om natten"); KREV(natt[i].x == dag[i].x && natt[i].y == dag[i].y, "ingen flytter seg når det blir natt"); for (size_t j = 0; j < i; ++j) KREV(std::hypot(dag[i].x - dag[j].x, dag[i].y - dag[j].y) > 1.0, "to fanger sitter ikke oppå hverandre"); }
	KREV(dag[0].gjor == Gjor::Ligger && dag[1].gjor == Gjor::Baare && dag[2].gjor == Gjor::Sitter && dag[3].gjor == Gjor::Prater, "såret, stelt, frisk og fornøyd");
	hvem.push_back({}); KREV(fangeleir::Folk(hvem, k, 0, 0, false).size() == 12, "en som ikke er fange, er ikke med");

	Fange f = k.fanger[0]; auto b = fangeleir::Om(f, "Oakrest", "", 10); KREV(b.tittel == "Ivar, prisoner from Oakrest" && b.fare && b.siden == "Taken today", b.tittel + " / " + b.siden);
	f.hjulpet = true; b = fangeleir::Om(f, "Oakrest", "Bo", 11); KREV(!b.fare && b.helse == "Wounded. Bo tends to them" && b.siden == "Taken yesterday", b.helse); KREV(fangeleir::Om(f, "Oakrest", "", 11).helse == "Wounded, but getting better", "legen er borte");
	f.helse = 100; std::set<std::string> ulike; for (const int t : {krigsfolk::ROMMER, krigsfolk::ROMMER + 1, krigsfolk::TRIVES}) { f.trives = t; ulike.insert(fangeleir::Om(f, "Oakrest", "", 14).trives); } KREV(ulike.size() == 3 && fangeleir::Om(f, "Oakrest", "", 14).helse == "Healthy", "tre ulike svar på hvordan de har det");
	printf("fangeleir: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
