// Prøver at folk oppgraderer veiene selv: sti til grus til stein når mange går der, bygda er stor nok og steinen er til overs. At varene stemmer, at det bygde går foran, og at alt er likt etter lagring.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <cstdio>
#include <functional>
#include <sstream>
using namespace gard;
using Lagt = veinett::Slag;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 20) printf("  FEIL: %s\n", s.c_str()); }
static int Tell(const Bygd& g, Lagt s) { int n = 0; for (const auto& [r, q] : g.veier.lagt) n += q == s; return n; }
static int Bestilt(const Bygd& g, Lagt s) { int n = 0; for (const auto& [r, q] : g.veier.bestilt) n += q.slag == s; return n; }
static const veivekst::Trinn &GATE = veivekst::TRINN[0], &STEINVEI = veivekst::TRINN[1], &GRUSVEI = veivekst::TRINN[2];

static void Landsby(Bygd& g) { g.tikk = std::max(g.tikk, bytrinn::DAGER * DOGN); g.bytrinnet = {bytrinn::Trinn::Landsby, 0, g.Dag()}; }
// En flat bygd med ti ruter mye brukt sti fra 20,20, nok av alt og like mange folk som trengs
static Bygd Flat(int folk, int skritt, int stein)
{
	Bygd g; g.Start(60, 40); g.fare = 0; g.NyTing(gard::Slag::Baal, 10, 10); const int l = g.NyTing(gard::Slag::Lager, 4, 5, 3, 2), m = g.NyTing(gard::Slag::Lager, 4, 12, 3, 2); g.GiVarer(l, KAAL, 140); g.GiVarer(l, FISK, 140); g.GiVarer(m, STEIN, stein);
	for (int i = 0; i < folk; ++i) g.NyFolk("F" + std::to_string(i), 8 + i % 8, 14 + i / 8); for (int i = 0; i < 10; ++i) g.stier.Sett(20 + i - g.HjorneX(), 20 - g.HjorneY(), skritt * sti::SKRITT); return g;
}

static void Valget()
{
	const int nok = 100, folk = GRUSVEI.folk, ofte = GRUSVEI.skritt + 2;
	{ const Bygd g = Flat(folk, ofte, nok); const auto u = g.Veiutvei(GRUSVEI); Krev(u.size() == 10, "valget: hele stien skal bli grus, " + std::to_string(u.size())); Krev(g.Veiutvei(STEINVEI).empty(), "valget: en sti blir ikke steinvei med en gang"); }
	Krev(Flat(folk - 1, ofte, nok).Veiutvei(GRUSVEI).empty(), "valget: for få folk"); Krev(Flat(folk, GRUSVEI.skritt - 1, nok).Veiutvei(GRUSVEI).empty(), "valget: for få går der"); Krev(Flat(folk, ofte, GRUSVEI.spar + 3).Veiutvei(GRUSVEI).empty(), "valget: steinen er ikke til overs");
	Krev(Flat(folk, ofte, GRUSVEI.spar + 6).Veiutvei(GRUSVEI).size() == 6, "valget: strekningen skal bli så lang som steinen rekker");
	{ Bygd g = Flat(folk, ofte, nok); const int id = g.Bygg(gard::Slag::Hus, 30, 10); Krev(id >= 0 && g.Steinrest() < nok, "valget: det huset trenger, er ikke til overs"); }
	{ Bygd g = Flat(folk, 0, nok); for (int i = 0; i < 8; ++i) g.stier.Sett(20 + i - g.HjorneX(), 20 + i - g.HjorneY(), ofte * sti::SKRITT); const auto u = g.Veiutvei(GRUSVEI); bool henger = u.size() == 15; for (size_t i = 1; i < u.size(); ++i) henger &= std::abs(u[i].first - u[i - 1].first) + std::abs(u[i].second - u[i - 1].second) == 1; Krev(henger, "valget: en sti på skrå skal henge sammen, " + std::to_string(u.size())); }
	{ Bygd g = Flat(folk, ofte, nok); g.tikk = 9 * DOGN + 1; g.Veimorgen(); Krev(g.veier.Tom(), "valget: ikke om vinteren"); }
	{ Bygd g = Flat(folk, ofte, nok); g.Veimorgen(); Krev(Bestilt(g, Lagt::Grus) == 10 && g.hendelser.back().tekst == GRUSVEI.nytt && g.hendelser.back().y == 20, "valget: det bestilles, og spilleren får vite det"); Krev(g.AngreVei(22, 20) == 1, "valget: spilleren kan angre"); for (int i = 0; i < 10; ++i) g.AngreVei(20 + i, 20); g.Veimorgen(); Krev(g.veier.Tom(), "valget: et nei skal vare"); g.tikk += veivekst::NEI * DOGN; if (g.Tid() != Aarstid::Vinter) { g.Veimorgen(); Krev(!g.veier.Tom(), "valget: et nei varer ikke for alltid"); } }
}

static void Trinnene()
{
	Bygd g = Flat(STEINVEI.folk, 20, 150); g.Veimorgen(); Juks::Veiene(g); Krev(Tell(g, Lagt::Grus) == 10 && g.stier.Slitt(24 - g.HjorneX(), 20 - g.HjorneY()) == 0 && g.veivekst.trafikk.Slitt(24 - g.HjorneX(), 20 - g.HjorneY()) == 20 * sti::SKRITT, "trinnene: de som gikk på stien, går på grusveien");
	Krev(g.Veiutvei(STEINVEI).empty(), "trinnene: en leir har ingen steinvei"); Landsby(g); Krev(g.Veiutvei(STEINVEI).size() == 10, "trinnene: landsbyen skal gjøre grusveien til steinvei");
	Krev(g.HindringVei(24, 20) == Byggfeil::Ingen && g.Hindring(gard::Slag::Hus, 23, 19) == Byggfeil::Ingen, "trinnene: spilleren kan legge stein på grusen, og bygge over den");
	{ Bygd h = g; Krev(h.Bygg(gard::Slag::Hus, 23, 19) >= 0 && Tell(h, Lagt::Grus) == 10 && Juks::Ferdigstill(h) == 1 && Tell(h, Lagt::Grus) < 10 && !h.Veien(24, 20) && !h.veivekst.trafikk.Slitt(24 - h.HjorneX(), 20 - h.HjorneY()), "trinnene: grusen viker for det som bygges"); }
	{ Bygd h = g; h.veivekst.neste = 0; h.Veimorgen(); Krev(Bestilt(h, Lagt::Vei) == 10 && Tell(h, Lagt::Grus) == 10, "trinnene: grusen ligger til steinen er lagt"); const std::string s = h.Lagre(); Bygd k; Krev(k.Last(s) && k.Lagre() == s && k.veier == h.veier && k.veivekst.neste == h.veivekst.neste, "trinnene: lagring midt i"); Juks::Veiene(k); Krev(Tell(k, Lagt::Vei) == 10 && !Tell(k, Lagt::Grus) && k.Veifast(24, 20) && k.Hindring(gard::Slag::Hus, 23, 19) == Byggfeil::Vei, "trinnene: steinveien"); Krev(k.HindringVei(24, 20) == Byggfeil::Opptatt && !k.LeggVei({{24, 20}}, Lagt::Grus), "trinnene: en vei går ikke ned igjen"); }
	// trafikken telles på veien, og går ned når ingen går der
	Folk& f = *g.Finn(g.folk[0].id); f.x = f.tx = 19; f.y = f.ty = 20; Krev(g.GiOrdre(f.id, behov::Ordre::Gaa, 20 * g.B + 31), "trinnene: turen"); std::ostringstream foer; veivekst::Skriv(foer, g.veivekst); for (int t = 0; t < 200; ++t) g.Tikk(); std::ostringstream etter; veivekst::Skriv(etter, g.veivekst); Krev(foer.str() != etter.str() && !g.stier.Slitt(24 - g.HjorneX(), 20 - g.HjorneY()), "trinnene: skrittene på veien telles for seg");
	for (int i = 0; i < 40; ++i) g.veivekst.trafikk.Morgen(); Krev(!g.veivekst.trafikk.Antall() && Tell(g, Lagt::Grus) == 10, "trinnene: en vei ingen bruker, blir liggende");
	for (const char* s : {"", "2 0 2 0", "1 -1 2 0", "1 0 2 1", "1 0 9 0"}) { std::istringstream i(s); veivekst::Tilstand t; Krev(!veivekst::Les(i, t), std::string("ble lest: ") + s); }
}

// Byen: torget rundt bålet, og så den travleste steinveien til en gate to ruter bred
// Formen følger husene: gata går helt inn til veggen når det er en smal glipe, og torget strekker seg mot et hus, men ikke ut i åpent land
static void Formen()
{
	const auto by = [](int hx, int hy) { Bygd g = Flat(GATE.folk, 0, 600); for (const Vare v : {KAAL, FISK, BAER}) g.GiVarer(g.Alle(gard::Slag::Lager)[0], v, 200); g.tikk = std::max(g.tikk, 2 * bytrinn::DAGER * DOGN); g.bytrinnet = {bytrinn::Trinn::By, 0, g.Dag()}; g.NyTing(gard::Slag::Hus, hx, hy, 3, 2); return g; };
	const auto gata = [&](int hy) { Bygd g = by(20, hy); std::vector<std::pair<int, int>> rad; for (int x = 16; x < 28; ++x) rad.push_back({x, 20}); g.LeggVei(rad); Juks::Veiene(g); for (const auto& [x, y] : rad) g.veivekst.trafikk.Sett(x - g.HjorneX(), y - g.HjorneY(), sti::MAKS_SLITASJE); const auto u = g.Veiutvei(GATE); return std::set<std::pair<int, int>>(u.begin(), u.end()); };
	const auto nord = gata(16), sor = gata(23), inntil = gata(18), fritt = gata(30); // huset er to ruter høyt
	Krev(nord.count({21, 19}) && nord.count({21, 18}) && !nord.count({21, 21}), "formen: glipa opp til huset er ikke brolagt"); Krev(nord.count({26, 21}) && !nord.count({26, 19}), "formen: forbi huset er gata to ruter bred");
	Krev(sor.count({21, 21}) && sor.count({21, 22}) && !sor.count({26, 22}), "formen: glipa ned til huset"); Krev(inntil.count({21, 21}) && !inntil.count({21, 22}), "formen: står huset helt inntil, blir gata to ruter bred"); Krev(fritt.count({21, 21}) && !fritt.count({21, 19}), "formen: uten hus nær");
	const auto torget = [&](int hx, int hy) { Bygd g = by(hx, hy); for (int i = 0; i < 9; ++i) { g.GiVarer(g.Alle(gard::Slag::Lager)[0], STEIN, 100); const auto u = g.Torgutvei(GATE); if (u.empty()) break; g.LeggVei(u, Lagt::Gate); Juks::Veiene(g); } return g; };
	const Bygd a = torget(30, 30), b = torget(18, 10); const auto er = [](const Bygd& g, int x, int y) { const Lagt* s = g.Veien(x, y); return s && *s == Lagt::Gate; };
	Krev(er(a, 15, 10) && !er(a, 17, 10) && !er(a, 15, 13), "formen: i åpent land er torget en oval"); Krev(er(b, 17, 10) && er(b, 17, 11) && !er(b, 17, 14), "formen: torget når ikke fram til huset");
}
static void Byen()
{
	Bygd g = Flat(GATE.folk, 0, 600); for (const Vare v : {KAAL, FISK, BAER}) g.GiVarer(g.Alle(gard::Slag::Lager)[0], v, 200); const auto gate = [&] { return Tell(g, Lagt::Gate); }; std::vector<std::pair<int, int>> rad; for (int x = 14; x < 34; ++x) rad.push_back({x, 20}); g.LeggVei(rad); Juks::Veiene(g); const auto travelt = [&] { for (const auto& [x, y] : rad) g.veivekst.trafikk.Sett(x - g.HjorneX(), y - g.HjorneY(), sti::MAKS_SLITASJE); }; travelt();
	Landsby(g); g.Veimorgen(); Krev(!Bestilt(g, Lagt::Gate), "byen: en landsby har ingen gater"); g.tikk = std::max(g.tikk, 2 * bytrinn::DAGER * DOGN); g.bytrinnet = {bytrinn::Trinn::By, 0, g.Dag()}; for (const auto& [x, y] : rad) g.AngreVei(x, y); travelt();
	{ Bygd h = g; h.folk.resize(size_t(GATE.folk - 1)); Krev(h.Torgutvei(GATE).empty() && h.Veiutvei(GATE).empty(), "byen: for få folk"); }
	const auto u = g.Veiutvei(GATE); int ned = 0, langt = 0; for (const auto& [x, y] : u) { ned += y == 21; langt += std::max(std::abs(x - 10), std::abs(y - 10)) > GATE.naer; } Krev(int(u.size()) >= 2 * veinett::MIN_FORSLAG && ned * 2 == int(u.size()) && !langt, "byen: gata er to ruter bred og nær plassen, " + std::to_string(ned) + " av " + std::to_string(u.size()));
	const int id = g.Bygg(gard::Slag::Hus, 30, 26); { Bygd h = g; const int stein = h.Antall(STEIN) - h.Steinrest(); Krev(id >= 0 && stein > 0, "byen: huset får steinen sin først"); }
	g.veivekst.neste = 0; g.hendelser.clear(); g.Veimorgen(); Krev(Bestilt(g, Lagt::Gate) >= veinett::MIN_FORSLAG && g.hendelser.size() == 1 && g.hendelser.back().tekst == veivekst::TORGNYTT, "byen: torget kommer først"); for (const auto& [r, q] : g.veier.bestilt) { const int dx = r.first + g.HjorneX() - 10, dy = r.second + g.HjorneY() - 10; Krev(q.slag != Lagt::Gate || (veivekst::Oval(dx, dy, veivekst::TORG_LANGT_B, veivekst::TORG_LANGT_H) && !veivekst::Oval(dx, dy, veivekst::PLASS_B, veivekst::PLASS_H)), "byen: torget er for stort"); }
	{ const std::string s = g.Lagre(); Bygd h; Krev(h.Last(s) && h.Lagre() == s, "byen: lagringen"); }
	int foer = -1; for (int i = 0; i < 40 && gate() > foer; ++i) { foer = gate(); Juks::Veiene(g); travelt(); const int l = g.Alle(gard::Slag::Lager)[1]; g.GiVarer(l, STEIN, 100); g.veivekst.neste = 0; g.Veimorgen(); if (!Bestilt(g, Lagt::Gate)) break; }
	Krev(g.Torgutvei(GATE).empty() && gate() > 40, "byen: torget er ikke ferdig"); Krev(g.Veien(20, 20) && *g.Veien(20, 20) == Lagt::Gate && g.Veien(20, 21) && *g.Veien(20, 21) == Lagt::Gate, "byen: gata er ikke lagt");
	Krev(g.Veien(33, 20) && *g.Veien(33, 20) == Lagt::Vei, "byen: langt unna er det fortsatt steinvei"); Krev(g.Veifast(20, 21) && g.HindringVei(20, 21) == Byggfeil::Opptatt && g.Hindring(gard::Slag::Hus, 20, 21) == Byggfeil::Vei, "byen: ingenting bygges på gata"); for (int v = 0; v < VARER; ++v) Krev(Juks::Avvik(g, Vare(v)) == 0, "byen: vare " + std::to_string(v) + " stemmer ikke");
}

// Farten: grus er halvveis mellom gress og stein
static void Farten()
{
	const auto tid = [](int slag) { Bygd g; g.Start(400, 12); g.fare = 0; g.NyTing(gard::Slag::Baal, 4, 3); const int id = g.NyFolk("Bo", 6, 6); if (slag >= 0) { std::vector<std::pair<int, int>> l; for (int x = 6; x < 300; ++x) l.push_back({x, 6}); g.LeggVei(l, Lagt(slag)); Juks::Veiene(g); } g.tikk = 60; if (!g.GiOrdre(id, behov::Ordre::Gaa, 6 * g.B + 290)) return 0; int t = 0; while (g.Finn(id)->x < 200 && ++t < 5000) g.Tikk(); return t; };
	const int gress = tid(-1), grus = tid(int(Lagt::Grus)), stein = tid(int(Lagt::Vei)); Krev(stein && stein < grus && grus < gress && std::abs((gress - grus) - (grus - stein)) < 20, "farten: " + std::to_string(gress) + ", " + std::to_string(grus) + ", " + std::to_string(stein));
}

// Hele bygder over tre år. Folk gjør alt selv
static void Bygder(uint32_t fro)
{
	const std::string hvor = "bygd " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); g.fare = 0; const Ting b = g.ting.at(g.Alle(gard::Slag::Baal)[0]); for (int i = 0; i < 16; ++i) Juks::NyVoksen(g, i % 2, false, b.x, b.y + 2); Landsby(g);
	const Jobb J[] = {Jobb::Fiske, Jobb::Hogg, Jobb::Gruve, Jobb::Baer, Jobb::Bygg}; for (size_t i = 0; i < g.folk.size(); ++i) g.GiJobb(g.folk[i].id, J[i % 5]); int foerst = 0; Bygd h;
	const auto fyll = [](Bygd& q) { for (const int id : q.Alle(gard::Slag::Lager)) { q.GiVarer(id, FISK, 60); q.GiVarer(id, KAAL, 60); q.GiVarer(id, STEIN, 100); q.GiVarer(id, VED, 60); } };
	for (int d = 0; d < 26; ++d)
	{
		fyll(g); if (d > 12) fyll(h); for (int t = 0; t < DOGN; ++t) { g.Tikk(); if (d > 12) h.Tikk(); g.hendelser.clear(); h.hendelser.clear(); }
		if (!foerst && Tell(g, Lagt::Grus)) foerst = g.Dag(); for (int v = 0; v < VARER; ++v) Krev(Juks::Avvik(g, Vare(v)) == 0, hvor + ": vare " + std::to_string(v) + " stemmer ikke"); for (const auto& q : g.graver) Krev(!g.Veien(q.x, q.y), hvor + ": vei over en grav");
		if (d == 12) Krev(h.Last(g.Lagre()), hvor + ": lagringen");
	}
	Krev(g.Lagre() == h.Lagre(), hvor + ": går ikke likt etter lasting"); Krev(foerst > 0 && Tell(g, Lagt::Vei) >= veinett::MIN_FORSLAG, hvor + ": grus dag " + std::to_string(foerst) + ", " + std::to_string(Tell(g, Lagt::Grus)) + " grus og " + std::to_string(Tell(g, Lagt::Vei)) + " stein");
	printf("bygd %u: første grus dag %d, etter to år %d ruter grus og %d stein\n", fro, foerst, Tell(g, Lagt::Grus), Tell(g, Lagt::Vei));
}

int main() { Valget(); Trinnene(); Byen(); Formen(); Farten(); for (uint32_t f = 1; f <= 4; ++f) Bygder(f); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil > 0; }
