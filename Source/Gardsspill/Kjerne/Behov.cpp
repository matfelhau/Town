#include "Behov.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::behov
{
using person::Person; using person::Akse; using person::Forhold; using person::Grunn;
static_assert(FULLT / NATT >= 10, "tallene blir for grove for en så lang dag");

Behov Start(uint32_t slump)
{
	Behov b; for (int s = 1; s < SLAG; ++s) { slump = slump * 1664525u + 1013904223u; b.tall[s] = Prosent(60 + int((slump >> 8) % 36u)); }
	return b;
}

static int Rest(int n) { return std::clamp(n, 0, FULLT); }

Skjedde Tikk(Behov& b, const Person& p, const Stund& s)
{
	const auto ta = [&](Slag k, long long prosent) { int& n = b.tall[int(k)]; n = Rest(n - int(FULLT / 100 * PER_DAG[int(k)] * prosent / 100 / NATT)); };
	int &sovn = b.tall[int(Slag::Sovn)], &tiss = b.tall[int(Slag::Do)];
	if (s.leie != Leie::Vaaken)
	{
		const int gir = s.leie == Leie::Seng ? NATT_SENG : s.leie == Leie::Baal ? NATT_BAAL : NATT_BAKKE;
		sovn = Rest(sovn + Prosent(gir) / (DOGN - NATT)); tiss = std::max(1, tiss - Prosent(DO_NATT) / (DOGN - NATT)); return Skjedde::Ingenting; // ingen uhell i søvne
	}
	const int sosial = p.trekk[int(Akse::Selskap)]; const bool langt = s.hjemmefra >= LANGT, vaaken = sovn > 0;
	ta(Slag::Sovn, s.arbeider && s.tungt ? TUNGT : 100); ta(Slag::Do, 100);
	ta(Slag::Vask, (s.arbeider && s.skittent ? SKITTENT : 100) * (langt ? LANGT_VASK : 100) / 100);
	ta(Slag::Prat, (sosial > 0 ? SOSIAL : sosial < 0 ? STILLE : 100) * (s.selskap ? SELSKAP : langt ? LANGT_PRAT : 100) / 100);
	ta(Slag::Moro, !s.arbeider || !s.smak ? 100 : s.smak > 0 ? LIKER : MISLIKER);
	// Ett flagg per hendelse. Begge behov kan nå null i samme tikk.
	static_assert(int(Skjedde::Ingenting) == 0 && int(Skjedde::Uhell) == 1 && int(Skjedde::Sovnet) == 2);
	int hendelser = vaaken && !sovn ? int(Skjedde::Sovnet) : 0;
	if (!tiss) { tiss = FULLT; int& v = b.tall[int(Slag::Vask)]; v = Rest(v - Prosent(UHELL_VASK)); hendelser |= int(Skjedde::Uhell); }
	return Skjedde(hendelser);
}

Dekning Dekker(Sted s, Slag b, bool vinter)
{
	switch (s)
	{
	case Sted::Skog: if (b == Slag::Do) return {b, 60, 100, Slag::Vask, -8}; break;
	case Sted::Utedo: if (b == Slag::Do) return {b, 40, 100}; break;
	case Sted::Elv: if (b == Slag::Vask) return {b, 120, vinter ? 35 : 70}; break; // iskaldt vann er fort gjort
	case Sted::Baal:
		if (b == Slag::Vask) return {b, 160, 45}; // en bøtte varmt vann
		if (b == Slag::Moro) return {b, 180, 50}; // varme og flammer å se på
		break;
	case Sted::Bronn: if (b == Slag::Vask) return {b, 100, 60}; break;
	case Sted::Vaskeplass: if (b == Slag::Vask) return {b, 120, 85}; break;
	case Sted::Benk: if (b == Slag::Moro) return {b, 150, 50}; break;
	case Sted::Langbord: if (b == Slag::Moro) return {b, 150, 60, Slag::Prat, 20}; break;
	case Sted::Badehus:
		if (b == Slag::Vask) return {b, 150, 100, Slag::Moro, 40};
		if (b == Slag::Moro) return {b, 150, 60, Slag::Vask, 60};
		break;
	case Sted::Vertshus: if (b == Slag::Moro) return {b, 300, 70, Slag::Prat, 60}; break; // et bord, et glass og noen å snakke med
	default: break;
	}
	return {b, 0, 0};
}

void Dekk(Behov& b, const Dekning& d, int tikk)
{
	if (d.tikk <= 0) return;
	const auto gi = [&](Slag s, int prosent) { if (s > Slag::Mat && s < Slag::Antall) b.tall[int(s)] = Rest(b.tall[int(s)] + int((long long)(Prosent(prosent)) * tikk / d.tikk)); };
	gi(d.slag, d.gir); gi(d.ogsaa, d.gir2);
}
void Spiste(Behov& b) { int& n = b.tall[int(Slag::Do)]; n = std::max(1, n - Prosent(MAALTID_DO)); }

// ------------------------------------------------ hva som haster
int Verdi(const Behov& b, Slag s, int mett) { return s == Slag::Mat ? std::clamp(int(100LL * mett / tall::METT), 0, 100) : (b.tall[int(s)] + FULLT / 100 - 1) / (FULLT / 100); }
Nivaa Nivaaet(const Behov& b, Slag s, int mett)
{
	if (s == Slag::Mat) return mett <= 0 ? Nivaa::Tomt : mett < tall::SULT_SVAK ? Nivaa::Kritisk : mett < tall::SULT_SPISER ? Nivaa::Lavt : Nivaa::Bra;
	const int n = b.tall[int(s)]; return n <= 0 ? Nivaa::Tomt : n < Prosent(KRITISK) ? Nivaa::Kritisk : n < Prosent(LAVT) ? Nivaa::Lavt : Nivaa::Bra;
}

Slag Haster(const Behov& b, int klokke, uint32_t kan, bool holdUt)
{
	Slag best = Slag::Antall; long long mest = 0;
	for (Slag s : {Slag::Do, Slag::Sovn, Slag::Vask, Slag::Prat, Slag::Moro})
	{
		if (!(kan >> int(s) & 1u)) continue;
		const bool kos = s != Slag::Do && s != Slag::Sovn; if (holdUt && kos) continue; // ingen dør av å være skitten, ensom eller lei
		// trøtte folk venter til natten så lenge de klarer det
		const int grense = Prosent(holdUt || s == Slag::Sovn ? KRITISK : kos && klokke >= KVELD ? KVELD_LAVT : LAVT);
		const long long n = (long long)(grense - b.tall[int(s)]) * (s == Slag::Do ? 4 : s == Slag::Sovn ? 3 : 1); if (n > mest) { mest = n; best = s; }
	}
	return best;
}

// ------------------------------------------------ hva det gjør med folk
static bool Under(const Behov& b, Slag s, int prosent) { return b.tall[int(s)] < Prosent(prosent); }

int Fart(const Behov& b)
{
	int n = Under(b, Slag::Sovn, KRITISK) ? 75 : Under(b, Slag::Sovn, 20) ? 90 : 100;
	if (Under(b, Slag::Do, KRITISK)) n -= 10;
	for (Slag s : {Slag::Prat, Slag::Moro}) if (Under(b, s, KRITISK)) n -= 8;
	return std::max(60, n);
}

std::vector<Grunn> Grunner(const Behov& b)
{
	std::vector<Grunn> g; const auto legg = [&](Slag s, int litt, const char* t, int mye, const char* u) { if (Under(b, s, KRITISK)) g.push_back({-mye, u}); else if (litt && Under(b, s, LAVT)) g.push_back({-litt, t}); };
	legg(Slag::Sovn, 4, "Tired", 14, "Exhausted"); legg(Slag::Do, 0, "", 8, "Really needs the toilet"); legg(Slag::Vask, 3, "Feels dirty", 9, "Filthy");
	legg(Slag::Prat, 3, "Misses company", 10, "Lonely"); legg(Slag::Moro, 3, "Bored", 8, "All work and no fun");
	if (g.empty() && std::all_of(b.tall + 1, b.tall + SLAG, [](int n) { return n >= Prosent(60); })) g.push_back({6, "Feels great"});
	return g;
}

int Smittefare(const Behov& b) { return Under(b, Slag::Vask, KRITISK) ? 200 : Under(b, Slag::Vask, LAVT) ? 140 : b.tall[int(Slag::Vask)] >= Prosent(80) ? 80 : 100; }
int Hyggelig(const Behov& a) { return Under(a, Slag::Vask, KRITISK) ? 50 : Under(a, Slag::Vask, LAVT) ? 80 : 100; }

int Lyst(const Person& p, int id)
{
	const auto i = p.kjente.find(id); if (i == p.kjente.end()) return 0;
	switch (i->second.nivaa) { case Forhold::Fiende: case Forhold::Uvenn: return NEI; case Forhold::NaerVenn: return 24; case Forhold::Venn: return 14; default: return i->second.tall / 5; }
}

Slag Gjelder(Ordre o)
{
	switch (o) { case Ordre::Spis: return Slag::Mat; case Ordre::Sov: return Slag::Sovn; case Ordre::Do: return Slag::Do; case Ordre::Vask: return Slag::Vask; case Ordre::Prat: return Slag::Prat; case Ordre::Slapp: return Slag::Moro; default: return Slag::Antall; }
}

// ------------------------------------------------ tekst
const char* Navn(Slag s) { static const char* const N[SLAG] = {"Food", "Sleep", "Toilet", "Hygiene", "Company", "Fun"}; return s < Slag::Mat || s >= Slag::Antall ? "" : N[int(s)]; }
const char* Hjelp(Slag s)
{
	static const char* const N[SLAG] = {"Eats from storage when hungry", "Sleeps at night, best in a bed. Heavy work is tiring", "Goes behind a tree when there is no outhouse",
		"Washes in the river, or by the fire. Digging, chopping and building are messy work", "Talks with friends. Working far from town is lonely", "Rests by the fire. Work they like is almost fun"};
	return s < Slag::Mat || s >= Slag::Antall ? "" : N[int(s)];
}
const char* Gjor(Slag s) { static const char* const N[SLAG] = {"Eating", "Sleeping", "Using the toilet", "Washing", "Talking", "Taking a break"}; return s < Slag::Mat || s >= Slag::Antall ? "" : N[int(s)]; }
const char* Navn(Ordre o) { static const char* const N[int(Ordre::Antall)] = {"", "Eat", "Go to sleep", "Use the toilet", "Wash up", "Talk to someone", "Relax", "Keep working", "Go here"}; return o < Ordre::Ingen || o >= Ordre::Antall ? "" : N[int(o)]; }

void Skriv(std::ostream& o, const Behov& b) { o << SLAG - 1 << ' '; for (int s = 1; s < SLAG; ++s) o << b.tall[s] << ' '; }
bool Les(std::istream& i, Behov& b)
{
	int n = 0; if (!(i >> n) || n < 0 || n >= SLAG) return false;
	b = Behov(); for (int s = 1; s <= n; ++s) if (!(i >> b.tall[s]) || b.tall[s] < 0 || b.tall[s] > FULLT) return false;
	return true;
}
}
