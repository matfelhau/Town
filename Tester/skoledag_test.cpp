// Skolen i bygda: læreren og barna går dit om dagen, spilleren kan velge læreren, og alt overlever lagring.
//   g++ -std=c++20 -O2 -pthread Tester/skoledag_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/skoledag && /tmp/skoledag
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Deler.h"
#include <algorithm>
#include <sstream>
#include <cstdio>
#include <string>
using namespace gard;

static long long sjekker = 0, feil = 0;
static void Krev(bool ok, const std::string& hva) { ++sjekker; if (!ok && ++feil < 40) printf("  FEIL: %s\n", hva.c_str()); }
#define KREV(ok, hva) Krev(ok, std::string("linje ") + std::to_string(__LINE__) + ": " + hva)

constexpr int STOR = skole::SKOLE_FRA; // alderen når skolen begynner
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
	std::vector<int> b; for (int i = 0; i < 3; ++i) b.push_back(Barn(g, STOR + i)); const int liten = Barn(g, STOR - 3); Mett(g); for (int id : b) KREV(g.VelgDag(id, skole::Vil::Skole), "de sendes på skolen");
	const int l = g.folk[1].id; KREV(g.VelgLaerer(skole, l) && g.Laereren(skole) && g.Laereren(skole)->id == l && g.Finn(l)->jobb == Jobb::Laerer, "spilleren velger læreren");
	KREV(!g.VelgLaerer(skole, b[0]) && !g.GiJobb(b[0], Jobb::Laerer) && !g.VelgLaerer(g.Alle(Slag::Baal)[0], l), "et barn kan ikke undervise, og et bål er ingen skole");
	{ Bygd u = g; Folk& f = *u.Finn(l); Juks::Mat(u, 40); if (!f.antall) { f.vare = STEIN; f.antall = 2; u.laget[STEIN] += 2; } f.tilTomt = -1; bool bar = false; for (int i = 0; i < DOGN && !bar; ++i) { u.Tikk(); const Folk& q = *u.Finn(l); bar = q.plan.gjor == Gjor::Lever && q.plan.jobb == Jobb::Laerer; } Bygd k; KREV(bar && k.Last(u.Lagre()) && k.Lagre() == u.Lagre(), "en lærer som bærer noe til lageret, blir med i lagringen"); }
	KREV(g.Elever(skole).empty(), "skolen begynner neste morgen");
	Morgen(g); KREV(g.Elever(skole) == b, "alle i skolealder er elever, og den lille er ikke det");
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
	Bygd g; g.NyVerden(5); const int skole = Skolen(g); for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Hogg); Mett(g); const int barn = Barn(g, STOR - 1);
	Morgen(g); KREV(!g.Laereren(skole), "den som har fått en jobb, slutter ikke av seg selv"); KREV(Sagt(g, "needs a teacher") && g.Finn(barn)->alder == STOR, "det meldes at skolen mangler en lærer");
	const int fri = g.folk[3].id; g.GiJobb(fri, Jobb::Ingen); Mett(g); Morgen(g);
	const Folk* l = g.Laereren(skole); KREV(l && l->id == fri && l->skoledag.meldte && Sagt(g, " offered to teach"), "den ledige melder seg"); KREV(g.Elever(skole) == std::vector<int>{barn}, "og underviser samme dag");
	Folk& b = *g.Finn(barn); b.alder = familie::NESTEN_VOKSEN - 1; b.skolegang.dager = 5; b.skolegang.laerer = fri; Mett(g); g.hendelser.clear(); Morgen(g);
	KREV(Bygd::Ung(*g.Finn(barn)) && Sagt(g, " finished school after "), "barnet blir ferdig på skolen"); KREV(g.Finn(fri)->jobb == Jobb::Ingen && !g.Laereren(skole), "uten elever er læreren ledig igjen");
	g.VelgLaerer(skole, fri); Mett(g); Morgen(g); KREV(g.Finn(fri)->jobb == Jobb::Laerer, "den spilleren har valgt, blir stående");
	Regnskap(g);
}

// Uten skole arbeider de store barna med det som er lett, i halve dagen, og bærer mindre enn en voksen
static void Arbeider()
{
	Bygd g; g.NyVerden(9); for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Ingen); Mett(g); Juks::Ta(g, VED, 1000); const Ting q = g.ting.at(g.Alle(Slag::Baal)[0]); int aakre = 0; for (int e = 2; e < 20 && aakre < 6; ++e) for (int x = -e; x <= e && aakre < 6; ++x) aakre += g.Bygg(Slag::Aaker, q.x + x, q.y + e) >= 0;
	const int b = Barn(g, STOR + 3), liten = Barn(g, STOR - 3); g.Finn(b)->evne[int(Jobb::Dyrk)] = 100; g.Finn(b)->person.ferdighet[int(Jobb::Dyrk)] = 0; KREV(aakre == 6 && g.VelgDag(b, skole::Vil::Arbeid, Jobb::Dyrk), "spilleren kan be et barn dyrke"); Morgen(g);
	KREV(g.Finn(b)->jobb == Jobb::Dyrk && g.Finn(b)->skoledag.gjor == skole::Gjor::Hjelper && g.Finn(b)->skoledag.hvorfor == skole::Hvorfor::Spilleren, "barnet dyrker"); KREV(g.Finn(liten)->jobb == Jobb::Ingen, "den minste leker");
	for (Jobb j : {Jobb::Hogg, Jobb::Gruve, Jobb::Bygg, Jobb::Skog, Jobb::Utforsk, Jobb::Laerer, Jobb::Fiske}) KREV(!g.GiJobb(b, j) && !g.VelgDag(b, skole::Vil::Arbeid, j) && g.Finn(b)->jobb == Jobb::Dyrk, "det er bare for voksne"); KREV(!g.GiJobb(liten, Jobb::Dyrk) && !g.VelgDag(liten, skole::Vil::Skole) && !g.VelgDag(g.folk[0].id, skole::Vil::Skole), "for liten, og for stor");
	int dyrket = 0, sent = 0; for (int i = 0; i < NATT - 10; ++i) { g.Tikk(); const Folk& f = *g.Finn(b); const bool a = f.plan.gjor == Gjor::Arbeid && f.plan.begynt; dyrket += a; sent += a && i > NATT * 3 / 4; KREV(f.antall <= Bygd::Baerer(f) && Bygd::Baerer(f) < f.plass, "bærer for mye"); }
	KREV(dyrket > 200 && !sent, "barnet dyrker om dagen og leker etterpå, dyrket i " + std::to_string(dyrket) + " tikk"); KREV(std::any_of(g.ting.begin(), g.ting.end(), [](const auto& t) { return t.second.slag == Slag::Aaker && t.second.saadd; }), "noe er sådd"); const int hjalp = g.Finn(b)->skolegang.hjalp, foer = g.Finn(b)->person.ferdighet[int(Jobb::Dyrk)];
	Bygd k; KREV(k.Last(g.Lagre()) && k.Lagre() == g.Lagre(), "arbeidet blir med i lagringen"); Morgen(g); KREV(g.Finn(b)->skolegang.hjalp == hjalp + 1 && g.Finn(b)->skolegang.dager == 0 && g.Finn(b)->person.ferdighet[int(Jobb::Dyrk)] > foer, "barnet lærte litt av det");
	KREV(g.VelgDag(b, skole::Vil::Selv) && g.GiJobb(b, Jobb::Baer) && g.Finn(b)->jobb == Jobb::Baer, "en ny oppgave gjelder med en gang"); Juks::Eldre(g, b, familie::VOKSEN_ALDER); KREV(!g.Finn(b)->barn && g.Finn(b)->jobb == Jobb::Ingen && g.Finn(b)->skoledag.vil == skole::Vil::Selv, "voksen og ledig"); Regnskap(g);
}

// Spilleren bytter mellom arbeid og skole midt på dagen, og en lagring med tungt arbeid for et barn blir avvist
static void Bytter()
{
	Bygd g; g.NyVerden(3); const int skole = Skolen(g), b = Barn(g, STOR + 1); g.VelgLaerer(skole, g.folk[1].id); Mett(g); g.VelgDag(b, skole::Vil::Arbeid); Morgen(g); KREV(g.Finn(b)->skoledag.gjor == skole::Gjor::Hjelper && g.Finn(b)->skoledag.vil == skole::Vil::Arbeid && g.Elever(skole).empty(), "barnet arbeider i stedet for skolen");
	KREV(g.VelgDag(b, skole::Vil::Skole) && g.Elever(skole) == std::vector<int>{b} && g.Finn(b)->jobb == Jobb::Ingen, "og begynner på skolen samme dag"); Fram(g, NATT / 2); KREV(g.Finn(b)->skoledag.tid > 0, "det er i klassen");
	{
		const std::string hel = g.Lagre(); const size_t p = hel.find("DEL SKOLE 2 "); KREV(p != std::string::npos, "skolen er en egen del"); Bygd u; u.NyVerden(3, 41); KREV(u.Lagre().find("DEL SKOLE") == std::string::npos, "en ny bygd har ingen skoledel");
		Bygd y = g; y.Finn(b)->skoledag.onske = Jobb::Gruve; Bygd z; KREV(!z.Last(y.Lagre()), "ønske om tungt arbeid avvises"); y = g; y.Finn(b)->skolegang.dager = -1; KREV(!z.Last(y.Lagre()), "feil tall i skolegangen avvises");
	}
	Bygd x = g; x.Finn(b)->jobb = Jobb::Gruve; Bygd k; KREV(!k.Last(x.Lagre()), "et barn i gruva er en ødelagt lagring"); Regnskap(g);
}

// Nesten voksen: prøver vanlige jobber, og tar med seg det som passet
static void Ungdom()
{
	Bygd g; g.NyVerden(14); Mett(g); const int b = Barn(g, familie::NESTEN_VOKSEN - 1); g.Finn(b)->person.misliker = 0; g.Finn(b)->person.talent = 0; g.Finn(b)->person.liker[0] = int(Jobb::Fiske); g.Finn(b)->person.liker[1] = int(Jobb::Fiske); g.Finn(b)->skolegang.prover = person::Fag::Hogg; std::vector<Jobb> prover; int arbeid = 0;
	for (int d = familie::NESTEN_VOKSEN; d < familie::VOKSEN_ALDER; ++d) { Mett(g); Juks::Ta(g, VED, 100); Morgen(g); const Folk& f = *g.Finn(b); KREV(Bygd::Ung(f) && !Bygd::Skolebarn(f) && f.skoledag.gjor == skole::Gjor::Prover && Bygd::Kan(f, f.jobb) && f.jobb != Jobb::Ingen, "den nesten voksne prøver noe hver dag"); prover.push_back(f.jobb); for (int i = 0; i < NATT; ++i) { g.Tikk(); arbeid += f.plan.gjor == Gjor::Arbeid && f.plan.begynt; } if (d == familie::NESTEN_VOKSEN + 2) { Bygd k; KREV(k.Last(g.Lagre()) && k.Lagre() == g.Lagre(), "det som er prøvd, blir med i lagringen"); } }
	KREV(prover[0] == Jobb::Hogg && prover[1] == Jobb::Hogg && prover[2] != Jobb::Hogg && prover.size() == 6, "to dager med hvert"); KREV(arbeid > 300, "hen arbeider, i " + std::to_string(arbeid) + " tikk"); const skole::Skolegang s = g.Finn(b)->skolegang; Mett(g); Morgen(g); const Folk& f = *g.Finn(b);
	KREV(!f.barn && f.jobb != Jobb::Ingen && (s.provd >> int(f.jobb) & 1) && (s.passer == person::Fag::Ingen || int(f.jobb) == int(s.passer)), "den voksne fortsetter med det som passet best"); KREV(!g.VelgDag(b, skole::Vil::Skole), "en voksen er ferdig med oppveksten");
	const int u = Barn(g, familie::NESTEN_VOKSEN + 1); KREV(!g.VelgDag(u, skole::Vil::Skole) && !g.GiJobb(u, Jobb::Utforsk) && !g.GiJobb(u, Jobb::Laerer) && g.GiJobb(u, Jobb::Gruve) && g.Finn(u)->jobb == Jobb::Gruve && g.Finn(u)->skoledag.vil == skole::Vil::Arbeid, "spilleren kan velge jobb, men ikke skole"); KREV(g.GiJobb(u, Jobb::Ingen) && g.Finn(u)->skoledag.vil == skole::Vil::Selv, "og la hen velge selv"); KREV(Bygd::Baerer(*g.Finn(u)) <= g.Finn(u)->plass, "bærer litt mindre"); Regnskap(g);
}

// Fra liten til voksen i to like bygder: den som gikk på skole, øver opp til dobbelt så fort etterpå, og den andre når ikke helt opp
static void Oppvekst()
{
	int evne[2] = {}, tak[2] = {}, dager[2] = {};
	for (int med = 0; med < 2; ++med)
	{
		Bygd g; g.NyVerden(12); const int skole = med ? Skolen(g) : -1; if (med) g.VelgLaerer(skole, g.folk[2].id); const int b = Barn(g, STOR - 1);
		for (int d = 0; d < familie::VOKSEN_ALDER; ++d) { Mett(g); Morgen(g); }
		Folk* f = g.Finn(b); KREV(f && !f->barn, "barnet blir voksent"); if (!f) return;
		dager[med] = f->skolegang.dager; std::fill(f->evne + 1, f->evne + int(Jobb::Antall), 100); for (int j = 1; j < int(Jobb::Antall); ++j) f->person.ferdighet[j] = f->person.topp[j] = 0; f->person.misliker = 0; g.GiJobb(b, Jobb::Bygg);
		const Ting q = g.ting.at(g.Alle(Slag::Baal)[0]); for (int e = 3, n = 0; e < 25 && n < 6; ++e) for (int x = -e; x <= e && n < 6; ++x) if (const int id = g.Bygg(Slag::Hus, q.x + x, q.y + e); id >= 0) ++n;
		for (int d = 0; d < 3; ++d) { Mett(g); Juks::Gi(g, STEIN, 150); Morgen(g); } evne[med] = g.Finn(b)->evne[int(Jobb::Bygg)]; tak[med] = skole::Tak(g.Finn(b)->skolegang); Regnskap(g);
	}
	KREV(dager[0] == 0 && dager[1] >= skole::SKOLETID - 1, "skoledager: " + std::to_string(dager[1])); KREV(evne[1] - 100 > (evne[0] - 100) * 3 / 2, "skolen skal gi raskere øvelse, " + std::to_string(evne[0]) + " mot " + std::to_string(evne[1])); KREV(tak[0] < tak[1], "uten skole når man ikke helt opp");
}

// Er det ingenting å bære, prøver den nesten voksne noe annet dagen etter
static void Ledig()
{
	Bygd g; g.NyVerden(14); Mett(g); const int b = Barn(g, familie::NESTEN_VOKSEN - 1); Folk& f = *g.Finn(b); f.person.misliker = f.person.talent = 0; f.skolegang.prover = person::Fag::Baer; Morgen(g); KREV(g.Finn(b)->jobb == Jobb::Baer, "hen fortsetter der hen slapp"); Mett(g); Morgen(g);
	KREV(g.Finn(b)->jobb != Jobb::Baer && g.Finn(b)->skoledag.gjor == skole::Gjor::Prover, "uten noe å bære prøver hen noe annet");
}

// Også når det var det som passet: da prøves noe annet dagen etter, og så ses det etter igjen
static void Ledigfavoritt()
{
	Bygd g; g.NyVerden(14); Mett(g); const int b = Barn(g, familie::NESTEN_VOKSEN - 1); { auto& s = g.Finn(b)->skolegang; g.Finn(b)->person.misliker = 0; s.passer = s.prover = person::Fag::Baer; s.provd = 1 << int(Jobb::Baer); s.provdager = 2; }
	Morgen(g); KREV(g.Finn(b)->jobb == Jobb::Baer, "det som passer, først"); Mett(g); Morgen(g); KREV(g.Finn(b)->jobb != Jobb::Baer && g.Finn(b)->skoledag.gjor == skole::Gjor::Prover, "uten noe å bære prøver hen noe annet"); KREV(g.Finn(b)->skolegang.passer == person::Fag::Baer, "men husker hva som passet");
	Mett(g); g.Finn(b)->skoledag.tid = NATT; Morgen(g); KREV(g.Finn(b)->jobb == Jobb::Baer, "og ser etter igjen når hen har gjort noe annet en dag");
}
// Den som bytter jobb midt på dagen, lærer ikke hele dagen av den siste
static void Bytte()
{
	Bygd g; g.NyVerden(14); Mett(g); const int b = Barn(g, familie::NESTEN_VOKSEN - 1); g.Finn(b)->skolegang.prover = person::Fag::Hogg; Juks::Ta(g, VED, 100); Morgen(g); Mett(g); Juks::Ta(g, VED, 100); Fram(g, DOGN - 1); KREV(g.Finn(b)->skoledag.tid > 500, "hen har hogget hele dagen");
	const int foer = g.Finn(b)->person.ferdighet[int(Jobb::Gruve)]; KREV(g.GiJobb(b, Jobb::Gruve), "ny jobb"); KREV(!g.Finn(b)->skoledag.tid, "tiden følger jobben"); g.Tikk(); KREV(g.Finn(b)->person.ferdighet[int(Jobb::Gruve)] == foer, "ingen øvelse i det hen ikke gjorde");
}
// En elev fra en lagring fra før 0.10 kan være nesten voksen. Da er skolen slutt samme kveld, og det meldes én gang
static void Gammelelev()
{
	Bygd g; g.NyVerden(14); Mett(g); const int skole = Skolen(g), l = g.folk[1].id, b = Barn(g, familie::NESTEN_VOKSEN - 2); g.VelgLaerer(skole, l); g.VelgDag(b, skole::Vil::Skole); Morgen(g); Mett(g); Fram(g, 1200); g.Finn(b)->alder = familie::NESTEN_VOKSEN; Bygd k; KREV(k.Last(g.Lagre()), "lagringen kan åpnes");
	int ferdig = 0; const int gikk = k.Finn(b)->skolegang.dager; for (int d = 0; d < 3; ++d) { Mett(k); k.hendelser.clear(); Morgen(k); ferdig += Sagt(k, " finished school after "); } const Folk& f = *k.Finn(b); KREV(ferdig == 1 && f.skolegang.dager == gikk + 1, "avslutningen kom " + std::to_string(ferdig) + " ganger"); KREV(f.skoledag.gjor == skole::Gjor::Prover && f.skoledag.vil == skole::Vil::Selv, "og hen prøver jobber");
}

// I SKOLE 1 kunne en nesten voksen elev ha gått én dag og fortsatt ha plass i klassen.
static void JobbFoerKvelden()
{
	Bygd g; g.NyVerden(14); Mett(g);
	const int skole = Skolen(g), l = g.folk[1].id, b = Barn(g, familie::NESTEN_VOKSEN);
	KREV(g.VelgLaerer(skole, l), "lærer på plass");
	const std::string rad = "1 " + std::to_string(b) + " 1 1 0 0 " + std::to_string(l) + " 0 2 " + std::to_string(l) + " 0 0 1 0 6";
	std::istringstream inn("SKOLE 1 " + std::to_string(rad.size()) + " " + rad + " SUM"); std::string neste;
	KREV(Deler::Les(g, inn, neste) && neste == "SUM" && g.Elever(skole) == std::vector<int>{b}, "elev fra SKOLE 1");
	KREV(g.GiJobb(b, Jobb::Hogg) && g.Elever(skole).empty(), "eleven slutter i klassen med en gang");
	Bygd kopi; KREV(kopi.Last(g.Lagre()), "lagret etter jobbvalget"); if (!kopi.Finn(b)) return;
	for (Bygd* by : {&g, &kopi})
	{
		KREV(by->GiJobb(b, Jobb::Hogg), "samme jobb en gang til før kvelden");
		for (int dag = 0; dag < 6; ++dag)
		{
			Mett(*by); by->hendelser.clear(); Morgen(*by);
			const auto antall = std::count_if(by->hendelser.begin(), by->hendelser.end(), [](const Hendelse& h) { return h.slag == Hendelse::Skole && h.tekst.find(" finished school after ") != std::string::npos; });
			KREV(antall == (dag == 0), "avslutning bare første kveld, fikk " + std::to_string(antall) + " på kveld " + std::to_string(dag + 1));
			KREV(by->Finn(b)->skolegang.dager == 1, "arbeidsdagen teller ikke som skole");
			if (!dag) KREV(by->Finn(b)->skoledag.onske == Jobb::Hogg && by->Finn(b)->skoledag.vil == skole::Vil::Arbeid, "beholder jobbvalget");
		}
	}
	KREV(g.Lagre() == kopi.Lagre(), "lik fortsettelse til voksen alder");
}

// Et barn som bærer en haug inn, tar halvparten av det en voksen tar
static void Baerer()
{
	Bygd g; g.NyVerden(9); for (Folk& f : g.folk) g.GiJobb(f.id, Jobb::Fiske); Mett(g); const int b = Barn(g, STOR + 3); g.Finn(b)->plass = 8; Juks::Ta(g, VED, 1000); g.VelgDag(b, skole::Vil::Arbeid, Jobb::Baer); Morgen(g); Mett(g); Juks::Ta(g, VED, 1000); Fram(g, NATT / 8);
	const Ting q = g.ting.at(g.Alle(Slag::Baal)[0]); int lager = -1; for (int d = 3; d < 20 && lager < 0; ++d) for (int x = -d; x <= d && lager < 0; ++x) lager = g.Bygg(Slag::Lager, q.x + x, q.y + d); KREV(lager >= 0, "en tomt"); if (lager < 0) return; g.GiVarer(lager, VED, 30); KREV(g.Fjern(lager) && !g.Alle(Slag::Haug).empty(), "varene på en tomt som tas bort, ligger igjen i en haug");
	int mest = 0; bool holder = true; for (int i = 0; i < NATT / 2; ++i) { g.Tikk(); const Folk& f = *g.Finn(b); mest = std::max(mest, f.antall); holder &= f.plan.gjor != Gjor::Hent || f.plan.antall <= Bygd::Baerer(f); } KREV(holder, "holder av mer enn hen kan bære"); KREV(mest == Bygd::Baerer(*g.Finn(b)) && mest == 4, "bar " + std::to_string(mest)); Regnskap(g);
}

// En lærer som bytter skole, får aldri flere elever enn det er plass til, og de som gikk på skolen fra før, går foran
static void Laererbytte()
{
	Bygd g; g.NyVerden(4); Mett(g); const int a = Skolen(g), b = Skolen(g), x = g.folk[1].id, y = g.folk[2].id; KREV(b >= 0 && a != b, "to skoler"); g.VelgLaerer(a, x); std::vector<int> l; for (int i = 0; i < skole::PLASSER; ++i) { l.push_back(Barn(g, STOR + 1)); KREV(g.VelgDag(l.back(), skole::Vil::Skole), "elev"); }
	g.VelgLaerer(b, y); const int siste = Barn(g, STOR + 1); g.VelgDag(siste, skole::Vil::Skole); KREV(int(g.Elever(a).size()) == skole::PLASSER && g.Elever(b) == std::vector<int>{siste}, "åtte og én");
	KREV(g.VelgLaerer(a, y) && g.Elever(a) == l && g.Elever(b).empty(), "den fulle klassen beholder plassene"); KREV(g.Finn(siste)->skoledag.gjor == skole::Gjor::Leker && g.Finn(siste)->skoledag.hos == -1 && g.Finn(siste)->skoledag.hvorfor == skole::Hvorfor::IkkePlass, "den niende får ikke plass");
	Bygd k; KREV(k.Last(g.Lagre()) && k.Lagre() == g.Lagre(), "lagres likt"); g.VelgLaerer(b, x); KREV(g.VelgDag(siste, skole::Vil::Skole) && g.Elever(b) == std::vector<int>{siste}, "og kan gå på den andre når den får en lærer");
}

// Dør læreren, kommer barnet til den nye når skolen velges igjen samme dag
static void NyLaerer()
{
	Bygd g; g.NyVerden(4); Mett(g); const int a = Skolen(g), x = g.folk[1].id, y = g.folk[2].id; g.VelgLaerer(a, x); const int b = Barn(g, STOR + 1); KREV(g.VelgDag(b, skole::Vil::Skole) && g.Finn(b)->skoledag.hos == x, "elev"); KREV(Juks::Do(g, x, person::Dodsfall::Sykdom), "læreren dør");
	KREV(g.VelgDag(b, skole::Vil::Skole) && g.Elever(a).empty(), "uten lærer er det ingen klasse"); KREV(g.VelgLaerer(a, y) && g.VelgDag(b, skole::Vil::Skole) && g.Finn(b)->skoledag.hos == y && g.Elever(a) == std::vector<int>{b}, "barnet går hos den nye læreren"); Bygd k; KREV(k.Last(g.Lagre()) && k.Lagre() == g.Lagre(), "lagres likt");
}

// En flink vakt og en flink lege blir ikke flinke til noe annet av at skolen teller opp hva folk kan
static void Fagene()
{
	Bygd g; g.NyVerden(4); Mett(g); Skolen(g); Barn(g, STOR + 1); const Folk &v = g.folk[1], &l = g.folk[2]; Juks::Evner(g, v.id, 150); Juks::Evner(g, l.id, 150); const int kokk = v.person.ferdighet[int(person::Fag::Kokk)], jakt = l.person.ferdighet[int(person::Fag::Jakt)], a = v.id, b = l.id; Morgen(g);
	KREV(g.Finn(a)->person.ferdighet[int(person::Fag::Kokk)] == kokk && g.Finn(b)->person.ferdighet[int(person::Fag::Jakt)] == jakt, "vakt og lege er ikke kokk og jeger"); KREV(g.Finn(a)->person.ferdighet[int(person::Fag::Vakt)] >= 4900, "vakten er flink som vakt");
}

// Den som har feber, holder sengen, også om hen er elev eller lærer. Den andre eleven går som før
static void Syke()
{
	Bygd g; g.NyVerden(4); const int skole = Skolen(g), frisk = Barn(g, STOR), syk = Barn(g, STOR + 1), l = g.folk[1].id; g.VelgLaerer(skole, l); for (int id : {frisk, syk}) g.VelgDag(id, skole::Vil::Skole); Mett(g);
	g.Finn(syk)->syk = {60, 1, 0, 0, true}; Morgen(g); g.Finn(syk)->syk.ligger = true; KREV(!sykdom::Arbeider(g.Finn(syk)->syk, g.sykvalg) && g.Elever(skole) == std::vector<int>{frisk}, "den syke er ikke elev i dag");
	for (int i = 0; i < NATT / 2; ++i) { g.Tikk(); KREV(g.Finn(syk)->plan.gjor != Gjor::Skole, "et sykt barn går ikke på skolen"); } KREV(!g.VelgDag(syk, skole::Vil::Arbeid) || g.Finn(syk)->jobb == Jobb::Ingen, "og settes ikke i arbeid");
	Mett(g); g.Finn(l)->syk = {60, 1, 0, 0, true}; Morgen(g); KREV(g.Elever(skole).empty(), "uten en frisk lærer er det ingen skole"); Regnskap(g);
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
	for (uint32_t f : {1u, 2u, 3u}) EnDag(f); MelderSeg(); Arbeider(); Bytter(); Ungdom(); Ledig(); Ledigfavoritt(); Bytte(); Gammelelev(); JobbFoerKvelden(); Oppvekst(); Baerer(); Laererbytte(); NyLaerer(); Fagene(); Syke(); Bygges();
	printf("%lld sjekker, %lld feil\n", sjekker, feil); return feil != 0;
}
