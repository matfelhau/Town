#include "Bistand.h"
#include "Bygd.h"

#include <algorithm>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard
{
namespace bistand
{
using nabo::Aerend; using nabo::Flokk; using nabo::Nyhet; using nabo::Verden; using nabo::VI;

// ------------------------------------------------ teksten spilleren ser
// % er byen, og & er den som angriper den
static constexpr const char *SPOR = "% fears an attack from &, and asks us to come and help", *INGEN = "No one here wanted to go and help %. They trust us less now", *OPPTATT = "We could not help % while we are in danger ourselves. They understand";
static constexpr const char *HOLDT = "Our people are back from %. Together they drove off &", *TAPTE = "Our people are back from %. & was too strong and got in", *ROLIG = "Our people are back from %. The attack never came", *HOLDT_ALENE = "% drove off & without our help", *TAPTE_ALENE = "& raided %. No one from here was there to help";

static std::string Bytt(std::string t, char tegn, const std::string& ord) { const size_t p = t.find(tegn); if (p != std::string::npos) t.replace(p, 1, ord); return t; }
static const nabo::By& Byen(const Verden& v, int by) { return v.byer[size_t(by)]; }
static std::string Antall(int n, const char* en, const char* flere) { return std::to_string(n) + " " + (n == 1 ? en : flere); }

std::string Tekst(const Verden& v, const Nytt& n)
{
	const Bonn& b = n.b; const std::string by = Byen(v, b.by).navn, mot = v.vet[size_t(b.mot)].dag < 0 ? "a town we do not know" : Byen(v, b.mot).navn; const auto sett = [&](const char* t) { std::string s = t; if (s[0] == '&') s = Bytt(s, '&', mot); s = Bytt(Bytt(s, '%', by), '&', mot); if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 'a' + 'A'); return s; };
	const std::string brent = b.brent ? ". " + Antall(b.brent, "house", "houses") + " there burned down" : "";
	switch (n.slag)
	{
	case Nytt::Spor: return sett(SPOR);
	case Nytt::Ingen: return sett(INGEN);
	case Nytt::Opptatt: return sett(OPPTATT);
	case Nytt::Gikk: { std::string s; for (size_t i = 0; i < n.navn.size(); ++i) s += (i ? i + 1 == n.navn.size() ? " and " : ", " : "") + n.navn[i]; return s + " left to help " + by + " against " + mot; }
	case Nytt::Hjemme: if (!b.slaatt) return sett(ROLIG);
		return sett(b.holdt ? HOLDT : TAPTE) + brent + ". " + (b.doede + b.skadde == 0 ? "None of ours were hurt" : (b.doede ? std::to_string(b.doede) + " of ours died" : std::string()) + (b.doede && b.skadde ? " and " : "") + (b.skadde ? std::to_string(b.skadde) + (b.doede ? "" : " of ours") + (b.skadde == 1 ? " was wounded" : " were wounded") : std::string()));
	default: return sett(b.holdt ? HOLDT_ALENE : TAPTE_ALENE) + brent;
	}
}
Nyhet::Slag Slaget(const Nytt& n) { return n.slag == Nytt::Spor ? Nyhet::Spor : n.slag == Nytt::Gikk || n.slag == Nytt::Hjemme ? Nyhet::Alliert : n.slag == Nytt::Ingen ? Nyhet::Brutt : Nyhet::Krig; }

// ------------------------------------------------ hvem som spør
const Bonn* Ventende(const Bok& b) { for (const Bonn& q : b.l) if (q.svar == Svaret::Venter) return &q; return nullptr; }
static Bonn* Ventende(Bok& b) { for (Bonn& q : b.l) if (q.svar == Svaret::Venter) return &q; return nullptr; }
const Bonn* Flokken(const Bok& b, int flokk) { for (const Bonn& q : b.l) if (flokk >= 0 && q.flokk == flokk) return &q; return nullptr; }
int Neiene(const Bok& b, int by, int dag) { return int(std::count_if(b.nei.begin(), b.nei.end(), [&](const Nei& n) { return n.by == by && dag - n.dag < HUSKES; })); }
bool Truet(const Verden& v) { return v.krav.by >= 0 || std::any_of(v.flokker.begin(), v.flokker.end(), [](const Flokk& f) { return f.til == VI && f.aerend == Aerend::Angrep && !f.hjem && (f.sett || f.slaass); }); }

// Samme verden og samme dag gir samme svar
static int Terning(uint32_t fro, int by, int dag) { uint32_t h = fro ^ uint32_t(by + 1) * 2654435761u ^ uint32_t(dag) * 40503u ^ 0x48454C50u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16; return int(h % 100u); }
static int Venn(const Verden& v, int a, int b) { const auto i = v.vennskap.find({std::min(a, b), std::max(a, b)}); return i == v.vennskap.end() ? 0 : i->second; }

// Naboen de er mest redd for. -1 når ingen er farlig
static int Farligst(const Verden& v, int by)
{
	const nabo::By& b = Byen(v, by); int ut = -1; for (const int i : b.naboer)
	{
		const nabo::By& q = Byen(v, i); if (!q.lever || q.syk || q.alliert || v.vet[size_t(i)].dag < 0 || q.Voksne() < 6 || q.Krigere() * 2 < b.Voksne()) continue;
		if (const int n = Venn(v, i, by); (n <= nabo::UVENN || (n < nabo::VENN && q.stridslyst > allianse::KRIGERSK)) && (ut < 0 || n < Venn(v, ut, by))) ut = i;
	}
	return ut;
}

std::vector<Nytt> NyMorgen(Bok& b, const allianse::Allianser& a, Verden& v, const nabo::Bygda& vi)
{
	std::vector<Nytt> ut; std::erase_if(b.nei, [&](const Nei& n) { return vi.dag - n.dag >= HUSKES; });
	// angriperne går når de må for å være framme den dagen løperen fortalte om
	for (Bonn& q : b.l) if (!q.dratt && vi.dag >= q.angrep - nabo::Reise(v, q.mot, q.by, vi)) { q.dratt = true; nabo::SendMot(v, vi, q.mot, q.by); }
	// det som hendte uten oss, får bygda vite av noen som har vært der etterpå. Flokken som gikk, forteller selv, se Hjemme
	std::erase_if(b.l, [&](const Bonn& q)
	{
		if (q.svar == Svaret::Venter || q.flokk >= 0) return false; const int dag = v.vet[size_t(q.by)].dag;
		if (q.slaatt && dag >= q.slagdag) { Nytt n; n.slag = Nytt::Hort; n.b = q; n.dag = q.slagdag; ut.push_back(n); std::erase_if(v.rykter, [&](const Nyhet& r) { return r.slag == Nyhet::Krig && r.by == q.mot && r.annen == q.by && r.dag == q.slagdag; }); return true; } // den samme nyheten skal ikke komme to ganger
		return (!q.slaatt && dag > q.angrep) || vi.dag - q.dag > GLEMT;
	});
	if (Ventende(b) || vi.tid == 3 || vi.voksne < MINST || Truet(v)) return ut;
	for (const auto& [by, pakt] : a.pakter)
	{
		if (!allianse::Gjelder(a, by) || !Byen(v, by).lever || std::any_of(b.l.begin(), b.l.end(), [&, by = by](const Bonn& q) { return q.by == by; })) continue;
		if (const auto i = b.spurt.find(by); (i != b.spurt.end() && vi.dag - i->second < HVILER) || vi.dag - pakt.siden < VENTER || Terning(v.fro, by, vi.dag) >= SJANSE) continue;
		const int vei = nabo::Reise(v, VI, by, vi), mot = vei > LANGT ? -1 : Farligst(v, by); if (mot < 0) continue;
		Bonn q; q.by = by; q.mot = mot; q.dag = vi.dag; q.frist = vi.dag + VENTER; q.angrep = q.frist + 1 + vei + Terning(v.fro, by, vi.dag + 1) % 2; b.l.push_back(q); b.spurt[by] = vi.dag; // de som går siste dagen, rekker det
		Nytt n; n.b = q; n.dag = vi.dag; ut.push_back(n); break;
	}
	return ut;
}

// ------------------------------------------------ svaret, og det som hendte
void Gikk(Bok& b, int flokk) { if (Bonn* q = Ventende(b)) { q->svar = Svaret::Ja; q->flokk = flokk; } }
std::vector<allianse::Nytt> Sviktet(Bok& b, allianse::Allianser& a, Verden& v, int dag, Svaret hvorfor)
{
	std::vector<allianse::Nytt> ut; Bonn* q = Ventende(b); if (!q) return ut;
	q->svar = hvorfor; if (hvorfor != Svaret::Nei) return ut;
	const int by = q->by; b.nei.push_back({by, dag}); nabo::Mistet(v, by, SKUFFET); if (Neiene(b, by, dag) >= NEI && allianse::Gjelder(a, by)) { ut.push_back(allianse::Sviktet(a, v, by, dag)); std::erase_if(b.nei, [&](const Nei& n) { return n.by == by; }); }
	return ut;
}
void Slaget(Bok& b, const Nyhet& n) { for (Bonn& q : b.l) if (!q.slaatt && (n.flokk >= 0 ? q.flokk == n.flokk : q.flokk < 0 && q.by == n.annen && q.mot == n.by)) { q.slaatt = true; q.mot = n.by; q.slagdag = n.dag; q.holdt = !n.vant; q.doede = n.doede; q.skadde = n.skadde; q.brent = n.brent; return; } }
Nytt Hjemme(Bok& b, int flokk, int dag) { Nytt n; n.slag = Nytt::Hjemme; n.dag = dag; for (size_t i = 0; i < b.l.size(); ++i) if (flokk >= 0 && b.l[i].flokk == flokk) { n.b = b.l[i]; b.l.erase(b.l.begin() + long(i)); break; } return n; }

// ------------------------------------------------ lagring
void Skriv(std::ostream& o, const Bok& b)
{
	o << b.l.size() << ' '; for (const Bonn& q : b.l) o << q.by << ' ' << q.mot << ' ' << q.dag << ' ' << q.frist << ' ' << q.angrep << ' ' << int(q.svar) << ' ' << q.flokk << ' ' << q.dratt << ' ' << q.slaatt << ' ' << q.slagdag << ' ' << q.doede << ' ' << q.skadde << ' ' << q.brent << ' ' << q.holdt << ' ';
	o << b.spurt.size() << ' '; for (const auto& [by, dag] : b.spurt) o << by << ' ' << dag << ' '; o << b.nei.size() << ' '; for (const Nei& n : b.nei) o << n.by << ' ' << n.dag << ' ';
}
bool Les(std::istream& i, Bok& ut, int byer)
{
	Bok b; int n = 0, venter = 0; const auto by = [&](int q) { return q >= 0 && q < byer; }; const auto antall = [&](int mest) { i >> n; return i && n >= 0 && n <= mest; };
	if (!antall(byer * 2)) return false;
	for (int k = n; k > 0; --k) { Bonn q; int s = 0; i >> q.by >> q.mot >> q.dag >> q.frist >> q.angrep >> s >> q.flokk >> q.dratt >> q.slaatt >> q.slagdag >> q.doede >> q.skadde >> q.brent >> q.holdt; if (!i || !by(q.by) || !by(q.mot) || q.by == q.mot || s < 0 || s >= int(Svaret::Antall) || q.flokk < -1 || q.doede < 0 || q.skadde < 0 || q.brent < 0) return false; q.svar = Svaret(s); venter += q.svar == Svaret::Venter; b.l.push_back(q); }
	if (venter > 1 || !antall(byer)) return false;
	for (int k = n; k > 0; --k) { int q = 0, dag = 0; i >> q >> dag; if (!i || !by(q) || !b.spurt.emplace(q, dag).second) return false; }
	if (!antall(10000)) return false;
	for (int k = n; k > 0; --k) { Nei q; i >> q.by >> q.dag; if (!i || !by(q.by)) return false; b.nei.push_back(q); }
	ut = std::move(b); return true;
}
}

// ------------------------------------------------ koblet til bygda
void Bygd::Fortell(const bistand::Nytt& n) { byskjerm::Linje l; l.dag = Dag(); l.hendte = n.dag; l.by = n.b.by; l.slag = bistand::Slaget(n); l.ord = bistand::Tekst(utland, n); dagbok.Legg(l); bynytt.push_back(l); }

bool Bygd::KanHjelpe(const Folk& f) const { return !f.barn && !f.gammel && !Sengeliggende(f) && sykdom::Trinnet(f.syk) == sykdom::Trinn::Frisk; }

// De som går hvis det blir avgjort nå: de som vil mest først, høyst én av foreldrene til et barn, og aldri flere enn halvparten
std::vector<int> Bygd::Hjelperne(int by) const
{
	std::vector<int> ut; if (bistand::Truet(utland) || strid.flokk) return ut;
	const int voksne = int(std::count_if(folk.begin(), folk.end(), [](const Folk& f) { return !f.barn && !f.gammel; })); ut = Frivillige(Stemmer(avgjorelse::Slag::Bistand, by), std::min({bistand::MEST, voksne / 2, voksne - tall::MINST_FOLK})); if (int(ut.size()) < bistand::MINST_TO) ut.clear(); return ut;
}
// De som sa ja og kan gå, de som vil mest først. Den som er alene med et barn, blir hjemme
std::vector<int> Bygd::Frivillige(avgjorelse::Utfall u, int mest) const
{
	std::vector<int> ut; std::stable_sort(u.svar.begin(), u.svar.end(), [](const auto& a, const auto& b) { return a.poeng > b.poeng; });
	for (const avgjorelse::Svar& s : u.svar) if (s.valg == 1 && int(ut.size()) < mest)
	{
		const Folk& f = *std::find_if(folk.begin(), folk.end(), [&](const Folk& q) { return q.id == s.id; }); if (!KanHjelpe(f)) continue; bool barn = false; for (const Folk& q : folk) barn |= q.barn && (q.mor == f.id || q.far == f.id || q.verge == f.id);
		const bool andre = f.partner >= 0 && std::any_of(folk.begin(), folk.end(), [&](const Folk& q) { return q.id == f.partner; }) && std::find(ut.begin(), ut.end(), f.partner) == ut.end(); if (!barn || andre) ut.push_back(s.id); // den som er alene med et barn, blir hjemme
	}
	return ut;
}

// Hver morgen, etter alliansene. Når fristen er ute, går de som vil. Spilleren trenger ikke å gjøre noe
void Bygd::Bistandsmorgen()
{
	if (const bistand::Bonn* q = bistand::Ventende(std::as_const(bistandsbok)); q && Dag() > q->frist)
	{
		bistand::Nytt n; n.b = *q; n.dag = Dag(); const int by = q->by; const bool over = !utland.byer[size_t(by)].lever || !allianse::Gjelder(allianser, by) /* da er det ingen å svare */, truet = over || bistand::Truet(utland) || strid.flokk; const std::vector<int> hvem = truet ? std::vector<int>() : Hjelperne(by);
		for (const int id : hvem) n.navn.push_back(Finn(id)->navn);
		if (const int flokk = hvem.empty() ? -1 : nabo::SendBistand(utland, Vi(), by, int(hvem.size())); flokk >= 0) { SendUt(flokk, int(hvem.size()), hvem); bistand::Gikk(bistandsbok, flokk); n.slag = bistand::Nytt::Gikk; Fortell(n); }
		else { n.slag = truet ? bistand::Nytt::Opptatt : bistand::Nytt::Ingen; const auto slutt = bistand::Sviktet(bistandsbok, allianser, utland, Dag(), truet ? bistand::Svaret::Truet : bistand::Svaret::Nei); if (!over) Fortell(n); for (const allianse::Nytt& s : slutt) Fortell(s); }
	}
	for (const bistand::Nytt& n : bistand::NyMorgen(bistandsbok, allianser, utland, Vi())) Fortell(n);
}

// De som gikk for å hjelpe, er hjemme. Nå får bygda vite hvem som falt. hvem er alle som gikk, og de finnes alle i folk
void Bygd::FraBistand(const std::vector<int>& hvem, int flokk, int doede)
{
	const bistand::Nytt n = bistand::Hjemme(bistandsbok, flokk, Dag()); if (n.b.by < 0) return;
	Fortell(n); if (!n.b.slaatt) return;
	const int mot = n.b.mot; const std::string& navn = utland.byer[size_t(mot)].navn; std::vector<int> igjen = hvem, falt; std::vector<krigsfolk::Opplevd> opplevd; std::vector<hevn::Tap> tap; std::vector<minner::Vitne> der;
	const auto trekk = [&] { const size_t i = size_t(Kast() % uint32_t(igjen.size())); const int id = igjen[i]; igjen.erase(igjen.begin() + long(i)); return id; };
	while (int(falt.size()) < doede && !igjen.empty()) falt.push_back(trekk());
	std::vector<int> saaret; for (int i = 0; i < n.b.skadde && !igjen.empty(); ++i) { const int id = trekk(); saaret.push_back(id); Folk& f = *Finn(id); const int var = f.person.helse; f.person.helse = std::min(var, std::max(person::KRITISK, var - bistand::SAARSKADE)); Saare(f, var - f.person.helse); }
	for (const int id : hvem) if (std::find(falt.begin(), falt.end(), id) == falt.end()) { const bool s = std::find(saaret.begin(), saaret.end(), id) != saaret.end(); krigsfolk::Opplevd o; o.hvem = id; o.saaret = s; opplevd.push_back(o); der.push_back({id, s ? minner::Kilde::Rammet : minner::Kilde::Saa, s ? minner::Naer::Selv : minner::Naer::Andre, false}); smie::Kjempet(verksted, id); }
	auto alle = Krigerne(); for (const int id : falt) { const Folk& f = *Finn(id); tap.push_back({id, f.navn, f.barn, f.gammel, {}, ""}); krigsfolk::Falt(krigsfolk, -1, id, f.navn, mot, Dag()); }
	Fortell(hevn::EtterSlag(hevner, alle, tap, mot, Dag())); Fortell(krigsfolk::EtterSlag(krigsfolk, alle, opplevd, falt, mot, Dag())); HuskTap(mot, navn, der, tap);
	for (const int id : falt) Gravlegg(Bort(id, person::Dodsfall::Angrep));
	Verger();
}

// Det siden på skjermen viser. Bare det bygda vet
byskjerm::Hjelpside Bygd::Hjelpen(int by) const
{
	byskjerm::Hjelpside p; const bistand::Bonn* q = bistand::Ventende(bistandsbok); if (!q || q->by != by) return p;
	p.venter = true; p.mot = utland.byer[size_t(q->mot)].navn; p.angrep = std::max(0, q->angrep - Dag()); p.frist = std::max(0, q->frist - Dag()); p.truet = bistand::Truet(utland); p.siste = bistand::Neiene(bistandsbok, by, Dag()) + 1 >= bistand::NEI; p.koster = bistand::SKUFFET; p.reise = nabo::Reise(utland, nabo::VI, by, Vi());
	const std::vector<int> gaar = Hjelperne(by); const avgjorelse::Utfall u = Stemmer(avgjorelse::Slag::Bistand, by); p.ja = u.stemmer[1]; p.nei = u.stemmer[0]; const avgjorelse::Spm om = Om(avgjorelse::Slag::Bistand, by);
	for (const int id : gaar) for (const Folk& f : folk) if (f.id == id) p.gaar.push_back(f.navn);
	for (const avgjorelse::Svar& s : u.svar) for (const Folk& f : folk) if (f.id == s.id) p.stemmer.push_back({f.navn, s.valg == 1, s.poeng, tegn::Hvorfor(tegnbok, s, om)});
	std::stable_sort(p.stemmer.begin(), p.stemmer.end(), [](const auto& a, const auto& b) { return a.ja != b.ja ? !a.ja : a.poeng > b.poeng; }); return p; // de som er imot først, som på siden om alliansen
}
saker::Bonn Bygd::Bistandssak() const { saker::Bonn s; if (const bistand::Bonn* q = bistand::Ventende(bistandsbok)) { s.by = q->by; s.frist = q->frist; s.vil = int(Hjelperne(q->by).size()); } return s; }
}
