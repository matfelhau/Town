// Prøver hvem folk er: trekk, ferdigheter, humør, vennskap, livshistorie og lagring, og måler hva det er verdt å plassere folk godt.
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include "../Source/Gardsspill/Kjerne/Person.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::person;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static int Antall(const Person& p) { int n = 0; for (int t : p.trekk) n += t != 0; return n; }
static int T(const Person& p) { return p.trekk[0]; }
static Person Med(Akse a, int side) { Person p; p.trekk[int(a)] = side; return p; }
static std::string Ut(const Person& p) { std::ostringstream o; Skriv(o, p); return o.str(); }
static bool Smaken(const Person& p) { return p.liker[0] > 0 && p.liker[0] < FAG_NAA && p.misliker > 0 && p.misliker < FAG_NAA && p.liker[0] != p.misliker && p.liker[1] != p.misliker && p.liker[1] != p.liker[0]; }

static void Voksne()
{
	std::map<std::pair<int, int>, int> sider; std::set<std::string> like; std::map<int, int> liker; double snitt = 0;
	for (const auto& v : familie::Voksne())
	{
		const std::string n = v.figur; const Person p = FraFigur(v.figur, v.navn); KREV(Antall(p) >= 2 && Antall(p) <= 3, n + ": skal ha to eller tre trekk"); KREV(Smaken(p), n + ": rar smak");
		std::string t; for (int a = 0; a < AKSER; ++a) { t += char('1' + p.trekk[a]); if (p.trekk[a]) ++sider[{a, p.trekk[a]}]; } KREV(like.insert(t).second, n + ": har samme trekk som en annen");
		++liker[p.liker[0]]; KREV(p.ferdighet[p.liker[0]] >= 2000 && std::accumulate(p.ferdighet, p.ferdighet + FAG, 0) == p.ferdighet[p.liker[0]], n + ": skal kunne litt av det første de liker, og bare det");
		Person u = p; std::fill(u.ferdighet, u.ferdighet + FAG, 0);
		for (int f = 1; f < FAG; ++f) for (int folk : {0, 1, 5}) for (bool langt : {false, true}) for (int h : {0, 50, 100}) { const int x = Fart(u, Fag(f), {folk, 0, 2, langt}, h); KREV(x >= 75 && x <= 130, n + ": ubrukelig eller overmenneskelig i " + Fagnavn(Fag(f))); }
		for (int f = 1; f < FAG_START; ++f) snitt += Egnet(u, Fag(f));
		Person k = FraFigur(v.figur, "Pip"); k.saer = p.saer; KREV(Ut(k) == Ut(p), n + ": trekkene skal følge figuren, ikke navnet");
	}
	for (int a = 0; a < AKSER; ++a) for (int s : {-1, 1}) KREV((sider[{a, s}] >= 4), std::string(Trekknavn(Akse(a), s)) + ": for få har dette trekket");
	for (int f = 1; f < FAG_START; ++f) KREV(liker[f] >= 3, std::string(Fagnavn(Fag(f))) + ": for få liker dette");
	int godt[FAG] = {}, daarlig[FAG] = {}, talent[FAG] = {}; for (int i = 0; i < 3000; ++i) { const Person p = FraFigur("", "navn" + std::to_string(i)); KREV(Smaken(p), "rar smak"); ++godt[p.liker[0]]; ++daarlig[p.misliker]; ++talent[p.talent]; }
	for (int f = 1; f < FAG_NAA; ++f) KREV(godt[f] >= 60 && daarlig[f] >= 60 && talent[f] >= 60, std::string(Fagnavn(Fag(f))) + ": alle jobbene i spillet skal ha noen som liker, misliker og har talent for dem");
	snitt /= 24 * 6; KREV(snitt > 98 && snitt < 102, "fart: trekkene skal ikke gjøre spillet lettere eller vanskeligere, snittet er " + std::to_string(snitt));
	const int start[][2] = {{0, 130}, {1, 160}, {2, 150}, {3, 160}}; const char* fire[] = {"ida", "bo", "ned", "ada"}; for (auto [i, e] : start) { const Person p = FraFigur(fire[i], fire[i]); KREV(p.ferdighet[p.liker[0]] == FraEvne(e), std::string(fire[i]) + ": skal kunne det samme som før"); }
	KREV(Baerer(FraFigur("ida", "Ida"), 10) == 10 && Baerer(FraFigur("bo", "Bo"), 5) == 8 && Baerer(FraFigur("ned", "Ned"), 5) == 5, "bære: feil");
}

// Hver side av hvert trekk skal merkes
static void Trekk()
{
	const Person vanlig; const Sted alene{0}, flokk{4}, langt{1, 0, 0, true};
	KREV(Egnet(vanlig, Fag::Hogg) == 100, "fart: en uten trekk er vanlig");
	for (int f = 1; f < FAG; ++f) KREV(Egnet(Med(Akse::Flid, 1), Fag(f)) > 100 && Egnet(Med(Akse::Flid, -1), Fag(f)) < 100, "flid: skal merkes i alt arbeid");
	KREV(Matlyst(Med(Akse::Flid, 1)) > 100 && Matlyst(Med(Akse::Flid, -1)) < 100 && Matlyst(Med(Akse::Kropp, 1)) > 100, "matlyst: den som gjør mer, spiser mer");
	KREV(Egnet(Med(Akse::Mot, 1), Fag::Gruve) > 100 && Egnet(Med(Akse::Mot, 1), Fag::Dyrk) < 100 && Egnet(Med(Akse::Mot, -1), Fag::Dyrk) > 100 && Egnet(Med(Akse::Mot, -1), Fag::Gruve) < 100, "mot: feil fag");
	KREV(Rekkevidde(Med(Akse::Mot, 1)) > 100 && Rekkevidde(Med(Akse::Mot, -1)) < 100, "mot: rekkevidde");
	KREV(Fart(Med(Akse::Selskap, 1), Fag::Hogg, flokk, 50) < 100 && Fart(Med(Akse::Selskap, 1), Fag::Hogg, alene, 50) == 100 && Fart(Med(Akse::Selskap, -1), Fag::Hogg, flokk, 50) > 100, "selskap: den pratsomme jobber mindre i selskap, og den stille mer");
	KREV(Pratelyst(Med(Akse::Selskap, 1)) > 100 && Pratelyst(Med(Akse::Selskap, -1)) < 100, "selskap: prat");
	KREV(Fart(Med(Akse::Ute, 1), Fag::Dyrk, langt, 50) > 100 && Fart(Med(Akse::Ute, -1), Fag::Dyrk, langt, 50) < 100 && Egnet(Med(Akse::Ute, 1), Fag::Fiske) > 100 && Egnet(Med(Akse::Ute, -1), Fag::Bygg) > 100, "ute: feil");
	KREV(Gangfart(Med(Akse::Kropp, -1), Fag::Hogg) > 100 && Baerer(Med(Akse::Kropp, 1), 5) > 5 && Baerer(Med(Akse::Kropp, -1), 5) == 5 && Egnet(Med(Akse::Kropp, 1), Fag::Gruve) > 100, "kropp: feil");
	KREV(Fart(vanlig, Fag::Hogg, {2, 2, 0}, 50) > 100 && Fart(vanlig, Fag::Hogg, {2, 0, 2}, 50) < 100, "fart: venner og uvenner ved siden av skal merkes");
	KREV(Fart(vanlig, Fag::Hogg, {}, 100) == 100 + HUMOR_FART && Fart(vanlig, Fag::Hogg, {}, 0) == 100 - HUMOR_FART, "fart: humøret skal merkes litt");
	Person p; p.liker[0] = int(Fag::Hogg); p.misliker = int(Fag::Dyrk); KREV(Egnet(p, Fag::Hogg) == 100 + LIKER_FART && Egnet(p, Fag::Dyrk) == 100 - LIKER_FART, "fart: likt og mislikt arbeid"); KREV(Laerefart(p, Fag::Hogg) > 100 && Laerefart(p, Fag::Dyrk) < 100, "lære: likt arbeid læres fortere");
	for (int a = 0; a < AKSER; ++a) for (int s : {-1, 1}) KREV(*Trekknavn(Akse(a), s) && *Trekkhjelp(Akse(a), s), "trekk: mangler tekst");
	KREV(!*Trekknavn(Akse::Mot, 0) && !*Trekknavn(Akse::Antall, 1), "trekk: skal ikke ha tekst");
}

static int Dager(Person p, Fag f, int maal) { int n = 0; while (p.ferdighet[int(f)] < maal && n < 100000) { Ov(p, f, 1); ++n; } return n * OVE_TIKK / (NATT * 2 / 3); } // to tredeler av dagen er arbeid

static void Ferdighet()
{
	KREV(FraEvne(80) == 0 && FraEvne(100) == 0 && FraEvne(150) == 5000 && FraEvne(200) == TAK && FraEvne(999) == TAK, "evne: feil overgang");
	Person g = FraFigur("bo", "Bo"); SettEvner(g, {100, 200, 100, 137, 80, 100, 100}); for (int f = 1; f < FAG; ++f) KREV(g.ferdighet[f] == (f == 1 ? 10000 : f == 3 ? 3700 : 0) && g.topp[f] == g.ferdighet[f], "evne: gamle lagringer");
	{ Person u; SettEvner(u, {100, 137}); KREV(Egnet(u, Fag::Hogg) == 137, "evne: en uten trekk skal ha samme fart som før"); }
	Person p; int sist = 0, mester = 0, forrige = 1 << 20; for (int i = 0; i < 2000; ++i) { mester += Ov(p, Fag::Gruve, 7) == Nytt::Mester; const int d = p.ferdighet[2] - sist; KREV(d >= 0 && d <= forrige && p.ferdighet[2] <= TAK, "øvelse: skal øke mindre og mindre"); forrige = d; sist = p.ferdighet[2]; }
	KREV(mester == 1 && p.ferdighet[2] == TAK && p.historie.size() == 1 && Tekst(p.historie[0]) == "Mastered Mining", "øvelse: mester skal meldes én gang"); KREV(Ov(p, Fag::Ingen, 1) == Nytt::Ingen && Ov(p, Fag::Antall, 1) == Nytt::Ingen, "øvelse: ikke noe fag");
	const int d = Dager(Person(), Fag::Hogg, MESTER), kjapp = Dager(Med(Akse::Laere, 1), Fag::Hogg, MESTER), sein = Dager(Med(Akse::Laere, -1), Fag::Hogg, MESTER);
	printf("Fra nybegynner til mester: %d dager, nysgjerrig %d, stødig %d. Et år er %d\n", d, kjapp, sein, AAR); KREV(kjapp < d && d < sein, "lære: trekket skal merkes"); KREV(d >= AAR / 3 && sein <= AAR * 3 / 2, "lære: mester tar for kort eller lang tid");

	for (int l : {-1, 0, 1})
	{
		Person q = Med(Akse::Laere, l); q.ferdighet[1] = q.topp[1] = 8030; for (int i = 0; i < HVILE; ++i) NyDag(q, 1); KREV(q.ferdighet[1] == 8030, "glemme: for tidlig");
		NyDag(q, 1); KREV(q.ferdighet[1] == 8030 - (l < 0 ? 0 : l ? 2 : 1) * GLEMMER, "glemme: feil fart"); for (int i = 0; i < 500; ++i) NyDag(q, 1); KREV(q.ferdighet[1] == (l < 0 ? 8030 : 5621), "glemme: skal bare falle litt"); KREV(q.topp[1] == 8030, "glemme: det beste huskes");
		Person r; r.ferdighet[1] = r.topp[1] = 5621; r.trekk[int(Akse::Laere)] = l; if (l >= 0) { Ov(q, Fag::Hogg, 1); Ov(r, Fag::Hogg, 1); KREV(q.ferdighet[1] > r.ferdighet[1] && q.hvile[1] == 0, "glemme: det kommer fortere tilbake"); }
	}
	Person m; m.ferdighet[1] = m.topp[1] = MESTER; for (int i = 0; i < 100; ++i) NyDag(m, 1); bool igjen = false; for (int i = 0; i < 500; ++i) igjen |= Ov(m, Fag::Hogg, 1) != Nytt::Ingen; KREV(!igjen && m.ferdighet[1] >= MESTER, "mester: blir det bare én gang");
	const char* n[] = {"Beginner", "Apprentice", "Skilled", "Expert", "Master"}; const int g2[] = {0, 1500, 4000, 6500, 9000}; for (int i = 0; i < 5; ++i) KREV(std::string(Nivaa(g2[i])) == n[i] && (!i || std::string(Nivaa(g2[i] - 1)) == n[i - 1]), "nivå: feil navn");
}

static void Kjenner(Person& p, int id, int n) { Endre(p, id, "X", n, Aarsak::Ingen, 1); }
static bool Fins(const std::vector<Grunn>& g, const std::string& s, int& n) { for (const auto& x : g) if (x.tekst == s) { n = x.poeng; return true; } return false; }
static void Humoret()
{
	int a = 0, b = 0; const Person p; Tilstand t; t.mett = 5000; t.seng = true; t.fag = Fag::Hogg;
	KREV(Humor({}) == 50 && Humor({{-90, ""}}) == 0 && Humor({{90, ""}}) == 100, "humør: grenser");
	const auto bedre = [&](const char* tekst, bool opp, auto endre) { Person q = p; Tilstand u = t; endre(q, u); int n = 0; const auto g = Grunner(q, u); KREV(Fins(g, tekst, n) && (n > 0) == opp && (Humor(g) > Humor(Grunner(p, t))) == opp, std::string("humør: ") + tekst); };
	bedre("Well fed", true, [](Person&, Tilstand& u) { u.mett = tall::METT * 9 / 10; }); bedre("Hungry", false, [](Person&, Tilstand& u) { u.mett = tall::SULT_SPISER - 500; }); bedre("Starving", false, [](Person&, Tilstand& u) { u.mett = 0; });
	bedre("Freezing at night", false, [](Person&, Tilstand& u) { u.kald = u.vinter = true; }); bedre("Warm in winter", true, [](Person&, Tilstand& u) { u.vinter = true; }); bedre("Has a home", true, [](Person&, Tilstand& u) { u.eget = true; }); bedre("Sleeps outside", false, [](Person&, Tilstand& u) { u.seng = false; });
	bedre("In love", true, [](Person&, Tilstand& u) { u.partner = true; }); bedre("Proud parent", true, [](Person&, Tilstand& u) { u.barn = 2; }); bedre("Has a good friend", true, [](Person& q, Tilstand&) { Kjenner(q, 4, 50); }); bedre("Has good friends", true, [](Person& q, Tilstand&) { for (int i : {4, 5, 6}) Kjenner(q, i, 50); }); bedre("Has a rival here", false, [](Person& q, Tilstand&) { Kjenner(q, 4, -50); });
	bedre("Likes the work", true, [](Person& q, Tilstand&) { q.liker[0] = 1; }); bedre("Dislikes the work", false, [](Person& q, Tilstand&) { q.misliker = 1; }); bedre("Proud of their work", true, [](Person& q, Tilstand&) { q.ferdighet[1] = MESTER; }); bedre("Misses Bo", false, [](Person& q, Tilstand&) { Kjenner(q, 7, 50); Dro(q, 7, "Bo", Baand::Ingen, 1); });
	bedre("Mourns Bo", false, [](Person& q, Tilstand&) { Dode(q, 7, "Bo", Baand::Familie, Dodsfall::Sult, 1); }); bedre("Feels weak", false, [](Person& q, Tilstand&) { q.helse = 30; }); bedre("Feels unwell", false, [](Person& q, Tilstand&) { q.helse = 60; });
	bedre("Good company at work", true, [](Person&, Tilstand& u) { u.pratsomme = 1; }); bedre("Lonely at work", false, [](Person& q, Tilstand& u) { q.trekk[int(Akse::Selskap)] = 1; u.kolleger = 0; }); bedre("Feels unnoticed", false, [](Person& q, Tilstand&) { q.overset = true; }); bedre("Has lost heart", false, [](Person& q, Tilstand& u) { q.motlosFra = u.dag; });
	bedre("Longs for a friend", false, [](Person& q, Tilstand&) { q.trekk[int(Akse::Selskap)] = 1; }); bedre("Nothing useful to do", false, [](Person& q, Tilstand& u) { q.trekk[0] = 1; u.fag = Fag::Ingen; }); bedre("Enjoys free time", true, [](Person& q, Tilstand& u) { q.trekk[0] = -1; u.fag = Fag::Ingen; });
	t.kald = true; Fins(Grunner(p, t), "Freezing at night", a); Fins(Grunner(Med(Akse::Ute, 1), t), "Freezing at night", b); KREV(b > a, "humør: friluftsfolk tåler kulde bedre"); Fins(Grunner(Med(Akse::Flid, -1), t), "Freezing at night", b); KREV(b > a, "humør: den bedagelige tar det med ro");
	t.kald = false; t.eget = true; Fins(Grunner(p, t), "Has a home", a); Fins(Grunner(Med(Akse::Ute, -1), t), "Has a home", b); KREV(b > a, "humør: den hjemmekjære er gladest i huset");

	Person s; Dro(s, 3, "Liv", Baand::Partner, 10); int sist = -100; for (int d = 10; d < 10 + SORG; ++d) { t.dag = d; int n = 0; KREV(Fins(Grunner(s, t), "Misses Liv", n) && n > sist && n < 0, "savn: skal bli lettere hver dag"); sist = n; } t.dag = 10 + SORG; KREV(!Fins(Grunner(s, t), "Misses Liv", a), "savn: skal gå over");
	Dro(s, 4, "Bo", Baand::Familie, 11); KREV(s.tapNavn == "Liv", "savn: det tyngste kjennes"); Dro(s, 5, "Una", Baand::Familie, 10 + SORG); KREV(s.tapNavn == "Una", "savn: et nytt etter det gamle"); 
	{ Person q; Kjenner(q, 8, -50); q.historie.clear(); Dode(q, 8, "Leo", Baand::Ingen, Dodsfall::Angrep, 1); Dro(q, 9, "Kai", Baand::Ingen, 1); KREV(!q.tap && q.kjente.empty() && q.historie.empty() && !Sorger(q, 1), "savn: ingen savner en uvenn eller en fremmed"); }
	{ int for_ = 0; for (auto [n, baand] : {std::pair{50, Baand::Ingen}, {90, Baand::Ingen}, {0, Baand::Familie}, {0, Baand::Partner}}) { Person q, r; if (n) { Kjenner(q, 8, n); Kjenner(r, 8, n); } Dro(q, 8, "Liv", baand, 5); Dode(r, 8, "Liv", baand, Dodsfall::Alder, 5); KREV(q.tap > for_ && r.tap > q.tap && Sorger(r, 5) && !Sorger(r, 5 + SORG) && Tekst(r.historie.back()) == "Lost Liv to old age", "sorg: jo nærmere, jo tyngre, og død er tyngst"); for_ = q.tap; } }
	{ Person q; Kjenner(q, 8, -90); Dode(q, 8, "Liv", Baand::Partner, Dodsfall::Drap, 5); KREV(Sorger(q, 5), "sorg: også når paret var uvenner"); }
	for (int h = 0; h <= 100; ++h) KREV(Taalmod(h) >= 100 && Taalmod(h) <= 150 && (!h || Taalmod(h) >= Taalmod(h - 1)), "tålmod: varselet må alltid komme i tide");
	KREV(Taalmod(90) > Taalmod(50), "tålmod: glade folk blir lenger");
	const auto g = Grunner(s, t); for (size_t i = 1; i < g.size(); ++i) KREV(std::abs(g[i - 1].poeng) >= std::abs(g[i].poeng), "humør: det viktigste først");
}

static void Forholdene()
{
	std::vector<Person> v; for (const auto& x : familie::Voksne()) v.push_back(FraFigur(x.figur, x.navn));
	int venn = 0, naer = 0, uvenn = 0, fiende = 0, par = 0; std::vector<int> antall(v.size());
	for (size_t i = 0; i < v.size(); ++i) for (size_t j = i + 1; j < v.size(); ++j)
	{
		KREV(Kjemi(v[i], v[j]) == Kjemi(v[j], v[i]), "forhold: ulik kjemi hver vei"); Person a = v[i], b = v[j]; ++par; int dager = 0;
		for (int d = 1; d <= 40; ++d) { Prat(a, 1, "A", 60, b, 2, "B", 60, d, uint32_t(d * 77 + i * 1000 + j)); if (!dager && Til(a, 2) >= Forhold::Venn) dager = d; }
		if (dager) KREV(dager >= 3, "forhold: venner for fort");
		if (Til(a, 2) >= Forhold::Venn) { ++venn; ++antall[i]; ++antall[j]; } naer += Til(a, 2) == Forhold::NaerVenn; uvenn += Til(a, 2) <= Forhold::Uvenn; fiende += Til(a, 2) == Forhold::Fiende;
		Person c = v[i], d = v[j]; FraKjent(c, 1, "A", d, 2, "B", 10); KREV(Til(c, 2) == Til(d, 1) && c.historie.empty() && c.kjente.size() <= 1, "forhold: fra en gammel lagring");
	}
	printf("Av %d par som prater ofte, blir %d venner (%d nære) og %d uvenner\n", par, venn, naer, uvenn); KREV(venn * 100 > par * 20 && venn * 100 < par * 55, "forhold: for få eller mange venner"); KREV(uvenn * 100 > par * 3 && uvenn * 100 < par * 20, "forhold: for få eller mange uvenner");
	KREV(fiende * 100 <= par * 2, "forhold: for mange blir fiender uten at noe har hendt, " + std::to_string(fiende));
	for (int n : antall) KREV(n > 0, "forhold: noen kan ikke få en eneste venn");
	{ Person a; KREV(!Prat(a, 1, "A", 0, a, 1, "A", 0, 1, 1) && a.kjente.empty(), "forhold: med seg selv"); }

	// fra venner til fiender og tilbake, med årsaken i livshistorien
	Person a; Endre(a, 2, "Bo", 50, Aarsak::Hjelp, 1); KREV(Til(a, 2) == Forhold::Venn && a.kjente[2].aarsak == Aarsak::Hjelp, "forhold: venn"); Endre(a, 2, "Bo", -20, Aarsak::Krangel, 2); KREV(Til(a, 2) == Forhold::Venn, "forhold: én krangel ødelegger ikke et vennskap");
	Endre(a, 2, "Bo", -75, Aarsak::Sjalusi, 3); KREV(Til(a, 2) == Forhold::Uvenn && Tekst(a.historie.back()) == "Fell out with Bo out of jealousy", "forhold: uvenn"); Endre(a, 2, "Bo", -35, Aarsak::Mat, 4); KREV(Til(a, 2) == Forhold::Fiende && a.kjente[2].aarsak == Aarsak::Sjalusi && Tekst(a.historie.back()) == "Came to hate Bo out of jealousy", "forhold: fiende, og den viktigste årsaken huskes");
	int d = 5; while (Til(a, 2) <= Forhold::Uvenn && d < 500) { KREV(d >= 4 + NAG_HVILE || a.kjente[2].tall == -80, "forhold: går over for fort"); NyDag(a, d++); } KREV(d > 20 && d < 150 && Tekst(a.historie.back()) == "Made peace with Bo", "forhold: nag går over med tiden, brukte " + std::to_string(d)); for (; d < 700; ++d) NyDag(a, d); KREV(a.kjente[2].tall == 0 && a.historie.size() == 4 && a.kjente[2].hat == 0, "forhold: ender som bekjente");
	{ Person p; for (int i = 0; i < 60; ++i) Endre(p, 2, "Bo", i % 2 ? 6 : -6, Aarsak::Krangel, i); Endre(p, 2, "Bo", -40, Aarsak::Krangel, 60); const size_t n = p.historie.size(); for (int i = 0; i < 60; ++i) Endre(p, 2, "Bo", i % 2 ? -6 : 6, Aarsak::Krangel, i); KREV(n == 1 && p.historie.size() == 1, "forhold: skal ikke skifte fram og tilbake på grensen"); }

	int rolig = 0, sur = 0, alt = 0, glad = 0; for (uint32_t i = 0; i < 20000; ++i) { const auto kr = [&](int h, int start, int flid) { Person p, q; p.trekk[0] = flid; q.saer = 9; if (start) { Endre(p, 2, "B", start, Aarsak::Krangel, 1); Endre(q, 1, "A", start, Aarsak::Krangel, 1); } return Prat(p, 1, "A", h, q, 2, "B", h, 2, i); }; glad += kr(60, 0, 0); sur += kr(15, 0, 0); rolig += kr(15, 0, -1); alt += kr(15, -80, 0); }
	KREV(glad < 600 && sur > glad * 5 && rolig < sur && alt > sur, "krangel: skal komme av dårlig humør og gammelt nag");

	Person x, y; KREV(!KanForelske(x, 1, y, 2, 1), "kjærlighet: fremmede"); Endre(x, 2, "B", 60, Aarsak::Ingen, 1); KREV(!KanForelske(x, 1, y, 2, 1), "kjærlighet: må gå begge veier"); Endre(y, 1, "A", 60, Aarsak::Ingen, 1); KREV(KanForelske(x, 1, y, 2, 1), "kjærlighet: venner kan"); Dode(y, 9, "Liv", Baand::Partner, Dodsfall::Kulde, 1); KREV(!KanForelske(x, 1, y, 2, 2) && KanForelske(x, 1, y, 2, 1 + SORG), "kjærlighet: ikke før sorgen er over");
}

// Drap skal være sjeldent og ha en lang, synlig forhistorie
static void Trusler()
{
	const auto dager = [](Person p, bool venner) { int sist = 0, hat = 0, d = 1; if (venner) { Kjenner(p, 5, 50); Kjenner(p, 6, 50); } for (; d < 200; ++d) { if (d % 2) Endre(p, 2, "Bo", -40, Aarsak::Mat, d); NyDag(p, d); const int n = int(Trusselen(p, 2, 10)); KREV(n - sist <= 1 && n >= sist, "trussel: et trinn ble hoppet over"); if (n == 2 && !hat) hat = d; sist = n; if (n == 3) { KREV(d - hat >= 2, "trussel: for kort varsel"); bool sett = false; for (const Minne& m : p.historie) sett |= m.slag == Minne::Fiende; KREV(sett, "trussel: forhistorien mangler"); break; } } return d; };
	const int vanlig = dager(Person(), false), forsiktig = dager(Med(Akse::Mot, -1), false), venner = dager(Person(), true); printf("Uten at noen griper inn tar det %d dager fra det første vonde til et fiendskap er farlig, %d for en forsiktig og %d for en med venner\n", vanlig, forsiktig, venner);
	KREV(vanlig >= FARE_DAGER && forsiktig > vanlig && venner > vanlig, "trussel: venner og et rolig sinn skal holde igjen");
	Person p; for (int d = 1; d <= 30; ++d) { Endre(p, 2, "Bo", -40, Aarsak::Svik, d); NyDag(p, d); } KREV(Trusselen(p, 2, 10) == Trussel::Fare && Trusselen(p, 2, FARE_HUMOR + FARE_GAMMEL) == Trussel::Hat, "trussel: bedre humør skal avverge"); Endre(p, 2, "Bo", 20, Aarsak::Hjelp, 31); KREV(Trusselen(p, 2, 10) == Trussel::Hat, "trussel: hjelp skal avverge"); Endre(p, 2, "Bo", 60, Aarsak::Hjelp, 31); KREV(Trusselen(p, 2, 0) == Trussel::Ingen && Trusselen(p, 3, 0) == Trussel::Ingen, "trussel: forsont");

	// tjue år i vanlige bygder, også med elendig humør: krangler alene skal aldri gjøre noen farlige
	int fare = 0, fiender = 0, folk = 0;
	for (uint32_t b = 0; b < 40; ++b)
	{
		std::vector<Person> l; for (size_t i = 0; i < 12; ++i) { const auto& x = familie::Voksne()[(i * 5 + b) % 24]; l.push_back(FraFigur(x.figur, x.navn)); } const int humor = b % 2 ? 60 : 15; uint32_t r = b * 999 + 1; std::set<std::pair<size_t, int>> var;
		for (int d = 1; d <= 20 * AAR; ++d) { for (int k = 0; k < 8; ++k) { r = r * 1664525u + 1013904223u; const size_t i = (r >> 9) % 12, j = (r >> 17) % 12; if (i != j) Prat(l[i], int(i), "I", humor, l[j], int(j), "J", humor, d, r ^ (r >> 11)); } for (size_t i = 0; i < 12; ++i) { NyDag(l[i], d); for (const auto& [id, k] : l[i].kjente) { fare += Trusselen(l[i], id, humor) == Trussel::Fare; if (k.nivaa == Forhold::Fiende) var.insert({i, id}); } } }
		fiender += int(var.size()); folk += 12;
	}
	printf("Tjue år med %d folk i 40 bygder: %d fiendskap og %d farlige dager\n", folk, fiender, fare); KREV(fiender > 0 && fiender < folk / 2, "trussel: for få eller mange fiendskap"); KREV(fare == 0, "trussel: krangler alene skal ikke gjøre noen farlige");
}

static void Helse()
{
	const int G = familie::ALDER_GAMMEL; int lav = 1 << 30, hoy = 0; for (const auto& x : familie::Voksne()) { const Person p = FraFigur(x.figur, x.navn); const int s = Skropelig(p); lav = std::min(lav, s); hoy = std::max(hoy, s); KREV(s >= G + SKROPELIG && s <= G + SKROPELIG + SKROPELIG_ULIKT, "alder: utenfor grensene"); KREV(Fase(p, 0) == Livsfase::Barn && Fase(p, 24) == Livsfase::Voksen && Fase(p, G) == Livsfase::Gammel && Fase(p, s - 1) == Livsfase::Gammel && Fase(p, s) == Livsfase::Skropelig, "alder: feil fase"); } KREV(hoy - lav > AAR, "alder: alle blir skrøpelige samtidig");
	Tilstand god; god.seng = true; Tilstand sulten = god, begge = god; sulten.mett = 0; begge.mett = 0; begge.kald = true;
	for (int alder : {30, G}) for (const Tilstand& t : {sulten, begge}) { Person p; std::string sist = Helsenavn(p.helse); std::vector<std::string> trinn{sist}; std::vector<int> naar{0}; int d = 0; while (p.helse > 0 && d < 100) { NyHelse(p, t, alder); ++d; if (Helsenavn(p.helse) != sist) { sist = Helsenavn(p.helse); trinn.push_back(sist); naar.push_back(d); } } KREV((trinn == std::vector<std::string>{"Healthy", "Unwell", "Weak", "Critical"}), "helse: et trinn ble hoppet over"); KREV(d >= 5, "helse: for fort"); for (size_t i = 1; i < naar.size(); ++i) KREV(naar[i] > naar[i - 1], "helse: minst én dag i hvert trinn"); p.helse = 1; for (int i = 0; i < 12; ++i) NyHelse(p, god, alder); KREV(p.helse == 100, "helse: mat, varme og seng skal hjelpe i alle trinn"); }
	Person g; const int s = Skropelig(g); for (int i = 0; i < 20; ++i) NyHelse(g, god, s); KREV(std::string(Helsenavn(g.helse)) == "Unwell" && g.helse >= SVAK, "helse: den skrøpelige skal synes, men ikke svekkes videre av seg selv"); KREV(Kraft(g, s) < 100 && Kraft(Person(), 30) == 100, "helse: kraft"); for (int h = 0; h <= 100; ++h) { Person p; p.helse = h; KREV(Kraft(p, s) >= 50 && Kraft(p, 30) >= Kraft(p, s), "helse: kraft utenfor grensene"); }
	for (int i = 0; i < int(Dodsfall::Antall); ++i) { Person p; Avslutt(p, Dodsfall(i), 9); KREV(Tekst(p.historie.back()).rfind("Died ", 0) == 0, "død: mangler tekst"); }
}

static void Barna()
{
	const Person a = FraFigur("ida", "Ida"), b = FraFigur("noor", "Noor"); std::set<std::string> ulike; int arvet = 0, eget = 0;
	for (uint32_t i = 0; i < 20000; ++i)
	{
		const Person k = NyttBarn(a, b, "Pip", i); KREV(Ut(k) == Ut(NyttBarn(a, b, "Pip", i)), "barn: samme tall skal gi samme barn"); KREV(Antall(k) >= 2 && Antall(k) <= 3 && Smaken(k), "barn: feil trekk eller smak");
		int fra = 0; for (int t = 0; t < AKSER; ++t) if (k.trekk[t]) (k.trekk[t] == a.trekk[t] || k.trekk[t] == b.trekk[t] ? ++fra, arvet : eget)++; KREV(fra > 0, "barn: skal arve minst ett trekk"); std::string s; for (int t : k.trekk) s += char('1' + t); ulike.insert(s);
		KREV(k.ferdighet[5] <= 2500 && k.historie.empty() && k.kjente.empty(), "barn: arvet for mye");
	}
	KREV(ulike.size() > 40 && eget > 10000 && arvet > eget, "barn: for lite variasjon"); Person x; for (uint32_t i = 0; i < 100; ++i) KREV(Antall(NyttBarn(x, x, "Nia", i)) >= 2, "barn: også når foreldrene ikke har trekk");
	Person m = a, n = b; std::fill(m.ferdighet, m.ferdighet + FAG, TAK); n = m; for (uint32_t i = 0; i < 40; ++i) { Person k = NyttBarn(m, n, "Odd", i), l = NyttBarn(n, m, "Una", i + 99); m = k; n = l; } for (int f = 1; f < FAG; ++f) KREV(m.ferdighet[f] < 2000, "barn: øvelse skal ikke hope seg opp");
	std::set<std::string> gamle; for (const char* navn : {"Pip", "Tilde", "Odd", "Nia", "Hazel", "Ash"}) { const Person k = FraFigur("barn0", navn); KREV(Antall(k) >= 2 && Antall(k) <= 3 && Smaken(k), "barn: fra en gammel lagring"); std::string s; for (int t : k.trekk) s += char('1' + t); gamle.insert(s); } KREV(gamle.size() > 3, "barn: fra gamle lagringer skal være ulike");
}

// De ti godkjente idéene om vaner. Id-en i idébanken står ved hver
static void Vaner()
{
	const auto Vane = [](Saer x) { Person p; p.saertrekk = x; return p; }; const auto naar = [](int k, bool ute = true, int venner = 0) { Sted s; s.klokke = k; s.ute = ute; s.venner = venner; return s; };
	std::map<Saer, int> saer; int morgen = 0, talenter = 0; for (const auto& v : familie::Voksne()) { const Person p = FraFigur(v.figur, v.navn); ++saer[p.saertrekk]; morgen += p.rytme > 0; talenter += p.talent > 0; KREV(std::abs(p.rytme) == 1 && p.talent < FAG_NAA && (!p.talent || p.talent != p.liker[0]) && !p.talentKjent, std::string(v.figur) + ": rar rytme eller talent"); }
	for (int i = 0; i < int(Saer::Antall); ++i) { KREV(saer[Saer(i)] >= 2, "vaner: for få har " + std::string(Saernavn(Saer(i)))); KREV(!i == !*Saernavn(Saer(i)) && !i == !*Saerhjelp(Saer(i)), "vaner: tekst"); } KREV(morgen >= 9 && morgen <= 15 && talenter >= 6 && talenter <= 18, "vaner: skjevt fordelt, " + std::to_string(morgen) + " morgenfugler og " + std::to_string(talenter) + " talenter");

	// morgenfugl-eller-nattugle
	Person m, n; n.rytme = -1; KREV(Fart(m, Fag::Hogg, naar(10), 50) > 100 && Fart(m, Fag::Hogg, naar(50), 50) == 100 && Fart(m, Fag::Hogg, naar(90), 50) < 100 && Fart(n, Fag::Hogg, naar(10), 50) < 100 && Fart(n, Fag::Hogg, naar(90), 50) > 100 && Fart(n, Fag::Vakt, naar(130), 50) > Fart(m, Fag::Vakt, naar(130), 50), "rytme: tidlig og sent");
	int sum = 0; for (int k = 0; k <= 100; ++k) sum += Fart(m, Fag::Hogg, naar(k), 50) - 100; KREV(std::abs(sum) <= RYTME_FART, "rytme: skal jevne seg ut over dagen"); int sov = 0, sovUgle = 0, sovDag = 0, selskap = 0; for (uint32_t i = 0; i < 1000; ++i) { Sted s = naar(130); s.folk = 0; sov += Sovner(m, s, i); sovUgle += Sovner(n, s, i); s.folk = 1; selskap += Sovner(m, s, i); sovDag += Sovner(m, naar(60), i); } KREV(sov > 250 && sov < 450 && !sovUgle && !sovDag && selskap < sov, "rytme: nattevakt"); KREV(*Rytmenavn(1) && *Rytmenavn(-1) && *Rytmehjelp(1) && *Rytmehjelp(-1), "rytme: tekst");
	// r5-005
	KREV(Arbeidstid(Person()).start == 0 && Arbeidstid(Person()).slutt == NATT && Arbeidstid(Vane(Saer::Sein)).start == TIME && Arbeidstid(Vane(Saer::Sein)).slutt == NATT + TIME, "sein: like lang dag, bare senere");
	// r1-007
	const Person redd = Vane(Saer::Morkredd); KREV(!Tor(redd, naar(110)) && Tor(redd, naar(110, true, 1)) && Tor(redd, naar(110, false)) && Tor(redd, naar(90)) && Tor(Person(), naar(110)), "mørkredd: bare ute, etter solnedgang og uten en venn");
	// r5-002
	int rot = 0; for (uint32_t i = 0; i < 1000; ++i) { rot += !PaaPlass(Vane(Saer::Rotete), i); KREV(PaaPlass(Vane(Saer::Ryddig), i) && PaaPlass(Person(), i), "ryddig: alltid på plass"); } KREV(rot > 230 && rot < 370, "rotete: feil sjanse"); KREV(Gangfart(Vane(Saer::Rotete), Fag::Baer) > 100 && Gangfart(Vane(Saer::Ryddig), Fag::Baer) < 100 && Gangfart(Vane(Saer::Rotete), Fag::Hogg) == 100, "ryddig: farten");
	// r2-009
	Person h = Vane(Saer::StilleHelt); int d = 40; NyDag(h, d); KREV(!h.overset && Egnet(h, Fag::Hogg) > 100, "helt: jobber mer enn andre, og er ny når han kommer"); for (; d <= 40 + TAKK_DAGER; ++d) NyDag(h, d); KREV(!h.overset, "helt: for tidlig"); NyDag(h, d); KREV(h.overset && Egnet(h, Fag::Hogg) < 100, "helt: gir opp uten takk"); { Person v; Endre(h, 2, "B", 60, Aarsak::Ingen, d); Endre(v, 1, "A", 60, Aarsak::Ingen, d); uint32_t s = 0; while (Prat(h, 1, "A", 60, v, 2, "B", 60, d, s)) ++s; KREV(!h.overset && Egnet(h, Fag::Hogg) > 100, "helt: en prat med en venn hjelper"); } { Person v = Person(); NyDag(v, 1); NyDag(v, 900); KREV(!v.overset, "helt: gjelder ikke andre"); }
	// r1-006
	Person t; t.talent = int(Fag::Gruve); KREV(Egnet(t, Fag::Gruve) == 100 && Fart(t, Fag::Gruve, {}, 50) > 100 && Fart(t, Fag::Hogg, {}, 50) == 100, "talent: skal være skjult, men merkes"); int nytt = 0; for (int i = 0; i < 300; ++i) nytt += Ov(t, Fag::Gruve, 5) == Nytt::Talent; KREV(nytt == 1 && t.talentKjent && Tekst(t.historie[0]) == "Discovered a gift for Mining" && Egnet(t, Fag::Gruve) > Egnet([&] { Person x = t; x.talent = 0; return x; }(), Fag::Gruve), "talent: skal oppdages én gang"); KREV(Laerefart(t, Fag::Gruve) > 100 && Laerefart(t, Fag::Hogg) == 100, "talent: lærer fortere");
	// r4-013
	const Person g = Vane(Saer::Gavmild); const int mett = tall::METT, tom = 0; KREV(DelerMat(g, mett, Forhold::Bekjent, tom) && !DelerMat(g, mett, Forhold::Uvenn, tom) && !DelerMat(g, tom, Forhold::Venn, tom) && !DelerMat(g, mett, Forhold::Venn, mett) && !DelerMat(Person(), mett, Forhold::Venn, tom), "gavmild: bare til en som sulter, og ikke når man er sulten selv");
	{ Person a = g, b, c; Delte(a, 1, "A", b, 2, "B", 3); KREV(b.kjente[1].tall == 20 && b.kjente[1].aarsak == Aarsak::Hjelp && a.takk == 3, "gavmild: mottakeren husker det"); KREV(!SaaDeling(c, 1), "gavmild: bare venner lærer"); Endre(c, 1, "A", 60, Aarsak::Ingen, 1); KREV(SaaDeling(c, 1) && !SaaDeling(c, 1) && DelerMat(c, mett, Forhold::Bekjent, tom), "gavmild: vennen deler også"); }
	// r4-025
	{ Person b; Tilstand s; s.mett = 0; NyHelse(b, s, 5); KREV(Matlyst(b) == 100, "sparsom: én dag er ikke nok"); NyHelse(b, s, 5); KREV(Matlyst(b) == 100 - SPARER, "sparsom: harde år setter spor"); Person v; for (int i = 0; i < 9; ++i) NyHelse(v, s, 40); KREV(Matlyst(v) == 100, "sparsom: bare den som var barn"); }
	// r3-010
	{ int bedre = 0, verre = 0; for (uint32_t i = 0; i < 2000; ++i) { Person a = Med(Akse::Flid, -1); if (StorHendelse(a, 9, i)) { const bool opp = T(a) > 0; ++(opp ? bedre : verre); KREV(a.historie.size() == 1 && opp == (Tekst(a.historie[0]) == "Turned over a new leaf") && opp == !a.motlosFra, "vending: feil"); KREV(!StorHendelse(a, 10, i), "vending: bare én gang"); } Person b; KREV(!StorHendelse(b, 9, i), "vending: bare den bedagelige"); } KREV(bedre > 550 && bedre < 850 && verre > 200 && verre < 400, "vending: feil sjanser"); }
	// arv
	{ const Person a = FraFigur("bo", "Bo"), b = FraFigur("rosa", "Rosa"), c = FraFigur("mira", "Mira"), e = FraFigur("sam", "Sam"); int gav = 0, rotet = 0, tidlig = 0, sent = 0, tal = 0; for (uint32_t i = 0; i < 4000; ++i) { const Person x = NyttBarn(a, b, "Pip", i), y = NyttBarn(c, e, "Nia", i); gav += x.saertrekk == Saer::Gavmild; rotet += y.saertrekk == Saer::Gavmild; tidlig += x.rytme > 0; sent += y.rytme > 0; tal += x.talent > 0; KREV(!x.talent || x.talent != x.liker[0], "arv: et talent for noe man alt liker best"); } KREV(gav > 5 * rotet && rotet > 0 && tidlig > 3000 && sent < 1000 && sent > 0 && tal > 1600 && tal < 3200, "arv: vaner og rytme følger familien"); }
}

static void Historie()
{
	Person p; Husk(p, Minne::Kom, 1); Vaar(p, 12, false); Vaar(p, 24, false); Vaar(p, 36, true); KREV(p.historie.size() == 3 && p.vintre == 3 && Tekst(p.historie[1]) == "Got through the first winter" && Tekst(p.historie[2]) == "Got through a hard winter", "historie: bare den første og de harde vintrene");
	Husk(p, Minne::Par, 40, "Liv"); for (int i = 0; i < 200; ++i) Husk(p, i % 3 ? Minne::Venn : Minne::Uvenn, 41 + i, "X", 0); KREV(int(p.historie.size()) == MINNER, "historie: for lang"); KREV(p.historie[0].slag == Minne::Kom && Tekst(p.historie[3]) == "Fell in love with Liv" && p.historie.back().dag > 235, "historie: det viktige og det nyeste skal bli");
	for (size_t i = 1; i < p.historie.size(); ++i) KREV(p.historie[i - 1].dag <= p.historie[i].dag, "historie: feil rekkefølge");
	for (int i = 0; i < 60; ++i) Husk(p, Minne::Barn, 300 + i, "Y");
	KREV(int(p.historie.size()) == MINNER && p.historie[0].slag == Minne::Kom, "historie: for lang med mange barn");
	for (int s = 0; s < Minne::Antall; ++s) { Minne m; m.slag = Minne::Slag(s); m.navn = "Bo"; m.tall = 2; KREV(!Tekst(m).empty() && Tekst(m).size() < 45, "historie: mangler tekst"); }
}

static void Lagring()
{
	Person p = NyttBarn(FraFigur("mira", "Mira"), FraFigur("tor", "Tor"), "Ash", 5), q; Person v = FraFigur("bo", "Bo"); for (int i = 0; i < 400; ++i) Ov(p, Fag::Gruve, i); for (int i = 0; i < 9; ++i) NyDag(p, 1); Husk(p, Minne::Fodt, 2); Prat(p, 1, "Ash", 50, v, 2, "Bo", 50, 9, 4); Dode(p, 3, "Tor", Baand::Familie, Dodsfall::Kulde, 11); Vaar(p, 12, true); Endre(p, 8, "Liv", -90, Aarsak::Sjalusi, 9); Endre(p, 9, "Una", 90, Aarsak::Hjelp, 9); p.helse = 63; p.kjente[8].hat = 7; p.saertrekk = Saer::StilleHelt; p.rytme = -1; p.talent = 3; p.talentKjent = p.overset = p.deler = true; p.takk = 5; p.sultetBarn = 6; p.motlosFra = 7;
	const std::string s = Ut(p); std::istringstream i(s + "slutt"); std::string rest; KREV(Les(i, q) && q == p && Ut(q) == s && (i >> rest) && rest == "slutt", "lagring: noe ble borte"); for (int k = 0; k < 50; ++k) { Ov(p, Fag::Hogg, k); Ov(q, Fag::Hogg, k); NyDag(p, 1); NyDag(q, 1); } KREV(Ut(p) == Ut(q), "lagring: går annerledes etterpå");
	const auto feiler = [](const std::string& t) { std::istringstream x(t); Person r; r.vintre = 77; return !Les(x, r) && r.vintre == 77; };
	for (size_t n = 0; n + 1 < s.size(); ++n) if (s[n] == ' ') KREV(feiler(s.substr(0, n)), "lagring: en avkuttet fil skal avvises");
	KREV(feiler("x") && feiler("6 5 0 0 0 0 0 1 2 3 15 "), "lagring: tull skal avvises");
	// en fil fra før de siste fagene kom
	std::ostringstream o; o << "6 1 0 0 0 0 -1 1 2 3 7 "; for (int f = 0; f < 7; ++f) o << f * 100 << ' ' << f * 100 << " 0 "; o << "2 -1 0 0 0 0 0 0 0 5 88 0 0 0 - 0 0 0 "; std::istringstream g(o.str()); KREV(Les(g, q) && q.ferdighet[6] == 600 && q.ferdighet[7] == 0 && q.tapNavn.empty(), "lagring: færre fag");
}

// Seks voksne i et år: to på jordet, og én på fiske, hogst, stein og bygging. Hvor mye mer gjør de når de er plassert best mulig enn når de er plassert verst?
static double Aaret(std::vector<Person> l, const std::vector<int>& hvor)
{
	const int fag[] = {4, 4, 3, 1, 2, 5}; double sum = 0;
	for (int d = 1; d <= AAR; ++d)
	{
		for (Person& p : l) NyDag(p, 1);
		for (size_t i = 0; i < l.size(); ++i)
		{
			Person& p = l[size_t(hvor[i])]; const Fag f = Fag(fag[i]); Tilstand t; t.mett = 7000; t.seng = true; t.fag = f; t.dag = d; const int h = Humor(Grunner(p, t));
			for (int k = 0; k < NATT * 2 / 3 / OVE_TIKK; ++k) { sum += Fart(p, f, {i < 2 ? 1 : 0, 0, 0, false}, h); Ov(p, f, d); }
		}
	}
	return sum;
}

static void Plassering()
{
	uint32_t r = 5; const auto slump = [&](int n) { r = r * 1664525u + 1013904223u; return int((r >> 8) % uint32_t(n)); };
	std::vector<double> best, vanlig; int flaks = 0; const int fag[] = {4, 4, 3, 1, 2, 5};
	for (int lag = 0; lag < 300; ++lag)
	{
		std::vector<Person> alle, l; for (const auto& v : familie::Voksne()) alle.push_back(FraFigur(v.figur, v.navn)); for (int i = 0; i < 6; ++i) { const int k = slump(int(alle.size())); l.push_back(alle[size_t(k)]); alle.erase(alle.begin() + k); }
		std::vector<int> o = {0, 1, 2, 3, 4, 5}, g, d; int hoy = -1, lav = 1 << 30; do { int s = 0; for (int i = 0; i < 6; ++i) s += Egnet(l[size_t(o[size_t(i)])], Fag(fag[i])); if (s > hoy) { hoy = s; g = o; } if (s < lav) { lav = s; d = o; } } while (std::next_permutation(o.begin(), o.end()));
		for (int i = 5; i > 0; --i) std::swap(o[size_t(i)], o[size_t(slump(i + 1))]);
		const double G = Aaret(l, g), D = Aaret(l, d), V = Aaret(l, o); best.push_back(100 * (G / D - 1)); vanlig.push_back(100 * (G / V - 1)); KREV(G > D, "plassering: Egnet peker ut feil folk"); flaks += G < V * 0.99;
		// uten skjulte talenter skal Egnet alltid treffe. Et talent ingen har oppdaget, kan den ikke vite om
		for (Person& p : l) p.talent = 0;
		KREV(Aaret(l, g) >= Aaret(l, o) * 0.99, "plassering: Egnet peker ut feil folk, også uten talenter");
	}
	std::sort(best.begin(), best.end()); std::sort(vanlig.begin(), vanlig.end()); const double m = best[150];
	printf("Et godt plassert lag gjør %.0f %% mer enn et dårlig i det første året (fra %.0f til %.0f), og %.0f %% mer enn et tilfeldig\n", m, best[15], best[284], vanlig[150]);
	KREV(flaks <= 9, "plassering: skjulte talenter slår Egnet for ofte, " + std::to_string(flaks)); KREV(m >= 15 && m <= 30, "plassering: skal være verdt 15 til 30 prosent"); KREV(best[15] >= 12 && best[284] <= 35, "plassering: for stor forskjell mellom lagene");
}

int main()
{
	{ Person p, q; p.tapNavn = "Ada Berg"; Husk(p, Minne::Venn, 3, "Bo av Nes"); std::istringstream i(Ut(p) + "7"); int n = 0; KREV(Les(i, q) && q == p && i >> n && n == 7, "lagring: navn med mellomrom"); }
	Voksne(); Trekk(); Ferdighet(); Humoret(); Forholdene(); Trusler(); Helse(); Barna(); Vaner(); Historie(); Lagring(); Plassering();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
