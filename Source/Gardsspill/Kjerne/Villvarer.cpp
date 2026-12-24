#include "Villvarer.h"
#include "Tall.h"
#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::villvarer
{
constexpr int MAT = tall::MAALTID;
static const Data DATA[] = {
	// slag, biom, fullt, dager, vinter, arbeid, metthet, vann, holder
	{Slag::Daddel, Biom::Orken, 12, 2, false, 22000, MAT, 0, 0},              // tørket av solen, og holder seg derfor gjennom vinteren
	{Slag::Kaktusfrukt, Biom::Orken, 6, 2, true, 16000, MAT / 2, 25, 8},      // mer drikke enn mat
	{Slag::Banan, Biom::Regnskog, 16, 1, true, 14000, MAT, 5, 5},             // mye og hele året, men det råtner fort
	{Slag::Legeplante, Biom::Regnskog, 4, 4, true, 30000, 0, 0, 0},           // tørkes, og hjelper mot bitt og feber
	{Slag::Svovel, Biom::Kilder, 30, 0, true, 20000, 0, 0, 0},                // røyken holder myggen borte. Når det er tomt, må noen finne et nytt sted
	{Slag::Salt, Biom::Salt, 40, 1, true, 12000, 0, 0, 0},
};
static_assert(std::size(DATA) == SLAG, "en ny vare trenger en linje her, i Navn og i Hjelp");

const Data& Om(Slag s) { return DATA[int(s)]; }
const char* Navn(Slag s) { static const char* const N[SLAG] = {"Dates", "Cactus fruit", "Bananas", "Healing plant", "Sulfur", "Salt"}; return N[int(s)]; }
const char* Hjelp(Slag s)
{
	static const char* const H[SLAG] = {"Sweet and dry. Keeps for years", "Eases both hunger and thirst, but spoils in a week", "Grows all year, but spoils in days",
		"Cures snakebites and helps against fever", "Its smoke keeps the mosquitoes away at night. It never grows back", "Keeps other food from spoiling"};
	return H[int(s)];
}

static uint32_t Bland(uint32_t a, uint32_t b) { uint32_t z = a * 0x9E3779B9u ^ (b + 0x7F4A7C15u); z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; return z ^ (z >> 16); }

std::vector<Sted> Stedene(uint32_t fro, int fx, int fy, const std::array<int, ALLE_BIOMER>& ruter)
{
	std::vector<Sted> ut; const uint32_t felt = Bland(Bland(fro, uint32_t(fx)), uint32_t(fy));
	for (const Data& d : DATA) for (int n = 0, hele = std::min(FLEST, ruter[size_t(d.biom)] / RUTER); n < hele; ++n)
	{
		const uint32_t k = Bland(felt, uint32_t(d.slag) * 16u + uint32_t(n)); if (k % 100 < 35) continue; // noen steder er det ingenting
		ut.push_back({d.slag, Bland(k, 1), d.fullt * int(50 + k / 100 % 51) / 100, 0});
	}
	return ut;
}
void NyMorgen(Sted& s, bool vinter)
{
	const Data& d = Om(s.slag); if (!d.dager || s.igjen >= d.fullt) { s.vekst = 0; return; }
	if ((!vinter || d.vinter) && ++s.vekst >= d.dager) { s.vekst = 0; ++s.igjen; }
}

int Bod::Antall(Slag s) const { int n = 0; for (const Kasse& k : kasser) if (k.slag == s) n += k.antall; return n; }
int Bod::Inne(Slag s) const { int n = 0; for (const Kasse& k : kasser) if (k.slag == s && k.hos < 0) n += k.antall; return n; }
int Bod::Baerer(int id) const { int n = 0; for (const Kasse& k : kasser) if (k.hos == id) n += k.antall; return n; }
int Bod::Alt() const { int n = 0; for (const Kasse& k : kasser) n += k.antall; return n; }
bool Bod::Stemmer() const { for (int s = 0; s < SLAG; ++s) if (laget[s] != Antall(Slag(s)) + spist[s] + brukt[s] + raatnet[s]) return false; return true; }

static void Legg(Bod& b, Kasse k)
{
	if (k.antall <= 0) return;
	for (Kasse& q : b.kasser) if (q.slag == k.slag && q.igjen == k.igjen && q.saltet == k.saltet && q.hos == k.hos) { q.antall += k.antall; return; }
	b.kasser.push_back(k);
}
std::string Bod::Lever(int id)
{
	std::string t; std::vector<Kasse> med; std::erase_if(kasser, [&](const Kasse& k) { if (k.hos == id) med.push_back(k); return k.hos == id; });
	for (int s = 0; s < SLAG; ++s) { int n = 0; for (const Kasse& k : med) if (k.slag == Slag(s)) n += k.antall; if (!n) continue; std::string navn = Navn(Slag(s)); navn[0] = char(navn[0] - 'A' + 'a'); t += (t.empty() ? "" : " and ") + std::to_string(n) + " " + navn; }
	for (Kasse k : med) { k.hos = -1; Legg(*this, k); } return t;
}
void Bod::Mist(int id) { std::erase_if(kasser, [&](const Kasse& k) { if (k.hos == id) raatnet[int(k.slag)] += k.antall; return k.hos == id; }); }
int Plukk(Sted& s, Bod& b, int antall, int hos)
{
	const int n = std::clamp(antall, 0, s.igjen); if (!n) return 0;
	s.igjen -= n; b.laget[int(s.slag)] += n; Legg(b, {s.slag, n, Om(s.slag).holder, false, hos}); return n;
}
int Ta(Bod& b, Slag s, int antall, Til til)
{
	int tatt = 0;
	while (tatt < antall)
	{
		Kasse* best = nullptr; for (Kasse& k : b.kasser) if (k.slag == s && k.hos < 0 && k.antall && (!best || k.igjen < best->igjen)) best = &k;
		if (!best) break; const int n = std::min(antall - tatt, best->antall); best->antall -= n; tatt += n;
	}
	(til == Til::Spist ? b.spist : b.brukt)[int(s)] += tatt; std::erase_if(b.kasser, [](const Kasse& k) { return !k.antall; }); return tatt;
}
int Salt(Bod& b, Slag s, int antall)
{
	if (!Om(s).holder) return 0; // det holder seg av seg selv
	int gjort = 0; const int rekker = std::min(antall, b.Inne(Slag::Salt) * SALTER);
	while (gjort < rekker)
	{
		Kasse* best = nullptr; for (Kasse& k : b.kasser) if (k.slag == s && k.hos < 0 && k.antall && !k.saltet && (!best || k.igjen > best->igjen)) best = &k;
		if (!best) break; const int n = std::min(rekker - gjort, best->antall); best->antall -= n; gjort += n; Legg(b, {s, n, SALTET, true});
	}
	Ta(b, Slag::Salt, (gjort + SALTER - 1) / SALTER, Til::Brukt); return gjort; // rydder også de tomme kassene
}
int NyMorgen(Bod& b)
{
	int n = 0; for (Kasse& k : b.kasser) if (Om(k.slag).holder && --k.igjen <= 0) { b.raatnet[int(k.slag)] += k.antall; n += k.antall; k.antall = 0; }
	std::erase_if(b.kasser, [](const Kasse& k) { return !k.antall; }); return n;
}

void Skriv(std::ostream& o, const Sted& s) { o << int(s.slag) << ' ' << s.kast << ' ' << s.igjen << ' ' << s.vekst << ' '; }
bool Les(std::istream& i, Sted& ut)
{
	Sted s; int slag = -1; i >> slag >> s.kast >> s.igjen >> s.vekst; if (!i || slag < 0 || slag >= SLAG) return false;
	s.slag = Slag(slag); if (s.igjen < 0 || s.igjen > Om(s.slag).fullt || s.vekst < 0 || s.vekst > Om(s.slag).dager) return false; ut = s; return true;
}
// Antallet slag står først, så en lagring med færre varer kan leses når det har kommet flere
void Skriv(std::ostream& o, const Bod& b)
{
	o << SLAG << ' '; for (int s = 0; s < SLAG; ++s) o << b.laget[s] << ' ' << b.spist[s] << ' ' << b.brukt[s] << ' ' << b.raatnet[s] << ' ';
	o << b.kasser.size() << ' '; for (const Kasse& k : b.kasser) o << int(k.slag) << ' ' << k.antall << ' ' << k.igjen << ' ' << k.saltet << ' ' << k.hos << ' ';
}
bool Les(std::istream& i, Bod& ut)
{
	Bod b; int slag = 0; size_t n = 0; i >> slag; if (!i || slag < 0 || slag > SLAG) return false;
	for (int s = 0; s < slag; ++s) i >> b.laget[s] >> b.spist[s] >> b.brukt[s] >> b.raatnet[s];
	i >> n; if (!i || n > 100000) return false;
	while (n--) { Kasse k; int s = -1; i >> s >> k.antall >> k.igjen >> k.saltet >> k.hos; if (!i || s < 0 || s >= slag || k.antall <= 0 || k.igjen < 0 || k.hos < -1) return false; k.slag = Slag(s); b.kasser.push_back(k); }
	if (!b.Stemmer()) return false; ut = b; return true;
}
}
