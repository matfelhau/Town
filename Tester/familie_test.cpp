// Prøver reglene for par, barn, arv og oppvekst: hver regel for seg, og så mange tilfeldige slekter over flere generasjoner.
#include "../Source/Gardsspill/Kjerne/Familie.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
using namespace gard::familie;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 12) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)

static Person Ny(int id, const char* navn, bool kvinne, int mor = -1, int far = -1) { Person p; p.id = id; p.navn = navn; p.figur = "f" + std::to_string(id); p.kvinne = kvinne; p.alder = 40; p.mor = mor; p.far = far; return p; }
static void Gift(Folkeliste& l, int a, int b) { for (Person& p : l) { if (p.id == a) p.partner = b; if (p.id == b) p.partner = a; } }

// En stor bygd klarer flere fødsler på de samme dagene, og holder ikke av flere senger enn den kan fylle
static void Storbygd()
{
	KREV(Fodsler(0) == 1 && Fodsler(FODSEL_FOLK - 1) == 1 && Fodsler(FODSEL_FOLK) == 2 && Fodsler(4 * FODSEL_FOLK) == 5, "stor bygd: feil antall fødsler"); KREV(FodslerMorgen(FODSEL_FOLK) == 1 && FodslerMorgen(2 * FODSEL_FOLK) == 2, "stor bygd: feil antall samme morgen");
	KREV(Holdes(0, 200) == 0 && Holdes(1, 10) == 1 && Holdes(9, 10) == SENGER_HOLDES && Holdes(9, FODSEL_FOLK) == 2 * SENGER_HOLDES, "stor bygd: feil antall senger holdes av");
	for (int folk : {FODSEL_FOLK - 1, FODSEL_FOLK, 3 * FODSEL_FOLK}) for (int nye = 0; nye <= 5; ++nye) for (int alder : {FODSEL_MELLOMROM - 1, FODSEL_MELLOMROM})
	{
		Folkeliste l; for (int i = 0; i < folk; ++i) l.push_back(Ny(i, "Folk", i % 2 == 0)); Gift(l, 0, 1);
		for (int i = 0; i < nye; ++i) { Person& b = l[size_t(folk - 1 - i)]; b.barn = true; b.alder = alder; b.mor = 2 + 2 * i; b.far = 3 + 2 * i; }
		KREV(KanFaaBarn(l, 0, 1, 9, 6 * folk, false) == (alder >= FODSEL_MELLOMROM || nye < Fodsler(folk)), "stor bygd: " + std::to_string(folk) + " folk og " + std::to_string(nye) + " nyfødte");
	}
}

static void Voksenlisten()
{
	const std::set<std::string> kvinner = {"ida", "ada", "rosa", "edda", "liv", "una", "mira", "freya", "noor", "signe", "yara", "astrid"}, menn = {"bo", "ned", "tor", "finn", "sam", "jo", "leo", "erik", "kai", "omar", "nils", "mateo"};
	std::set<std::string> k, m, gamle;
	for (const Voksen& v : Voksne())
	{
		std::string liten = v.navn; liten[0] = char(liten[0] + 32); KREV(liten == v.figur, liten + ": figuren er ikke navnet i små bokstaver");
		(v.kvinne ? k : m).insert(v.figur); if (v.gammel) gamle.insert(v.figur); KREV(FinnVoksen(v.navn) == &v, liten + ": finnes ikke på navn");
	}
	KREV(Voksne().size() == 24 && k == kvinner && m == menn, "de voksne: listen er ikke som i kontrakten"); KREV((gamle == std::set<std::string>{"ada", "edda"}), "de voksne: feil gamle");
	KREV(!FinnVoksen("Pip") && !FinnVoksen(""), "de voksne: fant en som ikke finnes");
}

static void Legninger()
{
	int n[3] = {}, par = 0, like = 0; for (uint32_t i = 0; i < 60000; ++i) ++n[int(Legningen(i * 2654435761u))];
	KREV(n[0] > 54000 && n[1] > 1800 && n[2] > 1800, "legning: feil andeler");
	// to tilfeldige som passer sammen, er nesten alltid mann og kvinne. Den som er alene, leter lenger, så blant par som faktisk finnes, er det flere (se folkelag_test)
	for (uint32_t i = 0; i < 60000; ++i) { const bool a = i & 1, b = i & 2; if (Passer(a, Legningen(i * 7919u + 1), b, Legningen(i * 104729u + 5))) { ++par; like += a == b; } }
	KREV(like > 0 && like * 100 < par * 5, "legning: feil andel par av samme kjønn");
	for (int i = 0; i < 12; ++i) { const bool a = i & 1, b = i & 2; const Legning l = Legning(i / 4); KREV(Passer(a, l, b, l) == (l == Legning::Begge || (l == Legning::Samme) == (a == b)), "legning: feil svar"); }
	KREV(!Passer(true, Legning::Samme, true, Legning::Andre) && !Passer(true, Legning::Samme, false, Legning::Begge) && Passer(true, Legning::Samme, true, Legning::Begge), "legning: begge må ville");
	Folkeliste l = {Ny(1, "A", true), Ny(2, "B", false), Ny(3, "C", true)}; for (Person& p : l) p.legning = Legning::Andre; KREV(KanBliPar(l, 1, 2) && !KanBliPar(l, 1, 3), "legning: KanBliPar følger den ikke");
	for (Person& p : l) p.legning = Legning::Samme; KREV(!KanBliPar(l, 1, 2) && KanBliPar(l, 1, 3), "legning: par av samme kjønn skal gå");
}

static void Parregler()
{
	// 1+2 fikk 3 og 4. 3+5 fikk 6, 4+7 fikk 8, 1+9 fikk 10 (halvsøsken av 3 og 4), 6+11 fikk 12
	Folkeliste l = {Ny(1, "A", true), Ny(2, "B", false), Ny(3, "C", true, 1, 2), Ny(4, "D", false, 1, 2), Ny(5, "E", false), Ny(6, "F", true, 3, 5), Ny(7, "G", true), Ny(8, "H", false, 7, 4), Ny(9, "I", false), Ny(10, "J", false, 1, 9), Ny(11, "K", false), Ny(12, "L", false, 6, 11)};
	auto kan = [&](int a, int b) { KREV(KanBliPar(l, a, b) == KanBliPar(l, b, a), "par: svaret avhenger av rekkefølgen"); return KanBliPar(l, a, b); };
	KREV(kan(1, 5), "par: to ubeslektede voksne skal kunne bli par"); KREV(kan(2, 5) && kan(1, 7), "par: når begge kan bli glade i begge, har kjønn ikke noe å si"); KREV(kan(2, 10), "par: 2 og 10 er ikke i slekt");
	KREV(!kan(1, 1), "par: ingen er par med seg selv"); KREV(!kan(1, 3) && !kan(2, 4), "par: forelder og barn"); KREV(!kan(3, 4), "par: søsken"); KREV(!kan(3, 10), "par: halvsøsken");
	KREV(!kan(1, 6), "par: besteforelder"); KREV(!kan(4, 6), "par: onkel og niese"); KREV(!kan(6, 8), "par: søskenbarn"); KREV(!kan(1, 12), "par: oldeforelder"); KREV(kan(5, 8), "par: inngiftet er ikke slekt");
	KREV(!kan(1, 99) && !kan(-1, 1) && !kan(-1, -1), "par: noen som ikke finnes");
	l[4].barn = true; KREV(!kan(1, 5), "par: et barn kan aldri være i et par"); l[4].barn = false;
	Gift(l, 5, 7); KREV(!kan(1, 5) && !kan(7, 9) && !kan(5, 7), "par: noen er opptatt"); 
	Folkeliste u = {l[2], l[3], l[9]}; KREV(!KanBliPar(u, 3, 4) && !KanBliPar(u, 3, 10), "par: søsken er søsken også når foreldrene har dratt");
	const Folkeliste foer = {l[2]}; Folkeliste v = {l[0], l[3], l[5], l[8]}; KREV(KanBliPar(v, 1, 6) && !KanBliPar(v, 1, 6, foer) && !KanBliPar(v, 6, 1, foer), "par: besteforelder og barnebarn når forelderen er borte"); KREV(!KanBliPar(v, 4, 6, foer), "par: onkel og niese når forelderen er borte"); KREV(KanBliPar(v, 6, 9, foer) && !KanBliPar(v, 3, 9, foer), "par: en som er borte, kan ikke være i et par");
	Folkeliste rar = {Ny(1, "A", true, 2, 1), Ny(2, "B", false, 1, 2), Ny(3, "C", true)}; KREV(!KanBliPar(rar, 1, 2) && KanBliPar(rar, 1, 3), "par: slekt i ring skal ikke henge");
}

static void Barneregler()
{
	Folkeliste l = {Ny(1, "A", true), Ny(2, "B", false), Ny(3, "C", true), Ny(4, "D", false)}; // fire folk, så 24 mat
	KREV(!KanFaaBarn(l, 1, 2, 9, 999, false), "barn: de er ikke par"); Gift(l, 1, 2);
	KREV(KanFaaBarn(l, 1, 2, 1, 24, false) && KanFaaBarn(l, 2, 1, 1, 24, false), "barn: alt ligger til rette"); KREV(!KanFaaBarn(l, 1, 2, 0, 999, false), "barn: ingen ledig seng"); KREV(!KanFaaBarn(l, 1, 2, 1, 23, false), "barn: for lite mat"); KREV(!KanFaaBarn(l, 1, 2, 9, 999, true), "barn: ingen fødes om vinteren");
	KREV(!KanFaaBarn(l, 1, 3, 9, 999, false) && !KanFaaBarn(l, 1, 1, 9, 999, false) && !KanFaaBarn(l, 1, 99, 9, 999, false), "barn: feil par");
	{ Folkeliste k = l; k[0].partner = -1; KREV(!KanFaaBarn(k, 1, 2, 9, 999, false) && !KanFaaBarn(k, 2, 1, 9, 999, false), "barn: begge må være i paret"); }
	{ Folkeliste k = l; k[0].barn = true; KREV(!KanFaaBarn(k, 1, 2, 9, 999, false), "barn: et barn kan ikke få barn"); }
	{ Folkeliste k = l; Gift(k, 3, 4); KREV(KanFaaBarn(k, 3, 4, 9, 999, false), "barn: alle par"); k[1].kvinne = true; KREV(KanFaaBarn(k, 1, 2, 9, 999, false), "barn: par av samme kjønn kan få barn"); }
	{ // høyst ett barn i året per par, og høyst én fødsel i bygda annenhver dag
		Folkeliste k = l; Gift(k, 3, 4); Person b = Ny(5, "E", true, 1, 2); b.barn = true; k.push_back(b);
		for (int d = 0; d < 30; ++d) { k[4].alder = d; k[4].barn = d < VOKSEN_ALDER; KREV(KanFaaBarn(k, 1, 2, 9, 999, false) == (d >= 12), "barn: paret får barn igjen etter " + std::to_string(d) + " dager"); KREV(KanFaaBarn(k, 3, 4, 9, 999, false) == (d >= 2), "barn: neste fødsel i bygda etter " + std::to_string(d) + " dager"); }
		k[4].alder = 5; k[4].far = 77; KREV(!KanFaaBarn(k, 1, 2, 9, 999, false), "barn: teller også barn med en tidligere partner"); k[4].mor = k[4].far = -1; k[4].alder = 0; KREV(KanFaaBarn(k, 1, 2, 9, 999, false), "barn: en som nettopp flyttet hit, er ingen fødsel"); }
	int ja = 0; for (uint32_t i = 0; i < 10000; ++i) { ja += FaarBarn(l, 1, 2, 1, 24, false, i); KREV(!FaarBarn(l, 1, 2, 0, 24, false, i), "barn: født uten seng"); } KREV(ja > 100 * (BARN_SJANSE - 3) && ja < 100 * (BARN_SJANSE + 3), "barn: sjansen er " + std::to_string(ja) + " av 10000");

	int jenter = 0; std::set<std::string> figurer, navn;
	for (uint32_t i = 0; i < 4000; ++i)
	{
		const Person b = NyttBarn(l, 2, 1, i); jenter += b.kvinne; figurer.insert(b.figur); navn.insert(b.navn);
		KREV(b.barn && !b.gammel && b.alder == 0 && b.partner == -1 && b.id == -1, "nyfødt: feil start"); KREV(b.mor == 1 && b.far == 2, "nyfødt: mor og far er byttet"); KREV((b.figur.back() - '0') % 2 == (b.kvinne ? 0 : 1), "nyfødt: figuren passer ikke"); KREV(!FinnVoksen(b.navn), "nyfødt: tok navnet til en av de 24");
		const Person c = NyttBarn(l, 2, 1, i); KREV(c.navn == b.navn && c.figur == b.figur && c.kvinne == b.kvinne, "nyfødt: samme tall skal gi samme barn");
	}
	KREV(jenter > 1850 && jenter < 2150, "nyfødt: skjevt mellom jenter og gutter, " + std::to_string(jenter)); KREV(figurer.size() == 8, "nyfødt: ikke alle barnefigurene brukes"); KREV(navn.size() == 48, "nyfødt: ikke alle navnene brukes");
	Folkeliste to = {Ny(1, "A", true), Ny(2, "B", true)}; const Person b = NyttBarn(to, 1, 2, 7); KREV(b.mor == 1 && b.far == 2, "nyfødt: begge foreldrene skal huskes");
	for (int i = 0; i < 300; ++i) { Person n = NyttBarn(l, 1, 2, uint32_t(i) * 77u); n.id = 100 + i; for (const Person& p : l) KREV(p.navn != n.navn, "navn: " + n.navn + " er brukt to ganger"); KREV(!n.navn.empty() && std::all_of(n.navn.begin(), n.navn.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); }), "navn: " + n.navn + " kan ikke lagres"); l.push_back(n); }
	std::map<std::string, int> antall; for (const Person& p : l) if (p.barn) ++antall[p.figur];
	for (int kj : {0, 1}) { int lav = 999, hoy = 0; for (int i = kj; i < 8; i += 2) { const int n = antall["barn" + std::to_string(i)]; lav = std::min(lav, n); hoy = std::max(hoy, n); } KREV(hoy - lav <= 1, "barnefigurer: skal brukes like mye"); }
}

static void Arv()
{
	const std::vector<int> a = {100, 160, 100, 200, 80, 100, 100}, b = {100, 100, 100, 200, 80, 150, 100}; std::set<int> hogst; double sum[7] = {};
	for (uint32_t i = 0; i < 20000; ++i)
	{
		const std::vector<int> k = ArvEvner(a, b, i); KREV(k.size() == 7 && k == ArvEvner(a, b, i), "arv: feil antall, eller samme tall gir ulikt svar"); hogst.insert(k[1]);
		for (size_t j = 0; j < k.size(); ++j) { sum[j] += k[j]; KREV(k[j] >= EVNE_MIN && k[j] <= EVNE_MAKS, "arv: utenfor grensene"); KREV(k[j] <= EVNE_VANLIG + (std::max(a[j], b[j]) - EVNE_VANLIG) / 2 + EVNE_AVVIK || std::max(a[j], b[j]) < EVNE_VANLIG, "arv: arvet for mye"); }
	}
	KREV(hogst.size() > 20, "arv: for lite variasjon"); KREV(sum[1] / 20000 > 110 && sum[1] / 20000 < 120, "arv: skal få noe fra den flinke forelderen"); KREV(sum[3] / 20000 > 148 && sum[3] / 20000 < 152, "arv: to mestere"); KREV(sum[5] > sum[2], "arv: skal arve fra begge");
	std::vector<int> x(7, 200), y(7, 200); for (uint32_t g = 0; g < 50; ++g) { const auto n = ArvEvner(x, y, g), m = ArvEvner(x, y, g + 999); x = n; y = m; } for (int e : x) KREV(e < 125, "arv: uten øvelse skal evnene falle mot det vanlige");
	std::set<int> plass; for (uint32_t i = 0; i < 1000; ++i) { plass.insert(ArvPlass(10, 5, i)); KREV(ArvPlass(5, 5, i) == 5, "arv: plass fra like foreldre"); } KREV(*plass.begin() == 5 && *plass.rbegin() == 10, "arv: plass skal ligge mellom foreldrene");
}

static void Oppvekst()
{
	Person p; p.barn = true; p.alder = VOKSEN_ALDER - 1; KREV(!BlirVoksen(p), "voksen: for tidlig"); p.alder = VOKSEN_ALDER; KREV(BlirVoksen(p), "voksen: skal bli voksen"); p.barn = false; KREV(!BlirVoksen(p), "voksen: er det alt");
	for (bool kvinne : {true, false})
	{
		const int unge = kvinne ? 10 : 12; Folkeliste l; std::map<std::string, int> n;
		for (int i = 0; i < unge * 3; ++i)
		{
			const std::string f = VoksenFigur(l, kvinne, uint32_t(i) * 31u); std::string navn = f; navn[0] = char(navn[0] - 32); const Voksen* v = FinnVoksen(navn);
			KREV(v && v->kvinne == kvinne && !v->gammel, "voksen: " + f + " passer ikke"); KREV(n[f] == i / unge, "voksen: " + f + " ble brukt på nytt for tidlig"); ++n[f]; Person q = Ny(i, "X", kvinne); q.navn += std::to_string(i); q.figur = f; l.push_back(q);
		}
	}
	Folkeliste l; for (int i = 0; i < 24; ++i) { const Voksen* v = NyInnflytter(l, uint32_t(i) * 13u); KREV(v, "innflytter: skal finnes 24"); if (!v) return; for (const Person& q : l) KREV(q.navn != v->navn, "innflytter: bor her alt"); Person q = Ny(i, v->navn, v->kvinne); q.figur = v->figur; l.push_back(q); }
	KREV(!NyInnflytter(l, 1), "innflytter: ingen igjen"); l.pop_back(); const Voksen* sist = NyInnflytter(l, 1); KREV(sist, "innflytter: en er ledig");
	Folkeliste t = {Ny(1, "Pip", false)}; t[0].figur = "leo"; std::set<std::string> kom; for (uint32_t i = 0; i < 3000; ++i) kom.insert(NyInnflytter(t, i)->navn); KREV(kom.size() == 23 && !kom.count("Leo"), "innflytter: skal helst ikke ligne på Pip");
}

// Egen utregning av slekt, fra en liste som husker alle som har levd
struct Arkiv
{
	std::map<int, std::pair<int, int>> f;
	void Opp(int a, int ledd, int maks, std::set<int>& ut) const { if (a < 0) return; ut.insert(a); if (ledd < maks) { auto i = f.find(a); if (i != f.end()) { Opp(i->second.first, ledd + 1, maks, ut); Opp(i->second.second, ledd + 1, maks, ut); } } }
	bool Slekt(int a, int b, int naer) const
	{
		std::set<int> A, C, nA, nC; Opp(a, 0, 99, A); Opp(b, 0, 99, C); if (naer == 2 && (A.count(b) || C.count(a))) return true;
		Opp(a, 0, naer, nA); Opp(b, 0, naer, nC); for (int x : nA) if (nC.count(x)) return true; return false;
	}
};

static int storstLedd = 0; static long long fodt = 0, parTall = 0;
static void Slekter(uint32_t fro, bool noenDrar)
{
	uint32_t r = fro * 7919u + 3; auto tall = [&] { r = r * 1664525u + 1013904223u; return r ^ (r >> 15); }; auto slump = [&](int n) { return int((tall() >> 4) % uint32_t(n)); };
	const std::string hvor = "slekt " + std::to_string(fro); Folkeliste l, foer; Arkiv ark; std::map<int, int> ledd; std::map<int, std::vector<int>> evner; int neste = 1, sisteFodsel = -99, iGaar = 0; std::map<int, int> sisteBarn; const int senger = 12 + 4 * slump(8);
	auto finn = [&](int id) -> Person* { for (Person& p : l) if (p.id == id) return &p; return nullptr; };
	auto kom = [&] { const Voksen* v = NyInnflytter(l, tall()); if (!v) return; Person p = Ny(neste++, v->navn, v->kvinne); p.figur = v->figur; p.gammel = v->gammel; l.push_back(p); ark.f[p.id] = {-1, -1}; ledd[p.id] = 0; evner[p.id] = std::vector<int>(7, 100 + slump(60)); };
	for (int i = 0; i < 4; ++i) kom();
	for (int dag = 0; dag < 240; ++dag)
	{
		for (Person& p : l) ++p.alder;
		for (size_t i = 0; i < l.size(); ++i) if (BlirVoksen(l[i])) { l[i].figur = VoksenFigur(l, l[i].kvinne, tall()); l[i].barn = false; }
		for (int i = 0; i < 6; ++i)
		{
			const Person &a = l[size_t(slump(int(l.size())))], &b = l[size_t(slump(int(l.size())))]; const int ai = a.id, bi = b.id; if (ai == bi) continue;
			KREV(Slekt(l, ai, bi, foer) == ark.Slekt(ai, bi, 2), hvor + ": slekten er regnet feil");
			if (!KanBliPar(l, ai, bi, foer)) continue;
			KREV(!ark.Slekt(ai, bi, 2), hvor + ": nær slekt ble par"); KREV(!a.barn && !b.barn && a.partner < 0 && b.partner < 0, hvor + ": ulovlig par"); Gift(l, ai, bi); ++parTall;
		}
		const size_t antall = l.size(); const bool vinter = dag % 12 >= 9; int iDag = 0;
		for (size_t i = 0; i < antall; ++i)
		{
			const int a = l[i].id, b = l[i].partner; if (b < a) continue;
			const int mat = slump(12) * int(l.size()); if (!FaarBarn(l, a, b, senger - int(l.size()), mat, vinter, tall())) continue;
			KREV(int(l.size()) < senger && mat >= 6 * int(l.size()) && !vinter, hvor + ": født uten seng eller mat, eller om vinteren"); KREV(++iDag + (sisteFodsel == dag - 1 ? iGaar : 0) <= 1 + int(l.size()) / 30, hvor + ": for mange fødsler på rad"); for (int f : {a, b}) { KREV(!sisteBarn.count(f) || dag - sisteBarn[f] >= 12, hvor + ": to barn på et år"); sisteBarn[f] = dag; }
			Person k = NyttBarn(l, a, b, tall()); k.id = neste++; KREV((k.mor == a && k.far == b) || (k.mor == b && k.far == a), hvor + ": feil foreldre"); ark.f[k.id] = {k.mor, k.far}; storstLedd = std::max(storstLedd, ledd[k.id] = 1 + std::max(ledd[a], ledd[b])); evner[k.id] = ArvEvner(evner[a], evner[b], tall()); l.push_back(k); ++fodt;
		} if (iDag) { sisteFodsel = dag; iGaar = iDag; }
		if (int(l.size()) < senger && slump(3) == 0) kom();
		if (noenDrar && l.size() > 6 && slump(4) == 0)
		{
			const int ut = l[size_t(slump(int(l.size())))].id; const Person* p = finn(ut); if (p->barn) continue;
			const Folkeliste var = l; std::erase_if(l, [&](const Person& q) { return q.id == ut || (q.barn && (q.mor == ut || q.far == ut) && !finn(q.mor == ut ? q.far : q.mor)); }); for (Person& q : l) if (q.partner == ut) q.partner = -1;
			for (const Person& q : var) if (!finn(q.id)) foer.push_back(q);
		}
		std::set<std::string> navn; std::map<std::string, int> figurer; bool alle[2] = {true, true};
		for (const Person& p : l)
		{
			KREV(navn.insert(p.navn).second, hvor + ": to heter " + p.navn); KREV(!p.navn.empty() && p.navn.find(' ') == std::string::npos && !p.figur.empty(), hvor + ": tomt eller delt navn"); KREV((p.figur.rfind("barn", 0) == 0) == p.barn, hvor + ": " + p.navn + " har feil slags figur"); KREV(!p.barn || (p.partner < 0 && p.alder < VOKSEN_ALDER), hvor + ": et barn er i et par, eller vokser aldri opp"); ++figurer[p.figur];
			if (p.partner >= 0) { const Person* q = finn(p.partner); KREV(q && q->partner == p.id, hvor + ": bare den ene er i paret"); }
			for (int e : evner[p.id]) KREV(e >= EVNE_MIN && e <= EVNE_MAKS, hvor + ": evne utenfor grensene");
		}
		KREV(int(l.size()) <= senger, hvor + ": flere folk enn senger");
		for (const Voksen& v : Voksne()) if (!v.gammel && !figurer.count(v.figur)) alle[v.kvinne] = false;
		if (!noenDrar) for (const Voksen& v : Voksne()) if (figurer[v.figur] > 1) KREV(alle[v.kvinne], hvor + ": " + v.figur + " er brukt to ganger før alle er i bruk");
	}
}

int main()
{
	Voksenlisten(); Legninger(); Parregler(); Barneregler(); Storbygd(); Arv(); Oppvekst(); printf("Enkeltprøver ferdige\n");
	for (uint32_t i = 1; i <= 200; ++i) Slekter(i, i % 2 == 0);
	KREV(storstLedd >= 4 && fodt > 1000, "slekter: for få generasjoner til å prøve noe");
	printf("%lld par, %lld barn, opptil %d generasjoner etter de første\n", parTall, fodt, storstLedd);
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
