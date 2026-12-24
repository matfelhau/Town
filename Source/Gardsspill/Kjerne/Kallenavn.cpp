#include "Kallenavn.h"
#include "Person.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::kallenavn
{
constexpr int UTGAVE = 1, AAR = person::AAR;
constexpr int KLART = 150, FORSPRANG = 20;   // så mye må til for å få et navn, og så langt foran det nest beste
constexpr int HOLDER = 110;                  // så lite kan det falle til før navnet glemmes
constexpr int MORGENER = 4;                  // på rad før de andre byene bruker navnet, eller slutter med det
constexpr int VARER_LENGE = AAR;             // dager før et navn kan skifte
constexpr int MINST = 8;                     // en leir med færre folk snakker ingen om
constexpr int FRED = 2 * AAR, TRYGGEST = 165; // dager uten vold som er vanlig for en by, og så mye kan det høyst telle, så en fredelig by også kan bli kjent for noe annet
constexpr int SEIER = 45, FALT = 6, MEST = 250; // hvor redde de blir av et angrep som slås tilbake, og av hver fiende som faller. Det går ned med én om dagen
static constexpr struct { const char* navn; const char* linje; } NAVNENE[] = {
	{"", ""},
	{"the Great", "Known far and wide for its size"},
	{"the Safe", "Known far and wide as the safest place to live"},
	{"the Rich", "Known far and wide for its full stores"},
	{"the Feared", "Known far and wide as a town no one dares to attack"}
};
static_assert(sizeof(NAVNENE) / sizeof(NAVNENE[0]) == size_t(Ry::Antall));

std::string Navn(const std::string& by, Ry s) { return s == Ry::Ingen ? by : by + (by.empty() ? "" : " ") + NAVNENE[int(s)].navn; }
const char* Linje(Ry s) { return NAVNENE[int(s)].linje; }

static int Mot(long long vi, std::vector<long long> andre) // mot den midterste av de andre, så én kjempe ikke bestemmer
{
	std::nth_element(andre.begin(), andre.begin() + std::ptrdiff_t(andre.size() / 2), andre.end());
	return int(std::min(1000LL, 100 * vi / std::max(1LL, andre[andre.size() / 2])));
}

int Maal(const Tilstand& t, const Dagen& d, Ry s)
{
	std::vector<long long> andre; const auto hver = [](const By& b) { return b.varer / std::max(1, b.folk); };
	switch (s)
	{
	case Ry::Storst: for (const By& b : d.andre) andre.push_back(b.folk); return andre.empty() ? 0 : Mot(d.vi.folk, std::move(andre));
	case Ry::Rikest: for (const By& b : d.andre) andre.push_back(hver(b)); return andre.empty() ? 0 : Mot(hver(d.vi), std::move(andre));
	case Ry::Tryggest: return std::min(TRYGGEST, 100 * std::max(0, d.dag - t.trygg) / FRED);
	case Ry::Fryktet: return std::min(MEST, t.skrekk + d.hat);
	default: return 0;
	}
}

bool Morgen(Tilstand& t, const Dagen& d)
{
	if (d.dag <= t.dag) return false;
	if (!t.dag) { t.trygg = d.dag; t.vold = d.vold; t.seire = d.seire; t.fiender = d.fiender; } // ny bygd, eller en eldre lagring: det som var før, vet ingen når var
	const long long skremt = std::max(0LL, d.seire - t.seire) * SEIER + std::max(0LL, d.fiender - t.fiender) * FALT;
	t.skrekk = int(std::min<long long>(MEST, std::max(0, t.skrekk - (t.dag ? d.dag - t.dag : 0)) + skremt)); if (d.vold > t.vold) t.trygg = d.dag;
	t.vold = d.vold; t.seire = d.seire; t.fiender = d.fiender; t.dag = d.dag;

	Ry best = Ry::Ingen; int mest = 0, nest = 0;
	for (int s = 1; s < int(Ry::Antall); ++s) { const int m = Maal(t, d, Ry(s)); if (m > mest) { nest = mest; mest = m; best = Ry(s); } else nest = std::max(nest, m); }
	if (!d.kjent || d.vi.folk < MINST || mest < KLART || mest - nest < FORSPRANG) best = Ry::Ingen;
	if (best == Ry::Ingen && t.kjent != Ry::Ingen && d.kjent && d.vi.folk >= MINST && Maal(t, d, t.kjent) >= HOLDER) best = t.kjent; // et navn henger ved så lenge noen der ute vet om byen
	if (best != t.kandidat) { t.kandidat = best; t.dager = 0; }
	t.dager = std::min(t.dager + 1, MORGENER);
	if (best == t.kjent || t.dager < MORGENER || (t.kjent != Ry::Ingen && d.dag - t.siden < VARER_LENGE)) return false;
	t.kjent = best; t.siden = d.dag; return true;
}

void Skriv(std::ostream& o, const Tilstand& t) { o << UTGAVE << ' ' << int(t.kjent) << ' ' << int(t.kandidat) << ' ' << t.siden << ' ' << t.dager << ' ' << t.dag << ' ' << t.trygg << ' ' << t.skrekk << ' ' << t.vold << ' ' << t.seire << ' ' << t.fiender << ' '; }

bool Les(std::istream& i, Tilstand& t)
{
	int utgave = 0, kjent = -1, kandidat = -1; Tilstand n; const auto slag = [](int s) { return s >= 0 && s < int(Ry::Antall); };
	if (!(i >> utgave >> kjent >> kandidat >> n.siden >> n.dager >> n.dag >> n.trygg >> n.skrekk >> n.vold >> n.seire >> n.fiender) || utgave != UTGAVE || !slag(kjent) || !slag(kandidat)) return false;
	if (n.dag < 1 || n.siden < 0 || n.siden > n.dag || n.trygg < 0 || n.trygg > n.dag || n.dager < 0 || n.dager > MORGENER || n.skrekk < 0 || n.skrekk > MEST || n.vold < 0 || n.seire < 0 || n.fiender < 0) return false;
	n.kjent = Ry(kjent); n.kandidat = Ry(kandidat); t = n; return true;
}
}
