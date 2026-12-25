#include "Tegn.h"
#include "Katalog.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::tegn
{
using person::Akse;

namespace
{
constexpr int NEI = 0, JA = 1, INTET = -1;
constexpr int TREKK = 25, MINNET = 60, MINST = 5; // hvor mye et trekk og et fullt minne flytter på det man tenker, og det minste hver mulig tanke veier. Selv den mildeste kan lese krig
constexpr int TVIL = 60;                        // den som ikke tror på tegn i det hele tatt, ville latt så mange prosent gå forbi

struct Motivrad { Slag slag; const char* navn; int vekt[int(Tanke::Antall)]; }; // vekt: hvor nær hver tanke ligger, i rekkefølgen til Tanke. 0 er umulig. Ingenting regnes ut av troen
constexpr Motivrad M[] =
{	//                                       -  Fare Uhell Fred Hevn Hjelp Vaare
	{Slag::Fugl, "a white bird",             {0,   0,  10,  50,   0,  30,  10}},
	{Slag::Fugl, "a black bird",             {0,  35,  40,   0,  25,   0,   0}},
	{Slag::Drom, "a fire",                   {0,  40,  20,   0,  30,  10,   0}},
	{Slag::Drom, "an empty storehouse",      {0,   0,  30,  20,   0,   0,  50}},
	{Slag::Drom, "an old friend",            {0,   0,   0,  35,  25,  40,   0}},
	{Slag::Drom, "a long table",             {0,   0,   0,  45,   0,  40,  15}},
	{Slag::Baal, "a wolf",                   {0,  50,  20,   0,   0,   0,  30}},
	{Slag::Baal, "a sword",                  {0,  25,  35,   0,  40,   0,   0}},
	{Slag::Baal, "a tree",                   {0,   0,   0,  45,   0,  25,  30}},
};
static_assert(std::size(M) == size_t(Motiv::Antall));

constexpr int SAKER = 8;                        // krig, fred, flyktninger, allianse, handel, bistand, angrep og skatt, i rekkefølgen til avgjorelse::Slag
static_assert(avgjorelse::OM_BYER <= SAKER, "en ny sak trenger en kolonne under");
struct Tankerad { const char* tekst; int peker[SAKER]; Akse akse; int retning /* den som har mye av trekket, tenker det oftere med 1 og sjeldnere med -1 */, minne /* det samme for den som husker noe godt om dem det gjelder */; };
constexpr Tankerad T[] =
{
	{"It means nothing",                   {INTET, INTET, INTET, INTET, INTET, INTET, INTET, INTET}, Akse::Mot,       0,  0},
	{"They will come for us",              {JA, NEI, NEI, JA, JA, NEI, JA, NEI},    Akse::Mot,      -1, -1},
	{"It will end badly",                  {NEI, JA, NEI, NEI, NEI, NEI, NEI, NEI},   Akse::Mot,      -1,  0},
	{"It is time for peace",               {NEI, JA, JA, JA, JA, NEI, NEI, NEI},    Akse::Selskap,   1,  1},
	{"They must pay for what they did",    {JA, NEI, NEI, NEI, NEI, JA, JA, JA},   Akse::Mot,       1, -1},
	{"Someone needs our help",             {NEI, JA, JA, JA, JA, JA, NEI, NEI},    Akse::Selskap,   1,  1},
	{"We must look after our own",         {NEI, JA, NEI, NEI, NEI, NEI, NEI, JA},   Akse::Selskap,  -1, -1},
};
static_assert(std::size(T) == size_t(Tanke::Antall));
constexpr const char* SAA[] = {"Saw ", "Dreamt of ", "Saw "}; static_assert(std::size(SAA) == size_t(Slag::Antall));

template <class E> bool Gyldig(E e) { return int(e) >= 0 && e < E::Antall; }
bool Samme(const Tolkning& t, int id, const Spm& s) { return t.folk == id && t.sak == s.slag && t.gjelder == s.gjelder; }
int Naa(const Tolkning& t, int dag) { const int n = dag - t.dag; return n < 0 || n >= BLEKNER ? 0 : (t.poeng * (BLEKNER - n) + BLEKNER / 2) / BLEKNER; }

// Hvor mye hver tanke veier hos en person, før det trekkes. Den som husker et drap, ser hevn der en annen ser fare
void Vei(Motiv m, const Spm& s, const Ser& v, const minner::Minnebok& b, int (&ut)[int(Tanke::Antall)])
{
	const int om = minner::Mener(b, v.id, s.gjelder, s.dag).tall; int sum = 0;
	for (int i = 1; i < int(Tanke::Antall); ++i)
	{
		const Tankerad& r = T[i]; const int n = M[int(m)].vekt[i]; if (!n) { ut[i] = 0; continue; }
		ut[i] = std::max(MINST, n + (v.hvem ? v.hvem->trekk[int(r.akse)] * r.retning * TREKK : 0) + om * r.minne * MINNET / 100); sum += ut[i];
	}
	const int gaarforbi = (100 - (v.hvem ? Tro(*v.hvem) : 100)) * TVIL / 100; ut[0] = sum * gaarforbi / (100 - gaarforbi);
}
}

int Tro(const person::Person& p) { uint32_t h = p.saer ^ 0x7E6E1A5Du; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16; return TRO_MIN + int(h % uint32_t(101 - TRO_MIN)); }

std::vector<Sjanse> Mulige(Motiv m, const Spm& s, const Ser& v, const minner::Minnebok& b)
{
	std::vector<Sjanse> ut; if (!Gyldig(m)) return ut;
	int l[int(Tanke::Antall)], alt = 0, delt = 0; Vei(m, s, v, b, l); for (int n : l) alt += n;
	for (int i = 0; i < int(Tanke::Antall); ++i) if (l[i]) { ut.push_back({Tanke(i), l[i] * 100 / alt}); delt += ut.back().prosent; }
	std::stable_sort(ut.begin(), ut.end(), [](const Sjanse& a, const Sjanse& c) { return a.prosent > c.prosent; }); ut[0].prosent += 100 - delt; return ut;
}

std::vector<Tolkning> Tolk(Tegnbok& t, Motiv m, const Spm& s, int vekt, const std::vector<Ser>& saa, const minner::Minnebok& b, uint32_t slump)
{
	std::vector<Tolkning> ut; if (!Gyldig(m) || !Gyldig(s.slag) || vekt <= 0) return ut;
	katalog::Terning terning{slump};
	for (const Ser& v : saa)
	{
		int l[int(Tanke::Antall)], alt = 0; Vei(m, s, v, b, l); for (int n : l) alt += n;
		int kast = terning.Kast(alt), i = 0; while (kast >= l[i]) kast -= l[i++];
		Tolkning n; n.folk = v.id; n.motiv = m; n.tanke = Tanke(i); n.sak = s.slag; n.gjelder = s.gjelder; n.dag = s.dag;
		if (n.tanke != Tanke::Ingenting) n.poeng = std::clamp(vekt * TYNGDE * (v.hvem ? Tro(*v.hvem) : 100) / 100, 1, MEST);
		t.l.push_back(n); ut.push_back(n);
	}
	return ut;
}

Raad Raadet(const Tegnbok& t, int id, const Spm& s)
{
	int sum[avgjorelse::VALG] = {}; for (const Tolkning& n : t.l) if (Samme(n, id, s)) if (const int v = Peker(n.tanke, s.slag); v >= 0) sum[v] += Naa(n, s.dag);
	const int d = sum[JA] - sum[NEI]; return d ? Raad{d > 0 ? JA : NEI, std::min(std::abs(d), MEST)} : Raad{};
}

// To råd til den samme. Peker de hver sin vei, står det igjen som skiller dem
static Raad Sammen(const Raad& a, const Raad& b)
{
	if (a.valg < 0) return b;
	if (b.valg < 0) return a;
	if (a.valg == b.valg) return {a.valg, a.poeng + b.poeng};
	return a.poeng >= b.poeng ? Raad{a.valg, a.poeng - b.poeng} : Raad{b.valg, b.poeng - a.poeng};
}

avgjorelse::Utfall Avgjor(const Tegnbok& t, const Spm& s, const std::vector<avgjorelse::Velger>& voksne, const minner::Minnebok& b, const avgjorelse::Byen& byen, const Raad& r, avgjorelse::Bestemmer hvem)
{
	std::vector<avgjorelse::Svar> l; for (const auto& v : voksne) l.push_back(avgjorelse::Mener(s, v, b, byen, Sammen(Raadet(t, v.id, s), r))); return avgjorelse::Tell(std::move(l), hvem, s.naa);
}

const Tolkning* Tyngst(const Tegnbok& t, int id, const Spm& s)
{
	const Raad r = Raadet(t, id, s); const Tolkning* ut = nullptr; int mest = 0;
	for (const Tolkning& n : t.l) if (Samme(n, id, s) && Peker(n.tanke, s.slag) == r.valg) if (const int p = Naa(n, s.dag); p > mest) { mest = p; ut = &n; }
	return ut;
}

void NyMorgen(Tegnbok& t, int dag) { std::erase_if(t.l, [dag](const Tolkning& n) { return dag - n.dag >= BLEKNER; }); }
void Borte(Tegnbok& t, int id) { std::erase_if(t.l, [id](const Tolkning& n) { return n.folk == id; }); }

Slag Slaget(Motiv m) { return M[int(m)].slag; }
int Peker(Tanke t, avgjorelse::Slag s) { return T[int(t)].peker[int(s)]; }
const char* Navn(Motiv m) { return M[int(m)].navn; }
const char* Tekst(Tanke t) { return T[int(t)].tekst; }
std::string Tekst(const Tolkning& t) { return std::string(SAA[int(Slaget(t.motiv))]) + Navn(t.motiv) + (Slaget(t.motiv) == Slag::Baal ? " in the fire: " : ": ") + Tekst(t.tanke); }
std::string Hvorfor(const Tegnbok& t, const avgjorelse::Svar& svar, const Spm& s) { if (svar.grunn == avgjorelse::Grunn::Raad) if (const Tolkning* n = Tyngst(t, svar.id, s); n && Peker(n->tanke, s.slag) == svar.valg) return Tekst(*n); return avgjorelse::Hvorfor(svar.grunn); }

// ------------------------------------------------ lagring
constexpr int VERSJON = 1, FLEST = 100000;
void Skriv(std::ostream& o, const Tegnbok& t)
{
	o << VERSJON << ' ' << t.l.size() << ' ';
	for (const Tolkning& n : t.l) o << n.folk << ' ' << int(n.motiv) << ' ' << int(n.tanke) << ' ' << int(n.sak) << ' ' << n.gjelder.id << ' ' << n.gjelder.fremmed.fro << ' ' << n.gjelder.fremmed.nr << ' ' << n.gjelder.by << ' ' << n.dag << ' ' << n.poeng << ' ';
}
bool Les(std::istream& i, Tegnbok& ut)
{
	Tegnbok t; int versjon = 0, antall = 0; i >> versjon >> antall; if (!i || versjon != VERSJON || antall < 0 || antall > FLEST) return false;
	while (antall--)
	{
		Tolkning n; int m = 0, k = 0, s = 0; i >> n.folk >> m >> k >> s >> n.gjelder.id >> n.gjelder.fremmed.fro >> n.gjelder.fremmed.nr >> n.gjelder.by >> n.dag >> n.poeng; n.motiv = Motiv(m); n.tanke = Tanke(k); n.sak = avgjorelse::Slag(s);
		if (!i || n.folk < 0 || !Gyldig(n.motiv) || !Gyldig(n.tanke) || !Gyldig(n.sak) || n.poeng < 0 || n.poeng > MEST || (n.tanke == Tanke::Ingenting && n.poeng)) return false;
		t.l.push_back(n);
	}
	ut = std::move(t); return true;
}
}
