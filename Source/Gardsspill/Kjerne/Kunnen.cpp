#include "Kunnen.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::kunnen
{
using person::Akse;
using person::Fag;
constexpr int UTGAVE = 1, VEKT = 3, TREKK = 2; // et trekk gir vekt 1, 3 eller 5
struct Fordel { Slag slag; Fag fag; Akse akse; int side, prosent; const char* navn; bool virker = false; };
static constexpr Fordel FORDELER[] = {
	{Slag::HoggFort, Fag::Hogg, Akse::Flid, 1, 10, "Faster chopping", true},
	{Slag::TryggHogst, Fag::Hogg, Akse::Mot, -1, 12, "Safer chopping"},
	{Slag::MerVed, Fag::Hogg, Akse::Kropp, 1, 15, "More firewood", true},
	{Slag::SparOks, Fag::Hogg, Akse::Laere, -1, 8, "Longer axe life", true},
	{Slag::GravFort, Fag::Gruve, Akse::Flid, 1, 10, "Faster mining", true},
	{Slag::TryggGruve, Fag::Gruve, Akse::Mot, -1, 12, "Safer mining"},
	{Slag::MerMalm, Fag::Gruve, Akse::Kropp, 1, 15, "More ore", true},
	{Slag::SparHakke, Fag::Gruve, Akse::Laere, -1, 8, "Longer pickaxe life", true},
	{Slag::FiskFort, Fag::Fiske, Akse::Kropp, -1, 10, "Faster fishing", true},
	{Slag::MerFisk, Fag::Fiske, Akse::Ute, 1, 12, "More fish", true},
	{Slag::TrygtFiske, Fag::Fiske, Akse::Mot, -1, 15, "Safer fishing"},
	{Slag::SparAgn, Fag::Fiske, Akse::Flid, 1, 8, "Less bait"},
	{Slag::VannFort, Fag::Dyrk, Akse::Flid, 1, 10, "Faster watering", true},
	{Slag::StorreHost, Fag::Dyrk, Akse::Ute, 1, 12, "Bigger harvests", true},
	{Slag::SaaFort, Fag::Dyrk, Akse::Kropp, -1, 15, "Faster sowing", true},
	{Slag::SparFro, Fag::Dyrk, Akse::Laere, -1, 8, "Fewer seeds needed"},
	{Slag::ByggFort, Fag::Bygg, Akse::Kropp, 1, 10, "Faster building", true},
	{Slag::SparVed, Fag::Bygg, Akse::Flid, 1, 12, "Less wood per building", true},
	{Slag::SparStein, Fag::Bygg, Akse::Laere, 1, 15, "Less stone per building", true},
	{Slag::TrygtBygg, Fag::Bygg, Akse::Mot, -1, 8, "Safer building"},
	{Slag::MerLast, Fag::Baer, Akse::Kropp, 1, 10, "Heavier loads", true},
	{Slag::BaerFort, Fag::Baer, Akse::Kropp, -1, 12, "Faster carrying", true},
	{Slag::LastFort, Fag::Baer, Akse::Flid, 1, 15, "Faster loading"},
	{Slag::LossFort, Fag::Baer, Akse::Selskap, 1, 8, "Faster unloading"},
	{Slag::SankFort, Fag::Sank, Akse::Kropp, -1, 10, "Faster gathering", true},
	{Slag::MerBaer, Fag::Sank, Akse::Ute, 1, 12, "More berries", true},
	{Slag::FinnUrt, Fag::Sank, Akse::Laere, 1, 15, "More herbs"},
	{Slag::SparKurv, Fag::Sank, Akse::Flid, 1, 8, "Longer basket life"},
	{Slag::PlantFort, Fag::Skogvokt, Akse::Flid, 1, 10, "Faster planting", true},
	{Slag::FlereSpirer, Fag::Skogvokt, Akse::Ute, 1, 12, "More seedlings", true},
	{Slag::TryggFelling, Fag::Skogvokt, Akse::Mot, -1, 15, "Safer felling"},
	{Slag::FellFort, Fag::Skogvokt, Akse::Kropp, 1, 8, "Faster felling", true},
	{Slag::SeLengre, Fag::Utforsk, Akse::Ute, 1, 10, "Longer sight range", true},
	{Slag::ReisFort, Fag::Utforsk, Akse::Kropp, -1, 12, "Faster travel", true},
	{Slag::UndersokFort, Fag::Utforsk, Akse::Laere, 1, 15, "Faster searches", true},
	{Slag::TryggReise, Fag::Utforsk, Akse::Mot, -1, 8, "Safer travel"},
	{Slag::SmiFort, Fag::Smi, Akse::Kropp, 1, 10, "Faster forging", true},
	{Slag::Kvalitet, Fag::Smi, Akse::Flid, 1, 12, "Better quality", true},
	{Slag::SparKull, Fag::Smi, Akse::Laere, 1, 15, "Less coal", true},
	{Slag::LappFort, Fag::Smi, Akse::Kropp, -1, 8, "Faster repairs"},
	{Slag::LagMatFort, Fag::Kokk, Akse::Kropp, -1, 10, "Faster cooking"},
	{Slag::FlereMaal, Fag::Kokk, Akse::Flid, 1, 12, "More portions"},
	{Slag::SparBrennstoff, Fag::Kokk, Akse::Laere, 1, 15, "Less firewood for cooking"},
	{Slag::Holdbar, Fag::Kokk, Akse::Laere, -1, 8, "Longer shelf life"},
	{Slag::JaktFort, Fag::Jakt, Akse::Ute, 1, 10, "Faster hunting"},
	{Slag::MerKjott, Fag::Jakt, Akse::Kropp, 1, 12, "More meat"},
	{Slag::TryggJakt, Fag::Jakt, Akse::Mot, -1, 15, "Safer hunting"},
	{Slag::SporFort, Fag::Jakt, Akse::Laere, 1, 8, "Faster tracking"},
	{Slag::Varsle, Fag::Vakt, Akse::Ute, 1, 10, "Earlier warning"},
	{Slag::Vern, Fag::Vakt, Akse::Kropp, 1, 12, "Stronger defence", true},
	{Slag::TryggVakt, Fag::Vakt, Akse::Mot, -1, 15, "Safer patrols", true},
	{Slag::PatruljeFort, Fag::Vakt, Akse::Flid, 1, 8, "Faster patrols", true},
	{Slag::MerUll, Fag::Gjet, Akse::Kropp, -1, 10, "More wool"},
	{Slag::TryggFlokk, Fag::Gjet, Akse::Mot, 1, 12, "Safer herds"},
	{Slag::SparFor, Fag::Gjet, Akse::Flid, 1, 15, "Less fodder"},
	{Slag::MerMelk, Fag::Gjet, Akse::Ute, 1, 8, "More milk"},
	{Slag::Isfiske, Fag::Fiske, Akse::Mot, 1, 8, "Faster ice fishing", true},
};
static_assert(std::size(FORDELER) + 1 == int(Slag::Antall));

static const Fordel* Finn(Slag s)
{
	for (const auto& f : FORDELER) if (f.slag == s) return &f;
	return nullptr;
}
bool Virker(Slag s) { const Fordel* f = Finn(s); return f && f->virker; }
std::string Tekst(const Kunnen& k, Slag s) { return std::string(Navn(s)) + " (" + std::to_string(Bonus(k, s)) + "%)"; }
const char* Navn(Slag s) { const Fordel* f = Finn(s); return f ? f->navn : ""; }

Slag Velg(Kunnen& k, Fag fag, const person::Person& p, uint32_t slump, bool bareVirker)
{
	if (fag <= Fag::Ingen || fag >= Fag::Antall) return Slag::Ingen;
	auto& rekken = k.valgt[int(fag)];
	const auto ledig = std::find(rekken.begin(), rekken.end(), Slag::Ingen);
	if (ledig == rekken.end() || p.ferdighet[int(fag)] < GRENSER[ledig-rekken.begin()]) return Slag::Ingen;
	const auto vekt = [&](const Fordel& f) {
		if (f.fag != fag || (bareVirker && !f.virker) || std::find(rekken.begin(), ledig, f.slag) != ledig) return 0;
		return VEKT + TREKK * f.side * std::clamp(p.trekk[int(f.akse)], -1, 1);
	};
	int sum = 0; for (const auto& f : FORDELER) sum += vekt(f);
	if (!sum) return Slag::Ingen;
	int lodd = int(slump % uint32_t(sum));
	for (const auto& f : FORDELER) if ((lodd -= vekt(f)) < 0) { *ledig = f.slag; return f.slag; }
	return Slag::Ingen;
}

int Bonus(const Kunnen& k, Slag s)
{
	const Fordel* f = Finn(s); if (!f) return 0;
	int igjen = MAKS_FAG;
	for (Slag valgt : k.valgt[int(f->fag)])
	{
		const Fordel* v = Finn(valgt); if (!v) break;
		const int n = std::min({v->prosent, MAKS_EN, igjen});
		if (valgt == s) return n;
		igjen -= n;
	}
	return 0;
}

void Skriv(std::ostream& o, const Kunnen& k)
{
	int n = 0; for (const auto& fag : k.valgt) for (Slag s : fag) n += s != Slag::Ingen;
	o << UTGAVE << ' ' << n << ' ';
	for (const auto& fag : k.valgt) for (Slag s : fag) if (s != Slag::Ingen) o << int(s) << ' ';
}

bool Les(std::istream& i, Kunnen& k)
{
	int utgave = 0, n = 0; Kunnen ny;
	if (!(i >> utgave) || utgave != UTGAVE || !(i >> n) || n < 0 || n > (person::FAG-1)*VALG) return false;
	for (int j = 0; j < n; ++j)
	{
		int nr = 0; if (!(i >> nr)) return false;
		const Fordel* f = Finn(Slag(nr)); if (!f) return false;
		auto& fag = ny.valgt[int(f->fag)];
		const auto ledig = std::find(fag.begin(), fag.end(), Slag::Ingen);
		if (ledig == fag.end() || std::find(fag.begin(), ledig, f->slag) != ledig) return false;
		*ledig = f->slag;
	}
	k = ny; return true;
}
}
