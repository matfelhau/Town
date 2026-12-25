#include "Familie.h"
#include <algorithm>
#include <cstdlib>

namespace gard::familie
{
// Ett tall utenfra blir til så mange kast som trengs
struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
};

const std::vector<Voksen>& Voksne()
{
	static const std::vector<Voksen> V = {
		{"Ida", "ida", true, false}, {"Ada", "ada", true, true}, {"Rosa", "rosa", true, false}, {"Edda", "edda", true, true},
		{"Liv", "liv", true, false}, {"Una", "una", true, false}, {"Mira", "mira", true, false}, {"Freya", "freya", true, false},
		{"Noor", "noor", true, false}, {"Signe", "signe", true, false}, {"Yara", "yara", true, false}, {"Astrid", "astrid", true, false},
		{"Bo", "bo", false, false}, {"Ned", "ned", false, false}, {"Tor", "tor", false, false}, {"Finn", "finn", false, false},
		{"Sam", "sam", false, false}, {"Jo", "jo", false, false}, {"Leo", "leo", false, false}, {"Erik", "erik", false, false},
		{"Kai", "kai", false, false}, {"Omar", "omar", false, false}, {"Nils", "nils", false, false}, {"Mateo", "mateo", false, false}};
	return V;
}

// Navn på barn født i bygda. Ingen av dem er blant de 24, så en innflytter aldri mister navnet sitt til et barn
static const std::vector<const char*>& Barnenavn(bool kvinne)
{
	static const std::vector<const char*> J = {"Tilde", "Nia", "Hazel", "Ivy", "Wren", "Clover", "Poppy", "Juniper", "Maya", "Elsa", "Luna", "Fern", "Olive", "Ruby", "Willow", "Saga", "Amina", "Lucia", "Ronja", "Daisy", "Selma", "Leila", "Marigold", "Vera"};
	static const std::vector<const char*> G = {"Pip", "Odd", "Rowan", "Ash", "Felix", "Basil", "Otto", "Milo", "Theo", "Jasper", "Reed", "Hugo", "Idris", "Birk", "Oscar", "Emil", "Robin", "Diego", "Storm", "Karim", "Linus", "Lars", "Magnus", "Ravi"};
	return kvinne ? J : G;
}

static const Person* Finn(const Folkeliste& alle, int id) { if (id < 0) return nullptr; for (const Person& p : alle) if (p.id == id) return &p; return nullptr; }
static bool NavnTatt(const Folkeliste& alle, const std::string& n) { for (const Person& p : alle) if (p.navn == n) return true; return false; }
static int Brukt(const Folkeliste& alle, const std::string& figur) { int n = 0; for (const Person& p : alle) n += p.figur == figur; return n; }

const Voksen* FinnVoksen(const std::string& navn) { for (const Voksen& v : Voksne()) if (navn == v.navn) return &v; return nullptr; }

const Voksen* NyInnflytter(const Folkeliste& alle, uint32_t slump)
{
	// helst en som ikke ligner på noen her: figuren kan være tatt av et barn som har vokst opp
	std::vector<const Voksen*> ny, lik;
	for (const Voksen& v : Voksne()) if (!NavnTatt(alle, v.navn)) (Brukt(alle, v.figur) ? lik : ny).push_back(&v);
	const auto& valg = ny.empty() ? lik : ny; if (valg.empty()) return nullptr;
	return valg[size_t(Terning{slump}.Kast(int(valg.size())))];
}

// ------------------------------------------------ par
// a selv og alle over, med hvor mange ledd det er opp. Leddene over en som er borte, finnes bare hvis den står i foer
static std::vector<std::pair<int, int>> Aner(const Folkeliste& alle, const Folkeliste& foer, int a)
{
	std::vector<std::pair<int, int>> ut{{a, 0}};
	for (size_t i = 0; i < ut.size(); ++i)
	{
		const Person* p = Finn(alle, ut[i].first); if (!p) p = Finn(foer, ut[i].first); if (!p) continue;
		const int ledd = ut[i].second + 1;
		for (int f : {p->mor, p->far}) if (f >= 0 && std::none_of(ut.begin(), ut.end(), [&](const auto& q) { return q.first == f; })) ut.push_back({f, ledd});
	}
	return ut;
}

bool Slekt(const Folkeliste& alle, int a, int b, const Folkeliste& foer)
{
	const auto A = Aner(alle, foer, a), C = Aner(alle, foer, b);
	for (const auto& [x, m] : A) for (const auto& [y, n] : C) if (x == y && (m == 0 || n == 0 || (m <= 2 && n <= 2))) return true;
	return false;
}

Legning Legningen(uint32_t fro)
{
	uint32_t x = fro ^ 0x4c65676eu; x = (x ^ (x >> 16)) * 0x45d9f3bu; x = (x ^ (x >> 16)) * 0x45d9f3bu; x ^= x >> 16; const int n = int(x % 100u);
	return n < LEGNING_SAMME ? Legning::Samme : n < LEGNING_SAMME + LEGNING_BEGGE ? Legning::Begge : Legning::Andre;
}
bool Tiltrekkes(bool kvinne, Legning l, bool annenKvinne) { return l == Legning::Begge || (l == Legning::Samme) == (kvinne == annenKvinne); }

bool KanBliPar(const Folkeliste& alle, int a, int b, const Folkeliste& foer)
{
	const Person *p = Finn(alle, a), *q = Finn(alle, b);
	return p && q && a != b && !p->barn && !q->barn && p->partner < 0 && q->partner < 0 && Passer(p->kvinne, p->legning, q->kvinne, q->legning) && !Slekt(alle, a, b, foer);
}

// ------------------------------------------------ barn
bool KanFaaBarn(const Folkeliste& alle, int a, int b, int ledigeSenger, int mat, bool vinter)
{
	const Person *p = Finn(alle, a), *q = Finn(alle, b);
	if (vinter || !p || !q || a == b || p->barn || q->barn || p->partner != b || q->partner != a || ledigeSenger < 1) return false;
	int nye = 0; for (const Person& k : alle)
	{
		if (k.mor < 0 && k.far < 0) continue; // ikke født her
		const bool vaar = k.mor == a || k.mor == b || k.far == a || k.far == b;
		if (vaar && k.alder < BARN_MELLOMROM) return false; if (k.alder < FODSEL_MELLOMROM && ++nye >= Fodsler(int(alle.size()))) return false;
	}
	return mat >= BARN_MAT * int(alle.size());
}

bool FaarBarn(const Folkeliste& alle, int a, int b, int ledigeSenger, int mat, bool vinter, uint32_t slump)
{
	return KanFaaBarn(alle, a, b, ledigeSenger, mat, vinter) && Terning{slump}.Kast(100) < BARN_SJANSE;
}

static std::string NyttNavn(const Folkeliste& alle, bool kvinne, Terning& t)
{
	const auto& N = Barnenavn(kvinne); const int start = t.Kast(int(N.size()));
	for (int runde = 1;; ++runde) for (size_t i = 0; i < N.size(); ++i)
	{
		std::string n = N[(size_t(start) + i) % N.size()]; if (runde > 1) n += std::to_string(runde); // Pip2 når alle navnene er i bruk
		if (!NavnTatt(alle, n)) return n;
	}
}

// Den figuren færrest bruker. Er flere like lite brukt, avgjør terningen
static std::string MinstBrukt(const Folkeliste& alle, const std::vector<std::string>& figurer, Terning& t)
{
	std::vector<const std::string*> best; int minst = 1 << 29;
	for (const std::string& f : figurer) { const int n = Brukt(alle, f); if (n < minst) { minst = n; best.clear(); } if (n == minst) best.push_back(&f); }
	return *best[size_t(t.Kast(int(best.size())))];
}

Person NyttBarn(const Folkeliste& alle, int a, int b, uint32_t slump)
{
	Terning t{slump}; Person k; k.id = -1; k.barn = true; k.kvinne = t.Kast(2) == 0; k.navn = NyttNavn(alle, k.kvinne, t);
	std::vector<std::string> f; for (int i = k.kvinne ? 0 : 1; i < BARNEFIGURER; i += 2) f.push_back("barn" + std::to_string(i));
	k.figur = MinstBrukt(alle, f, t);
	// har paret samme kjønn, står den ene som mor og den andre som far. Reglene bruker dem bare som to foreldre
	const Person *p = Finn(alle, a), *q = Finn(alle, b); const bool bytt = p && q && !p->kvinne && q->kvinne;
	k.mor = bytt ? b : a; k.far = bytt ? a : b; return k;
}

std::vector<int> ArvEvner(const std::vector<int>& a, const std::vector<int>& b, uint32_t slump)
{
	Terning t{slump}; std::vector<int> ut(std::min(a.size(), b.size()));
	for (size_t i = 0; i < ut.size(); ++i)
	{
		// mellom foreldrene, men bare halvparten av øvelsen følger med. Ellers ble alle mestere etter noen slektsledd
		const int del = 25 + t.Kast(51), snitt = (a[i] * del + b[i] * (100 - del)) / 100;
		ut[i] = std::clamp(EVNE_VANLIG + (snitt - EVNE_VANLIG) / 2 + t.Kast(2 * EVNE_AVVIK + 1) - EVNE_AVVIK, EVNE_MIN, EVNE_MAKS);
	}
	return ut;
}

int ArvPlass(int a, int b, uint32_t slump) { return std::min(a, b) + Terning{slump}.Kast(std::abs(a - b) + 1); }

// ------------------------------------------------ oppvekst
bool BlirVoksen(const Person& p) { return p.barn && p.alder >= VOKSEN_ALDER; }

std::string VoksenFigur(const Folkeliste& alle, bool kvinne, uint32_t slump)
{
	std::vector<std::string> f; for (const Voksen& v : Voksne()) if (v.kvinne == kvinne && !v.gammel) f.push_back(v.figur); // ingen går rett fra barn til gammel
	Terning t{slump}; return MinstBrukt(alle, f, t);
}
}
