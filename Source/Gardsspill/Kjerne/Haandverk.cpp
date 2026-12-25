// Gruven og smien i bygda. Reglene for fjellet, verktøyet og smeden står i Smie.*; her får de folk, varer og vei fram.
// Alt gruvearbeiderne henter opp, føres i laget når de får det i hendene. Det smeden bruker, og veden til fakler og bjelker, føres i brukt.
#include "Bygd.h"
#include <algorithm>

namespace gard
{
static_assert(int(Jobb::Gruve) == int(person::Fag::Gruve) && int(Jobb::Skog) == int(person::Fag::Skogvokt) && int(Jobb::Smi) == int(person::Fag::Smi) && int(Jobb::Antall) == int(Jobb::Smi) + 3, "Faget må kjenne jobben");
static constexpr Vare VARENE[smie::STOFFER] = {STEIN, JERN, KULL, KRYSTALL};

bool Bygd::IHytte(const Folk& f) const { if (f.jobb == Jobb::Gruve || f.jobb == Jobb::Vakt || f.jobb == Jobb::Fiske) { const auto i = ting.find(f.hytte); return i != ting.end() && i->second.slag == Plassen(f.jobb)->slag; } /* disse kan også gjøres ute */ return Plassen(f.jobb) != nullptr; }
smie::Gruve& Bygd::Gruven(int id) { auto i = gruver.find(id); if (i == gruver.end()) i = gruver.emplace(id, smie::NyGruve(Kast())).first; return i->second; }

int Bygd::Onsker(const Ting& h, int v) const
{
	const Arbeidsplass* a = Plassen(h.slag); if (!a || (h.slag != Slag::Gruvehus && h.slag != Slag::Smie) || std::none_of(folk.begin(), folk.end(), [&](const Folk& f) { return f.hytte == h.id; })) return 0;
	if (h.slag == Slag::Smie) return v == JERN ? tall::SMIE_JERN : v == KULL ? tall::SMIE_KULL : v == VED ? tall::SMIE_VEDEN : 0;
	if (v != VED) return 0;
	const auto g = gruver.find(h.id); const smie::Neste n = g == gruver.end() ? smie::Neste{smie::Steg::Aapne, smie::VED_BJELKER, 0} : smie::Nest(g->second); return n.steg == smie::Steg::Tom ? 0 : std::max(n.ved, tall::GRUVE_VEDEN);
}

// ------------------------------------------------ gruven
// Alle hjelper til med å åpne et nytt nivå, og hva som mangler på det, står i Ting::arbeid. Å hakke gjør hver for seg. antall i planen er 0 når de åpner
bool Bygd::VelgGruve(Folk& f, const Ting& h)
{
	const smie::Neste n = smie::Nest(Gruven(h.id)); if (n.steg == smie::Steg::Tom) { f.grunn = Grunn::GruveTom; return false; }
	if (h.varer[VED] < n.ved) { if (Forsyn(f, h.id)) return true; f.grunn = Grunn::ManglerVed; return false; }
	Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Gruve; p.maal = h.id; p.rute = Naa(h); if (p.rute < 0 || Unngaas(f, h.id)) { f.grunn = Grunn::IngenHytte; return false; }
	if (n.steg == smie::Steg::Aapne) p.igjen = 4000; else { p.antall = smie::GIR_HAKK; p.igjen = f.kurv ? std::min(f.kurv, n.arbeid) : n.arbeid; }
	return Sett(f, p);
}

bool Bygd::OnskeGruve(int id, int stoff) { const auto i = ting.find(id); if (i == ting.end() || i->second.slag != Slag::Gruvehus || stoff < -1 || stoff >= smie::STOFFER) return false; Gruven(id).onske = stoff; return true; }

// ------------------------------------------------ smien
int Bygd::Jernet() const { int n = 0; for (const auto& [id, g] : gruver) if (g.dybde) n += g.jern; return n > 0 ? 1 : n < 0 ? -1 : 0; } // jernet fra alle gruvene ligger sammen på lageret
smie::Raad Bygd::Raadet(const Ting& s) const { return {s.varer[JERN], s.varer[KULL], s.varer[VED], Jernet()}; }

// Er flere smeder i arbeid, tar hver sin bestilling, og ingen regner med det de andre skal bruke. antall i planen er arbeidet den tar, så den kan kjennes igjen
bool Bygd::VelgSmi(Folk& f, const Ting& h)
{
	if (!h.varer[KULL] && Antall(KULL) && Forsyn(f, h.id)) return true; // med bare ved i ilden blir ingenting riktig godt
	const auto velg = [&]
	{
		smie::Raad r = Raadet(h); int andre = 0; for (const Folk& a : folk) andre += a.id != f.id && a.plan.gjor == Gjor::Arbeid && a.plan.maal == h.id;
		for (const smie::Bestilling& b : verksted.ko) if (const smie::Kost k = smie::Koster(verksted, b, r); k.nok) { if (!andre--) return smie::Arbeid(b); r.jern -= k.jern; r.kull -= k.kull; r.ved -= k.ved; }
		return 0;
	};
	int arbeid = velg(); smie::Bestilling mangler; const bool bestilt = !verksted.ko.empty(); bool noe = bestilt; if (noe) mangler = verksted.ko[0];
	if (!arbeid)
	{
		if (noe && Forsyn(f, h.id)) return true; // det som er bestilt, går foran, så da brukes ikke jernet til noe annet
		std::vector<smie::Arbeider> alle; for (const Folk& a : folk) if (!a.barn) alle.push_back({a.id, Faget(a.jobb)});
		for (const smie::Bestilling& b : smie::Forslag(verksted, alle)) { if (!noe) { noe = true; mangler = b; } const smie::Kost k = smie::Koster(verksted, b, Raadet(h)); if (k.nok && (!bestilt || !k.jern) && smie::Bestill(verksted, b) && (arbeid = velg())) break; }
	}
	if (!arbeid)
	{
		if (Forsyn(f, h.id)) return true;
		f.neste = tikk + 50; if (!noe) { f.grunn = Grunn::IngenBestilling; return false; }
		const smie::Kost k = smie::Koster(verksted, mangler, Raadet(h)); f.grunn = k.jern > h.varer[JERN] ? Grunn::ManglerJern : k.ved > h.varer[VED] ? Grunn::ManglerVed : !k.nok && !h.varer[KULL] ? Grunn::ManglerKull : Grunn::Opptatt; return false;
	}
	Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Smi; p.maal = h.id; p.rute = Naa(h); p.antall = arbeid; p.igjen = h.mengde == arbeid && h.arbeid > 0 ? std::min(h.arbeid, arbeid) : arbeid;
	if (p.rute < 0 || Unngaas(f, h.id)) { f.grunn = Grunn::IngenSmie; return false; }
	return Sett(f, p);
}

bool Bygd::Bestill(const smie::Bestilling& b)
{
	if (b.til >= 0) { const Folk* f = Finn(b.til); if (!f || f->barn) return false; }
	if (!smie::Bestill(verksted, b)) return false;
	return true;
}
bool Bygd::Avbestill(int nr) { if (nr < 0 || nr >= int(verksted.ko.size())) return false; verksted.ko.erase(verksted.ko.begin() + nr); return true; }
bool Bygd::GiRedskap(int redskap, int til) { const Folk* f = til < 0 ? nullptr : Finn(til); if (til >= 0 && (!f || f->barn)) return false; return smie::Gi(verksted, redskap, f ? til : -1, f ? f->navn : ""); }

// Et arbeid i en gruve eller en smie: ett tikk til er gjort
void Bygd::Haandverk(Folk& f, Ting& t, int fart)
{
	Plan& p = f.plan;
	if (t.slag == Slag::Gruvehus)
	{
		smie::Gruve& g = Gruven(t.id); const smie::Neste n = smie::Nest(g);
		if (n.steg != (p.antall ? smie::Steg::Hakk : smie::Steg::Aapne) || t.varer[VED] < n.ved) { p.begynt = false; Avbryt(f, false); return; } // de andre rakk det først
		if (n.steg == smie::Steg::Aapne) { if (t.arbeid <= 0) t.arbeid = n.arbeid; t.arbeid -= fart; if (t.arbeid > 0) { if (p.igjen <= 0) Avbryt(f, false); return; } t.arbeid = 0; }
		else if (p.igjen > 0) return;
		else f.kurv = 0;
		const smie::Funn u = smie::Ferdig(g, t.varer[VED], Kast()); t.varer[VED] -= u.ved; brukt[VED] += u.ved;
		if (u.antall) Faa(f, t.x, t.y, VARENE[int(u.stoff)], Mer(f, kunnen::Slag::MerMalm, u.antall));
		p.begynt = false; Avbryt(f, false); return;
	}
	if (p.igjen > 0) return;
	const smie::Raad r = Raadet(t); int nr = -1; for (int k = 0; k < 2 && nr < 0; ++k) for (size_t i = 0; i < verksted.ko.size() && nr < 0; ++i) if (const int a = smie::Arbeid(verksted.ko[i]); (k ? a < p.antall : a == p.antall) && smie::Koster(verksted, verksted.ko[i], r).nok) nr = int(i);
	p.begynt = false; if (nr < 0) { Avbryt(f, false); return; } // bestillingen er trukket tilbake
	smie::Utfall u = smie::Smi(verksted, {f.id, f.navn, f.person.ferdighet[int(person::Fag::Smi)], Bonus(f, kunnen::Slag::Kvalitet)}, nr, r, Dag(), Kast());
	if (u.brukt.kull && Sparer(f, kunnen::Slag::SparKull)) --u.brukt.kull;
	for (const auto& [v, n] : {std::pair{JERN, u.brukt.jern}, std::pair{KULL, u.brukt.kull}, std::pair{VED, u.brukt.ved}}) { t.varer[v] -= n; brukt[v] += n; }
	if (u.hendelse.slag == smie::Hendelse::Laget) { Verkstedet(u.hendelse); if (u.hendelse.b >= 0) GiRedskap(u.redskap, u.hendelse.b); }
	else if (u.hendelse.slag == smie::Hendelse::Sprakk) if (const smie::Bestilling& b = verksted.ko.front(); sprukket.insert({int(b.slag), b.til}).second) { Verkstedet(u.hendelse); hendelser.back().tekst = smie::Sprukket(verksted, b, Raadet(t), f.navn); } // bestillingen ligger først i køen igjen
	Avbryt(f, false);
}

// De som mangler verktøy til arbeidet sitt, får det beste som ligger ledig. Mesterstykkene deler bare spilleren ut
void Bygd::Utdeling()
{
	for (const Folk& f : folk)
	{
		const auto fag = Faget(f.jobb); if (f.barn || f.jobb == Jobb::Ingen || smie::Med(verksted, f.id, fag)) continue;
		const smie::Redskap* best = nullptr; for (const smie::Redskap& r : verksted.ting) if (r.eier < 0 && !r.mester && !r.Brukket() && smie::Til(r.slag, fag) && (!best || r.kvalitet > best->kvalitet)) best = &r;
		if (best) smie::Gi(verksted, best->id, f.id, f.navn);
	}
}

void Bygd::SmieMorgen()
{
	sprukket.clear();
	for (int id : Alle(Slag::Smie))
	{
		std::vector<smie::Smed> smeder; std::vector<int> ledig; Ting& t = ting.at(id); const bool stille = smie::Velg(verksted, Raadet(t)) < 0;
		for (const Folk& f : folk) if (f.hytte == id && f.jobb == Jobb::Smi) { smeder.push_back({f.id, f.navn, f.person.ferdighet[int(person::Fag::Smi)]}); if (stille) ledig.push_back(f.id); }
		if (smeder.empty()) continue;
		const int foer = t.varer[JERN]; const auto nytt = smie::NyDag(verksted, smeder, ledig, t.varer[JERN], Dag(), Kast()); brukt[JERN] += foer - t.varer[JERN];
		for (const smie::Hendelse& h : nytt) Verkstedet(h);
	}
	if (!Alle(Slag::Smie).empty() && smie::Slipedag(Dag())) for (const smie::Redskap& r : verksted.ting) if (r.eier >= 0 && r.sloev >= smie::SLOVT_ETTER / 4) smie::Bestill(verksted, {smie::Bestilling::Slip, r.slag, -1, r.id});
	if (!verksted.ting.empty()) Utdeling();
}

// borte er navnet til den som dro, for Arvet er b den som hadde det, og for Glemt er det a
void Bygd::Verkstedet(const smie::Hendelse& h, const std::string& borte)
{
	const Folk *a = Finn(h.a), *b = Finn(h.b); Meld(Hendelse::Verksted, a); Hendelse& n = hendelser.back(); n.hva = int(h.slag);
	n.tekst = smie::Tekst(h, verksted, !borte.empty() && h.slag == smie::Hendelse::Glemt ? borte : a ? a->navn : "Someone", !borte.empty() && h.slag == smie::Hendelse::Arvet ? borte : b ? b->navn : "");
}

// ------------------------------------------------ lagring
// Varene som kom med gruven, og hvor flink hver av dem er til å smi, ligger her. Da er resten av filen som før de fantes. Folk står i samme rekkefølge som i filen
constexpr Vare NYE[] = {JERN, KULL, KRYSTALL};
void Bygd::SkrivHaandverk(std::ostream& o) const
{
	for (const Vare v : NYE) o << laget[v] << ' ' << brukt[v] << ' ';
	const auto har = [](const Ting& t) { return std::any_of(std::begin(NYE), std::end(NYE), [&](Vare v) { return t.varer[v] != 0; }); };
	o << std::count_if(ting.begin(), ting.end(), [&](const auto& t) { return har(t.second); }) << ' '; for (const auto& [id, t] : ting) if (har(t)) { o << id << ' '; for (const Vare v : NYE) o << t.varer[v] << ' '; }
	const auto evner = [&](const std::vector<Folk>& l) { for (const Folk& f : l) o << f.evne[int(Jobb::Smi)] << ' '; }; evner(folk); for (const Ferd& f : ferder) evner(f.folk);
	o << gruver.size(); for (const auto& [id, g] : gruver) { o << ' ' << id; smie::Skriv(o, g); } smie::Skriv(o, verksted);
}
bool Bygd::LesHaandverk(std::istream& i)
{
	for (const Vare v : NYE) if (!(i >> laget[v] >> brukt[v]) || laget[v] < 0 || brukt[v] < 0) return false;
	size_t k = 0; if (!(i >> k) || k > ting.size()) return false;
	while (k--) { int id = 0; i >> id; const auto t = ting.find(id); if (!i || t == ting.end()) return false; for (const Vare v : NYE) if (!(i >> t->second.varer[v]) || t->second.varer[v] < 0) return false; }
	for (Folk* f : AlleFolk()) if (!(i >> f->evne[int(Jobb::Smi)])) return false;
	if (!(i >> k) || k > ting.size()) return false;
	while (k--) { int id = 0; i >> id; const auto t = ting.find(id); if (!i || t == ting.end() || t->second.slag != Slag::Gruvehus || gruver.count(id) || !smie::Les(i, gruver[id])) return false; }
	return smie::Les(i, verksted);
}
}
