#include "Villfare.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::villfare
{
constexpr int BITT_GIFT = 40, HVILE = -20, SLIT = 15, GAMMEL = 10, PLANTE = -70; // det som flytter giften på ett døgn
static_assert(HVILE + GAMMEL < 0, "den som hviler, blir alltid bedre");
static_assert(BITT_GIFT + SLIT < KRITISK && BITT_GIFT + 2 * (SLIT + GAMMEL) < FULLGIFT, "ingen blir kritisk den første morgenen");

static uint32_t Bland(uint32_t a, uint32_t b) { uint32_t z = a * 0x9E3779B9u ^ (b + 0x7F4A7C15u); z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; return z ^ (z >> 16); }
static int Ned(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }

bool Hett(Biom b, bool vinter, bool natt) { return (b == Biom::Orken || b == Biom::Salt) && !vinter && !natt; }

bool Storm(uint32_t fro, int fx, int fy, int dag)
{
	const uint32_t her = Bland(Bland(fro ^ 0x53544fu, uint32_t(Ned(fx, STORMCELLE))), uint32_t(Ned(fy, STORMCELLE)));
	const auto vil = [&](int d) { return Bland(her, uint32_t(d)) % 100; };
	return dag > 1 && vil(dag) < uint32_t(STORMFARE) && vil(dag) < vil(dag - 1) && vil(dag) <= vil(dag + 1); // den kraftigste av tre dager, så det aldri blir to på rad
}

int Utbrudd(uint32_t fro, int x, int y, long long tikk)
{
	const uint32_t k = Bland(Bland(fro ^ 0x474559u, uint32_t(x)), uint32_t(y)); const int hver = 350 + int(k % 450);
	return int((tikk + k / 450 % 4096) % hver) - hver + GEYSIR_SPRUTER;
}
Geysir Geysiren(uint32_t fro, int x, int y, long long tikk) { const int n = Utbrudd(fro, x, y, tikk); return n >= 0 ? Geysir::Spruter : n >= -GEYSIR_RUMLER ? Geysir::Rumler : Geysir::Rolig; }
Kildestein Steinen(uint32_t fro, int x, int y) { return Kildestein(std::min(3u, Bland(Bland(fro ^ 0x53544eu, uint32_t(x)), uint32_t(y)) % 5)); }

int Syn(Biom b, bool storm, int klokke, bool vinter)
{
	if (b == Biom::Orken && storm) return 30;
	return b == Biom::Salt && !vinter && klokke >= 30 && klokke <= 70 ? 60 : 100; // midt på dagen er saltet så hvitt at det er vondt å se på
}

int Forbruk(const Ute& u)
{
	int n = DRIKKER; if (Hett(u.biom, u.vinter, u.natt)) n *= u.ly ? 1 : 2; if (u.storm && u.biom == Biom::Orken && !u.ly) n += DRIKKER / 2;
	if (u.arbeider) n += DRIKKER / 2; if (u.gammel) n += DRIKKER / 4; return u.natt ? std::max(1, n / 2) : n;
}
void Gaa(Kropp& k, const Ute& u) { k.vann = std::max(0, k.vann - Forbruk(u)); k.tomt = k.vann ? 0 : k.tomt + 1; }
void Drikk(Kropp& k, int vann) { k.vann = std::min(FULLT, k.vann + std::max(0, vann)); if (k.vann) k.tomt = 0; }
bool Drikkelig(Biom b) { return b != Biom::Kilder && b != Biom::Salt; }
// Den som er tørst, går saktere, og derfor regnes veien som om farten var den laveste som kan komme før SVIMMEL
bool Snu(const Kropp& k, const Ute& u, int tikkHjem)
{
	Ute hjem = u; hjem.ly = hjem.arbeider = false; hjem.natt = false; if (k.vann <= SVIMMEL) return true;
	const int fart = 85 * (u.storm && u.biom == Biom::Orken ? 50 : 100) / 100, deler = (std::max(0, tikkHjem) * 100 / fart + DEL - 1) / DEL + 1;
	return k.vann - deler * Forbruk(hjem) <= SVIMMEL;
}

int Bittfare(Biom b, bool vinter, bool kjent) { return b != Biom::Regnskog ? 0 : (vinter ? BITT / 2 : BITT) / (kjent ? 3 : 1); }
int Myggfare(Biom b, bool vinter, bool ute, bool roek) { return b != Biom::Regnskog || vinter ? 0 : (ute ? MYGG : MYGG / 3) / (roek ? 3 : 1); }
void Bit(Kropp& k) { k.gift = std::min(FULLGIFT, std::max(k.gift, BITT_GIFT)); }
void Brenn(Kropp& k) { k.brent = BRENT_DAGER; }

Trinn Torsten(const Kropp& k) { return !k.vann ? Trinn::Kritisk : k.vann < SVIMMEL ? Trinn::Daarlig : k.vann < TORST ? Trinn::Plaget : Trinn::Frisk; }
Trinn Giften(const Kropp& k) { return k.gift >= KRITISK ? Trinn::Kritisk : k.gift >= BITT_GIFT ? Trinn::Daarlig : k.gift ? Trinn::Plaget : Trinn::Frisk; }
Trinn Verst(const Kropp& k) { return std::max({Torsten(k), Giften(k), k.brent ? Trinn::Plaget : Trinn::Frisk}); }
int Fart(const Kropp& k, bool storm) { static constexpr int F[] = {100, 85, 55, 30}; return F[int(Verst(k))] * (storm ? 50 : 100) / 100; } // også den som er kritisk, kan komme seg hjem

Morgen NyMorgen(std::vector<En>& alle, bool dodAlt)
{
	Morgen m; int voksne = 0; for (const En& e : alle) voksne += !e.barn;
	for (En& e : alle)
	{
		Kropp& k = *e.kropp; k.brent = std::max(0, k.brent - 1); if (!k.gift) { k.full = 0; continue; }
		const Trinn foer = Giften(k); const int d = (e.hvilte ? HVILE : SLIT) + (e.gammel ? GAMMEL : 0) + (e.plante ? PLANTE : 0);
		k.gift = std::clamp(k.gift + d, 0, foer == Trinn::Kritisk ? FULLGIFT : FULLGIFT - 1); k.full = k.gift >= FULLGIFT ? k.full + 1 : 0; // ingen hopper over å være kritisk
		if (Giften(k) != foer) m.gift.push_back({e.id, Giften(k)});
	}
	// den det har vart lengst for. Barn sist, og alltid en dag senere
	const auto over = [](const En& e) { return std::max(e.kropp->full - 1, e.kropp->tomt / UTTORKET) - e.barn; };
	const En* v = nullptr; if (!dodAlt && voksne > tall::MINST_FOLK) for (const En& e : alle) if (over(e) > 0 && (!v || over(e) > over(*v) || (over(e) == over(*v) && (e.barn < v->barn || (e.barn == v->barn && e.id < v->id))))) v = &e;
	if (v) { m.dod = v->id; m.av = v->kropp->full - 1 >= v->kropp->tomt / UTTORKET ? Av::Gift : Av::Torst; std::erase_if(m.gift, [&](const Morgen::Nytt& n) { return n.id == m.dod; }); }
	return m;
}

void Skriv(std::ostream& o, const Kropp& k) { o << k.vann << ' ' << k.tomt << ' ' << k.gift << ' ' << k.full << ' ' << k.brent << ' '; }
bool Les(std::istream& i, Kropp& ut)
{
	Kropp k; i >> k.vann >> k.tomt >> k.gift >> k.full >> k.brent;
	if (!i || k.vann < 0 || k.vann > FULLT || k.tomt < 0 || (k.vann && k.tomt) || k.gift < 0 || k.gift > FULLGIFT || k.full < 0 || (k.gift < FULLGIFT && k.full) || k.brent < 0 || k.brent > BRENT_DAGER) return false; ut = k; return true;
}

std::string Tekst(const std::string& navn, const Kropp& k)
{
	const Trinn t = Torsten(k), g = Giften(k); if (g != Trinn::Frisk && g >= t) return navn + (g == Trinn::Kritisk ? " is dying from a snakebite" : g == Trinn::Daarlig ? " was bitten by a snake" : " is recovering from a snakebite");
	if (t != Trinn::Frisk) return navn + (t == Trinn::Kritisk ? " is dying of thirst" : t == Trinn::Daarlig ? " is dizzy with thirst" : " is thirsty");
	return k.brent ? navn + " was burned by a geyser" : "";
}
const char* Stormvarsel() { return "The sky is turning yellow. A sandstorm comes tomorrow"; }
const char* Raad(Av av) { return av == Av::Torst ? "Fresh water or cactus fruit helps" : av == Av::Gift ? "Rest helps. A healing plant cures it faster" : ""; }
}
