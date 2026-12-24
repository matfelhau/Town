// Skolen i bygda: læreren og barna går dit om dagen, spilleren kan velge læreren, og alt overlever lagring.
//   g++ -std=c++20 -O2 -pthread Tester/skoledag_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/skoledag && /tmp/skoledag
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
#include <string>
using namespace gard;

static long long sjekker = 0, feil = 0;
static void Krev(bool ok, const std::string& hva) { ++sjekker; if (!ok && ++feil < 40) printf("  FEIL: %s\n", hva.c_str()); }
#define KREV(ok, hva) Krev(ok, std::string("linje ") + std::to_string(__LINE__) + ": " + hva)

static int Skolen(Bygd& g) // setter en ferdig skole på et sted det er plass nær bålet
{
	const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int d = 3; d < 30; ++d) for (int y = -d; y <= d; ++y) for (int x = -d; x <= d; ++x) if (std::max(std::abs(x), std::abs(y)) == d) if (const int id = Juks::Sett(g, Slag::Skole, b.x + x, b.y + y); id >= 0) return id;
	return -1;
}
static int Barn(Bygd& g, int alder) { const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); const int id = Juks::NyttBarn(g, g.folk[0].id, b.x, b.y + 1); if (Folk* f = g.Finn(id)) { f->alder = alder; f->behov = g.folk[0].behov; } return id; }
static void Mett(Bygd& g) { Juks::Gi(g, FISK, 150); Juks::Gi(g, VED, 150); for (Folk& f : g.folk) { f.sult = tall::METT; f.kulde = f.frost = 0; } }
static void Fram(Bygd& g, int tikk) { while (tikk--) g.Tikk(); }
static void TilKlokka(Bygd& g, int t) { do g.Tikk(); while (g.tikk % DOGN != t); }
static void Morgen(Bygd& g) { do g.Tikk(); while (g.tikk % DOGN); }
static void Regnskap(const Bygd& g) { for (int v = 0; v < VARER; ++v) KREV(Juks::Avvik(g, Vare(v)) == 0, "regnskapet stemmer ikke"); }
static bool Sagt(const Bygd& g, const std::string& hva) { return std::any_of(g.hendelser.begin(), g.hendelser.end(), [&](const Hendelse& h) { return h.slag == Hendelse::Skole && h.tekst.find(hva) != std::string::npos; }); }

static void EnDag(uint32_t fro)
{
	Bygd g; g.NyVerden(fro); const int skole = Skolen(g); KREV(skole >= 0, "skolen skal kunne settes ned"); if (skole < 0) return;
	const Ting t = g.ting.at(skole); KREV(t.b == 5 && t.h == 3 && !g.Fri(t.x + 1, t.y + 1) && g.JobbPaa(t.x, t.y) == Jobb::Laerer, "skolen har vegger, og å velge den er å bli lærer");
	std::vector<int> b; for (int i = 0; i < 3; ++i) b.push_back(Barn(g, 6 + i)); const int liten = Barn(g, 3); Mett(g);
	const int l = g.folk[1].id; KREV(g.VelgLaerer(skole, l) && g.Laereren(skole) && g.Laereren(skole)->id == l && g.Finn(l)->jobb == Jobb::Laerer, "spilleren velger læreren");
	KREV(!g.VelgLaerer(skole, b[0]) && !g.GiJobb(b[0], Jobb::Laerer) && !g.VelgLaerer(g.Alle(Slag::Baal)[0], l), "et barn kan ikke undervise, og et bål er ingen skole");
	KREV(g.Elever(skole).empty(), "skolen begynner neste morgen");
	Morgen(g); KREV(g.Elever(skole) == b, "alle på 6 og eldre er elever, og den på 3 er ikke det");
	TilKlokka(g, NATT * 35 / 100); int inne = 0; for (int id : b) inne += Bygd::IKlassen(*g.Finn(id));
	KREV(inne >= 2 && Bygd::IKlassen(*g.Finn(l)), "midt på dagen er de i klassen, fant " + std::to_string(inne)); KREV(!Bygd::IKlassen(*g.Finn(liten)), "den minste leker");
	KREV(g.Gjoremaal(*g.Finn(l)) == "Teaching", "læreren underviser, ikke " + g.Gjoremaal(*g.Finn(l)));
	// å lagre midt i timen og fortsette skal gi nøyaktig den samme bygda
	Bygd k; KREV(k.Last(g.Lagre()) && k.Lagre() == g.Lagre(), "skoledagen skal bli med i lagringen"); k.hendelser.clear();
	for (int i = 0; i < DOGN; ++i) { g.Tikk(); k.Tikk(); } KREV(k.Lagre() == g.Lagre(), "bygda går likt videre etter lasting");
	for (int id : b) { const Folk& f = *g.Finn(id); KREV(f.skolegang.dager == 1 && f.skolegang.laerer == l, "hver elev har én skoledag, " + f.navn + " har " + std::to_string(f.skolegang.dager)); }
	KREV(g.Finn(l)->skolegang.undervist == 1 && g.Finn(liten)->skolegang.dager == 0, "læreren har undervist én dag"); KREV(Sagt(g, " started school with "), "det meldes at noen begynner");
	for (int d = 0; d < 2; ++d) { Morgen(g); TilKlokka(g, NATT * 80 / 100); KREV(std::none_of(g.folk.begin(), g.folk.end(), [](const Folk& f) { return f.plan.gjor == Gjor::Skole; }), "om ettermiddagen er skolen ut"); Mett(g); }
	const int m = g.folk[2].id; const auto klassen = g.Elever(skole); g.VelgLaerer(skole, m); KREV(klassen.size() >= 3 && g.Elever(skole) == klassen, "klassen følger med til den nye læreren"); KREV(g.Laereren(skole)->id == m && g.Finn(l)->jobb == Jobb::Ingen, "en ny lærer tar over, og den gamle er ledig");
	const Ting q = g.ting.at(skole); KREV(!g.GiOppgave(l, q.x, q.y), "skolen har bare plass til én lærer"); Regnskap(g);
}

// Ingen er satt til å undervise: en ledig voksen melder seg, og blir ledig igjen når barna er ferdige
static void MelderSeg()
{
	Bygd g; g.NyVerden(5); const int skole = Skolen(g); for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Hogg); Mett(g); const int barn = Barn(g, 6);
	Morgen(g); KREV(!g.Laereren(skole), "den som har fått en jobb, slutter ikke av seg selv"); KREV(Sagt(g, "needs a teacher") || g.Finn(barn)->alder != 6, "det meldes at skolen mangler en lærer");
	const int fri = g.folk[3].id; g.GiJobb(fri, Jobb::Ingen); Mett(g); Morgen(g);
	const Folk* l = g.Laereren(skole); KREV(l && l->id == fri && l->skoledag.meldte && Sagt(g, " offered to teach"), "den ledige melder seg"); KREV(g.Elever(skole) == std::vector<int>{barn}, "og underviser samme dag");
	Folk& b = *g.Finn(barn); b.alder = familie::VOKSEN_ALDER - 1; b.skolegang.dager = 5; b.skolegang.laerer = fri; Mett(g); g.hendelser.clear(); Morgen(g);
	KREV(!g.Finn(barn)->barn && Sagt(g, " finished school after "), "barnet blir ferdig på skolen"); KREV(g.Finn(fri)->jobb == Jobb::Ingen && !g.Laereren(skole), "uten elever er læreren ledig igjen");
	g.VelgLaerer(skole, fri); Mett(g); Morgen(g); KREV(g.Finn(fri)->jobb == Jobb::Laerer, "den spilleren har valgt, blir stående");
	Regnskap(g);
}

// Uten skole hjelper barna til, og den voksne arbeider fortere mens de er der
static void Hjelper()
{
	Bygd g; g.NyVerden(9); const int v = g.folk[0].id; for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Hogg); Mett(g); const int b = Barn(g, 9); Morgen(g); Juks::Ta(g, VED, 1000); /* plass til det de hogger */
	const Folk* f = g.Finn(b); KREV(f->skoledag.gjor == skole::Gjor::Hjelper && f->skoledag.hos == v && g.Finn(v)->skoledag.hos == b, "barnet hjelper forelderen");
	int hjalp = 0; for (int i = 0; i < NATT - 10; ++i) { g.Tikk(); hjalp += g.Finn(b)->plan.gjor == Gjor::Hjelp && g.Finn(b)->plan.begynt; } KREV(hjalp > 200, "barnet er der den voksne arbeider, var der i " + std::to_string(hjalp) + " tikk");
	Bygd k; KREV(k.Last(g.Lagre()) && k.Lagre() == g.Lagre(), "hjelpen blir med i lagringen");
	Morgen(g); KREV(g.Finn(b)->skolegang.dager == 0, "det er ikke skole"); Regnskap(g);
}

// Fra liten til voksen i to like bygder: den som gikk på skole, øver opp til dobbelt så fort etterpå, og den andre når ikke helt opp
static void Oppvekst()
{
	int evne[2] = {}, tak[2] = {}, dager[2] = {};
	for (int med = 0; med < 2; ++med)
	{
		Bygd g; g.NyVerden(12); const int skole = med ? Skolen(g) : -1; if (med) g.VelgLaerer(skole, g.folk[2].id); const int b = Barn(g, 5);
		for (int d = 0; d < familie::VOKSEN_ALDER; ++d) { Mett(g); Morgen(g); }
		Folk* f = g.Finn(b); KREV(f && !f->barn, "barnet blir voksent"); if (!f) return;
		dager[med] = f->skolegang.dager; std::fill(f->evne + 1, f->evne + int(Jobb::Antall), 100); f->person.misliker = 0; g.GiJobb(b, Jobb::Bygg);
		const Ting q = g.ting.at(g.Alle(Slag::Baal)[0]); for (int e = 3, n = 0; e < 25 && n < 6; ++e) for (int x = -e; x <= e && n < 6; ++x) if (const int id = g.Bygg(Slag::Hus, q.x + x, q.y + e); id >= 0) ++n;
		for (int d = 0; d < 3; ++d) { Mett(g); Juks::Gi(g, STEIN, 150); Morgen(g); } evne[med] = g.Finn(b)->evne[int(Jobb::Bygg)]; tak[med] = skole::Tak(g.Finn(b)->skolegang); Regnskap(g);
	}
	KREV(dager[0] == 0 && dager[1] >= skole::SKOLETID - 1, "skoledager: " + std::to_string(dager[1])); KREV(evne[1] - 100 > (evne[0] - 100) * 3 / 2, "skolen skal gi raskere øvelse, " + std::to_string(evne[0]) + " mot " + std::to_string(evne[1])); KREV(tak[0] < tak[1], "uten skole når man ikke helt opp");
}

// Å bygge den som spiller: tomta får materialene, og ingenting forsvinner
static void Bygges()
{
	Bygd g; g.NyVerden(21); Mett(g); Juks::Gi(g, STEIN, 100); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); int id = -1; for (int d = 3; d < 20 && id < 0; ++d) for (int x = -d; x <= d && id < 0; ++x) id = g.Bygg(Slag::Skole, b.x + x, b.y + d);
	KREV(id >= 0 && g.ting.at(id).blir == Slag::Skole, "en tomt til en skole"); if (id < 0) return;
	for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Bygg); int d = 0; for (; d < 12 && g.ting.at(id).slag == Slag::Tomt; ++d) { Mett(g); Fram(g, DOGN); } KREV(g.ting.at(id).slag == Slag::Skole, "skolen skal bli ferdig"); Regnskap(g);
	Bygd k; KREV(k.Last(g.Lagre()) && k.Alle(Slag::Skole).size() == 1, "skolen blir med i lagringen"); printf("  fire byggere brukte %d dager\n", d);
}

int main()
{
	for (uint32_t f : {1u, 2u, 3u}) EnDag(f); MelderSeg(); Hjelper(); Oppvekst(); Bygges();
	printf("%lld sjekker, %lld feil\n", sjekker, feil); return feil != 0;
}
