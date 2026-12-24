#include "Husdyr.h"
#include <algorithm>
#include <istream>
#include <limits>
#include <ostream>
#include <set>
#include <utility>

namespace gard::husdyr
{
constexpr int UTGAVE = 1, MAKS_DYR = 10000, MAKS_NAVN = 64, STELL = 2;
static constexpr Behov ARTER[] = {
	// fôr, egg, ull, plass, voksen, levealder, sjanse
	{1, 1, 0, 1,  6, 48, 12}, // høne
	{2, 0, 1, 2, 12, 84,  6}  // sau
};
static_assert(std::size(ARTER) == int(Art::Antall) && FRISK > VARSEL);
static constexpr const char* NAVN[] = {"Clover", "Pepper", "Hazel", "Pip", "Fern", "Bramble", "Moss", "Daisy"};

const Behov& Krav(Art art) { return ARTER[int(art)]; }
int Plass(const Flokk& f)
{
	int n = 0; for (const Dyr& d : f.dyr) n += Krav(d.art).plass;
	return n;
}

static bool KanLeggeTil(const Flokk& f) { return f.dyr.size() < MAKS_DYR && f.neste < std::numeric_limits<int>::max(); }
static Dyr Lag(Flokk& f, Art art, const std::string& navn)
{
	const int id = f.neste++;
	return {id, art, navn.empty() ? NAVN[(id-1) % std::size(NAVN)] : navn};
}

int Nytt(Flokk& f, Art art, int plass, const std::string& navn)
{
	if (art < Art::Hone || art >= Art::Antall || !KanLeggeTil(f) || navn.size() > MAKS_NAVN || Plass(f)+Krav(art).plass > plass) return 0;
	f.dyr.push_back(Lag(f, art, navn)); return f.dyr.back().id;
}

Utfall Morgen(Flokk& f, int mat, int plass, uint32_t slump)
{
	Utfall ut;
	int brukt = Plass(f);
	for (Dyr& d : f.dyr)
	{
		const Behov& a = Krav(d.art);
		d.alder = std::min(a.levealder, d.alder+1);
		d.mett = mat >= a.forbruk;
		if (d.mett) { mat -= a.forbruk; ut.brukt += a.forbruk; }
		const bool stelt = d.stelt; d.stelt = false;
		d.frisk = std::clamp(d.frisk + (d.mett && stelt ? 1 : -1), 0, FRISK);
		const int igjen = std::min(d.frisk, a.levealder-d.alder);
		if (!igjen && d.varslet >= VARSEL) { ut.dode.push_back(d); brukt -= a.plass; d.id = 0; continue; }
		if (igjen <= VARSEL) { ut.varsel.push_back(d.id); d.varslet = std::min(VARSEL, d.varslet+1); }
		else d.varslet = 0;
		if (!d.mett || d.alder < a.voksen) continue;
		ut.egg += a.egg * (stelt ? STELL : 1); ut.ull += a.ull * (stelt ? STELL : 1);
		if (!stelt || d.varslet || brukt+a.plass > plass || f.dyr.size()+ut.fodte.size() >= MAKS_DYR || !KanLeggeTil(f)) continue;
		// Fordel dagens ene tall fra Slump på dyrene, uavhengig av hvilke andre som fikk mat.
		uint32_t kast = slump ^ (uint32_t(d.id)*0x9e3779b9u);
		kast = (kast ^ (kast >> 16))*0x85ebca6bu; kast ^= kast >> 13;
		if (int(kast % 100) < a.sjanse) { ut.fodte.push_back(Lag(f, d.art, {})); brukt += a.plass; }
	}
	std::erase_if(f.dyr, [](const Dyr& d) { return !d.id; });
	f.dyr.insert(f.dyr.end(), ut.fodte.begin(), ut.fodte.end());
	return ut;
}

void Skriv(std::ostream& o, const Flokk& f)
{
	o << UTGAVE << ' ' << f.neste << ' ' << f.dyr.size() << ' ';
	for (const Dyr& d : f.dyr) o << d.id << ' ' << int(d.art) << ' ' << d.alder << ' ' << d.mett << ' ' << d.frisk << ' '
		<< d.stelt << ' ' << d.varslet << ' ' << d.navn.size() << ' ' << d.navn << ' ';
}

bool Les(std::istream& i, Flokk& f)
{
	int utgave = 0, antall = 0; Flokk ny; std::set<int> sett;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> ny.neste >> antall) || ny.neste < 1 || antall < 0 || antall > MAKS_DYR) return false;
	while (antall--)
	{
		Dyr d; int art = 0, lengde = 0;
		if (!(i >> d.id >> art >> d.alder >> d.mett >> d.frisk >> d.stelt >> d.varslet >> lengde)) return false;
		if (d.id < 1 || d.id >= ny.neste || !sett.insert(d.id).second || art < 0 || art >= int(Art::Antall)) return false;
		d.art = Art(art);
		if (d.alder < 0 || d.alder > Krav(d.art).levealder || d.frisk < 0 || d.frisk > FRISK || d.varslet < 0 || d.varslet > VARSEL) return false;
		if (lengde < 1 || lengde > MAKS_NAVN || i.get() != ' ') return false;
		d.navn.resize(size_t(lengde)); if (!i.read(d.navn.data(), lengde)) return false;
		ny.dyr.push_back(std::move(d));
	}
	f = std::move(ny); return true;
}
}
