// C281. Et ekte markedsbytte ved daggry, øvrige hendelser via utviklerverktøyet uten at klokka går.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <iterator>
#include <cstdio>
#include <cstdlib>
using namespace gard;

static std::string hvor = "oppsett";
static void Krev(bool ok, const std::string& hva)
{
	if (!ok) { std::fprintf(stderr, "%s: %s\n", hvor.c_str(), hva.c_str()); std::exit(1); }
}

static void Regnskap(const Bygd& g)
{
	for (int v = 0; v < VARER; ++v) Krev(Juks::Avvik(g, Vare(v)) == 0, "vare " + std::to_string(v));
	for (int t = 0; t < marked::TING; ++t) Krev(marked::Avvik(g.marked, marked::Kram(t)) == 0, "markedsting " + std::to_string(t));
}

struct Roller { int hus, eier, arving, forelder, drapsmann, offer, gammel; };

static Roller Forbered(Bygd& g)
{
	g.NyVerden(7919, 41);
	const int x = g.folk.front().x, y = g.folk.front().y;
	std::vector<int> hus;
	for (int j = 0; j < 15 && hus.size() < 2; ++j) for (int i = 3; i < 25 && hus.size() < 2; ++i)
		if (g.KanBygge(Slag::Hus, x+i, y+j)) { const int h = Juks::Sett(g, Slag::Hus, x+i, y+j); if (h >= 0) hus.push_back(h); }
	Krev(hus.size() == 2, "trenger to hus");
	for (int i = 0; i < 4; ++i) Krev(Juks::NyVoksen(g, i%2, false, x, y) >= 0, "voksen");
	int par = 0;
	for (const Folk& f : g.folk) if (par < 2 && f.partner < 0 && Juks::FinnPartner(g, f.id) >= 0) ++par;
	Krev(par == 2, "trenger to par");
	// To hushold med hvert sitt overskudd. Også det som legges ut før første marked, må bokføres.
	for (int i = 0; i < 2; ++i)
	{
		const int t = int(i ? marked::Kram::Lys : marked::Kram::Krukke);
		g.marked.skap[hus[i]][t] += 4; g.marked.laget[t] += 4;
	}
	Roller r{};
	r.drapsmann = Juks::NyVoksen(g, true, false, x, y);
	r.offer = Juks::NyVoksen(g, false, false, x, y);
	r.gammel = Juks::NyVoksen(g, false, true, x, y);
	Krev(r.drapsmann >= 0 && r.offer >= 0 && r.gammel >= 0, "mangler folk");
	Juks::Mat(g, 10);
	do { g.Tikk(); } while (!g.Markedsdag() && g.tikk < 4*DOGN);
	Krev(g.Markedsdag() && g.marked.dag == g.Dag() && !g.marked.sist.empty(), "ingen bytter på markedsdagen");
	Krev(g.eiere.size() == 2, "husene mangler eiere");
	const auto a = g.eiere.begin(), b = std::next(a);
	Krev(a->second.eiere.size() == 2 && b->second.eiere.size() == 2, "parene eier ikke hvert sitt hus");
	r.hus = a->first; r.eier = a->second.eiere[0]; r.arving = a->second.eiere[1]; r.forelder = b->second.eiere[0];
	Regnskap(g); return r;
}

enum Hva { Marked, Drap, Dod, Fodsel, Innflytting, Arv, Angrep, Antall };
static const char* navn[] = {"marked", "drap", "dødsfall", "fødsel", "innflytting", "arv", "angrep"};

static void Utlos(Bygd& g, int hva, const Roller& r)
{
	const auto antall = g.folk.size();
	switch (hva)
	{
	case Marked: Krev(g.marked.dag == g.Dag() && !g.marked.sist.empty(), "ingen handel"); break;
	case Drap:
		Krev(Juks::Drep(g, r.drapsmann, r.offer, Juks::Drap::Kjent) && !g.Finn(r.offer) && g.uvenner.saker.size() == 1, "drapet uteble"); break;
	case Dod:
		Krev(Juks::Do(g, r.gammel, person::Dodsfall::Alder) && !g.Finn(r.gammel) && g.folk.size()+1 == antall, "dødsfallet uteble"); break;
	case Fodsel:
		Krev(Juks::Fodsel(g, r.forelder) >= 0 && g.folk.size() == antall+1 && !g.hendelser.empty() && g.hendelser.back().slag == Hendelse::Fodt, "ingen fødsel"); break;
	case Innflytting:
		Krev(Juks::Innflytter(g) >= 0 && g.folk.size() == antall+1 && !g.hendelser.empty() && g.hendelser.back().slag == Hendelse::Kom, "ingen innflytter"); break;
	case Arv:
		Krev(Juks::Do(g, r.eier, person::Dodsfall::Alder) && g.eiere.count(r.hus) && g.eiere.at(r.hus).eiere == std::vector<int>{r.arving}, "feil arving"); break;
	case Angrep:
		Krev(Juks::Besok(g, nabo::Aerend::Angrep, 8) >= 0 && g.strid.flokk, "angrepet uteble"); break;
	}
}

int main()
{
	Bygd grunn; const Roller r = Forbered(grunn); int par = 0;
	for (int a = 0; a < Antall; ++a) for (int b = a+1; b < Antall; ++b)
	{
		hvor = std::string(navn[a]) + " + " + navn[b];
		Bygd g = grunn; if (a != Marked) g.Tikk(); // skill de andre parene fra markedstikket
		const int t = g.tikk;
		Utlos(g, a, r); Utlos(g, b, r); // angrep sist, så slaget fremdeles pågår ved lagring
		Krev(g.tikk == t, "klokka gikk mellom hendelsene");
		const std::string fil = g.Lagre(); Regnskap(g);
		Bygd k; Krev(k.Last(fil), "lasting feilet"); Regnskap(k);
		Krev(k.Lagre() == fil, "lagringen endret seg ved lasting");
		for (int i = 0; i < 60; ++i) { g.Tikk(); k.Tikk(); }
		Regnskap(g); Regnskap(k); Krev(g.Lagre() == k.Lagre(), "ulik fortsettelse"); ++par;
	}
	std::printf("SAMTIDIG: %d par med regnskap, lagring og 60 tikk videre\n", par);
	return par != 21;
}
