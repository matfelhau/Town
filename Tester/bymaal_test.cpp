// Prøver målene for byen: at de teller riktig, at det som ikke angår bygda ennå, hoppes over, at rekken alltid tar slutt, og at de verken endrer bygda eller lagringen.
#include "../Source/Gardsspill/Kjerne/Bymaal.h"
#include <cstdio>
#include <set>
using namespace gard;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", s, __LINE__); } while (0)

static int Nr(const char* tekst) { for (int i = 0; i < bymaal::ANTALL; ++i) if (std::string(bymaal::Tekst(i)) == tekst) return i; KREV(false, tekst); return 0; }

int main()
{
	const int hjem = Nr("A house for every family"), tjue = Nr("Grow to 20 people"), by = Nr("Meet another town"), lager = Nr("Build a great storehouse"), barnebarn = Nr("See a grandchild born here"), alliert = Nr("Win an ally"), mur = Nr("Raise a wall around the town");
	std::set<std::string> tekster; for (int i = 0; i < bymaal::ANTALL; ++i) tekster.insert(bymaal::Tekst(i)); KREV(int(tekster.size()) == bymaal::ANTALL && !*bymaal::Tekst(-1) && !*bymaal::Tekst(bymaal::ANTALL), "alle målene har hver sin tekst"); KREV(!bymaal::Se(Bygd(), -1).gjelder && !bymaal::Se(Bygd(), bymaal::ANTALL).gjelder, "et nummer utenfor tabellen gjelder ikke");

	Bygd g; g.Start(40, 30); g.NyTing(Slag::Baal, 20, 12); std::vector<int> f; for (int i = 0; i < 4; ++i) f.push_back(g.NyFolk("F" + std::to_string(i), 16 + i, 14));
	KREV(!bymaal::Se(g, hjem).gjelder && !bymaal::Se(g, lager).gjelder && !bymaal::Se(g, by).gjelder && !bymaal::Se(g, alliert).gjelder && !bymaal::Se(g, mur).gjelder && !bymaal::Se(g, barnebarn).gjelder, "det som ikke finnes ennå, gjelder ikke"); KREV(bymaal::Neste(g, 0) == tjue, "da er folketallet det første");

	// hjem til familiene
	g.Finn(f[0])->partner = f[1]; g.Finn(f[1])->partner = f[0]; bymaal::Naa n = bymaal::Se(g, hjem); KREV(n.gjelder && n.har == 0 && n.av == 1 && bymaal::Neste(g, 0) == hjem, "et par uten hus"); g.NyTing(Slag::Hus, 6, 6, 4, 3); n = bymaal::Se(g, hjem); KREV(n.har == 1 && n.Naadd(), "paret har et hus");
	{ const int k = g.NyFolk("K", 18, 15); Folk& b = *g.Finn(k); b.barn = true; b.mor = f[0]; b.far = f[1]; b.alder = 1; } KREV(bymaal::Se(g, hjem).av == 1, "barnet hører til foreldrene");
	{ const int k = g.NyFolk("L", 18, 16); Folk& b = *g.Finn(k); b.barn = true; b.mor = f[2]; b.far = -1; b.alder = 1; } KREV(bymaal::Se(g, hjem).av == 2, "en voksen med barn er også en familie");

	// barnebarnet, også når den som er født her, er død
	KREV(bymaal::Se(g, barnebarn).gjelder && !bymaal::Se(g, barnebarn).Naadd(), "barn, men ingen barnebarn"); { Bygd b = g; Folk& barn = b.folk.back(); barn.mor = b.folk[4].id; KREV(bymaal::Se(b, barnebarn).Naadd(), "barnebarnet er født"); livslop::Grav d; d.hvem.id = b.folk[4].id; d.hvem.mor = f[0]; d.hvem.far = f[1]; b.graver.push_back(d); b.folk.erase(b.folk.begin() + 4); KREV(bymaal::Se(b, barnebarn).Naadd(), "forelderen er død, men husket"); }

	// lageret og muren
	g.NyTing(Slag::Lager, 12, 6, 3, 2); n = bymaal::Se(g, lager); KREV(n.har == 1 && n.av == Bygd::NIVAAER, "lageret er på første nivå"); for (int i = 0; i < 59; ++i) g.NyTing(Slag::Mur, i % 40, 24 + i / 40); n = bymaal::Se(g, mur); KREV(n.gjelder && n.har == 59 && !n.Naadd(), "59 ruter mur"); g.NyTing(Slag::Port, 5, 27, 2, 1); KREV(bymaal::Se(g, mur).Naadd(), "porten teller to, og mer enn nok er nådd");

	// de andre byene: bare det bygda vet, teller
	{
		Bygd b; b.NyVerden(3, 41); KREV(!b.utland.byer.empty(), "det finnes andre byer"); nabo::Vet& v = b.utland.vet[0]; v = {}; KREV(bymaal::Se(b, by).gjelder && !bymaal::Se(b, by).Naadd() && !bymaal::Se(b, alliert).gjelder, "ingen kjente byer");
		v.dag = 1; v.lever = true; KREV(!bymaal::Se(b, by).Naadd(), "bare hørt om"); v.sett = v.kjenner = true; KREV(bymaal::Se(b, by).Naadd() && bymaal::Se(b, alliert).gjelder && !bymaal::Se(b, alliert).Naadd() && !bymaal::Se(b, mur).gjelder, "møtt"); v.tillit = nabo::UVENN; KREV(bymaal::Se(b, mur).gjelder, "en fiendtlig by gir grunn til en mur"); v.alliert = true; KREV(bymaal::Se(b, alliert).Naadd(), "alliert");
	}

	// et klikk går rundt alle som er åpne, og kommer tilbake til det første
	{ std::set<int> sett; int i = bymaal::Neste(g, 0); const int forst = i; for (int k = 0; k < bymaal::ANTALL + 2; ++k) { const bymaal::Naa q = bymaal::Se(g, i); KREV(q.gjelder && !q.Naadd() && q.har >= 0 && q.har < q.av, "bare det som ikke er nådd"); sett.insert(i); i = bymaal::Neste(g, i + 1); } KREV(sett.size() > 3 && sett.count(forst), "klikket går rundt"); }

	// rekken tar slutt når alt er nådd, og å se på den endrer ingenting
	{ Bygd b; b.Start(40, 30); b.NyTing(Slag::Baal, 20, 12); for (int i = 0; i < 80; ++i) b.NyFolk("F" + std::to_string(i), i % 40, 14 + i / 40); KREV(bymaal::Neste(b, 0) == bymaal::ANTALL, "alt som gjelder, er nådd"); b.maalnr = bymaal::FORST + bymaal::ANTALL; const std::string s = b.Lagre(); for (int i = -2; i < 14; ++i) { bymaal::Se(b, i); bymaal::Neste(b, i); } KREV(b.Lagre() == s, "å se på målene endrer ikke bygda"); Bygd c; KREV(c.Last(s) && c.maalnr == b.maalnr, "målet er med i lagringen"); }
	printf("bymaal: %d sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
