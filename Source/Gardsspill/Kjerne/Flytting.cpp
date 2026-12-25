#include "Bygd.h"

#include <algorithm>
#include <optional>
#include <set>

// Kobler Innflytter til bygda og de andre byene. Om noen kommer i dag, er alt bestemt i NyMorgen. Her prøves det om det kan være en fra en by vi kjenner, og byen mister da den samme personen.
namespace gard
{
constexpr int VENNSKAP = person::VENN + 10; // så gode venner er de to når den ene kommer
bool Bygd::FlytterHit()
{
	if (!Deler || utland.byer.empty() || strid.flokk) return false;
	std::vector<innflytter::By> byer; const nabo::Bygda vi = Vi(); std::vector<nabo::Innbygger> bli; // de noen her har et forhold til, blir der de er, for reglene om krig og vennskap regner med det
	for (const auto& v : krigsfolk.venner) bli.push_back({v.til.fro, v.til.nr, 0, Biom::Skog});
	for (size_t n = 0; n < utland.byer.size(); ++n)
	{
		const nabo::By& b = utland.byer[n]; if (!b.lever) continue;
		innflytter::By q; q.nr = int(n); q.folk = b.Folk(); q.voksne = b.Voksne(); q.senger = b.hus * tall::SENGER; q.reise = nabo::Reise(utland, q.nr, nabo::VI, vi); q.tillit = b.tillit; q.hat = b.hat; q.kjenner = b.kjenner; q.alliert = b.alliert;
		q.venn = std::any_of(krigsfolk.venner.begin(), krigsfolk.venner.end(), [&](const krigsfolk::Venn& v) { return v.by == q.nr && (Finn(v.hvem) || Borte(v.hvem)); }); q.uvenn = utland.krav.by == q.nr || krigsfolk.krig.count(q.nr) || std::any_of(utland.flokker.begin(), utland.flokker.end(), [&](const nabo::Flokk& f) { return f.aerend == nabo::Aerend::Angrep && ((f.fra == q.nr && f.til == nabo::VI) || (f.fra == nabo::VI && f.til == q.nr)); });
		byer.push_back(q);
	}
	const bool noen = std::any_of(byer.begin(), byer.end(), [&](const innflytter::By& b) { return innflytter::Kan(innflyttere, b, Dag()); }); if (!noen) return false;
	const innflytter::Valg valg = innflytter::Velg(innflyttere, byer, int(folk.size()) + Ute(), Dag(), Kast()); const auto hvem = nabo::Flytt(utland, valg.by, Kast(), bli); if (!hvem) return false;
	const size_t foer = folk.size(); Flyktninger({*hvem}); if (folk.size() == foer) { nabo::FlyttTilbake(utland, valg.by, *hvem); return false; }
	std::set<int> her; for (const Folk* f : AlleFolk()) her.insert(f->id); std::erase_if(innflyttere.kom, [&](const auto& k) { return !her.count(k.first); });
	if (valg.grunn == innflytter::Hvorfor::Venn) // den vi kjenner der, blir boende. Hen som kommer, har møtt den samme av oss
	{
		const krigsfolk::Venn* w = nullptr; for (const krigsfolk::Venn& v : krigsfolk.venner) if (v.by == valg.by && (Finn(v.hvem) || Borte(v.hvem)) && (!w || v.tall > w->tall)) w = &v;
		if (w) for (Folk* p : AlleFolk()) if (p->id == w->hvem) { Folk& ny = folk.back(); person::Endre(p->person, ny.id, ny.navn, VENNSKAP, person::Aarsak::Ingen, Dag()); person::Endre(ny.person, p->id, p->navn, VENNSKAP, person::Aarsak::Ingen, Dag()); break; }
	}
	const Folk& f = folk.back(); const std::string by = utland.byer[size_t(valg.by)].navn; innflyttere.sist[valg.by] = Dag(); innflyttere.kom[f.id] = {valg.by, Dag(), valg.grunn, by};
	hendelser.back().tekst = innflytter::Tekst(f.navn, by, valg.grunn);
	const innflytter::Bagasje med = innflytter::Med(valg.grunn); int gods[nabo::GODS] = {}; const int n = gods[med.gods] = nabo::TaMed(utland, valg.by, nabo::Gods(med.gods), med.antall); if (n) { Motta(gods); hendelser.back().tekst += ". Brought " + std::to_string(n) + " " + nabo::Tekst(nabo::Gods(med.gods)); }
	return true; // Flyktninger har nettopp meldt at hen kom
}
}
