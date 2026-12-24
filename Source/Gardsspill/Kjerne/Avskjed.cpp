#include "Avskjed.h"
#include "Bygd.h"
#include <algorithm>
#include <utility>
#include <istream>
#include <ostream>

namespace gard
{
namespace avskjed
{
constexpr int UTGAVE = 1; constexpr size_t FLEST = 1 << 16; // så mange kan stå i en lagring

const En* Finn(const Tilstand& t, int flokk) { for (const En& e : t.liste) if (e.flokk == flokk) return &e; return nullptr; }
En* Finn(Tilstand& t, int flokk) { return const_cast<En*>(Finn(std::as_const(t), flokk)); }
bool Venter(const Tilstand& t) { return std::any_of(t.liste.begin(), t.liste.end(), [](const En& e) { return !e.gaatt; }); }
bool Skal(const Tilstand& t, int id) { return std::any_of(t.liste.begin(), t.liste.end(), [&](const En& e) { return !e.gaatt && std::binary_search(e.drar.begin(), e.drar.end(), id); }); }
double Dogn(double dogn, double gikk) { return dogn <= gikk ? 0.0 : (dogn - gikk) / (1.0 - gikk); }

static void Tall(std::ostream& o, const std::vector<int>& l) { o << l.size() << ' '; for (const int n : l) o << n << ' '; }
static bool Tall(std::istream& i, std::vector<int>& l)
{
	size_t n = 0; if (!(i >> n) || n > FLEST) return false;
	while (n--) { int id = -1; if (!(i >> id) || id < 0 || (!l.empty() && id <= l.back())) return false; l.push_back(id); }
	return true;
}
void Skriv(std::ostream& o, const Tilstand& t) { o << UTGAVE << ' ' << t.liste.size() << ' '; for (const En& e : t.liste) { o << e.flokk << ' ' << e.dag << ' ' << e.gaatt << ' '; Tall(o, e.drar); Tall(o, e.kom); } }
bool Les(std::istream& i, Tilstand& t)
{
	int utgave = 0; size_t n = 0; Tilstand ny; if (!(i >> utgave >> n) || utgave != UTGAVE || n > FLEST) return false;
	while (n--) { En e; int gaatt = -1; if (!(i >> e.flokk >> e.dag >> gaatt) || e.flokk < 1 || e.dag < 1 || gaatt < 0 || gaatt > 1 || Finn(ny, e.flokk) || !Tall(i, e.drar) || !Tall(i, e.kom)) return false; e.gaatt = gaatt != 0; ny.liste.push_back(std::move(e)); }
	t = std::move(ny); return true;
}
}

// ------------------------------------------------ koblet til bygda
using Hva = samling::Slag;

// De som slåss for bygda ute: i et angrep, eller sammen med en alliert
static bool Krig(const nabo::Verden& v, int flokk) { return std::any_of(v.flokker.begin(), v.flokker.end(), [&](const nabo::Flokk& f) { return f.id == flokk && f.fra == nabo::VI && !f.hjem && (f.aerend == nabo::Aerend::Angrep || f.aerend == nabo::Aerend::Vern); }); }
static void Med(std::vector<int>& l, int id) { if (const auto i = std::lower_bound(l.begin(), l.end(), id); i == l.end() || *i != id) l.insert(i, id); }
static int Tikket(Hva s) { return (samling::Regelen(s).til * NATT + 99) / 100; } // når på dagen den er over. Klokka runder av, så det regnes på tikket

// Spørres før noen går. Etter at tiden for avskjeden har begynt, eller når bygda er i kamp, går de med en gang
bool Bygd::TarFarvel(int flokk) const { return Krig(utland, flokk) && !strid.flokk && !Alle(Slag::Baal).empty() && Klokke() < samling::Regelen(Hva::Avreise).fra; }

// Kommer noen for denne? Familien og vennene gjør det. Den som er uvenn med hen, kan la være, også i familien
static bool Kommer(const Folk& f, const Folk& d)
{
	const auto k = f.person.kjente.find(d.id); const auto nivaa = k == f.person.kjente.end() ? person::Forhold::Bekjent : k->second.nivaa; if (nivaa <= person::Forhold::Uvenn) return false;
	const auto felles = [](int a, int b) { return a >= 0 && a == b; };
	return nivaa >= person::Forhold::Venn || f.partner == d.id || felles(f.mor, d.id) || felles(f.far, d.id) || felles(f.verge, d.id) || felles(d.mor, f.id) || felles(d.far, f.id) || felles(d.verge, f.id) || felles(f.mor, d.mor) || felles(f.far, d.far);
}

// Sist om morgenen, når det er klart hvem som drar og hvem som er kommet hjem. hjemme er alle som kom hjem fra krigen i dag, og farvel er dem som så dem dra
void Bygd::Avskjedsmorgen(const std::vector<int>& hjemme, const std::vector<int>& farvel)
{
	const auto baal = Alle(Slag::Baal); if (baal.empty()) { FoelgetGaar(); return; }
	const auto legg = [&](Hva slag, std::vector<int> hvem, const std::vector<int>& kjente)
	{
		std::erase_if(hvem, [&](int id) { return !Finn(id); }); if (hvem.empty()) return false; // de falne er alt begravet
		samling::Samling s; s.slag = slag; s.x = ting.at(baal[0]).x; s.y = ting.at(baal[0]).y; s.hvem = s.kommer = hvem; bool noen = false;
		for (const Folk& f : folk) if (!std::binary_search(hvem.begin(), hvem.end(), f.id) && !Sengeliggende(f) && (std::binary_search(kjente.begin(), kjente.end(), f.id) || std::any_of(hvem.begin(), hvem.end(), [&](int id) { return Kommer(f, *Finn(id)); }))) { Med(s.kommer, f.id); noen = true; }
		if (noen) samlinger.liste.push_back(std::move(s)); return noen;
	};
	std::vector<int> drar; for (const avskjed::En& e : avskjeder.liste) if (!e.gaatt) for (const int id : e.drar) Med(drar, id);
	if (!drar.empty() && !legg(Hva::Avreise, drar, {})) FoelgetGaar(); // ingen å ta farvel med
	legg(Hva::Hjemkomst, hjemme, farvel);
}

// Avskjeden er over. Nå går de, akkurat som andre som drar ut
void Bygd::FoelgetGaar()
{
	for (avskjed::En& e : avskjeder.liste) if (!e.gaatt)
	{
		e.gaatt = true; const auto ferd = std::find_if(ferder.begin(), ferder.end(), [&](const Ferd& q) { return q.flokk == e.flokk; }); if (ferd == ferder.end()) continue;
		for (const int id : e.drar) if (Finn(id)) Pakk(id, *ferd);
		for (nabo::Flokk& f : utland.flokker) if (f.id == e.flokk) { f.folk = std::min(f.folk, std::max(1, int(ferd->folk.size()))); f.vakter = std::min(f.vakter, f.folk); } // noen kan ha dødd mens de tok farvel
	}
}
void Bygd::Avskjedstikk() { if (avskjed::Venter(avskjeder) && (strid.flokk || tikk % DOGN >= Tikket(Hva::Avreise))) FoelgetGaar(); }

// Den første er framme ved bålet
void Bygd::Avskjedsnytt(const samling::Samling& s)
{
	std::vector<std::string> navn; for (const int id : s.hvem) if (const Folk* f = Finn(id)) navn.push_back(f->navn); if (navn.empty()) return;
	std::string ord; if (navn.size() > 3) ord = std::to_string(navn.size()) + " of us"; else for (size_t i = 0; i < navn.size(); ++i) ord += (!i ? "" : i + 1 == navn.size() ? " and " : ", ") + navn[i];
	Si(Hendelse::Nytt, s.slag == Hva::Avreise ? "People gather at the campfire to see off " + ord : "People gather at the campfire to welcome " + ord + " home", nullptr); hendelser.back().x = s.x; hendelser.back().y = s.y;
}
// Den som er med på avskjeden, blir husket til de kommer hjem
void Bygd::TokFarvel(int id) { for (avskjed::En& e : avskjeder.liste) if (!e.gaatt && !std::binary_search(e.drar.begin(), e.drar.end(), id)) Med(e.kom, id); }

// Hvor langt en flokk har gått, fra 0 til 1. Den som ventet til etter avskjeden, begynner ved bålet da
double Bygd::Gaatt(const nabo::Flokk& f, const nabo::Bygda& vi, double dogn) const
{
	const avskjed::En* e = f.fra == nabo::VI && !f.hjem ? avskjed::Finn(avskjeder, f.id) : nullptr; return nabo::Gaatt(f, vi, e && e->dag == vi.dag ? avskjed::Dogn(dogn, double(Tikket(Hva::Avreise)) / DOGN) : dogn);
}

bool Bygd::LesAvskjed(std::istream& i)
{
	if (!avskjed::Les(i, avskjeder)) return false;
	for (const avskjed::En& e : avskjeder.liste) if (e.dag > Dag() || (!e.gaatt && e.dag != Dag()) || std::none_of(ferder.begin(), ferder.end(), [&](const Ferd& q) { return q.flokk == e.flokk; })) return false;
	return true;
}
}
