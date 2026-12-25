// Prøver hvem som styrer byen: hver styreform, skifter av leder, bytte av styreform, hverdagsvalgene, protest og opprør, lagringen, og byer som styrer seg selv i 30 år.
// g++ -std=c++20 -O2 Tester/styre_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/styre && /tmp/styre. Med ordet «maal» skrives tallene fra de 30 årene.
#include "../Source/Gardsspill/Kjerne/Styre.h"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::styre; using person::Akse; using person::Fag; using person::Person;
static int feil = 0, sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 30) printf("  FEIL (%d): %s\n", __LINE__, std::string(s).c_str()); } while (0)
constexpr int AAR = person::AAR;

struct Bygda
{
	std::vector<std::unique_ptr<Person>> p; std::vector<Borger> v; Byen b; Tilstand t; int dag = 0; uint32_t fro = 1;
	explicit Bygda(int n) { for (int i = 0; i < n; ++i) Til(40 + i); b.folk = b.senger = n; b.matdager = 12; b.veddager = 20; b.vinterOm = 8; }
	Borger& Til(int alder) { p.push_back(std::make_unique<Person>()); Person& q = *p.back(); q.saer = uint32_t(p.size()) * 7919u; Borger k; k.id = int(p.size()) - 1; k.hvem = &q; k.alder = alder; k.fag = Fag(1 + k.id % 6); v.push_back(k); return v.back(); }
	Borger& B(int id) { return *std::find_if(v.begin(), v.end(), [&](const Borger& x) { return x.id == id; }); }
	Person& P(int id) { return *p[size_t(id)]; }
	void Liker(int hvem, int n) { for (auto& x : v) if (x.id != hvem) P(x.id).kjente[hvem].tall = n; }
	void Bort(int id) { std::erase_if(v, [&](const Borger& x) { return x.id == id; }); b.folk = int(v.size()); }
	Dagen Dag() { return Morgen(t, v, b, ++dag, fro = fro * 1664525u + 1013904223u); }
	std::vector<Hendelse> Fram(int n) { std::vector<Hendelse> ut; while (n--) { Dagen d = Dag(); ut.insert(ut.end(), d.hendt.begin(), d.hendt.end()); } return ut; }
	void Som(Form f, std::vector<int> l) { t.form = f; t.ledere = std::move(l); t.byttet = dag; t.valgdag = dag + PERIODE; t.mest = std::max(t.mest, 60); t.dag = dag; } // rett til en styreform
};
static int Antall(const std::vector<Hendelse>& h, Hendelse::Slag s) { return int(std::count_if(h.begin(), h.end(), [&](const Hendelse& x) { return x.slag == s; })); }
static std::string Lagret(const Tilstand& t) { std::ostringstream o; Skriv(o, t); return o.str(); }

static void Eldste()
{
	Bygda g(8); g.B(3).alder = 90; g.B(3).gammel = true; g.B(5).alder = 99; g.B(5).gammel = true; g.Liker(5, -40); auto h = g.Fram(1);
	KREV(g.t.form == Form::Eldste && g.t.ledere == std::vector<int>{3} && Antall(h, Hendelse::NyLeder) == 1, "eldste: den eldste med respekt");
	g.B(4).alder = 95; g.B(4).gammel = true; g.Fram(3); KREV(g.t.ledere[0] == 3, "eldste: en ny eldre tar ikke over mens lederen lever");
	const Myndighet lov = Hvem(g.t, g.v, Emne::Lov), krig = Hvem(g.t, g.v, Emne::Stort); KREV(lov.hvordan == Bestemmer::Enige && lov.folket && lov.hvem == (std::vector<int>{4, 3}), "eldste: de gamle må bli enige om en lov"); KREV(krig.hvordan == Bestemmer::Alle && krig.hvem.size() == 8, "eldste: alle avgjør krig, som før");
	g.Bort(3); h = g.Fram(1); KREV(g.t.ledere == std::vector<int>{4} && Antall(h, Hendelse::Borte) == 1 && Antall(h, Hendelse::NyLeder) == 1, "eldste: den nest eldste tar over");
	const Tilstand foer = g.t; Morgen(g.t, g.v, g.b, g.dag, 5); KREV(foer == g.t, "samme dag to ganger"); const Tilstand a = [&] { Tilstand x = g.t; auto v = g.v; std::reverse(v.begin(), v.end()); Morgen(x, v, g.b, g.dag + 1, 9); return x; }(); Tilstand c = g.t; Morgen(c, g.v, g.b, g.dag + 1, 9); KREV(a == c, "rekkefølgen på folk");
	Bygda tom(0); tom.Fram(3); KREV(tom.t.ledere.empty() && Hvem(tom.t, tom.v, Emne::Lov).hvem.empty(), "ingen voksne"); Bygda en(1); en.Fram(3 * AAR); KREV(en.t.ledere.size() == 1, "én voksen");
	for (int f = 0; f < FORMER; ++f) { Bygda to(1); to.Som(Form(f), {0}); to.Fram(5 * AAR); KREV(to.t.ledere == std::vector<int>{0}, std::string("alene som ") + Navn(Form(f))); }
}
static void Hovding()
{
	Bygda g(14); g.P(6).trekk[int(Akse::Mot)] = 1; g.P(6).trekk[int(Akse::Kropp)] = 1; g.B(6).kamper = 3; g.Som(Form::Hovding, {}); g.Fram(1); KREV(g.t.ledere == std::vector<int>{6}, "høvding: den sterkeste");
	for (const Emne e : {Emne::Hverdag, Emne::Stort, Emne::Lov}) { const Myndighet m = Hvem(g.t, g.v, e); KREV(m.hvordan == Bestemmer::Alene && m.hvem == g.t.ledere && !m.folket, "høvding: bestemmer alene"); }
	g.Liker(6, 60); int tapt = 0, falt = 0; for (int i = 0; i < 40 * AAR; ++i) { const auto d = g.Dag(); tapt += Antall(d.hendt, Hendelse::Utfordret); falt += Antall(d.hendt, Hendelse::Avsatt); g.t.byttet = g.dag; } KREV(tapt > 3 && falt <= 1, "høvding: en sterk holder stand, " + std::to_string(tapt) + " tapte og " + std::to_string(falt) + " falt");
	if (g.t.ledere[0] == 6) { g.B(6).gammel = true; g.P(6).helse = 40; g.B(2).kamper = 5; g.P(2).trekk[int(Akse::Mot)] = 1; g.P(2).trekk[int(Akse::Kropp)] = 1; int aar = 0; while (g.t.ledere[0] == 6 && aar++ < 10) { g.Fram(AAR); g.t.byttet = g.dag; } KREV(g.t.ledere[0] == 2, "høvding: en gammel må gi seg"); KREV(g.t.folk[6].tillit < 0, "høvding: den slagne husker det"); }
}
static void Ordforer()
{
	Bygda g(20); g.Som(Form::Ordforer, {}); g.Liker(7, 70); Dagen d = g.Dag(); int sum = 0; for (const auto& k : d.kandidater) sum += k.stemmer; KREV(g.t.ledere == std::vector<int>{7} && d.kandidater.size() == 3 && sum == 20 && d.stemmer.size() == 20, "ordfører: den folk liker, vinner valget"); KREV(g.t.lofte != Lofte::Ingen && *Tekst(g.t.lofte), "ordfører: lover noe");
	const Myndighet m = Hvem(g.t, g.v, Emne::Lov); KREV(m.hvordan == Bestemmer::Alle && m.hvem.size() == 20 && m.folket && Hvem(g.t, g.v, Emne::Hverdag).hvem.size() == 1, "ordfører: folkeavstemning om lover");
	auto h = g.Fram(PERIODE - 1); KREV(!Antall(h, Hendelse::Gjenvalgt), "ordfører: valget kom for tidlig"); h = g.Fram(1); KREV(Antall(h, Hendelse::Gjenvalgt) == 1 && g.t.valgdag == g.dag + PERIODE, "ordfører: gjenvalgt etter tre år");
	// et brutt løfte koster stemmer, og støtten fra spilleren hjelper, men avgjør ikke mot byen
	Bygda k(20); k.Som(Form::Ordforer, {}); k.Liker(7, 40); k.Liker(8, 30); k.b.matdager = 2; k.Dag(); KREV(k.t.ledere[0] == 7 && k.t.lofte == Lofte::Mat, "ordfører: lover det byen trenger"); const Tilstand vanlig = k.t; k.Fram(PERIODE - 1); const auto uten = k.Dag(); KREV(k.t.ledere[0] == 7, "ordfører: løftet holdt"); k.t = vanlig; k.dag = 1; k.b.sultet = true; h = k.Fram(1); k.b.sultet = false; KREV(Antall(h, Hendelse::LofteBrutt) == 1 && k.t.brutt, "ordfører: løftet ble brutt"); k.t.uro = 10000; k.Fram(PERIODE - 2); k.t.uro = 0; const auto med = k.Dag(); KREV(!med.kandidater.empty() && med.kandidater[0].stemmer < uten.kandidater[0].stemmer && k.t.ledere[0] != 7, "ordfører: brutte løfter koster stemmer");
	Bygda s(21); s.Som(Form::Ordforer, {}); s.Liker(3, 30); s.Liker(4, 25); Tilstand x = s.t; s.Dag(); const int foer = s.t.ledere[0]; s.t = x; s.dag = 0; for (auto& q : s.v) s.t.folk[q.id]; const int andre = foer == 3 ? 4 : 3; KREV(!Stott(s.t, 99, 20) && !Stott(s.t, andre, 0) && Stott(s.t, andre, 20), "støtte: hvem"); s.Dag(); KREV(s.t.ledere[0] == andre && s.t.stotte < 0, "støtte: vipper et jevnt valg"); s.t = x; s.dag = 0; for (auto& q : s.v) s.t.folk[q.id]; s.Liker(3, 100); s.Liker(4, -60); Stott(s.t, 4, 20); s.Dag(); KREV(s.t.ledere[0] == 3, "støtte: byen har siste ord");
}
static void Raadet()
{
	Bygda g(30); g.Som(Form::Raad, {}); g.Dag(); std::set<int> fag; for (int id : g.t.ledere) fag.insert(int(g.B(id).fag)); KREV(g.t.ledere.size() == 5 && fag.size() == 5, "råd: fem yrker"); const Myndighet m = Hvem(g.t, g.v, Emne::Stort); KREV(m.hvordan == Bestemmer::Flertall && m.hvem.size() == 5, "råd: tre av fem");
	const int ut = g.t.ledere[2]; const auto foer = g.t.ledere; const Fag yrke = g.B(ut).fag; g.Bort(ut); auto h = g.Fram(1); KREV(g.t.ledere.size() == 5 && Antall(h, Hendelse::NyLeder) == 1 && Antall(h, Hendelse::Borte) == 1, "råd: en plass fylles"); for (int id : foer) KREV(id == ut || Leder(g.t, id), "råd: de andre blir sittende"); (void)yrke;
	g.Fram(PERIODE); KREV(g.t.ledere.size() == 5 && g.t.valgdag > g.dag, "råd: nytt valg"); Bygda f(3); f.Som(Form::Raad, {}); f.Dag(); KREV(f.t.ledere.size() == 3, "råd: færre folk enn plasser"); Bygda e(12); for (auto& x : e.v) x.fag = Fag::Fiske; e.Som(Form::Raad, {}); e.Dag(); KREV(e.t.ledere.size() == 5, "råd: bare ett yrke");
	// uenighet i en krise: ingenting endres
	std::vector<avgjorelse::Svar> s(5); const int valg[] = {0, 0, 1, 1, 2}; for (int i = 0; i < 5; ++i) s[size_t(i)].valg = valg[i]; KREV(avgjorelse::Tell(s, Bestemmer::Flertall, 3).valg == 3, "råd: låst"); s[4].valg = 1; KREV(avgjorelse::Tell(s, Bestemmer::Flertall, 3).valg == 1, "råd: tre av fem"); KREV(avgjorelse::Tell(s, Bestemmer::Enige, 2).valg == 2 && avgjorelse::Tell(s, Bestemmer::Alene, 2).valg == 0 && avgjorelse::Tell({}, Bestemmer::Alene, 2).valg == 2 && avgjorelse::Tell({}, Bestemmer::Enige, 1).valg == 1, "måtene å bestemme på");
}
static void Krone()
{
	Bygda g(12); g.Som(Form::Krone, {}); g.Liker(4, 50); g.Dag(); KREV(g.t.ledere == std::vector<int>{4}, "krone: den mest ansette"); g.B(8).mor = 4; g.B(9).mor = 4; g.B(9).alder = 80; g.B(2).partner = 4; g.Fram(1); KREV(g.t.arving == 9, "krone: eldste barn"); g.Liker(9, -30); g.Bort(4); auto h = g.Fram(1); KREV(g.t.ledere == std::vector<int>{9} && Antall(h, Hendelse::NyLeder) == 1, "krone: arver også uten å være likt"); KREV(g.t.arving == 8, "krone: søsken etterpå"); g.Bort(8); g.Fram(1); KREV(g.t.arving == -1, "krone: ingen arving"); g.Bort(9); g.Fram(1); KREV(g.t.ledere.size() == 1, "krone: en ny slekt");
	Bygda s(60); s.Som(Form::Krone, {3}); s.Liker(3, 50); s.Fram(PERIODE * 3); KREV(s.t.form == Form::Krone && s.t.ledere[0] == 3, "krone: livet ut");
}
static void Bytte()
{
	Bygda g(20); g.Fram(1); KREV(!Aapen(g.t, Form::Ordforer) && Aapen(g.t, Form::Hovding) && !KanForesla(g.t, Form::Krone, 2) && !KanForesla(g.t, Form::Eldste, 2), "bytte: hva som er åpent"); Bygda liten(6); liten.Fram(1); KREV(!Aapen(liten.t, Form::Hovding), "bytte: for få til høvding"); liten.b.angrepet = true; liten.Fram(1); liten.b.angrepet = false; KREV(Aapen(liten.t, Form::Hovding), "bytte: et angrep åpner høvding");
	Bygda s(45); s.Fram(1); KREV(Foresla(s.t, Form::Ordforer, s.dag) && !Foresla(s.t, Form::Raad, s.dag), "bytte: ett forslag om gangen"); const auto naa = OmBytte(s.t, s.v, s.b, Form::Ordforer); KREV(naa.valg == 1 && naa.svar.size() == 45, "bytte: en stor by vil ha ordfører"); const int gammel = s.t.ledere[0]; auto h = s.Fram(1); KREV(s.t.form == Form::Eldste, "bytte: to dager å tenke på"); const Dagen d = s.Dag(); KREV(s.t.form == Form::Ordforer && s.t.ledere.empty() && Antall(d.hendt, Hendelse::Byttet) == 1 && d.stemmer.size() == 45, "bytte: gjennomført");
	KREV(s.t.folk[gammel].tillit <= -40 && s.t.folk[gammel].nag > 0, "bytte: den som mistet makten"); KREV(Arbeid(s.t, 3, s.dag) == TREGERE && Hvem(s.t, s.v, Emne::Lov).hvem.empty() && Hvem(s.t, s.v, Emne::Stort).hvem.size() == 45, "bytte: uten leder"); const auto valg = s.t.valg; h = s.Fram(3); KREV(s.t.ledere.empty() && s.t.valg == valg, "bytte: fire dager uten leder"); s.Fram(1); KREV(s.t.ledere.size() == 1 && Arbeid(s.t, s.t.ledere[0], s.dag) == 100, "bytte: ny leder"); KREV(!KanForesla(s.t, Form::Raad, s.dag) && !KanForesla(s.t, Form::Raad, s.t.byttet + PERIODE - 1) && KanForesla(s.t, Form::Raad, s.t.byttet + PERIODE), "bytte: tidligst etter tre år");
	Bygda l(13); l.Fram(1); KREV(Foresla(l.t, Form::Hovding, l.dag), "bytte: forslag"); h = l.Fram(2); KREV(l.t.form == Form::Eldste && Antall(h, Hendelse::Avvist) == 1 && !KanForesla(l.t, Form::Hovding, l.dag), "bytte: byen kan si nei");
	Bygda k(20); k.Som(Form::Hovding, {5}); k.t.byttet = -PERIODE; k.P(5).trekk[int(Akse::Mot)] = 1; k.Liker(5, 40); k.Fram(1); k.t.byttet = -PERIODE; k.t.avvist = -RO; k.t.forslag = {}; KREV(Foresla(k.t, Form::Eldste, k.dag) && OmBytte(k.t, k.v, k.b, Form::Eldste).svar.size() == 1, "bytte: høvdingen svarer alene"); k.t.utfordret = k.dag; h = k.Fram(2); KREV(k.t.form == Form::Hovding && Antall(h, Hendelse::Avvist) == 1, "bytte: en modig høvding sier nei");
	// byen tar det opp selv når den vokser, og etter angrep vil flere ha en høvding
	Bygda v(12); v.Fram(AAR); KREV(v.t.form == Form::Eldste, "vekst: en liten by holder på de eldste"); while (v.v.size() < 45) v.Til(40); v.b.folk = v.b.senger = 45; h = v.Fram(AAR); KREV(Antall(h, Hendelse::Foreslatt) == 1 && (v.t.form == Form::Ordforer || v.t.form == Form::Raad), "vekst: en stor by vil velge selv"); for (const auto& x : h) if (x.slag == Hendelse::Foreslatt) KREV(x.hvem >= 0, "vekst: noen tok det opp");
	Bygda a(16); a.Fram(2); a.b.angrepet = true; a.Fram(1); a.b.angrepet = false; a.Fram(AAR); KREV(a.t.form == Form::Eldste, "angrep: ett er ikke nok"); a.b.angrepet = true; a.Fram(3); a.b.angrepet = false; a.Fram(AAR); KREV(a.t.form == Form::Hovding, "angrep: byen vil ha en høvding");
}
static void Hverdag()
{
	Bygda g(10); g.Fram(2); for (int o = 0; o < OMRAADER; ++o) { KREV(*Navn(Omraade(o)), "hverdag: navn"); for (int i = 0; i < Valgene(Omraade(o)); ++i) KREV(*Valget(Omraade(o), i), "hverdag: tekst"); KREV(!*Valget(Omraade(o), -1) && !*Valget(Omraade(o), 4), "hverdag: utenfor"); } const auto valg = [&](Omraade o) { return g.t.valg[size_t(int(o))]; };
	g.b.matdager = 1; g.Fram(1); KREV(valg(Omraade::Jobber) == 1 && valg(Omraade::Mat) == 1 && valg(Omraade::Handel) == 1 && valg(Omraade::Bygging) == 0 && valg(Omraade::Utforsking) == 0, "hverdag: lite mat"); KREV(Synes(g.t, g.v[0], g.b, Omraade::Mat).grunn == Grunn::Sult, "hverdag: grunnen er sult");
	g.b.matdager = 25; g.b.lager = 95; g.b.vinterOm = 6; g.Fram(1); KREV(valg(Omraade::Jobber) != 1 && valg(Omraade::Mat) == 0 && valg(Omraade::Handel) == 2 && valg(Omraade::Bygging) == 2, "hverdag: fullt lager"); g.b.vinterOm = 2; g.b.veddager = 1; g.Fram(1); KREV(valg(Omraade::Jobber) == 2, "hverdag: lite ved før vinteren"); g.b.veddager = 30; g.b.lager = 40; g.b.folk = 16; g.Fram(1); KREV(valg(Omraade::Bygging) == 1 && valg(Omraade::Jobber) == 3, "hverdag: mangler senger"); g.b.folk = 10; g.b.trussel = 90; g.Fram(1); KREV(valg(Omraade::Forsvar) == 1 && valg(Omraade::Bygging) == 3 && valg(Omraade::Utforsking) == 0, "hverdag: truet"); g.b.trussel = 0; g.b.vakter = 6; g.Fram(1); KREV(valg(Omraade::Forsvar) == 2, "hverdag: for mange vakter");
	g.b.matdager = 1; g.B(g.t.ledere[0]).borte = true; const auto foer = g.t.valg; g.Fram(1); KREV(g.t.valg == foer, "hverdag: lederen er på reise");
	std::set<int> ulike; for (int mot = -1; mot <= 1; ++mot) { Person q; q.trekk[int(Akse::Mot)] = mot; Borger x; x.id = 1; x.hvem = &q; Byen y; y.folk = y.senger = 10; y.matdager = 12; y.trussel = 32; ulike.insert(Synes(Tilstand{}, x, y, Omraade::Forsvar).valg); } KREV(ulike.size() == 2, "hverdag: lederen har sin egen stil");
}
static void Misnoye()
{
	Bygda g(21); for (int i = 0; i < 21; ++i) g.P(i).trekk[int(Akse::Mot)] = i % 3 - 1; g.Som(Form::Krone, {0}); g.Dag(); g.t.uro = 10000; for (auto& x : g.v) x.mening = -100; g.Liker(0, -80); int protest = 0, dager = 0; bool rekke = true; std::vector<Hendelse> h;
	Motstand foer[21] = {}; for (; dager < 14; ++dager) { const Dagen d = g.Dag(); h.insert(h.end(), d.hendt.begin(), d.hendt.end()); for (int i = 1; i < 21; ++i) { const Motstand n = g.t.folk[i].trinn; rekke &= int(n) <= int(foer[i]) + (foer[i] == Motstand::Protest ? 2 : 1); foer[i] = n; protest += n == Motstand::Protest; } }
	KREV(rekke && protest > 0 && Antall(h, Hendelse::Protest) > 0, "misnøye: trinn for trinn"); for (int i = 1; i < 21; ++i) { const Motstand n = foer[i]; const int mot = i % 3 - 1; KREV(n == (mot < 0 ? Motstand::Skjult : mot > 0 ? Motstand::Oppror : Motstand::Flytte), "misnøye: en modig går lenger enn en redd"); KREV(Arbeid(g.t, i, g.dag) == (mot < 0 ? 90 : 60), "misnøye: arbeidet"); } h = g.Fram(12); KREV(Antall(h, Hendelse::VilFlytte) > 0, "misnøye: noen vil dra");
	g.t.uro = -RO; h = g.Fram(1); KREV(Antall(h, Hendelse::Oppror) == 1 && !Leder(g.t, 0), "opprør: kongen falt"); KREV(g.t.folk[0].tillit <= -30, "opprør: kongen husker det"); h = g.Fram(AAR - 1); KREV(Antall(h, Hendelse::Oppror) + Antall(h, Hendelse::OpprorSlatt) == 0, "opprør: høyst ett i året");
	// færre enn en tredel er ikke nok, og de som er for lederen, kan stå imot
	Bygda f(24); f.Som(Form::Krone, {0}); f.Liker(0, 90); for (int i = 1; i <= 6; ++i) { f.P(i).trekk[int(Akse::Mot)] = 1; f.P(i).kjente[0].tall = -100; f.B(i).mening = -100; f.B(i).urett = 100; } for (int i = 7; i < 24; ++i) f.B(i).mening = 60; h = f.Fram(2 * AAR); KREV(Antall(h, Hendelse::Oppror) + Antall(h, Hendelse::OpprorSlatt) == 0 && f.t.folk[1].trinn == Motstand::Oppror, "opprør: for få"); for (int i = 7; i <= 9; ++i) { f.P(i).trekk[int(Akse::Mot)] = 1; f.P(i).kjente[0].tall = -100; f.B(i).mening = -100; f.B(i).urett = 100; } h = f.Fram(AAR); KREV(Antall(h, Hendelse::OpprorSlatt) == 1 && Leder(f.t, 0), "opprør: slått ned");
	// i et demokrati faller lederen uten opprør
	Bygda d(20); d.Som(Form::Ordforer, {}); d.Dag(); const int foran = d.t.ledere[0]; for (auto& x : d.v) x.mening = -100; d.Liker(foran, -80); h = d.Fram(9); KREV(Antall(h, Hendelse::Avsatt) == 1 && d.t.ledere[0] != foran && !Antall(h, Hendelse::Oppror), "mistillit: ordføreren måtte gå");
	Bygda r(20); r.Som(Form::Eldste, {}); for (auto& x : r.v) x.mening = 40; h = r.Fram(10 * AAR); KREV(!Antall(h, Hendelse::Protest) && !Antall(h, Hendelse::Avsatt), "en fornøyd by er rolig"); Bygda s(20), n(20); for (Bygda* x : {&s, &n}) { x->Som(x == &s ? Form::Hovding : Form::Krone, {4}); x->Dag(); x->t.utfordret = x->dag; x->b.sultet = true; x->Dag(); } KREV(Tillit(s.t) < Tillit(n.t) && Tillit(n.t) < 0, "høvdingen spiser først, og det koster");
	int uenig[2]; for (int i = 0; i < 2; ++i) { Bygda u(12); u.b.trussel = 32; for (int k = 0; k < 12; ++k) u.P(k).trekk[int(Akse::Mot)] = k == 11 ? 1 : -1; u.b.folkene.fill(i == 1); u.Fram(20); uenig[i] = Tillit(u.t); } KREV(uenig[1] < uenig[0], "uenig med lederen, der folkene bestemmer");
}
static void Lagring()
{
	Bygda g(45); g.b.angrepet = true; g.Fram(1); g.b.angrepet = false; Foresla(g.t, Form::Raad, g.dag); Stott(g.t, 7, 9); g.t.lofte = Lofte::Hus; const std::string s = Lagret(g.t); Tilstand k; std::istringstream i(s); KREV(Les(i, k) && k == g.t && Lagret(k) == s, "lagring: fram og tilbake");
	for (int d = 0; d < 6 * AAR; ++d) { g.b.sultet = d % 17 == 0; g.b.angrepet = d % 41 == 0; std::istringstream inn(Lagret(g.t)); Tilstand l; KREV(Les(inn, l), "lagring: underveis"); g.Dag(); Morgen(l, g.v, g.b, g.dag, g.fro); KREV(l == g.t, "lagring: samme fortsettelse"); }
	for (size_t n = 0; n + 2 < s.size(); n += 3) { std::istringstream d(s.substr(0, n)); Tilstand x; x.mest = 77; const bool ok = Les(d, x); KREV(ok || x.mest == 77, "lagring: en ødelagt fil endrer ingenting"); }
	std::vector<long long> tall; { std::istringstream d(s); long long n; while (d >> n) tall.push_back(n); } const auto med = [&](size_t plass, long long n) { auto t = tall; t[plass] = n; std::ostringstream o; for (const auto x : t) o << x << ' '; std::istringstream d(o.str()); Tilstand x; return Les(d, x); }; KREV(med(0, 1) && !med(0, 2) && !med(1, 5) && !med(1, -1) && !med(7, 100000) && !med(9, 100000) && !med(10, 100000) && !med(11, 100000) && !med(20, 100000) && !med(21, 100000), "lagring: tall som ikke kan stemme");
	std::set<std::string> l; for (int n = 0; n < int(Hendelse::Antall); ++n) { Hendelse h; h.slag = Hendelse::Slag(n); h.tall = 1; const std::string x = Tekst(h, "Anna"); KREV(!x.empty() && l.insert(x).second, "tekst: hendelse"); } for (int f = 0; f < FORMER; ++f) KREV(*Navn(Form(f)) && *Tittel(Form(f)), "tekst: styreform");
}

// Byer som styrer seg selv i 30 år: folk blir født, eldes, blir venner og uvenner, og det kommer gode år, sult og angrep
struct Maal { int bytter = 0, ledere = 0, protester = 0, uro = 0, flytter = 0, sult = 0, angrep = 0; std::set<int> former; Form slutt = Form::Eldste; int dagerForm[FORMER] = {}; };
static Maal Aarene(uint32_t fro, int kar) // kar: 0 rolig, 1 vanlig, 2 hardt
{
	uint32_t x = fro * 2654435761u + 1; const auto kast = [&](int n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return int(x % uint32_t(n)); };
	Bygda g(0); const auto ny = [&](int alder, int mor, int far) { Borger& b = g.Til(alder); Person& p = g.P(b.id); p.saer = uint32_t(kast(1 << 24)); for (int k = 0; k < 3; ++k) p.trekk[kast(person::AKSER)] = kast(2) * 2 - 1; b.mor = mor; b.far = far; b.fag = Fag(1 + kast(7)); return b.id; };
	for (int i = 0; i < 8; ++i) ny(36 + kast(20), -1, -1); struct Barn { int dag, mor, far; }; std::vector<Barn> barn; Maal m; int mat = 14, sisteBytte = -PERIODE; Form form = Form::Eldste;
	for (int d = 1; d <= 30 * AAR; ++d)
	{
		for (Borger& b : g.v) { ++b.alder; b.gammel = b.alder >= 108; if (b.partner >= 0 && std::none_of(g.v.begin(), g.v.end(), [&](const Borger& q) { return q.id == b.partner; })) b.partner = -1; if (b.partner < 0) for (Borger& q : g.v) if (q.id != b.id && q.partner < 0 && std::abs(q.alder - b.alder) < 30 && q.mor != b.mor + (b.mor < 0 ? -9 : 0) && kast(30) == 0) { b.partner = q.id; q.partner = b.id; break; } }
		const int n = int(g.v.size()); if (n < 90) for (const Borger& b : g.v) if (b.partner > b.id && !b.gammel && kast(16) == 0) barn.push_back({d + 24, b.id, b.partner}); std::vector<int> dor; for (const Borger& b : g.v) if (b.alder > 130 + int(g.P(b.id).saer % 40)) dor.push_back(b.id); for (int id : dor) g.Bort(id); for (size_t i = 0; i < barn.size();) if (barn[i].dag <= d) { ny(24, barn[i].mor, barn[i].far); barn[i] = barn.back(); barn.pop_back(); } else ++i;
		for (int k = 0; k < int(g.v.size()); ++k) { Borger &p = g.v[size_t(kast(int(g.v.size())))], &q = g.v[size_t(kast(int(g.v.size())))]; if (p.id == q.id) continue; const int kj = person::Kjemi(g.P(p.id), g.P(q.id)); for (auto [a, b] : {std::pair(&p, &q), std::pair(&q, &p)}) { int& t = g.P(a->id).kjente[b->id].tall; t = std::clamp(t + (kj > t ? 6 : -6), -100, 100); } }
		const int aar = d % AAR; g.b.vinterOm = aar >= 9 ? 0 : 9 - aar; mat = std::clamp(mat + (aar < 9 ? 1 + kast(3) : -3) - (kast(12) < kar ? 5 : 0) - (mat > 25 ? 3 : 0), 0, 30); g.b.matdager = mat; g.b.sultet = mat == 0; g.b.angrepet = kast(AAR * 6) < kar * 2; g.b.drap = kast(AAR * 6) == 0; m.sult += g.b.sultet; m.angrep += g.b.angrepet; if (g.b.angrepet) for (Borger& p : g.v) p.kamper += kast(3) == 0;
		g.b.folk = int(g.v.size()) + int(barn.size()); g.b.senger = g.b.folk + kast(6) - 2; g.b.lager = mat * 3; g.b.veddager = 15; g.b.vakter = g.b.folk / 12; g.b.trussel = std::max(0, g.b.trussel - 2) + (g.b.angrepet ? 60 : 0); g.b.trussel = std::min(100, g.b.trussel); g.b.folkene.fill(true); for (Borger& p : g.v) p.mening = std::clamp(p.mening + ((mat > 8 ? 40 : mat > 3 ? 0 : -60) + int(g.P(p.id).saer % 41) - 20 - p.mening) / 3, -100, 100);
		const auto dag = g.Dag(); m.protester += Antall(dag.hendt, Hendelse::Protest); m.uro += Antall(dag.hendt, Hendelse::Oppror) + Antall(dag.hendt, Hendelse::OpprorSlatt) + Antall(dag.hendt, Hendelse::Avsatt); m.ledere += Antall(dag.hendt, Hendelse::NyLeder); m.flytter += Antall(dag.hendt, Hendelse::VilFlytte);
		for (int id : g.t.ledere) KREV(std::any_of(g.v.begin(), g.v.end(), [&](const Borger& b) { return b.id == id; }), "30 år: en leder som ikke bor her"); KREV(g.t.ledere.size() <= (g.t.form == Form::Raad ? 5u : 1u) && (!g.t.ledere.empty() || g.v.empty() || g.dag < g.t.ledigTil), "30 år: uten leder"); KREV(Aapen(g.t, g.t.form), "30 år: en form som ikke er åpen"); KREV(g.t.folk.size() == g.v.size(), "30 år: folk som er borte");
		if (g.t.form != form) { ++m.bytter; const bool uro = Antall(dag.hendt, Hendelse::Oppror) > 0; KREV(uro || d - sisteBytte >= PERIODE, "30 år: byttet for fort"); sisteBytte = d; form = g.t.form; m.former.insert(int(form)); } ++m.dagerForm[int(form)];
		if (d % 97 == 0) { std::istringstream i(Lagret(g.t)); Tilstand l; KREV(Les(i, l) && l == g.t, "30 år: lagringen"); }
	}
	m.slutt = form; return m;
}
int main(int argc, char** argv)
{
	Eldste(); Hovding(); Ordforer(); Raadet(); Krone(); Bytte(); Hverdag(); Misnoye(); Lagring();
	const bool vis = argc > 1; const char* NAVN[] = {"rolig", "vanlig", "hardt"}; double uro[3] = {}, protest[3] = {};
	for (int kar = 0; kar < 3; ++kar)
	{
		int slutt[FORMER] = {}, bytter = 0, ledere = 0, flytter = 0, dager[FORMER] = {}, sult = 0, angrep = 0; constexpr int BYER = 40; for (int i = 0; i < BYER; ++i) { const Maal m = Aarene(uint32_t(100 * kar + i + 1), kar); ++slutt[int(m.slutt)]; bytter += m.bytter; ledere += m.ledere; uro[kar] += m.uro; protest[kar] += m.protester; flytter += m.flytter; sult += m.sult; angrep += m.angrep; KREV(m.bytter <= 10, "30 år: fram og tilbake"); for (int f = 0; f < FORMER; ++f) dager[f] += m.dagerForm[f]; }
		if (vis) { printf("%s: per by i 30 år: %.1f bytter, %.1f nye ledere, %.1f protester, %.1f avsatt/opprør, %.1f vil flytte, %.1f sultedager, %.1f angrep. Slutt:", NAVN[kar], bytter / double(BYER), ledere / double(BYER), protest[kar] / BYER, uro[kar] / BYER, flytter / double(BYER), sult / double(BYER), angrep / double(BYER)); for (int f = 0; f < FORMER; ++f) printf(" %s %d (%d %%)", Navn(Form(f)), slutt[f], dager[f] * 100 / (BYER * 30 * AAR)); printf("\n"); }
		KREV(bytter > BYER / 2, "30 år: styret vokser ikke fram"); KREV(*std::max_element(slutt, slutt + FORMER) < BYER, "30 år: alle byene endte likt"); KREV(ledere > 3 * BYER, "30 år: samme leder hele tiden");
	}
	KREV(uro[2] > uro[0] && protest[2] > protest[0], "30 år: harde år skal gi mer uro enn rolige");
	printf("styre_test: %d sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
