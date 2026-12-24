// Trær og berg spilleren har merket: de tas først, merkene lagres, og regnskapet stemmer
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <sstream>
using namespace gard;
static int feil, proever;
static void Krev(bool ok, const std::string& hva) { ++proever; if (!ok) { std::cerr << "FEIL: " << hva << "\n"; ++feil; } }

static long long Finnes(const Bygd& g, Vare v) { long long n = 0; for (const auto& [id, t] : g.ting) n += t.varer[v]; for (const Folk& f : g.folk) if (f.vare == v) n += f.antall; return n; }
static void Regnskap(const Bygd& g, const std::string& hva) { for (int v = 0; v < VARER; ++v) Krev(Finnes(g, Vare(v)) == g.laget[v] - g.brukt[v], hva + ": regnskapet for vare " + std::to_string(v)); }
static int Slag_(const Bygd& g, int id) { const auto t = g.ting.find(id); return t == g.ting.end() ? -1 : int(t->second.slag); }
static void Mett(Bygd& g) { for (Folk& f : g.folk) f.sult = tall::METT; }

// En åpen slette med et lager, trær like ved og en lund lenger unna
struct Slette { Bygd g; int lager = 0; std::vector<int> naer, fjern; };
static Slette Lag(int folk, Jobb j = Jobb::Hogg, Slag s = Slag::Tre)
{
	Slette l; Bygd& g = l.g; g.Start(48, 30); g.NyTing(Slag::Baal, 8, 8); l.lager = g.NyTing(Slag::Lager, 4, 4, 3, 2); g.GiVarer(l.lager, KAAL, 60);
	for (int i = 0; i < 6; ++i) l.naer.push_back(g.NyTing(s, 6 + 2 * i, 13));
	for (int i = 0; i < 4; ++i) l.fjern.push_back(g.NyTing(s, 34 + 2 * i, 20));
	for (int i = 0; i < folk; ++i) { const int id = g.NyFolk("Bo", 8 + i, 10); g.GiJobb(id, j); }
	return l;
}

static void Foerst()
{
	Slette l = Lag(2); Bygd& g = l.g;
	Krev(g.Marker(l.fjern, true) == 4 && g.Marker(l.fjern, true) == 0 && g.Markerte().size() == 4, "fire trær merkes én gang");
	Krev(g.Gevinst(l.fjern) == 4 * tall::GIR_VED, "så mye ved gir de");
	int igjen = 4; for (int i = 0; i < 3 * NATT && igjen; ++i)
	{
		Mett(g); g.Tikk(); igjen = 0; for (int id : l.fjern) igjen += g.Markert(id);
		if (igjen > 1) for (int id : l.naer) if (Slag_(g, id) != int(Slag::Tre)) { Krev(false, "et tre uten merke ble hogd mens det fantes ledige merkede"); return; } // med ett igjen tar den andre et vanlig
	}
	Krev(!igjen, "alle de merkede trærne blir hogd");
	for (int id : l.fjern) Krev(Slag_(g, id) != int(Slag::Tre), "merket forsvinner bare når treet er hogd"); Regnskap(g, "etter hogsten");
	int hogd = 0; for (int i = 0; i < 2 * DOGN && !hogd; ++i) { Mett(g); g.Tikk(); for (int id : l.naer) hogd += Slag_(g, id) != int(Slag::Tre); }
	Krev(hogd > 0, "så velger de selv igjen");
}

static void Stein()
{
	Slette l = Lag(1, Jobb::Gruve, Slag::Berg); Bygd& g = l.g; const int id = l.fjern[0]; g.ting.at(id).mengde = 7;
	Krev(g.Gevinst({id}) == 7, "berget gir det som er igjen"); g.Marker({id}, true); bool delvis = false;
	for (int i = 0; i < 3 * DOGN && g.Markert(id); ++i) { Mett(g); g.Tikk(); if (const auto t = g.ting.find(id); t != g.ting.end() && t->second.mengde < 7) { delvis = true; Krev(g.Markert(id), "berget er merket til det er tomt"); } }
	Krev(delvis && !g.ting.count(id) && g.Markerte().empty(), "berget er borte, og merket med det"); Regnskap(g, "etter gruven");
}

static void FulltLager()
{
	Slette l = Lag(1); Bygd& g = l.g; g.GiVarer(l.lager, VED, Bygd::Rom());
	for (int i = 0; i < NATT / 2; ++i) { Mett(g); g.Tikk(); }
	for (int id : l.naer) Krev(Slag_(g, id) == int(Slag::Tre), "ingen hogger av seg selv når lageret er fullt");
	g.Marker({l.naer[0], l.naer[1], l.naer[2]}, true); for (int i = 0; i < 2 * DOGN && g.Markerte().size(); ++i) { Mett(g); g.Tikk(); }
	Krev(g.Markerte().empty(), "det som er merket, hogges selv om lageret er fullt"); Regnskap(g, "med fullt lager");
}

static void Uframkommelig()
{
	// et tre med berg på alle kanter kan ikke nås. Da skal hoggeren ikke bli stående
	Slette l = Lag(1); Bygd& g = l.g; const int inne = g.NyTing(Slag::Tre, 40, 8); for (int y = 7; y < 10; ++y) for (int x = 39; x < 42; ++x) if (x != 40 || y != 8) g.NyTing(Slag::Berg, x, y);
	g.Marker({inne}, true); int hogd = 0; for (int i = 0; i < DOGN && !hogd; ++i) { Mett(g); g.Tikk(); for (int id : l.naer) hogd += Slag_(g, id) != int(Slag::Tre); }
	Krev(hogd > 0 && g.Markert(inne), "kan ikke noe merket nås, velger de selv");
}

static void Velge()
{
	Slette l = Lag(0); Bygd& g = l.g;
	Krev(g.IFirkant(Slag::Tre, 11, 14, 5, 12) == std::vector<int>({l.naer[0], l.naer[1], l.naer[2]}), "firkanten kan dras begge veier");
	Krev(g.IFirkant(Slag::Tre, -50, -50, 500, 500).size() == 10 && g.IFirkant(Slag::Berg, 0, 0, 47, 29).empty(), "firkanten kan gå utenfor kartet, og tar bare det slaget man ber om");
	Krev(g.Marker({l.lager, 9999}, true) == 0 && g.Markerte().empty(), "lager og ting som ikke finnes, kan ikke merkes");
	g.Marker(l.naer, true); Krev(g.Marker({l.naer[0]}, false) == 1 && !g.Markert(l.naer[0]) && g.Markert(l.naer[1]), "merket kan tas bort igjen");
	Bygd v; v.NyVerden(3, 21); int ukjent = 0; for (int id : v.IFirkant(Slag::Tre, 0, 0, 300, 300)) { const Ting& t = v.ting.at(id); ukjent += !v.Kjent(t.x, t.y); } Krev(!ukjent, "bare det folk har sett, kan merkes");
}

static void Lagring()
{
	Slette l = Lag(2); Bygd& g = l.g; const std::string uten = g.Lagre(); Krev(uten.find("MERKET") == std::string::npos, "uten merker er lagringen som før");
	g.Marker(l.fjern, true); for (int i = 0; i < 300; ++i) g.Tikk();
	const std::string s = g.Lagre(); Bygd n; Krev(n.Last(s) && n.Markerte() == g.Markerte() && n.Lagre() == s, "merkene er med i lagringen");
	const std::string tre = std::to_string(*n.Markerte().begin()), lager = std::to_string(n.Alle(Slag::Lager)[0]); for (const std::string& t : {std::string(), std::string("1 999999"), "1 " + lager, "2 " + tre, "2 " + tre + " " + tre, std::string("999999999 1")}) { std::istringstream i(t); Bygd m = n; Krev(!m.LesMerker(i), "godtok merkene «" + t + "»"); }
	std::istringstream riktig("1 " + tre); Bygd m = n; Krev(m.LesMerker(riktig) && m.Markerte().size() == 1, "et riktig merke skal kunne leses");
	for (int i = 0; i < DOGN; ++i) { g.Tikk(); n.Tikk(); } Krev(n.Lagre() == g.Lagre(), "det går likt videre etter lasting");
	std::string gal = s; const size_t p = gal.find("MERKET "); gal.replace(p, 7, "MERKET 9"); Krev(!n.Last(gal), "en ødelagt liste blir ikke lastet");
}

// Merker som er tatt bort igjen, skal ikke ha endret noe
static void SomFoer()
{
	Bygd a, b; a.NyVerden(11); b.NyVerden(11); int i = 0; for (Folk& f : a.folk) { const Jobb j = i++ % 2 ? Jobb::Hogg : Jobb::Gruve; const int id = f.id; a.GiJobb(id, j); b.GiJobb(id, j); }
	std::vector<int> alt = b.IFirkant(Slag::Tre, 0, 0, b.B, b.H); b.Marker(alt, true); b.Marker(alt, false);
	for (int k = 0; k < DOGN; ++k) { a.Tikk(); b.Tikk(); } Krev(a.Lagre() == b.Lagre(), "uten merker er dagen som før");
}

// En hel skog merket i en ekte dal, med en hogger og en gruvearbeider
static void Dal()
{
	for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		Bygd g; g.NyVerden(fro); int i = 0; for (const Folk& f : std::vector<Folk>(g.folk)) g.GiJobb(f.id, i++ % 2 ? Jobb::Gruve : Jobb::Hogg);
		int cx = 0, cy = 0; for (const auto& [id, t] : g.ting) if (t.slag == Slag::Baal) { cx = t.x; cy = t.y; }
		auto m = g.IFirkant(Slag::Tre, cx - 12, cy - 10, cx + 12, cy + 10); const auto b = g.IFirkant(Slag::Berg, cx - 14, cy - 12, cx + 14, cy + 12); m.insert(m.end(), b.begin(), b.end()); g.Marker(m, true); const size_t foer = g.Markerte().size();
		for (int k = 0; k < 2 * DOGN; ++k) { g.Tikk(); if (k % 500 == 0) for (int id : g.Markerte()) { const int s = Slag_(g, id); Krev(s == int(Slag::Tre) || s == int(Slag::Berg), "bare trær og berg er merket"); } }
		Krev(foer > 5 && g.Markerte().size() < foer, "merkene blir færre i dal " + std::to_string(fro)); Regnskap(g, "dal " + std::to_string(fro));
	}
}

// Et jorde i en hvilken som helst størrelse er én ting per rute. Ingen stenges inne, og det kan ryddes igjen
static void Jorde()
{
	Slette l = Lag(2); Bygd& g = l.g; int n = 0; for (int y = 14; y < 26; ++y) for (int x = 4; x < 30; ++x) if (g.KanBygge(Slag::Aaker, x, y)) n += g.Bygg(Slag::Aaker, x, y) > 0;
	Krev(n == 12 * 26, "et jorde på 26 x 12"); const std::string s = g.Lagre(); Bygd k; Krev(k.Last(s) && k.Alle(Slag::Aaker).size() == size_t(n), "jordet er med i lagringen");
	g.Marker(l.fjern, true); for (int i = 0; i < 3 * DOGN && !g.Markerte().empty(); ++i) { Mett(g); g.Tikk(); } Krev(g.Markerte().empty(), "folk går over jordet til trærne på den andre siden");
}

int main()
{
	Foerst(); Stein(); FulltLager(); Uframkommelig(); Velge(); Lagring(); SomFoer(); Dal(); Jorde();
	std::cout << proever << " prøver, " << feil << " feil\n"; return feil ? 1 : 0;
}
