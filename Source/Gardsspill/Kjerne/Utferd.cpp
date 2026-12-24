// Sjeldne steder i bygda: den som utforsker, får øye på dem, går bort og tar med seg det som er der. Selve stedene følger av landet, se Steder.h.
// - Et sted blir en ting på kartet først når noen ser det. Da kan ingen gå gjennom det, bygge der eller plante der.
// - Landet kan være laget før stedene kom i spillet. Er det ikke plass, finnes ikke stedet likevel.
#include "Bygd.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

namespace gard
{
static const int UENDELIG = 1 << 29;
constexpr int VEKK = 32;                // tikk mellom hver gang det ses etter steder rundt folk. De vekkes så langt unna at ingen rekker å gå forbi
constexpr int LYSNING = 4;              // rader foran et sted uten trær og stein, for et tre er nesten fire rader høyt
constexpr int ARBEID_LETE = 4500;       // å gå over et sjeldent sted, tre ganger så lenge som å se seg om

static const char* Retning(int dx, int dy) { const int a = std::abs(dx), b = std::abs(dy); return 2 * a < b ? dy < 0 ? "north" : "south" : 2 * b < a ? dx < 0 ? "west" : "east" : dy < 0 ? dx < 0 ? "north-west" : "north-east" : dx < 0 ? "south-west" : "south-east"; }

// Om stedet får plass i verden, med en rute rundt. Kanten av verden kan skjære gjennom et sted
static bool Innenfor(const steder::Sted& s, int ramme, int rammeH) { int b, h; steder::Storrelse(s.slag, b, h); const int x = s.x + (ramme / 2 - 1) * FELTB, y = s.y + (rammeH / 2 - 1) * FELTH; return x > 0 && y > 0 && x + b < ramme * FELTB && y + h < rammeH * FELTH; }

// travelt: det er alt laget land i dette tikket, så det tunge får vente til neste
void Bygd::Stedene(bool travelt)
{
	const int ox = (ramme / 2 - 1) * FELTB, oy = (rammeH / 2 - 1) * FELTH; // stedene ligger i startkartets egne tall
	if (tikk % VEKK == 0) for (const Folk& f : folk) steder.Vekk(f.x - ox, f.y - oy);
	// den første som utforsker, har med et gammelt kart, så det alltid finnes et mål der ute
	if (tikk % VEKK == 0 && steder.leter.empty() && std::none_of(steder.poster.begin(), steder.poster.end(), [](const auto& p) { return p.second.Kjent(); })) for (const Folk& f : folk) if (f.jobb == Jobb::Utforsk) { steder.Let(f.x - ox, f.y - oy); break; }
	if (!travelt) steder.Steg(*startkart, Dag());
	for (const auto& n : std::exchange(steder.nyheter, {}))
	{
		Folk* f = Finn(n.folk); const auto p = steder.poster.find(n.sted);
		if (n.slag == steder::Nyhet::FullBok) { Meld(Hendelse::Bok, f); hendelser.back().biom = int(n.biom); }
		if (p == steder.poster.end() || (n.slag != steder::Nyhet::Sett && n.slag != steder::Nyhet::Rykte)) continue; // det som ble funnet, meldes av Undersok
		if (n.slag == steder::Nyhet::Rykte && !Innenfor(p->second.sted, ramme, rammeH)) { steder.Finnes(n.sted, false); continue; } // utenfor verdens kant. Da vises et annet sted på kartet neste gang
		const auto& s = p->second.sted; int x = 0, y = 0; if (!Alle(Slag::Baal).empty()) { const Ting& b = ting.at(Alle(Slag::Baal)[0]); x = b.x; y = b.y; }
		Meld(n.slag == steder::Nyhet::Sett ? Hendelse::Sted : Hendelse::Kart, f); Hendelse& h = hendelser.back(); h.sted = int(s.slag); if (h.slag == Hendelse::Kart) h.funn = Retning(s.x + ox - x, s.y + oy - y); else { h.x = s.x + ox; h.y = s.y + oy; }
	}
}

// Store ting synes over trærne på langt hold. Da blir landet rett rundt kjent, og en utforsker uten annet mål går dit
void Bygd::SeSteder(Folk& f)
{
	const size_t foer = steder.nyheter.size(); steder.Se(f.x - (ramme / 2 - 1) * FELTB, f.y - (rammeH / 2 - 1) * FELTH, tall::SYN, Dag(), f.id);
	std::vector<int> nye; for (size_t i = foer; i < steder.nyheter.size(); ++i) if (steder.nyheter[i].slag == steder::Nyhet::Sett) nye.push_back(steder.nyheter[i].sted);
	for (const int nr : nye)
	{
		const bool finnes = SettSted(nr); steder.Finnes(nr, finnes); if (!finnes) continue;
		const Ting t = ting.at(nesteId - 1); Avdekk(t.x + t.b / 2, t.y + t.h / 2, std::max(t.b, t.h) / 2 + 3, &f);
		if (f.jobb == Jobb::Utforsk && !f.gaaDit) { f.gaaDit = true; f.ox = t.x; f.oy = t.y + t.h - 1; }
	}
}

// Setter stedet på kartet i en lysning uten trær og stein, så det synes og går an å gå rundt. false når det ikke er plass, eller når det ville stengt en vei
bool Bygd::SettSted(int nr)
{
	const auto& s = steder.poster.at(nr).sted; Ting t; t.slag = Slag::Sted; t.mengde = nr; steder::Storrelse(s.slag, t.b, t.h); t.x = s.x + (ramme / 2 - 1) * FELTB; t.y = s.y + (rammeH / 2 - 1) * FELTH;
	if (!Innenfor(s, ramme, rammeH) || Byen(t.x - 1, t.y - 1, t.b + 2, t.h + 2) >= 0 /* der bor det folk */) return false;
	LagLand(t.x / FELTB, t.y / FELTH); // hele stedet og ringen rundt ligger i ett felt
	std::vector<int> bort, rundt; // ringen rundt, i rekkefølge
	for (int x = t.x - 1; x < t.x + t.b; ++x) rundt.push_back((t.y - 1) * B + x);
	for (int y = t.y - 1; y < t.y + t.h; ++y) rundt.push_back(y * B + t.x + t.b);
	for (int x = t.x + t.b; x >= t.x; --x) rundt.push_back((t.y + t.h) * B + x);
	for (int y = t.y + t.h; y >= t.y; --y) rundt.push_back(y * B + t.x - 1);
	const auto skog = [&](int r) { const Ting* q = Paa(r % B, r / B); return q && (q->slag == Slag::Tre || q->slag == Slag::Berg || q->slag == Slag::Spire || q->slag == Slag::Plante); };
	for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) { const int r = y * B + x; if (vann[r] || vad[r]) return false; if (oppslag[r] && !skog(r)) return false; }
	int hull = 0; bool foran = false; // går det an å gå rundt, blir ingen stengt ute
	for (size_t i = 0; i < rundt.size(); ++i)
	{
		const auto aapen = [&](int r) { const Ting* q = Paa(r % B, r / B); return !vann[r] && (!q || !Hindrer(q->slag) || skog(r)); }; const int r = rundt[i];
		hull += !aapen(r) && aapen(rundt[(i + 1) % rundt.size()]); foran |= aapen(r) && r / B == t.y + t.h && r % B >= t.x && r % B < t.x + t.b;
	}
	if (hull > 1 || !foran) return false;
	for (int y = t.y - 1; y < std::min(t.y + t.h + LYSNING, rammeH * FELTH); ++y) for (int x = std::max(0, t.x - 2); x < std::min(t.x + t.b + 2, ramme * FELTB); ++x) if (const int r = y * B + x; skog(r)) bort.push_back(oppslag[r]);
	for (const int id : bort) TaBort(id);
	SettInn(t); return true;
}

// En utforsker uten eget mål går dit et rykte sier. Høyst én, så de andre leter andre steder
void Bygd::VelgRykte(Folk& f)
{
	if (f.gaaDit) return;
	int bd = UENDELIG; for (const auto& [nr, p] : steder.poster) if (p.rykte >= 0 && p.sett < 0)
	{
		const int x = p.sted.x + (ramme / 2 - 1) * FELTB, y = p.sted.y + (rammeH / 2 - 1) * FELTH, d = std::max(std::abs(x - f.x), std::abs(y - f.y));
		if (d < bd && std::none_of(folk.begin(), folk.end(), [&](const Folk& a) { return a.id != f.id && a.jobb == Jobb::Utforsk && a.gaaDit && a.ox == x && a.oy == y; })) { bd = d; f.ox = x; f.oy = y; f.gaaDit = true; }
	}
}

// Det nærmeste stedet det er noe å hente på. tid og mat er hvor langt hen rekker. Det spilleren pekte på, går foran, også når bygda har vært der før
bool Bygd::VelgSted(Folk& f, int tid, int mat)
{
	const Ting* pekt = f.gaaDit ? Paa(f.ox, f.oy) : nullptr; int best = -1, rute = -1, bd = UENDELIG;
	for (const int id : Alle(Slag::Sted))
	{
		const Ting& t = ting.at(id); const bool valgt = pekt && pekt->id == id; const auto& p = steder.poster.at(t.mengde);
		if (!steder.Nytt(t.mengde, Dag(), f.id) || (!valgt && p.undersokt >= 0 && p.sted.slag == steder::Slag::Kilde) || Unngaas(f, id) || 5 * std::max(std::abs(t.x - f.x), std::abs(t.y - f.y)) > std::min(tid, mat) + 5 * t.b) continue;
		if (std::any_of(folk.begin(), folk.end(), [&](const Folk& a) { return a.id != f.id && a.plan.gjor == Gjor::Arbeid && a.plan.maal == id; })) continue; // noen er alt på vei dit
		const int r = Naa(t); if (r < 0 || avst[r] > std::min(tid, mat)) continue;
		if (const int d = valgt ? -1 : avst[r]; d < bd) { bd = d; best = id; rute = r; }
	}
	if (best < 0) return false;
	Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Utforsk; p.maal = best; p.rute = rute; p.igjen = ARBEID_LETE; return Sett(f, p);
}

// Hen tar med seg så mye ved eller stein som hen kan bære. Resten blir liggende der ute, og finnes ikke i regnskapet
void Bygd::Undersok(Folk& f, int nr)
{
	const steder::Funn n = steder.Undersok(nr, Dag(), f.id); if (!n.noe) return;
	std::string s; const auto fant = [&](int k, const std::string& navn) { if (k > 0) s += (s.empty() ? "" : ", ") + std::to_string(k) + " " + navn; };
	for (int i = 0; i < steder::SJELDNE; ++i) { funnet[i] += n.sjeldne[i]; std::string navn = steder::Navn(steder::Sjelden(i)); navn[0] = char(navn[0] - 'A' + 'a'); fant(n.sjeldne[i], navn); }
	const Vare v = n.ved ? VED : STEIN; const int k = std::min(n.ved ? n.ved : n.stein, !f.antall || f.vare == v ? f.plass - f.antall : 0);
	if (k > 0) { laget[v] += k; f.vare = v; f.antall += k; fant(k, v == VED ? "wood" : "stone"); }
	if (n.frisk) for (int i = 1; i < behov::SLAG; ++i) if (i == int(behov::Slag::Sovn) || i == int(behov::Slag::Vask)) f.behov.tall[i] = behov::FULLT;
	const auto& p = steder.poster.at(nr); Meld(Hendelse::Undersokt, &f); hendelser.back().sted = int(p.sted.slag); hendelser.back().funn = s;
	steder.Tegn(p.sted.biom, Dag(), Kast(), f.id);
}
}
