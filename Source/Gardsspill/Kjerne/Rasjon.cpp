#include "Rasjon.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::rasjon
{
// halve måltider om dagen: {voksen, barn}
constexpr int BEHOV[int(Porsjon::Antall)][2] = {{6, 3}, {3, 2}, {3, 3}};
static_assert(BEHOV[1][0] >= 2 && BEHOV[1][1] >= 2, "alle får minst ett måltid om dagen");
static_assert(BEHOV[0][0] * tall::MAALTID / 2 >= NATT * tall::SULT_DAG + (DOGN - NATT) * tall::SULT_NATT, "full porsjon er det en voksen trenger");

static bool Gyldig(Porsjon p) { return p >= Porsjon::Full && p < Porsjon::Antall; }
bool KanVelge(const Rasjon& r, Porsjon p, int dag) { return Gyldig(p) && p != r.valg && (r.siden == 0 || dag - r.siden >= SAMME); }
bool Velg(Rasjon& r, Porsjon p, int dag) { if (!KanVelge(r, p, dag)) return false; r = {p, dag}; return true; }

int Behov(Porsjon p, bool barn) { return Gyldig(p) ? BEHOV[int(p)][barn] : 0; }
int Maaltider(Porsjon p, bool barn, int id, int dag)
{
	if (p == Porsjon::Full || (barn && p == Porsjon::BarnaForst)) return 1 << 20; // spiser når de er sultne
	const int n = Behov(p, barn); return n / 2 + (n % 2 && (id + dag) % 2 ? 1 : 0);
}

int DagerMat(Porsjon p, const Bygda& b) { const int n = b.voksne * Behov(p, false) + b.barn * Behov(p, true); return n ? 2 * std::max(0, b.mat) / n : tall::METT; }

bool FaarSpise(const Rasjon& r, const Bygda& b, bool barn, int id, int spist, bool kritisk)
{
	if (b.mat <= 0) return false;
	if (kritisk && !spist) return true;
	if (spist >= Maaltider(r.valg, barn, id, b.dag)) return false;
	return r.valg != Porsjon::BarnaForst || barn || 2 * b.mat > b.barn * Behov(r.valg, true); // det barna trenger i dag, blir liggende
}

Porsjon Forslag(const Bygda& b)
{
	const int trengs = std::max(b.tilVaar, LITE);
	for (Porsjon p : {Porsjon::Full, Porsjon::BarnaForst, Porsjon::Halv}) if ((p != Porsjon::BarnaForst || b.barn) && DagerMat(p, b) >= trengs) return p;
	return Porsjon::Halv;
}

Raad Raadet(const Rasjon& r, const Bygda& b)
{
	if (!b.voksne && !b.barn) return Raad::Ingen;
	const int full = DagerMat(Porsjon::Full, b), trengs = std::max(b.tilVaar, LITE);
	if (r.valg == Porsjon::Full) return full < trengs ? Raad::Spar : Raad::Ingen;
	return full > trengs ? Raad::Nok : Raad::Ingen; // én dag til gode, så rådet ikke skifter fram og tilbake
}

// Vintermeldingen gjelder valgt porsjon. Det vanlige sparerådet kan allerede være synlig.
// Skjermen husker underskuddet fra forrige bilde, også når meldingen ikke skal gjentas.
bool NyVintermangel(const Rasjon& r, const Bygda& b, bool& manglet)
{
	const bool mangler = b.tilVaar > 0 && DagerMat(r.valg, b) < b.tilVaar;
	const bool ny = mangler && !manglet; manglet = mangler;
	return ny;
}

bool SeEtter(Rasjon& r, const Bygda& b)
{
	if (Raadet(r, b) != Raad::Nok || DagerMat(Porsjon::Full, b) <= b.overVinter) { r.nok = 0; return false; }
	r.nok = std::min(r.nok + 1, TRYGT); return r.nok == TRYGT && Velg(r, Porsjon::Full, b.dag);
}

person::Grunn Humor(const Rasjon& r, bool barn, bool harBarn, int dag)
{
	if (r.valg == Porsjon::Full || (barn && r.valg == Porsjon::BarnaForst)) return {0, ""};
	const int n = -4 - 6 * std::clamp(dag - r.siden, 0, TUNGT_DAGER) / TUNGT_DAGER; // tyngre for hver dag
	if (r.valg == Porsjon::BarnaForst) return harBarn ? person::Grunn{n / 2, "Eats less, but the children are fed"} : person::Grunn{n, "Eats after the children"};
	return {n, "On half rations"};
}

int Smitte(const Rasjon& r, bool barn, int dag) { const int n = -Humor(r, barn, false, dag).poeng; return 100 + 5 * n; }

// nok ligger i samme tall som valget, så lagringene fra før kan åpnes
void Skriv(std::ostream& o, const Rasjon& r) { o << int(r.valg) + int(Porsjon::Antall) * r.nok << ' ' << r.siden << ' '; }
bool Les(std::istream& i, Rasjon& ut) { int v = 0; Rasjon r; i >> v >> r.siden; if (!i || v < 0 || r.siden < 0) return false; r.valg = Porsjon(v % int(Porsjon::Antall)); r.nok = v / int(Porsjon::Antall); if (r.nok > TRYGT || (r.nok && r.valg == Porsjon::Full)) return false; ut = r; return true; }

const char* Navn(Porsjon p) { return p == Porsjon::Full ? "Full meals" : p == Porsjon::Halv ? "Half rations" : p == Porsjon::BarnaForst ? "Children first" : ""; }
const char* Hjelp(Porsjon p) { return p == Porsjon::Full ? "Everyone eats when they are hungry" : p == Porsjon::Halv ? "Everyone eats less. The food lasts longer, but people get sad and slow, and fall sick more easily" : p == Porsjon::BarnaForst ? "Children eat as usual. Adults get less, and wait if there is little left" : ""; }

std::string Varer(const Rasjon& r, const Bygda& b)
{
	const auto dager = [](int n) { return std::to_string(n) + (n == 1 ? " day" : " days"); };
	const int n = DagerMat(r.valg, b); const std::string mat = n ? "Food for " + dager(n) : b.mat > 0 ? "Food for less than a day" : "No food left";
	return b.tilVaar > 0 ? mat + ", " + dager(b.tilVaar) + " until spring" : mat;
}
}
