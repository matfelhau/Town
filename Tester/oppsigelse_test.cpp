// Prøver at allianser kan sies opp, se Oppsigelse.h: at styreformen avgjør hvem som bestemmer, her og i de andre byene, at bygda tar det opp selv og får betenkningstid, og at lagringen er lik. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
#include <sstream>
using namespace gard; using styre::Form;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
constexpr size_t FORSVAR = size_t(selvstyre::Omraade::Forsvar);

static int Sagt(const Bygd& g, const char* ord) { return int(std::count_if(g.dagbok.linjer.begin(), g.dagbok.linjer.end(), [&](const byskjerm::Linje& l) { return l.ord.find(ord) != std::string::npos; })); }
static int Alliert(Bygd& g, uint32_t fro) // en bygd med tolv voksne til og en alliert by. -1 når landet er tomt
{
	g.NyVerden(fro, 41); for (int i = 0; i < 12; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); for (const Vare v : {VED, KAAL, FISK}) Juks::Gi(g, v, 100); g.selvstyre[FORSVAR] = true;
	for (int i = 0; i < int(g.utland.byer.size()); ++i) if (nabo::By& b = g.utland.byer[size_t(i)]; b.lever && b.Voksne() >= 6) { b.tillit = 80; nabo::Se(g.utland, i, g.Dag()); allianse::Inngaa(g.allianser, g.utland, i, g.Dag()); return i; } return -1;
}
static std::vector<int> Voksne(const Bygd& g) { std::vector<int> l; for (const Folk& f : g.folk) if (!f.barn) l.push_back(f.id); return l; }
static void Drept(Bygd& g, int by, const std::vector<int>& hvem) // de mistet en i familien, og byen gjorde det
{
	minner::Hvem de, ned; de.by = by; ned.id = 9999; std::vector<minner::Vitne> l; for (const int id : hvem) l.push_back({id, minner::Kilde::Hoerte, minner::Naer::Familie}); for (int i = 0; i < 3; ++i) g.Husk(minner::Slag::Drap, de, g.utland.byer[size_t(by)].navn, ned, "Ned", l);
}

static void Styreformene()
{
	for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		Bygd ren; const int by = Alliert(ren, fro); if (by < 0) continue; const auto alle = Voksne(ren); const std::string hvor = "bygd " + std::to_string(fro); KREV(!ren.KanSiOpp(by) && !ren.SiOpp(by), hvor + ": ingen sier opp en god alliert");
		for (int f = 0; f < styre::FORMER; ++f)
		{
			const Form form = Form(f); const bool en = form == Form::Hovding || form == Form::Krone, raad = form == Form::Raad; const std::string her = hvor + " form " + std::to_string(f);
			const size_t antall = form == Form::Eldste ? 0 : raad ? 3 : 1; const std::vector<int> ledere(alle.begin(), alle.begin() + long(antall)); std::vector<int> andre(alle.begin() + long(antall), alle.end());
			Bygd a = ren; a.styret.form = form; a.styret.ledere = ledere; Bygd b = a; Drept(a, by, en || raad ? ledere : alle); KREV(a.KanSiOpp(by), her + ": de som bestemmer, vil ut");
			if (en || raad) { Drept(b, by, andre); KREV(!b.KanSiOpp(by) && !b.Pakten(by).blir.empty() && b.Pakten(by).blir != "Most of the adults say no", her + ": det hjelper ikke at resten vil"); }
			else if (!ledere.empty()) { Drept(b, by, ledere); KREV(!b.KanSiOpp(by), her + ": lederen alene får ikke gjøre det"); }
			const int tillit = a.utland.byer[size_t(by)].tillit; const auto side = a.Pakten(by); KREV(side.alliert && side.blir.empty() && side.sluttom < 0 && !side.styrer.empty() && side.nei > side.ja, her + ": siden sier det samme");
			Bygd c = a; KREV(a.SiOpp(by) && !allianse::Tror(a.allianser, by) && !a.utland.vet[size_t(by)].alliert && a.allianser.svik.empty(), her + ": den er over, og det er ikke svik"); KREV(a.utland.byer[size_t(by)].tillit == tillit - oppsigelse::MISTER && Sagt(a, "We ended it ourselves") == 1 && !a.SiOpp(by), her + ": de liker det ikke");
			// de tar det opp selv, og den som bestemmer alene, bruker kortere tid
			c.Oppsigelsesmorgen(); KREV(c.oppsigelser.by == by && c.oppsigelser.frist == c.Dag() + oppsigelse::BETENKT[f] && Sagt(c, "end our alliance") == 1 && c.Oppsigelsessak().by == by && c.Pakten(by).sluttom == oppsigelse::BETENKT[f], her + ": de tar det opp"); Bygd d = c;
			for (int i = 0; i < oppsigelse::BETENKT[f]; ++i) { KREV(allianse::Tror(c.allianser, by), her + ": for tidlig"); c.tikk += DOGN; c.Oppsigelsesmorgen(); } KREV(!allianse::Tror(c.allianser, by) && c.oppsigelser.by < 0 && Sagt(c, "We ended it ourselves") == 1, her + ": fristen er ute");
			// har de roet seg innen fristen, blir den stående, og de tar det ikke opp igjen med det første
			d.minnebok = {}; for (int i = 0; i < 6; ++i) { d.tikk += DOGN; d.Oppsigelsesmorgen(); } KREV(allianse::Tror(d.allianser, by) && Sagt(d, "after all") == 1 && d.oppsigelser.by < 0, her + ": de ombestemte seg"); Drept(d, by, alle); d.Oppsigelsesmorgen(); KREV(d.oppsigelser.by < 0, her + ": ikke tatt opp igjen så fort");
		}
		Bygd s = ren; Drept(s, by, alle); s.selvstyre[FORSVAR] = false; s.Oppsigelsesmorgen(); KREV(s.oppsigelser.Tom(), hvor + ": bestemmer spilleren, tar de det ikke opp"); s.minnebok = {}; KREV(s.KanSiOpp(by) && s.SiOpp(by), hvor + ": og da kan spilleren gjøre det alene");
	}
}

static void Lagringen()
{
	for (uint32_t fro = 1; fro <= 4; ++fro)
	{
		Bygd g; const int by = Alliert(g, fro); if (by < 0) continue; Drept(g, by, Voksne(g)); g.Oppsigelsesmorgen(); KREV(g.oppsigelser.by == by, "tatt opp"); const std::string l = g.Lagre(); Bygd to; KREV(to.Last(l) && to.Lagre() == l && to.oppsigelser == g.oppsigelser, "lagringen er lik");
		for (int i = 0; i < 3 * DOGN; ++i) { g.Tikk(); to.Tikk(); } KREV(g.Lagre() == to.Lagre(), "og går likt etterpå"); KREV(!allianse::Tror(g.allianser, by), "bygda sier den opp i vanlig gang"); for (int v = 0; v < VARER; ++v) KREV(!Juks::Avvik(g, Vare(v)), "varene stemmer");
	}
	oppsigelse::Bok b; b.by = 1; b.frist = 9; b.spurt[1] = 7; std::ostringstream o; oppsigelse::Skriv(o, b); std::istringstream i(o.str()), j(o.str()); oppsigelse::Bok n; KREV(oppsigelse::Les(i, n, 2) && n == b && !oppsigelse::Les(j, n, 1), "boken er lik, og en by som ikke finnes, avvises");
}

// De andre byene: styreformen følger av byen, og avgjør hvor lenge de holder ut
static void DeAndre()
{
	int sett[styre::FORMER] = {}; for (int folk = 2; folk <= 70; ++folk) for (int strid = 0; strid <= 100; strid += 20) for (uint32_t fro = 1; fro <= 2; ++fro)
	{
		nabo::Verden v; nabo::By b; b.navn = "Oakrest"; b.fro = fro; b.lever = true; b.stridslyst = strid; b.tillit = allianse::TILLIT - 1; b.folk.resize(size_t(folk)); v.byer.push_back(b); v.vet.resize(1); v.vet[0].dag = 500; v.vet[0].lever = true; const Form f = oppsigelse::Styrt(b); ++sett[int(f)];
		allianse::Allianser a; allianse::Inngaa(a, v, 0, 1); int dager = 0; std::vector<allianse::Nytt> n; while (n.empty() && dager < 30) { ++dager; n = allianse::NyMorgen(a, v, dager); } KREV(dager == oppsigelse::TAALER[int(f)] && n.size() == 1 && n[0].slutt == allianse::Slutt::Tillit, "så lenge holder de ut");
		KREV(!n.empty() && allianse::Tekst(v, n[0]).find(oppsigelse::Tillitslos(f)) != std::string::npos, "nyheten sier hvem som avgjorde"); KREV(folk >= styre::AAPNER[int(f)], "en liten by har ingen konge");
	}
	for (const int n : sett) KREV(n > 0, "alle styreformene finnes der ute"); for (int f = 0; f < styre::FORMER; ++f) for (int n = 0; n < int(oppsigelse::Nytt::Antall); ++n) KREV(!oppsigelse::Tekst(oppsigelse::Nytt(n), Form(f), "X").empty(), "tekst til alt");
}

int main() { Styreformene(); Lagringen(); DeAndre(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
