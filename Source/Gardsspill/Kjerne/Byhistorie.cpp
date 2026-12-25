#include "Byhistorie.h"
#include <algorithm>
#include <set>

namespace gard::byhistorie
{
using person::Dodsfall; using person::Minne; using slekt::Blad; using slekt::Linje; using slekt::Skjebne; using nabo::Nyhet;

// Hvor viktig noe er når året har for mange hendelser, i samme rekkefølge som Slag
static const int Slagene[] = {100, 4, 5, 6, 5, 8, 100, 7, 3, 9, 4, 7, 9, 3, 7, 6, 6, 5}; static_assert(sizeof Slagene / sizeof *Slagene == size_t(Slag::Antall));
static const char* const DODE[] = {"died of old age", "died of hunger", "froze to death", "died of sickness", "died in an attack", "murdered", "died of thirst", "died of a snakebite", "fell to the wolves"}; static_assert(sizeof DODE / sizeof *DODE == size_t(Dodsfall::Antall));

static std::string Tallord(int n, bool stor) { static const char* const T[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten"}; std::string s = n >= 0 && n < 11 ? T[n] : std::to_string(n); if (stor && s[0] >= 'a') s[0] = char(s[0] - 'a' + 'A'); return s; }
static std::string Navnene(const std::vector<std::string>& n)
{
	const size_t vist = n.size() > size_t(NAVN) + 1 ? size_t(NAVN) : n.size(); std::string s; for (size_t i = 0; i < vist; ++i) s += (!i ? "" : i + 1 == n.size() ? " and " : ", ") + n[i];
	return n.size() > vist ? s + " and " + std::to_string(n.size() - vist) + " others" : s;
}

// Hendelser av samme slag i samme årstid blir én linje: "Astrid, Omar and Miles died of old age"
struct Samler
{
	struct Rad { Hendelse h; int vri = 0; std::vector<std::string> navn; std::string en, flere; }; const Bygd& b; int forste = 1; /* den første dagen i år 1 */ std::vector<Rad> rader;
	void Folk(Slag s, int vri, int dag, std::vector<int> hvem, std::vector<std::string> navn, const std::string& en, const std::string& flere)
	{
		const int aar = b.Aar(dag), tid = int(b.Tid(std::max(dag, forste))); for (Rad& r : rader) if (r.h.slag == s && r.vri == vri && r.h.tid == tid && b.Aar(r.h.dag) == aar && !r.flere.empty() && !flere.empty()) { r.navn.insert(r.navn.end(), navn.begin(), navn.end()); r.h.hvem.insert(r.h.hvem.end(), hvem.begin(), hvem.end()); return; }
		rader.push_back({{s, dag, tid, -1, "", std::move(hvem)}, vri, std::move(navn), en, flere});
	}
	void En(Slag s, int dag, std::string tekst, std::vector<int> hvem = {}) { Folk(s, 0, dag, std::move(hvem), {}, tekst, ""); }
	void Ferdig() { for (Rad& r : rader) r.h.tekst = r.navn.empty() ? r.en : Navnene(r.navn) + (r.navn.size() > 1 ? r.flere : r.en); }
};

static std::string By(const Bygd& b, int by) { return by >= 0 && by < int(b.utland.byer.size()) ? b.utland.byer[size_t(by)].navn : std::string("another town"); }

// ------------------------------------------------ kildene, én for hver
static void Fra(Samler& ut, const slekt::Bok& bok)
{
	std::vector<std::pair<int, const Blad*>> alle; for (const auto& [id, a] : bok.Alle()) alle.push_back({id, &a});
	std::vector<int> grunnla; for (const auto& [id, a] : alle) if (slekt::Grunnla(*a)) grunnla.push_back(id);
	if (!grunnla.empty()) { const int n = int(grunnla.size()); ut.En(Slag::Grunnlagt, 1, Tallord(n, true) + (n == 1 ? " stranger" : " strangers") + " woke in the forest", std::move(grunnla)); }
	std::stable_sort(alle.begin(), alle.end(), [](const auto& x, const auto& y) { return x.second->kom < y.second->kom; });
	for (const auto& [id, a] : alle) if (!slekt::Grunnla(*a)) { if (a->fodt == a->kom) ut.Folk(Slag::Fodt, 0, a->kom, {id}, {a->navn}, " was born", " were born"); else ut.Folk(Slag::Kom, 0, a->kom, {id}, {a->navn}, " moved in", " moved in"); }

	std::set<std::pair<int, int>> par; std::map<int, std::pair<int, const Linje*>> land; std::vector<std::pair<int, const Linje*>> linjer; for (const auto& [id, a] : alle) for (const Linje& l : a->liv) linjer.push_back({id, &l});
	std::stable_sort(linjer.begin(), linjer.end(), [](const auto& x, const auto& y) { return x.second->dag < y.second->dag; });
	for (const auto& [id, l] : linjer)
	{
		const Blad& a = *bok.Finn(id); switch (l->slag)
		{
		case Minne::Par: if (l->hvem < 0 || par.insert({std::min(id, l->hvem), std::max(id, l->hvem)}).second) ut.En(Slag::Par, l->dag, a.navn + " and " + l->navn + " fell in love", l->hvem < 0 ? std::vector<int>{id} : std::vector<int>{id, l->hvem}); break;
		case Minne::Mester: { std::string fag = slekt::Tekst(*l); for (char& c : fag) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a'); ut.Folk(Slag::Mester, l->tall, l->dag, {id}, {a.navn}, " " + fag, " " + fag); break; } // "Ned and Ada mastered fishing"
		case Minne::Dom: ut.En(Slag::Dom, l->dag, a.navn + " was found guilty, " + (l->tall == 0 ? "and forgiven" : l->tall == 1 ? "and had to make amends for " + l->navn : "and sent away"), {id}); break;
		case Linje::Land: if (land.insert({l->tall, {id, l}}).second) if (const std::string t = slekt::Tekst(*l); !t.empty()) ut.En(Slag::Land, l->dag, a.navn + " d" + t.substr(1), {id}); break; // bare den første som fant det
		default: break;
		}
	}
	std::stable_sort(alle.begin(), alle.end(), [](const auto& x, const auto& y) { return x.second->slutt < y.second->slutt; });
	for (const auto& [id, a] : alle)
	{
		if (a->skjebne == Skjebne::Dro) { const bool savnet = std::any_of(a->liv.begin(), a->liv.end(), [](const Linje& l) { return l.slag == Linje::Dro && l.tall > 0; }); if (savnet) ut.Folk(Slag::Savnet, 0, a->slutt, {id}, {a->navn}, " went missing", " went missing"); else ut.Folk(Slag::Dro, 0, a->slutt, {id}, {a->navn}, " moved away", " moved away"); }
		if (a->skjebne != Skjebne::Dod) continue;
		if (a->av == int(Dodsfall::Drap)) { ut.En(Slag::Drept, a->slutt, a->navn + " was murdered", {id}); continue; }
		const std::string t = std::string(" ") + (a->av < 0 || a->av >= int(Dodsfall::Antall) ? "died" : DODE[a->av]); ut.Folk(Slag::Dod, a->av, a->slutt, {id}, {a->navn}, t, t);
	}
}

// Hvem som døde, står på en egen linje, så det tas ut av nyheten: "Redgate raided the town and took 8 food. 1 house burned down"
static std::string Slaget(const std::string& ord)
{
	std::string s; for (size_t i = 0; i < ord.size();) { size_t j = ord.find(". ", i); if (j == std::string::npos) j = ord.size(); std::string del = ord.substr(i, j - i); if (del.ends_with('.')) del.pop_back(); if (s.empty() || (del.find(" died") == std::string::npos && del.find(" wounded") == std::string::npos)) s += (s.empty() ? "" : ". ") + del; i = j + 2; }
	return s;
}

static void Fra(Samler& ut, const Bygd& b, const stat::Bybok& bok) // nyhetene husker bare de siste, men boken husker når vi først hørte om en by
{
	std::set<int> funnet; for (const byskjerm::Linje& l : b.dagbok.linjer)
	{
		const std::string by = By(b, l.by); const auto Ta = [&](Slag s, std::string t) { ut.En(s, l.hendte > 0 ? l.hendte : l.dag, std::move(t)); ut.rader.back().h.by = l.by; };
		switch (l.slag)
		{
		case Nyhet::Funnet: if (funnet.insert(l.by).second) Ta(Slag::By, "We found " + by); break;
		case Nyhet::Angrepet: Ta(Slag::Angrep, Slaget(l.ord)); break; case Nyhet::Hjem: Ta(Slag::Uvennlig, l.ord); break;
		case Nyhet::Krever: Ta(Slag::Krav, by + " demanded goods from us"); break; case Nyhet::Fred: Ta(Slag::Vennlig, "We made peace with " + by); break;
		case Nyhet::Hjelper: case Nyhet::Skatt: Ta(Slag::Vennlig, l.ord); break; case Nyhet::Alliert: Ta(Slag::Vennlig, "We became allies with " + by); break;
		case Nyhet::Brutt: Ta(Slag::Uvennlig, "The alliance with " + by + " ended"); break; case Nyhet::Forlatt: Ta(Slag::Uvennlig, by + " was abandoned"); break;
		default: break;
		}
	}
	for (const auto& [by, n] : bok.Alle())
	{
		if (n.empty()) continue; const int dag = std::max(1, n.front().dag), aar = b.Aar(dag); if (std::any_of(ut.rader.begin(), ut.rader.end(), [&](const Samler::Rad& r) { return r.h.slag == Slag::By && r.en == "We found " + By(b, by) && b.Aar(r.h.dag) == aar; })) continue;
		ut.En(Slag::By, dag, "The first news of " + By(b, by));
	}
}

static void Fra(Samler& ut, const Bygd& b, const stat::Aarbok& bok, const slekt::Bok& folk)
{
	const auto& d = bok.Dager(); if (!d.empty() && d.front().dag <= 1) for (const auto& q : d) if (q.tall[stat::A_HUS] > 0) { ut.En(Slag::Bygd, q.dag, "The first building was finished"); break; }
	for (int aar = 1; aar <= b.Aar(); ++aar)
	{
		const stat::Dager v = stat::Aarstiden(b, aar, int(Aarstid::Vinter)); if (v.til >= b.Dag() || v.til < v.fra || v.til < 1) continue; // ikke over ennå
		int doede = 0; for (const auto& [id, a] : folk.Alle()) doede += a.skjebne == Skjebne::Dod && a.slutt >= v.fra && a.slutt <= v.til; const std::string hvem = doede ? "The town made it" : "Everyone made it";
		double sultne = 0, kalde = 0, alle = 0; bok.Tallet(stat::A_FOLK, v.til, v.til, alle); const double mange = std::max(MANGE_SULTNE, alle / 4.0); const bool kjent = bok.Tallet(stat::A_SULTNE, std::max(1, v.fra), v.til, sultne) && bok.Tallet(stat::A_KALDE, std::max(1, v.fra), v.til, kalde);
		if (kjent && sultne >= mange) ut.En(Slag::Vinter, v.til, hvem + " through a hungry winter"); else if (kjent && kalde >= mange) ut.En(Slag::Vinter, v.til, hvem + " through a cold winter"); else if (aar == 1) ut.En(Slag::Vinter, v.til, hvem + " through the first winter");
	}
}

// ------------------------------------------------ overskriften til et år: det første som passer, og som ikke er brukt i året før
static std::string Tittel(const Aar& a, const Bygd& b, const slekt::Bok& bok, const std::string& forrige)
{
	int by = -1, n[size_t(Slag::Antall)] = {}, av[size_t(Dodsfall::Antall)] = {}, doede = 0; const Hendelse* drept = nullptr; for (const Hendelse& h : a.hendt) { n[size_t(h.slag)] += std::max(1, int(h.hvem.size())); if (h.slag == Slag::Drept) drept = &h; if (h.slag == Slag::Angrep && by < 0) by = h.by; if (h.slag == Slag::Dod) for (int id : h.hvem) { ++doede; if (const Blad* q = bok.Finn(id); q && q->av >= 0 && q->av < int(Dodsfall::Antall)) ++av[q->av]; } }
	const auto N = [&](Slag s) { return n[size_t(s)]; }; std::vector<std::string> kan;
	if (N(Slag::Drept) == 1) kan.push_back("The murder of " + bok.Finn(drept->hvem[0])->navn);
	else if (N(Slag::Drept) > 1) kan.push_back("The year of the murders");
	if (av[int(Dodsfall::Angrep)]) kan.push_back(by < 0 ? "The attack" : "The attack from " + By(b, by)); if (av[int(Dodsfall::Ulver)]) kan.push_back("The year of the wolves"); if (av[int(Dodsfall::Sult)]) kan.push_back("The year of hunger"); if (av[int(Dodsfall::Kulde)]) kan.push_back("The deadly cold"); if (av[int(Dodsfall::Sykdom)] > 1) kan.push_back("The year of the fever");
	if (doede >= 3) kan.push_back("The year of goodbyes");
	if (a.aar == 1) kan.push_back(b.Aar() > 1 || b.Tid() == Aarstid::Vinter ? "The first winter" : "A new beginning");
	if (by >= 0) kan.push_back("The raid from " + By(b, by)); if (N(Slag::By)) kan.push_back("New neighbours");
	if (N(Slag::Fodt) >= 3) kan.push_back("The year of the children"); if (N(Slag::Kom) >= 3) kan.push_back("New faces"); if (N(Slag::Par) >= 4) kan.push_back("The year of love"); if (N(Slag::Mester)) kan.push_back("Skilled hands"); if (N(Slag::Land)) kan.push_back("Into the unknown"); if (N(Slag::Fodt)) kan.push_back("New life"); if (N(Slag::Par)) kan.push_back("Love is in the air");
	for (const std::string& s : kan) if (s != forrige) return s;
	return a.aar == b.Aar() ? "The story goes on" : a.hendt.empty() ? "A quiet year" : "Another year";
}

Historie Lag(const Bygd& b, const stat::Statistikk& s)
{
	Historie h; h.dager = b.Dag(); h.trinn = int(b.bytrinnet.trinn);
	{
		// det som mangler når byen ikke har noe, er hele kravet, så tallene står bare i Bytrinn.cpp
		const bytrinn::By alt = bytrinn::Neste(b.bytrinnet.trinn, {}), mangler = bytrinn::Neste(b.bytrinnet.trinn, b.TilTrinn()); const auto Rad = [&](const char* navn, int av, int igjen) { if (av > 0) h.neste.push_back({navn, av - igjen, av}); };
		Rad("People", alt.folk, mangler.folk); Rad("Beds", alt.senger, mangler.senger); Rad("Houses", alt.hus, mangler.hus); Rad("Days of food", alt.matdager, mangler.matdager); if (!h.neste.empty() && mangler == bytrinn::By{}) h.morgener = bytrinn::DAGER - b.bytrinnet.dager;
	}
	 Samler ut{b, stat::Aarstiden(b, 1, -1).fra, {}}; Fra(ut, s.bok); Fra(ut, b, s.bybok); Fra(ut, b, s.aarbok, s.bok); ut.Ferdig();
	for (int aar = 1; aar <= b.Aar(); ++aar) h.aar.push_back({aar, "", {}});
	for (Samler::Rad& r : ut.rader) h.aar[size_t(std::clamp(b.Aar(r.h.dag), 1, b.Aar()) - 1)].hendt.push_back(std::move(r.h));
	std::string forrige; for (Aar& a : h.aar)
	{
		std::stable_sort(a.hendt.begin(), a.hendt.end(), [](const Hendelse& x, const Hendelse& y) { return x.tid != y.tid ? x.tid < y.tid : (x.slag == Slag::By) != (y.slag == Slag::By) && x.dag > 1 && y.dag > 1 ? x.slag == Slag::By /* man hører om en by før den krever noe */ : x.dag != y.dag ? x.dag < y.dag : x.slag == Slag::Angrep && y.slag != Slag::Angrep; }); a.tittel = forrige = Tittel(a, b, s.bok, forrige);
		while (int(a.hendt.size()) > LINJER_I_AARET) a.hendt.erase(std::min_element(a.hendt.begin(), a.hendt.end(), [](const Hendelse& x, const Hendelse& y) { return Slagene[size_t(x.slag)] < Slagene[size_t(y.slag)]; }));
	}

	// det bygda er kjent for
	int grunnla = 0; std::vector<int> forste; std::vector<std::string> mestre; const Blad* drept = nullptr; std::set<int> land;
	for (const auto& [id, a] : s.bok.Alle())
	{
		if (slekt::Grunnla(a)) { ++grunnla; forste.push_back(id); } if (a.skjebne == Skjebne::Dod && a.av == int(Dodsfall::Drap) && (!drept || a.slutt >= drept->slutt)) drept = &a;
		bool mester = false; for (const Linje& l : a.liv) { mester |= l.slag == Minne::Mester; if (l.slag == Linje::Land) land.insert(l.tall); } if (mester && a.skjebne == Skjebne::Her) mestre.push_back(a.navn);
	}
	int slatt = 0; for (const byskjerm::Linje& l : b.dagbok.linjer) slatt += byskjerm::Vant(l);
	if (grunnla) h.kjent.push_back({Slag::Grunnlagt, "Founded by " + Tallord(grunnla, false) + (grunnla == 1 ? " stranger" : " strangers")});
	if (!mestre.empty()) h.kjent.push_back({Slag::Mester, mestre.size() == 1 ? "A master, " + mestre[0] : mestre.size() > 2 ? Tallord(int(mestre.size()), true) + " masters" : "Two masters, " + mestre[0] + " and " + mestre[1]});
	if (drept) h.kjent.push_back({Slag::Drept, "The murder of " + drept->navn});
	if (slatt) h.kjent.push_back({Slag::Angrep, slatt == 1 ? "Drove off a raid" : "Drove off " + Tallord(slatt, false) + " raids"});
	if (!land.empty()) h.kjent.push_back({Slag::Land, land.size() == 1 ? "Explored one new land" : "Explored " + Tallord(int(land.size()), false) + " new lands"});
	if (h.kjent.size() > size_t(KJENT)) h.kjent.resize(size_t(KJENT));

	// slektene som har minst to her. Byens skjold er satt sammen av skjoldene til de to første
	std::map<int, Familie> fam; for (const auto& [id, a] : s.bok.Alle()) if (a.skjebne == Skjebne::Her) { const int f = s.bok.Stamfar(id); Familie& q = fam[f]; q.stamfar = f; q.navn = s.bok.Finn(f)->navn; q.her.push_back(id); }
	for (auto& [id, f] : fam) if (f.her.size() > 1) { std::stable_sort(f.her.begin(), f.her.end(), [&](int x, int y) { return s.bok.Finn(x)->fodt < s.bok.Finn(y)->fodt; }); h.familier.push_back(std::move(f)); }
	std::stable_sort(h.familier.begin(), h.familier.end(), [](const Familie& x, const Familie& y) { return x.her.size() > y.her.size(); });
	if (forste.empty() && !s.bok.Alle().empty()) forste.push_back(s.bok.Alle().begin()->first);
	if (!forste.empty()) { h.vaapen = slekt::Vaapen(*s.bok.Finn(forste.front())); const slekt::Skjold to = slekt::Vaapen(*s.bok.Finn(forste[forste.size() > 1 ? 1 : 0])); h.vaapen.topp = true; if (to.farge[0] != h.vaapen.farge[0]) h.vaapen.farge[1] = to.farge[0]; if (to.tegn[0] != h.vaapen.tegn[0]) h.vaapen.tegn[1] = to.tegn[0]; }
	return h;
}
}
