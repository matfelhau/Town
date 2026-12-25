// Prøver steinveier og bruer: at bygda legger dem, at varene stemmer, at folk velger den raskeste veien, at begge måtene å lete på gir samme svar, og at alt er likt etter lagring.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <functional>
#include <queue>
#include <sstream>
using namespace gard;
using veinett::Rute;
static int feil = 0, andresiden = 0; static long long sjekker = 0;
static void Krev(bool b, const std::string& s) { ++sjekker; if (!b && feil++ < 20) printf("  FEIL: %s\n", s.c_str()); }
static double Naa() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
static void Varene(const Bygd& g, const std::string& hvor) { for (int v = 0; v < VARER; ++v) Krev(Juks::Avvik(g, Vare(v)) == 0, hvor + ": vare " + std::to_string(v) + " stemmer ikke"); }

// ------------------------------------------------ nettet for seg
static void Nettet()
{
	veinett::Nett n; Krev(n.Tom() && n.Bestill({1, 1}, veinett::Slag::Vei) && !n.Bestill({1, 1}, veinett::Slag::Bru), "to ting på samme rute");
	for (int x = 5; x < 9; ++x) n.Bestill({x, -3}, veinett::Slag::Bru); n.Ferdig({5, -3}); Krev(n.lagt.size() == 1 && n.bestilt.size() == 4, "det som er lagt, er ikke lenger bestilt");
	std::ostringstream o; veinett::Skriv(o, n); std::istringstream i(o.str()); veinett::Nett m; Krev(veinett::Les(i, m) && m == n, "likt etter lagring");
	for (const char* s : {"", "2 0 0", "1 1 0 3 3 4", "1 2 0 3 3 0 3 3 0", "1 1 1 3 3 0 3 3 0 5", "1 0 1 3 3 0 0", "1 0 1 3 3 0 24001", "1 -1 0", "1 0 401", "1 1 1 3 3 1 3 3 0 5", "1 1 1 3 3 2 3 3 2 5", "1 1 1 3 3 3 3 3 0 5", "1 1 1 3 3 1 3 3 3 5", "1 1 0 3"}) { std::istringstream q(s); veinett::Nett f = n; Krev(!veinett::Les(q, f) && f == n, std::string("ble lest: ") + s); }
	Krev(m.Angre({7, -3}) == 3 && m.bestilt.size() == 1 && m.lagt.size() == 1 && m.Angre({5, -3}) == 0 && m.Angre({1, 1}) == 1, "bare resten av brua kan angres");
	{ // to bruer ved siden av hverandre, en på tvers, og en der midten er lagt
		veinett::Nett b; for (int y = 0; y < 2; ++y) for (int x = 1; x < 4; ++x) b.Bestill({x, y}, veinett::Slag::Bru); for (int x = 10; x < 12; ++x) for (int y = 1; y < 4; ++y) b.Bestill({x, y}, veinett::Slag::Bru, true);
		std::ostringstream u; veinett::Skriv(u, b); std::istringstream w(u.str()); veinett::Nett k; Krev(veinett::Les(w, k) && k == b, "retningen på bruene er lik etter lagring");
		Krev(k.Angre({2, 0}) == 3 && k.bestilt.count({2, 1}) && k.Angre({11, 2}) == 3 && k.bestilt.count({10, 2}) && k.bestilt.size() == 6, "naboen til brua ble også angret"); k.Ferdig({2, 1}); Krev(k.Angre({1, 1}) == 2 && k.lagt.size() == 1, "resten på den andre siden av det som er lagt");
	}
	veinett::Nett full; for (int x = 0; x < veinett::MAKS_BESTILT; ++x) full.Bestill({x, 0}, veinett::Slag::Vei); Krev(!full.Bestill({0, 1}, veinett::Slag::Vei), "listen har en grense");
	std::map<Rute, int> s; std::set<Rute> vei; Krev(veinett::Forslag(s, vei).empty(), "ingen stier, ingen vei"); for (int x = 0; x < 40; ++x) for (int y = 0; y < 3; ++y) s[{x, y}] = y != 1 ? 1 : x > 20 ? 3 : 2; for (int x = 0; x < 3; ++x) s[{x, 9}] = 3;
	const auto rett = [&](const std::vector<Rute>& f) { bool ok = f.size() >= size_t(veinett::MIN_FORSLAG) && f.size() <= size_t(veinett::MAKS_FORSLAG); for (size_t i = 0; i < f.size(); ++i) { ok &= s.count(f[i]) && !vei.count(f[i]); if (i) ok &= std::max(std::abs(f[i].first - f[i - 1].first), std::abs(f[i].second - f[i - 1].second)) == 1; } return ok; };
	auto f = veinett::Forslag(s, vei); Krev(rett(f) && std::count_if(f.begin(), f.end(), [](Rute r) { return r.second == 1; }) >= int(f.size()) - 1, "den mest slitte stien foreslås først, én rute bred");
	vei.insert(f.begin(), f.end()); f = veinett::Forslag(s, vei); Krev(rett(f) && vei.size() > 10 && std::any_of(vei.begin(), vei.end(), [&](Rute r) { return std::max(std::abs(r.first - f[0].first), std::abs(r.second - f[0].second)) == 1; }), "neste forslag går videre fra veien"); 
	vei.insert(f.begin(), f.end()); f = veinett::Forslag(s, vei); Krev(f.empty(), "to veier side om side");
}

// ------------------------------------------------ veien folk velger
static int Skritt(const Bygd& g, int ax, int ay, int bx, int by) { return (ax != bx && ay != by ? veinett::SKRAA : veinett::RETT) - (g.Veien(ax, ay) && g.Veien(bx, by) ? veinett::SPARER : 0); }
static int Kortest(const Bygd& g, int s, int m) // Dijkstra uten noe av det som gjør spillet raskt
{
	std::map<int, int> d; std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<>> k; d[s] = 0; k.push({0, s});
	while (!k.empty())
	{
		const auto [a, r] = k.top(); k.pop(); if (a > d[r]) continue; if (r == m) return a;
		const int x = r % g.B, y = r / g.B; for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) { if ((!i && !j) || !g.Fri(x + i, y + j) || !g.Fri(x + i, y) || !g.Fri(x, y + j)) continue; const int q = (y + j) * g.B + x + i, n = a + Skritt(g, x, y, x + i, y + j); if (const auto t = d.find(q); t == d.end() || n < t->second) { d[q] = n; k.push({n, q}); } }
	}
	return -1;
}

static void Veivalg(uint32_t fro)
{
	const std::string hvor = "veivalg " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); Juks::Avdekk(g, b.x, b.y, 110); g.tikk = 100;
	uint32_t z = fro * 7919u + 1; const auto slump = [&](int n) { z = z * 1664525u + 1013904223u; return int((z >> 8) % uint32_t(n)); };
	// lange veier på kryss og tvers, lagt mens spillet alt har regnet ut avstander
	const int id = g.folk[0].id; int gikk = 0, paavei = 0, lange = 0;
	for (int runde = 0; runde < 30; ++runde)
	{
		if (runde % 3 == 0) { int x = b.x + slump(160) - 80, y = b.y + slump(120) - 60; const int dx = slump(3) - 1, dy = dx ? slump(3) - 1 : 1; std::vector<std::pair<int, int>> l; for (int i = 0; i < 60; ++i) l.push_back({x += dx, y += slump(5) ? dy : 0}); g.LeggVei(l); Juks::Veiene(g); }
		if (runde % 7 == 3) if (const auto q = g.Bruforslag(); q.spart) { Krev(g.LeggBru(q.x0, q.y0, q.x1, q.y1), hvor + ": den foreslåtte brua kan ikke bygges"); Juks::Veiene(g); }
		if (runde % 3 == 1) { Folk& f = *g.Finn(id); std::vector<std::pair<int, int>> l; for (int i = 1; i < 9; ++i) l.push_back({f.tx + i, f.ty}); if (g.GiOrdre(id, behov::Ordre::Gaa, f.ty * g.B + f.tx + 20)) { g.LeggVei(l); l.assign(1, {f.tx, f.ty}); g.LeggVei(l); Juks::Veiene(g); } } // veien kommer etter at avstandene herfra er regnet ut
		int x = 0, y = 0; for (int i = 0; i < 400; ++i) { x = b.x + slump(200) - 100; y = b.y + slump(140) - 70; if (g.Fri(x, y) && Juks::Henger(g, b.x, b.y + 1, x, y)) break; } if (!g.Fri(x, y)) continue;
		Folk& f = *g.Finn(id); if (!g.GiOrdre(id, behov::Ordre::Gaa, y * g.B + x) || f.bane.empty()) continue;
		int sum = 0, px = f.tx, py = f.ty; for (size_t i = f.bane.size(); i--;) { const int r = f.bane[i]; sum += Skritt(g, px, py, r % g.B, r / g.B); px = r % g.B; py = r / g.B; paavei += g.Veien(px, py) != nullptr; }
		Krev(sum == Kortest(g, f.ty * g.B + f.tx, y * g.B + x), hvor + ": det finnes en raskere vei"); ++gikk; lange += f.bane.size() > 70;
		g.GiOrdre(id, behov::Ordre::Ingen); f.x = f.tx = x; f.y = f.ty = y; f.steg = 0; f.bane.clear();
	}
	Krev(gikk > 15 && paavei > 20 && lange > 2, hvor + ": for lite ble prøvd: " + std::to_string(gikk) + " turer, " + std::to_string(paavei) + " ruter på vei, " + std::to_string(lange) + " lange");
	// et helt døgn med veier skal gå likt med begge måtene å lete på, og etter lasting
	for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2, false, b.x, b.y + 2); const Jobb J[] = {Jobb::Utforsk, Jobb::Hogg, Jobb::Baer, Jobb::Fiske, Jobb::Gruve}; for (size_t i = 0; i < g.folk.size(); ++i) g.GiJobb(g.folk[i].id, J[i % 5]);
	const std::string s = g.Lagre(); Bygd h, alle; Krev(h.Last(s) && h.Lagre() == s && alle.Last(s), hvor + ": lagringen"); for (int t = 0; t < 2500; ++t) { g.Tikk(); h.Tikk(); } Bygd::gaaRett = false; for (int t = 0; t < 2500; ++t) alle.Tikk(); Bygd::gaaRett = true;
	Krev(g.Lagre() == h.Lagre(), hvor + ": går ikke likt etter lasting"); Krev(g.Lagre() == alle.Lagre(), hvor + ": letingen rett mot målet gir et annet svar"); Varene(g, hvor);
}

// ------------------------------------------------ bygda legger dem selv
static bool Legges(Bygd& g, int dogn, const std::string& hvor)
{
	for (int t = 0; t < dogn * DOGN && !g.veier.bestilt.empty(); ++t) { g.Tikk(); g.hendelser.clear(); if (t % 50 == 0) Varene(g, hvor); }
	return g.veier.bestilt.empty();
}

static void Bygda(uint32_t fro)
{
	const std::string hvor = "bygda " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); g.fare = 0; Krev(g.Lagre().find(" DEL VEIER ") == std::string::npos, hvor + ": uten veier er det ingen del");
	for (int t = 0; t < 8 * DOGN; ++t) g.Tikk(); g.hendelser.clear();
	auto l = g.Veiforslag(); if (l.empty()) { Krev(false, hvor + ": folk ønsker seg ingen vei etter åtte dager"); return; }
	for (const auto& [x, y] : l) Krev(g.HindringVei(x, y) == Byggfeil::Ingen, hvor + ": foreslår en rute det ikke går an å legge");
	Folk& f = g.folk[0]; g.GiJobb(f.id, Jobb::Bygg); Juks::Ta(g, STEIN, 10000); const long long brukt = g.brukt[STEIN];
	const int n = g.LeggVei(l); Krev(n == int(l.size()) && g.LeggVei(l) == 0 && g.HindringVei(l[0].first, l[0].second) == Byggfeil::Opptatt, hvor + ": bestillingen");
	for (int t = 0; t < 800; ++t) g.Tikk(); Krev(int(g.veier.bestilt.size()) == n || g.brukt[STEIN] > brukt, hvor + ": vei uten stein"); 
	Juks::Gi(g, STEIN, 60); Juks::Gi(g, KAAL, 100); const long long foer = g.brukt[STEIN]; const int igjen = int(g.veier.bestilt.size());
	for (int t = 0; t < 2000 && int(g.veier.bestilt.size()) > igjen - 2; ++t) g.Tikk(); { const std::string s = g.Lagre(); Bygd h; Krev(s.find(" DEL VEIER 1 ") != std::string::npos && h.Last(s) && h.Lagre() == s, hvor + ": halvferdig vei etter lasting"); for (int t = 0; t < 1500; ++t) { g.Tikk(); h.Tikk(); } Krev(g.Lagre() == h.Lagre(), hvor + ": går ikke likt videre"); }
	Krev(Legges(g, 4, hvor), hvor + ": veien ble aldri ferdig, " + std::to_string(g.veier.bestilt.size()) + " ruter igjen"); Krev(g.brukt[STEIN] - foer >= int(g.veier.lagt.size()) - (n - igjen), hvor + ": steinen er ikke ført som brukt");
	// ei bru der den korter mest. Finnes ikke noe slikt sted, er det greit
	if (const auto q = g.Bruforslag(); q.spart)
	{
		const int langt = std::abs(q.x1 - q.x0) + std::abs(q.y1 - q.y0); const long long ved = g.brukt[VED]; const std::pair<int, int> over = g.HindringVei(q.x0, q.y0) == Byggfeil::IngenVei ? std::pair{q.x0, q.y0} : std::pair{q.x1, q.y1}; const bool stengt = g.HindringVei(over.first, over.second) == Byggfeil::IngenVei; Krev(langt <= veinett::MAKS_BRU + 1 && g.LeggBru(q.x0, q.y0, q.x1, q.y1) && !g.LeggBru(q.x0, q.y0, q.x1, q.y1), hvor + ": brua kunne ikke bestilles én gang");
		if (stengt) { ++andresiden; Krev(g.LeggVei({over}) == 1, hvor + ": veien kan ikke fortsette på den andre siden av ei bestilt bru"); Juks::Gi(g, STEIN, 20); }
		Juks::Gi(g, VED, 100); Juks::Gi(g, KAAL, 100); Krev(Legges(g, 4, hvor), hvor + ": brua ble aldri ferdig"); Krev(!stengt || g.Veien(over.first, over.second), hvor + ": veien på den andre siden ble ikke lagt"); Krev(g.brukt[VED] - ved >= veinett::Koster(veinett::Slag::Bru).antall * (langt - 1), hvor + ": veden er ikke ført som brukt");
		const int dx = (q.x1 > q.x0) - (q.x1 < q.x0), dy = (q.y1 > q.y0) - (q.y1 < q.y0); for (int i = 1; i < langt; ++i) { const int x = q.x0 + i * dx, y = q.y0 + i * dy; Krev(g.Fri(x, y) && !g.Vann(x, y) && g.Vad(x, y) && g.Veien(x, y) && !g.KanBygge(Slag::Hus, x, y), hvor + ": det går ikke an å gå på brua, eller det går an å bygge på den"); }
		const std::string s = g.Lagre(); Bygd h; Krev(Juks::Henger(g, q.x0, q.y0, q.x1, q.y1) && h.Last(s) && h.Lagre() == s && Juks::Henger(h, q.x0, q.y0, q.x1, q.y1), hvor + ": sidene henger ikke sammen"); const auto ny = g.Bruforslag(); Krev(ny.x0 != q.x0 || ny.y0 != q.y0 || ny.x1 != q.x1 || ny.y1 != q.y1, hvor + ": den samme brua foreslås om igjen");
	}
	// en vei gir raskere skritt
	int raske = 0; for (int t = 0; t < 2 * DOGN; ++t) { g.Tikk(); for (const Folk& a : g.folk) if (a.steg && a.steg == a.stegAlt && g.Veien(a.x, a.y) && g.Veien(a.tx, a.ty)) { ++raske; Krev(a.stegAlt == (a.x != a.tx && a.y != a.ty ? 4 : 3) || a.plan.gjor == Gjor::Ingenting, hvor + ": skrittet på veien tok feil tid"); } } Krev(raske > 20, hvor + ": ingen bruker veien"); Varene(g, hvor);
	// det som ikke er lagt, kan angres og bygges over
	Bygd k; k.NyVerden(fro, 41); const Ting b = k.ting.at(k.Alle(Slag::Baal)[0]); std::vector<std::pair<int, int>> rad; for (int x = -6; x <= 6; ++x) rad.push_back({b.x + x, b.y + 3}); const int m = k.LeggVei(rad); int angret = 0; for (const auto& [x, y] : rad) angret += k.AngreVei(x, y); Krev(m > 5 && angret == m && k.veier.Tom(), hvor + ": angre");
	Krev(k.HindringVei(b.x, b.y) == Byggfeil::Opptatt && k.HindringVei(0, 0) == Byggfeil::Opptatt && k.HindringBru(b.x - 3, b.y + 3, b.x + 3, b.y + 3) != Byggfeil::Ingen && k.HindringBru(0, 0, 3, 3) != Byggfeil::Ingen, hvor + ": vei på bålet, i ukjent land, eller bru på land");
}

// De som ikke har noe å gjøre i egen jobb, legger det som er bestilt, også når ingen har jobben Bygg. Mangler steinen, henter de den først
static void Ledige(uint32_t fro, Jobb jobb, int stein)
{
	const std::string hvor = "ledige " + std::to_string(fro) + ", " + std::to_string(stein) + " stein"; Bygd g; g.NyVerden(fro, 41); g.fare = 0; const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); int lager = -1; for (int r = 3; r < 12 && lager < 0; ++r) for (int y = -r; y <= r && lager < 0; ++y) for (int x = -r; x <= r && lager < 0; ++x) if (g.KanBygge(Slag::Lager, b.x + x, b.y + y)) lager = g.NyTing(Slag::Lager, b.x + x, b.y + y, 3, 2);
	Krev(lager >= 0, hvor + ": ikke plass til lager"); if (lager < 0) return;
	g.GiVarer(lager, KAAL, 100); g.GiVarer(lager, VED, 60); if (stein) g.GiVarer(lager, STEIN, stein); for (Folk& f : g.folk) g.GiJobb(f.id, jobb);
	std::vector<std::pair<int, int>> rad; for (int y = -4; y <= 4; ++y) for (int x = -5; x <= 5; ++x) if (rad.size() < 6 && g.HindringVei(b.x + x, b.y + y) == Byggfeil::Ingen) rad.push_back({b.x + x, b.y + y});
	const int n = g.LeggVei(rad); Krev(n == 6, hvor + ": bestilte bare " + std::to_string(n)); for (int t = 0; t < 3 * DOGN && !g.veier.bestilt.empty(); ++t) g.Tikk();
	Krev(int(g.veier.lagt.size()) == n, hvor + ": la bare " + std::to_string(g.veier.lagt.size())); Varene(g, hvor);
}

// Den som går på en steinvei, tråkker ikke en sti i den
static void Traakk()
{
	for (const bool vei : {false, true})
	{
		Bygd g; g.Start(36, 22); g.fare = 0; g.NyTing(Slag::Baal, 8, 3); const int l = g.NyTing(Slag::Lager, 4, 3, 3, 2); { Bygd k; Krev(k.Last(g.Lagre()), "tråkk: kartet kan ikke åpnes"); g = std::move(k); } g.GiVarer(l, KAAL, 40);
		std::vector<std::pair<int, int>> r; for (int x = 4; x < 32; ++x) r.push_back({x, 12}); if (vei) { Krev(g.LeggVei(r) == int(r.size()), "tråkk: veien kan ikke bestilles"); Juks::Veiene(g); }
		const int id = g.NyFolk("Bo", 4, 12); for (int i = 0; i < 16; ++i) { Krev(g.GiOrdre(id, behov::Ordre::Gaa, 12 * g.B + (i % 2 ? 4 : 31)), "tråkk: får ikke gå"); for (int t = 0; t < 400; ++t) g.Tikk(); }
		int spor = 0; for (const auto& [x, y] : r) spor += g.stier.Slitt(x - g.HjorneX(), y - g.HjorneY()) > 0; Krev(vei ? spor == 0 : spor > 20, "tråkk: " + std::to_string(spor) + " spor" + (vei ? " på veien" : " uten vei"));
	}
}

// Ei bru som avbestilles halvveis, kan bestilles på nytt, og det som er lagt, koster ikke en gang til
static void Halvbru()
{
	for (const bool lastet : {false, true})
	{
		Bygd g; g.Start(36, 22); for (int y = 0; y < 22; ++y) for (int x = 14; x <= 16; ++x) g.vann[size_t(y) * 36 + size_t(x)] = 1; g.NyTing(Slag::Baal, 8, 10); const int l = g.NyTing(Slag::Lager, 4, 5, 3, 2); g.fare = 0;
		{ Bygd k; Krev(k.Last(g.Lagre()), "halv bru: kartet kan ikke åpnes"); g = std::move(k); } g.GiVarer(l, VED, 12); g.GiVarer(l, KAAL, 40); const int id = g.NyFolk("Bo", 9, 10); g.GiJobb(id, Jobb::Bygg);
		Krev(g.LeggBru(13, 10, 17, 10) && g.LeggBru(13, 11, 17, 11) && g.AngreVei(15, 11) == 3 && g.veier.bestilt.size() == 3, "halv bru: bare den ene angres");
		for (int t = 0; t < 2 * DOGN && g.veier.lagt.empty(); ++t) g.Tikk(); Krev(g.veier.lagt.size() == 1 && g.AngreVei(15, 10) == 2, "halv bru: én rute er lagt");
		if (lastet) { Bygd k; Krev(k.Last(g.Lagre()), "halv bru: lagring"); g = std::move(k); }
		Krev(g.HindringBru(13, 10, 17, 10) == Byggfeil::Ingen && g.LeggBru(13, 10, 17, 10) && g.veier.bestilt.size() == 2, "halv bru: kan ikke bestilles på nytt"); for (int t = 0; t < 4 * DOGN && !g.veier.bestilt.empty(); ++t) g.Tikk();
		Krev(g.veier.lagt.size() == 3 && g.brukt[VED] >= 12 && g.HindringBru(13, 10, 17, 10) == Byggfeil::Opptatt, "halv bru: ble ikke ferdig"); Varene(g, "halv bru");
	}
}

// Ingen hus eller jorder oppå en steinvei, men en mur kan gå over den
static void Oppaa()
{
	Bygd g; g.Start(36, 30); g.NyTing(Slag::Baal, 8, 10); g.fare = 0; Krev(g.Hindring(Slag::Hus, 18, 14) == Byggfeil::Ingen && g.LeggVei({{20, 15}, {20, 16}}) == 2 && g.Hindring(Slag::Hus, 18, 14) == Byggfeil::Ingen, "oppå vei: en bestilt vei stenger ikke"); Juks::Veiene(g);
	for (Slag s : {Slag::Hus, Slag::Lager, Slag::Aaker, Slag::Fakkel}) { int b, h; g.Storrelse(s, b, h); for (int y = 0; y < h; ++y) for (int x = 0; x < b; ++x) Krev(g.Hindring(s, 20 - x, 15 - y) == Byggfeil::Vei && g.Bygg(s, 20 - x, 15 - y) < 0, "oppå vei: bygg nummer " + std::to_string(int(s))); Krev(g.Hindring(s, 21, 14) == Byggfeil::Ingen, "oppå vei: ved siden av skal det gå"); }
	Krev(g.HindringMur({{20, 15}})[0] == Byggfeil::Ingen && std::string(Bygd::Tekst(Byggfeil::Vei)) == "There is a road here", "oppå vei: mur og tekst");
}

// Ingen vei over en grav, og ingen grav der det er lagt eller bestilt vei
static void Gravene()
{
	int plasser = 0; for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		const std::string hvor = "graver " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 40; ++i) Juks::NyVoksen(g, i % 2, false, 0, 0); const auto dor = [&](int n) { while (n--) Juks::Do(g, g.folk.back().id, person::Dodsfall::Alder); };
		dor(4); Krev(g.graver.size() == 4 && g.gravplasser.size() == 1, hvor + ": de første"); const auto p = g.gravplasser[0]; const auto& q = g.graver[0]; Krev(g.HindringVei(q.x, q.y) == Byggfeil::Grav && g.LeggVei({{q.x, q.y}}) == 0, hvor + ": vei over en grav");
		std::vector<std::pair<int, int>> l; for (int y = p.y; y < p.y + p.h; ++y) for (int x = p.x; x < p.x + p.b; ++x) l.push_back({x, y}); // hele resten av plassen, først halvparten lagt, så resten bare bestilt
		g.LeggVei({l.begin(), l.begin() + std::ptrdiff_t(l.size() / 2)}); Juks::Veiene(g); g.LeggVei(l); Krev(!g.veier.lagt.empty() && !g.veier.bestilt.empty(), hvor + ": veien"); dor(25); plasser += int(g.gravplasser.size());
		for (const auto& a : g.graver) { const Rute r(a.x - g.HjorneX(), a.y - g.HjorneY()); Krev(!g.veier.lagt.count(r) && !g.veier.bestilt.count(r), hvor + ": en grav ligger på veien"); }
	}
	Krev(plasser > 6, "graver: ingen måtte finne en ny plass");
}

// Åtte ruter vei på feil side av ei bru som er avbestilt, skal ikke stoppe den ene som kan nås
static void Feilside()
{
	Bygd g; g.Start(36, 64); for (int y = 0; y < 64; ++y) for (int x = 14; x <= 16; ++x) g.vann[size_t(y) * 36 + size_t(x)] = 1; g.NyTing(Slag::Baal, 8, 10); const int l = g.NyTing(Slag::Lager, 4, 5, 3, 2); g.fare = 0;
	{ Bygd k; Krev(k.Last(g.Lagre()), "feil side: kartet kan ikke åpnes"); g = std::move(k); } g.GiVarer(l, STEIN, 30); g.GiVarer(l, KAAL, 40); const int id = g.NyFolk("Bo", 9, 10); g.GiJobb(id, Jobb::Bygg);
	std::vector<std::pair<int, int>> v; for (int y = 10; y < 18; ++y) v.push_back({17, y}); Krev(g.LeggBru(13, 10, 17, 10) && g.LeggVei(v) == 8 && g.AngreVei(15, 10) == 3 && g.LeggVei({{9, 55}}) == 1, "feil side: bestillingene");
	for (int t = 0; t < 3000 && g.veier.lagt.empty(); ++t) g.Tikk(); Krev(g.Veien(9, 55) && g.veier.bestilt.size() == 8, "feil side: veien som kan nås, blir ikke lagt"); Varene(g, "feil side");
}

// 30 folk og mange veier. Tallene skrives ut, og kravet er det samme som i land_test
static void Fart()
{
	for (const bool med : {false, true})
	{
		Bygd g; g.NyVerden(7, 41); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int y = -4; y <= 4; ++y) for (int x = -4; x <= 4; ++x) Juks::Avdekk(g, b.x + x * FELTB, b.y + y * FELTH, 30);
		if (med) for (int k = -5; k <= 5; ++k) { std::vector<std::pair<int, int>> l; for (int i = -60; i <= 60; ++i) { l.push_back({b.x + i, b.y + 6 * k}); l.push_back({b.x + 11 * k, b.y + i}); } while (g.LeggVei(l)) Juks::Veiene(g); }
		const Jobb J[] = {Jobb::Hogg, Jobb::Dyrk, Jobb::Fiske, Jobb::Gruve, Jobb::Utforsk, Jobb::Baer}; for (int i = 0; int(g.folk.size()) < 30 && i < 90; ++i) Juks::NyVoksen(g, i % 2, false, b.x, b.y + 2); for (size_t i = 0; i < g.folk.size(); ++i) g.GiJobb(g.folk[i].id, J[i % 6]);
		std::vector<double> t; double sum = 0; for (int i = 0; i < DOGN; ++i) { const double a = Naa(); g.Tikk(); t.push_back(Naa() - a); sum += t.back(); g.hendelser.clear(); } const double start = t[0]; t.erase(t.begin()); std::sort(t.begin(), t.end()); // i det første tikket finner alle tretti veien samtidig, i land som nettopp ble avdekket. Det tar fem ganger så lang tid som det nest verste, også uten veier, og har derfor sin egen grense
		double a = Naa(); g.Veiforslag(); const double vei = Naa() - a; a = Naa(); g.Bruforslag(); const double bru = Naa() - a;
		printf("%zu ruter vei: snitt %.3f ms, 99%% %.2f, verst %.2f ms per tikk, det første %.2f. Forslag til vei %.2f ms, til bru %.2f ms\n", g.veier.lagt.size(), sum / DOGN, t[t.size() * 99 / 100], t.back(), start, vei, bru); Krev(sum / DOGN < 3.0 && t.back() < 40.0 && start < 100.0, "fart");
	}
}

// ------------------------------------------------ helt ute ved kanten av landet
static void Kanten(uint32_t fro)
{
	const std::string hvor = "kanten " + std::to_string(fro); Bygd g; g.NyVerden(fro, 5); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); Juks::Avdekk(g, b.x, b.y, 1000); g.tikk = 100;
	std::vector<std::pair<int, int>> l; for (int x = 0; x < g.B; ++x) { l.push_back({x, 0}); l.push_back({x, g.H - 1}); } for (int y = 1; y < g.H - 1; ++y) { l.push_back({0, y}); l.push_back({g.B - 1, y}); }
	for (size_t i = 0; i < l.size(); i += 100) { g.LeggVei({l.begin() + i, l.begin() + std::min(l.size(), i + 100)}); Juks::Veiene(g); }
	const std::string s = g.Lagre(); Bygd h; Krev(h.Last(s), hvor + ": lagringen"); int gikk = 0, ved = 0; const int id = h.folk[0].id; // etter lasting regnes alle avstandene på nytt, med veien på plass
	std::vector<int> maal; for (const auto& [x, y] : l) if (h.Veien(x, y) && Juks::Henger(h, b.x, b.y + 1, x, y)) maal.push_back(y * h.B + x);
	for (size_t i = 0; i < maal.size(); i += maal.size() / 12 + 1)
	{
		Folk& f = *h.Finn(id); const int m = maal[i]; if (!h.GiOrdre(id, behov::Ordre::Gaa, m) || f.bane.empty()) continue;
		int sum = 0, px = f.tx, py = f.ty; for (size_t j = f.bane.size(); j--;) { const int r = f.bane[j]; sum += Skritt(h, px, py, r % h.B, r / h.B); px = r % h.B; py = r / h.B; ved += !px || !py || px == h.B - 1 || py == h.H - 1; }
		Krev(sum == Kortest(h, f.ty * h.B + f.tx, m), hvor + ": det finnes en raskere vei"); ++gikk; h.GiOrdre(id, behov::Ordre::Ingen); f.x = f.tx = m % h.B; f.y = f.ty = m / h.B; f.steg = 0; f.bane.clear();
	}
	Krev(gikk > 5 && ved > 20, hvor + ": for lite ble prøvd: " + std::to_string(maal.size()) + " ruter vei, " + std::to_string(gikk) + " turer, " + std::to_string(ved) + " ruter ved kanten");
}

int main()
{
	for (uint32_t f = 1; f <= 3; ++f) Kanten(f);
	for (uint32_t f = 1; f <= 6; ++f) for (Jobb j : {Jobb::Ingen, Jobb::Dyrk}) for (int stein : {30, 0}) Ledige(f, j, stein);
	Nettet(); Halvbru(); Oppaa(); Gravene(); Feilside(); Traakk(); Fart(); for (uint32_t f = 1; f <= 6; ++f) Veivalg(f); for (uint32_t f = 1; f <= 8; ++f) Bygda(f); Krev(andresiden > 0, "ingen bygd hadde ei bru til land ingen kunne nå");
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil > 0;
}
