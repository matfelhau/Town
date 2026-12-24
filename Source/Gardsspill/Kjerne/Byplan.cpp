#include "Byplan.h"
#include <algorithm>
#include <cmath>

namespace gard::byplan
{
static uint32_t Miks(uint32_t a, uint32_t b) { a ^= b * 0x9E3779B1u; a = (a ^ (a >> 15)) * 0x2C1B3C6Du; a = (a ^ (a >> 12)) * 0x297A2D39u; return a ^ (a >> 15); }
static int Tall(uint32_t a, uint32_t b, int n) { return int(Miks(a, b) % uint32_t(n)); } // fra 0 til n - 1, alltid det samme

Grunnlag Fra(const nabo::By& b, int dag)
{
	Grunnlag g{b.x, b.y, b.fro, b.biom}; g.hus = b.hus; g.folk = b.Folk() + b.ute; g.lever = b.lever; g.alder = std::max(0, (b.lever ? dag : b.forlatt) - b.grunnlagt) / nabo::AAR; g.taarn = b.stridslyst > 60 && b.hus >= 5; return g;
}
Grunnlag Fra(const nabo::By& b, const nabo::Vet& k, int dag)
{
	Grunnlag g = Fra(b, dag); g.hus = k.hus; g.folk = k.folk; g.lever = k.lever; g.taarn = b.stridslyst > 60 && k.hus >= 5; g.alder = std::max(0, k.dag - b.grunnlagt) / nabo::AAR; return g;
}

// ------------------------------------------------ gatene og tomtene
Plan Lag(const Grunnlag& g, const Fri& fri)
{
	Plan p; p.av = g; const auto rad = [&](int r) -> Plan::Rad& { return p.rader[r + RADER]; }; constexpr int LANGT = 1 + TOMTER * TOMT;
	const auto gatelengde = [&](int r) { Plan::Rad& q = rad(r); q = {true, 0, 0}; const int y = g.y + r * GATE; while (q.til < LANGT && fri(g.x + q.til + 1, y)) ++q.til; while (q.fra > -LANGT && fri(g.x + q.fra - 1, y)) --q.fra; };
	// hovedgaten går til første hinder i hver retning
	gatelengde(0); for (int vei : {-1, 1}) for (int r = vei; std::abs(r) <= RADER; r += vei) { bool ok = true; for (int j = 1; j <= GATE; ++j) ok = ok && fri(g.x, g.y + (r - vei) * GATE + vei * j); if (!ok) break; gatelengde(r); }

	struct Tomt { int x, r, vei, k; uint32_t fro; double vekt; }; std::vector<Tomt> hus, jorder;
	const auto passer = [&](int x, int y, int b, int h) { for (int j = 0; j < h; ++j) for (int i = 0; i < b; ++i) if (!fri(x + i, y + j)) return false; return true; };
	const auto naas = [&](int r, int x) { const Plan::Rad& q = rad(r); return q.fri && x - g.x >= q.fra && x - g.x <= q.til; }; // kommer man dit langs gaten?
	for (int r = -RADER; r <= RADER; ++r) for (int vei : {-1, 1}) for (int k = 0; k < TOMTER; ++k)
	{
		if (r == 0 && k < 2) continue; // torget med bål, lager, vakttårn og graver
		const int x = vei > 0 ? g.x + 2 + k * TOMT : g.x - 1 - (k + 1) * TOMT; const uint32_t fro = Miks(Miks(g.fro, uint32_t(r + 40) * 97u), uint32_t(vei * (k + 1) + 20));
		const double langt = std::abs(r) * 1.15 + k + Tall(fro, 1, 80) * 0.01; const Tomt t{x, r, vei, k, fro, langt}; (langt > 1.7 && Tall(fro, 2, 5) < 2 ? jorder : hus).push_back(t); // noen tomter er alltid jorder, så et hus aldri kommer oppå en åker
	}
	const auto naermest = [](const Tomt& a, const Tomt& b) { return a.vekt < b.vekt; }; std::sort(hus.begin(), hus.end(), naermest); std::sort(jorder.begin(), jorder.end(), naermest);

	const int vil = std::max(g.lever ? 1 : 3, g.hus);
	for (const Tomt& t : hus)
	{
		if (p.hus >= vil) break;
		Sted s; s.slag = g.lever ? Slag::Hus : Slag::Ruin; s.fro = t.fro; const Husstil st = Stil(s, g.biom); const int rom = 2 * (st.hoyre + st.venstre); s.b = 4 + rom; s.h = 3; s.gate = g.y + t.r * GATE;
		s.x = t.x + Tall(t.fro, 3, TOMT - s.b); s.y = s.gate - 4 - Tall(t.fro, 4, 2); s.dor = s.x + (st.venstre ? 2 : 0) + 1; if (!naas(t.r, s.dor - 1) || !naas(t.r, s.dor + 2) || !passer(s.x, s.y, s.b, s.gate - s.y)) continue;
		s.nr = p.hus++; p.steder.push_back(s);
	}
	int nr = 0; for (const Tomt& t : jorder) // ett jorde for hver sjette
	{
		if (nr >= (g.folk + 5) / 6) break;
		Sted s{Slag::Aaker, t.x + 1 - (t.vei < 0), g.y + t.r * GATE - 4 - Tall(t.fro, 4, 2), 6, 3, g.y + t.r * GATE, 0, t.fro, nr}; s.dor = s.x + 2; if (!naas(t.r, s.x) || !naas(t.r, s.x + s.b - 1) || !passer(s.x, s.y, s.b, s.gate - s.y)) continue;
		++nr; p.steder.push_back(s);
	}
	// torget. Bålet er alltid der, for hovedgaten går forbi
	const auto torg = [&](Slag slag, int x, int y, int b, int h, int n) { Sted s{slag, g.x + x, g.y + y, b, h, g.y, g.x + x + b / 2, Miks(g.fro, uint32_t(slag) * 31u + uint32_t(n)), n}; if (naas(0, s.dor) && passer(s.x, s.y, b, h)) p.steder.push_back(s); };
	const int side = Tall(g.fro, 5, 2) ? 1 : -1; if (g.lever) { torg(Slag::Baal, side * 4, -2, 1, 1, 0); torg(Slag::Lager, side > 0 ? -7 : 4, -3, 3, 2, 0); }
	if (g.taarn && g.lever) torg(Slag::Taarn, side > 0 ? 12 : -14, -4, 3, 2, 0);
	const int graver = std::min(g.lever ? 10 : 14, g.alder / 2 + (g.lever ? 0 : 4)); for (int i = 0; i < graver; ++i) torg(Slag::Grav, (side > 0 ? -17 : 8) + i % 5 * 2, -5 + i / 5 * 2, 1, 1, i);
	{ int sor = 0; while (sor < RADER && rad(sor + 1).fri) ++sor; const int y = g.y + sor * GATE + 1; if (fri(g.x + 2, y)) p.steder.push_back({Slag::Skilt, g.x + 2, y, 1, 1, g.y + sor * GATE, g.x + 2, g.fro, 0}); }

	std::sort(p.steder.begin(), p.steder.end(), [](const Sted& a, const Sted& b) { return a.y + a.h != b.y + b.h ? a.y + a.h < b.y + b.h : a.x < b.x; });
	// gatene er bare så lange som noen bruker dem, så byen ikke har tomme veier ut i skogen
	Plan::Rad kort[2 * RADER + 1]; int nord = 0, sor = 0; for (const Sted& s : p.steder) { const int r = (s.gate - g.y) / GATE; Plan::Rad& q = kort[r + RADER]; q.fri = true; q.fra = std::min({q.fra, s.dor - (s.slag == Slag::Hus) - g.x, s.slag == Slag::Aaker ? s.x - g.x : 0}); q.til = std::max({q.til, s.dor + 2 * (s.slag == Slag::Hus) - g.x, s.slag == Slag::Aaker ? s.x + s.b - 1 - g.x : 0}); nord = std::min(nord, r); sor = std::max(sor, r); }
	for (int r = nord; r <= sor; ++r) kort[r + RADER].fri = true;
	for (int i = 0; i <= 2 * RADER; ++i) p.rader[i] = kort[i]; rad(0).fri = true;
	p.x0 = g.x - 2; p.x1 = g.x + 2; p.y0 = g.y + nord * GATE - 2; p.y1 = g.y + sor * GATE + 2;
	for (const Sted& s : p.steder) { p.x0 = std::min(p.x0, s.x - 1); p.x1 = std::max(p.x1, s.x + s.b); p.y0 = std::min(p.y0, s.y - 1); p.y1 = std::max(p.y1, s.y + s.h); }
	return p;
}

bool Plan::Gate(int rx, int ry) const
{
	const int d = ry - av.y, r = d >= 0 ? (d + GATE / 2) / GATE : -((-d + GATE / 2) / GATE); if (std::abs(r) > RADER) return false;
	const Rad& q = rader[r + RADER]; if (q.fri && d == r * GATE && rx - av.x >= q.fra && rx - av.x <= q.til) return true;
	if (rx != av.x) return false;
	const int ned = d >= 0 ? d / GATE : -((-d + GATE - 1) / GATE), opp = d >= 0 ? (d + GATE - 1) / GATE : -(-d / GATE); return std::max(std::abs(ned), std::abs(opp)) <= RADER && rader[ned + RADER].fri && rader[opp + RADER].fri;
}
bool Plan::Ryddet(int rx, int ry) const
{
	if (rx < x0 - 1 || rx > x1 + 1 || ry < y0 - 1 || ry > y1 + 1) return false;
	for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) if (Gate(rx + i, ry + j)) return true;
	if (std::abs(rx - av.x) <= TOMT && ry >= av.y - 5 && ry <= av.y) return true; // torget
	for (const Sted& s : steder) if (rx >= s.x - 1 && rx <= s.x + s.b && ry >= s.y - (s.slag == Slag::Hus || s.slag == Slag::Ruin ? 2 : 1) && ry <= std::max(s.y + s.h, s.gate)) return true;
	return false;
}

// Hvert landskap har sine materialer og farger, så man kjenner igjen hvor en by hører til
Husstil Stil(const Sted& s, Biom biom)
{
	static const struct { const char *vegg[3], *tak[3]; } B[ALLE_BIOMER] = {{{"tommer", "tommer", "puss"}, {"rod", "gronn", "gul"}}, {{"puss", "puss", "tommer"}, {"gul", "rod", "gul"}}, {{"stein", "stein", "tommer"}, {"bla", "gronn", "bla"}}, {{"tommer", "tommer", "tommer"}, {"gronn", "lilla", "gronn"}}, {{"tommer", "puss", "stein"}, {"rod", "gul", "gronn"}},
		{{"puss", "stein", "puss"}, {"bla", "rod", "bla"}}, {{"stein", "tommer", "stein"}, {"bla", "lilla", "bla"}}, {{"puss", "puss", "tommer"}, {"rosa", "lilla", "rosa"}}, {{"puss", "stein", "puss"}, {"rod", "rod", "gul"}}, {{"stein", "stein", "stein"}, {"rod", "lilla", "rod"}}, {{"tommer", "tommer", "stein"}, {"gronn", "gronn", "rosa"}}, {{"puss", "puss", "stein"}, {"gul", "gul", "rod"}}, {{"tommer", "tommer", "tommer"}, {"gul", "gronn", "gul"}}, {{"puss", "stein", "tommer"}, {"bla", "gul", "bla"}}, {{"puss", "puss", "puss"}, {"rosa", "bla", "rosa"}}};
	static const char* DOR[] = {"gront", "rod", "gul", "lilla"}; const auto& v = B[std::clamp(int(biom), 0, ALLE_BIOMER - 1)]; Husstil h; h.vegg = v.vegg[Tall(s.fro, 11, 3)]; h.tak = v.tak[Tall(s.fro, 12, 3)]; h.dor = DOR[Tall(s.fro, 13, 4)];
	const int rom = Tall(s.fro, 14, 6); h.hoyre = rom == 0; h.venstre = rom == 1; h.etasje = Tall(s.fro, 15, 5) == 0; h.blomster = Tall(s.fro, 16, 3) == 0; h.lykt = Tall(s.fro, 17, 2) == 0; return h;
}

std::vector<Bit> Husbiter(const Husstil& h, bool lys, bool vinter)
{
	std::vector<Bit> ut; const double opp = h.etasje ? -46 : 0; const std::string v = h.vegg, t = h.tak, vindu = lys ? "h_vindu_l" : "h_vindu"; const auto legg = [&](const std::string& n, double x = 0, double y = 0, bool s = false) { ut.push_back({n, x, y, s}); };
	legg("h_pipe", 0, opp); for (int s = 1; s >= 0; --s) if (s ? h.venstre : h.hoyre) { legg("h_rom_" + v, 0, 0, s == 1); if (vinter) legg("h_rom_sno", 0, 0, s == 1); legg(vindu, s ? -99 : 99, -16, s == 1); legg("h_romtak_" + t, 0, 0, s == 1); if (vinter) legg("h_romtak_sno", 0, 0, s == 1); }
	legg("h_vegg_" + v); if (vinter) legg("h_vegg_sno"); legg(std::string("h_dor_") + h.dor); legg(vindu, -39, -18); legg(vindu, 40, -18); if (h.etasje) { legg("h_etasje_" + v); for (int x : {-38, 0, 38}) legg(vindu, x, -71); }
	if (h.lykt) legg(lys ? "h_lykt_l" : "h_lykt"); if (h.blomster) { legg("h_blomster"); if (h.etasje) legg("h_blomster", 0, opp); } legg("h_tak_" + t, 0, opp); if (vinter) legg("h_tak_sno", 0, opp); return ut;
}
std::vector<Flekk> Sti(const Plan& p, int rx, int ry)
{
	// åtte strimler på fire piksler, på langs av gaten. Enden av hver er tilfeldig der det er gress ved siden av
	std::vector<Flekk> ut; const bool v = p.Gate(rx - 1, ry), h = p.Gate(rx + 1, ry), o = p.Gate(rx, ry - 1), u = p.Gate(rx, ry + 1), bort = v || h; const uint32_t fro = Miks(Miks(p.av.fro, uint32_t(rx)), uint32_t(ry) + 77u);
	for (int k = 0; k < 8; ++k)
	{
		// kanten holder seg lik to strimler av gangen, så den ser tråkket ut og ikke revet
		const uint32_t s = Miks(fro, uint32_t(k / 2)); const int inn = Tall(s, 1, 2), ut_ = Tall(s, 2, 2); int a = (bort ? o : v) ? 0 : inn, b = (bort ? u : h) ? 8 : 8 - ut_; if (bort ? ((!v && k == 0) || (!h && k == 7)) : ((!o && k == 0) || (!u && k == 7))) { a += 2; b -= 2; } if (b <= a) continue;
		ut.push_back(bort ? Flekk{k * 4, a * 4, 4, (b - a) * 4, 0} : Flekk{a * 4, k * 4, (b - a) * 4, 4, 0}); if (Tall(s, 3 + uint32_t(k % 2), 5) < 2) { const int c = a + Tall(s, 5 + uint32_t(k), b - a); ut.push_back(bort ? Flekk{k * 4, c * 4, std::min(8, 32 - k * 4), 4, 1 + k % 3 / 2} : Flekk{c * 4, k * 4, std::min(8, 32 - c * 4), 4, 1 + k % 3 / 2}); }
	}
	return ut;
}

// ------------------------------------------------ folkene
// Et sted å være: føttene, og gaten man kommer fra. Fra stedet går man rett ned eller opp til gaten, og derfra langs gatene
struct Punkt { double x = 0, y = 0; int gate = 0; Gjor gjor = Gjor::Staar; bool mot = false; };
struct Arbeid { std::vector<const Sted*> hus, jorder; const Sted *baal = nullptr, *lager = nullptr, *taarn = nullptr; };

static Punkt Dor(const Plan& p, const Arbeid& a, const Innbygger& q, bool inne)
{
	if (a.hus.empty()) return {p.av.x + 0.5, p.av.y + 0.5, p.av.y, inne ? Gjor::Inne : Gjor::Staar};
	const Sted& s = *a.hus[size_t(q.nr) % a.hus.size()]; static constexpr double VED[] = {-0.95, 0.95, -1.75, 1.75}; const int k = q.nr / int(a.hus.size()) % 4; return {s.dor + 1.0 + (inne ? 0.0 : VED[k]), s.y + s.h + (inne ? 0.02 : 0.42 + k / 2 * 0.12), s.gate, inne ? Gjor::Inne : Gjor::Prater, k % 2 == 1}; // de som bor sammen, står på hver sin plass
}
static Punkt Torget(const Plan& p, const Arbeid& a, int nr, bool sitter)
{
	// rundt bålet på de tre sidene som ikke er bak det, så veien dit er fri. nr er plassen i listen over folk, så ingen sitter oppå hverandre før det er flere enn 24
	static constexpr double PLASS[12][2] = {{1.35, 0.15}, {0.5, 1.05}, {2.3, -0.2}, {2.2, 0.75}, {1.35, 1.2}, {1.7, -0.75}, {3.1, 0.35}, {2.75, -0.85}, {3.0, 1.2}, {2.15, 1.4}, {0.95, 1.45}, {3.5, -0.3}};
	const bool venstre = nr % 2 == 1; const double* q = PLASS[nr / 2 % 12]; return {(a.baal ? a.baal->x : p.av.x) + 0.5 + (venstre ? -q[0] : q[0]), std::min((a.baal ? a.baal->y : p.av.y - 2) + 0.9 + q[1], p.av.y + 0.6), p.av.y, sitter ? Gjor::Sitter : Gjor::Prater, !venstre};
}
static Punkt Skogen(const Plan& p, uint32_t fro)
{
	// der en gate slutter, begynner skogen
	int r = Tall(fro, 23, 2 * RADER + 1); for (int k = 0; k <= 2 * RADER && !p.rader[r].fri; ++k) r = (r + 1) % (2 * RADER + 1); const Plan::Rad& q = p.rader[r]; const bool v = Tall(fro, 24, 2) == 1; const int y = p.av.y + (r - RADER) * GATE; return {p.av.x + (v ? q.fra + 0.2 : q.til + 0.8), y + 0.5, y, Gjor::Hogger, v};
}

constexpr int DEL = (NATT - 400) / 5;             // dagen har fem deler: hjemme, arbeid, mat, arbeid og kveld. Den lengste veien i en by tar kortere tid enn en del, og alle er hjemme før det blir morgen
static_assert(DEL > (2 * (1 + TOMTER * TOMT) + 2 * RADER * GATE + 12) * TAKT);
static Punkt Hvor(const Plan& p, const Arbeid& a, const Innbygger& q, int nr, int dag, int del, bool vinter)
{
	const uint32_t s = Miks(q.fro, uint32_t(q.nr)), idag = Miks(s, uint32_t(dag)); const int rolle = Tall(s, 31, 100); const bool barn = q.alder < nabo::VOKSEN, gammel = q.alder >= nabo::GAMMEL, vakt = !barn && !gammel && a.taarn && rolle >= 92;
	if (vakt && del != 2) return {a.taarn->x + a.taarn->b * 0.5 + (Tall(s, 32, 3) - 1) * 0.9, a.taarn->y + a.taarn->h + 0.45, a.taarn->gate, Gjor::Vakt, Tall(idag, 33, 2) == 0}; // holder utkikk om natten også
	if (del >= 5 || del < 0 || (barn && q.alder < 2)) return Dor(p, a, q, true); // de minste er inne
	if (del == 0) return Dor(p, a, q, Tall(idag, 34, 2) == 0);
	if (del == 2) return Tall(idag, 35, 3) ? Torget(p, a, nr, true) : Dor(p, a, q, false);
	if (del == 4) return Tall(idag, 36, 4) ? Torget(p, a, nr, Tall(idag, 37, 2) == 0) : Dor(p, a, q, false);
	if (barn) { const int y = p.av.y; return {p.av.x + (Tall(idag, 38 + uint32_t(del), 60) - 30) * 0.08 + 0.5, y + 0.5, y, Gjor::Leker, Tall(idag, 39, 2) == 0}; }
	if (gammel) return Tall(idag, 40, 2) ? Torget(p, a, nr, true) : Dor(p, a, q, false);
	if (rolle < 50 && !vinter && !a.jorder.empty()) { const Sted& j = *a.jorder[size_t(Tall(s, 41, int(a.jorder.size())))]; return {j.x + 0.4 + Tall(idag, 42 + uint32_t(del), 52) * 0.1, j.y + 0.8 + Tall(idag, 52 + uint32_t(del), 3), j.gate, Gjor::Dyrker, Tall(idag, 43, 2) == 0}; }
	if (rolle < 35) return Tall(idag, 46, 2) ? Torget(p, a, nr, true) : Dor(p, a, q, false); if (rolle < 50) return Skogen(p, s); // uten jorder å stelle, og om vinteren: noen hogger ved, og resten holder seg hjemme eller ved bålet
	if (rolle < 65 && a.lager) return {a.lager->x + 0.4 + Tall(idag, 44, 22) * 0.1, a.lager->y + a.lager->h + 0.4, a.lager->gate, Gjor::Baerer, Tall(idag, 45, 2) == 0};
	if (rolle < 85) return Skogen(p, s);
	return Dor(p, a, q, false);
}

// Hvor alle er i en del av dagen. De som bærer, leker eller hogger, flytter seg litt til siden når noen alt står der
static std::vector<Punkt> Plasser(const Plan& p, const Arbeid& a, const nabo::Folkeflokk& folk, int dag, int del, bool vinter)
{
	std::vector<Punkt> ut; ut.reserve(folk.size()); std::vector<size_t> flytt; for (const Innbygger& q : folk) { ut.push_back(Hvor(p, a, q, int(ut.size()), dag, del, vinter)); const Gjor g = ut.back().gjor; if (g == Gjor::Baerer || g == Gjor::Leker || g == Gjor::Hogger) flytt.push_back(ut.size() - 1); }
	std::vector<bool> staar(ut.size(), true); for (const size_t i : flytt) staar[i] = false;
	std::stable_partition(flytt.begin(), flytt.end(), [&](size_t i) { return ut[i].gjor != Gjor::Baerer; }); // de som bærer, har plass bak seg og går sist
	for (const size_t i : flytt)
	{
		Punkt& u = ut[i]; const double x = u.x, y = u.y, vei = u.gjor == Gjor::Hogger ? (u.mot ? 1 : -1) : 0; // hoggerne står innover langs gaten, der det alltid er tørt, og de andre til en av sidene
		const auto opptatt = [&] { for (size_t j = 0; j < ut.size(); ++j) if (staar[j] && ut[j].gjor != Gjor::Inne && std::abs(ut[j].x - u.x) < 0.6 && std::abs(ut[j].y - u.y) < 0.5) return true; return false; };
		const bool baerer = u.gjor == Gjor::Baerer; // er det fullt foran lageret, står de bak hverandre
		for (int k = 1; k <= (baerer ? 26 : 8) && opptatt(); ++k) { const int n = baerer ? k % 9 : k; u.x = x + (vei != 0 ? vei * k * 0.6 : (n + 1) / 2 * (n % 2 ? 0.6 : -0.6)); if (baerer) u.y = y + k / 9 * 0.5; }
		staar[i] = true;
	}
	return ut;
}

std::vector<Figur> Folk(const Plan& p, const nabo::Folkeflokk& folk, int dag, int tikk, bool vinter)
{
	std::vector<Figur> ut; if (!p.av.lever) return ut;
	Arbeid a; for (const Sted& s : p.steder) if (s.slag == Slag::Hus) a.hus.push_back(&s); else if (s.slag == Slag::Aaker) a.jorder.push_back(&s); else if (s.slag == Slag::Baal) a.baal = &s; else if (s.slag == Slag::Lager) a.lager = &s; else if (s.slag == Slag::Taarn) a.taarn = &s;
	const auto nr = [](const Sted* x, const Sted* y) { return x->nr < y->nr; }; std::sort(a.hus.begin(), a.hus.end(), nr); std::sort(a.jorder.begin(), a.jorder.end(), nr); ut.reserve(folk.size());
	tikk = std::clamp(tikk, 0, DOGN - 1);
	std::vector<std::pair<int, std::vector<Punkt>>> deler; // to eller tre av dem er i bruk om gangen, for ikke alle går samtidig
	const auto stedet = [&](int nr_, int del) { for (const auto& [d, l] : deler) if (d == del) return l[size_t(nr_)]; deler.push_back({del, Plasser(p, a, folk, del < -1 ? dag - 1 : dag, del < -1 ? 5 : del, vinter)}); return deler.back().second[size_t(nr_)]; }; // -2 er natten før
	int plass = -1; for (const Innbygger& q : folk)
	{
		++plass;
		// alle går til litt ulik tid. Den som går, følger gatene, og er der en strekning av veien etter så mange tikk
		const uint32_t s = Miks(q.fro, uint32_t(q.nr)); const int sen = 10 + Tall(s, 51, DEL / 3), t = tikk - sen, del = t < 0 ? -1 : std::min(5, t / DEL); const Punkt til = stedet(plass, del), fra = stedet(plass, del - 1);
		Figur f{q, til.x, til.y, til.gjor, til.mot}; const double spor = (Tall(s, 52, 7) - 3) * 0.1, gx = p.av.x + 0.5 + spor, gy = 0.5 + spor;
		if (t >= 0 && (fra.x != til.x || fra.y != til.y))
		{
			std::vector<std::pair<double, double>> vei{{fra.x, fra.y}, {fra.x, fra.gate + gy}}; if (fra.gate != til.gate) { vei.push_back({gx, fra.gate + gy}); vei.push_back({gx, til.gate + gy}); } vei.push_back({til.x, til.gate + gy}); vei.push_back({til.x, til.y});
			double igjen = double(t - del * DEL) / TAKT; for (size_t i = 0; i + 1 < vei.size(); ++i)
			{
				const double dx = vei[i + 1].first - vei[i].first, dy = vei[i + 1].second - vei[i].second, l = std::abs(dx) + std::abs(dy); if (igjen >= l) { igjen -= l; continue; }
				f.x = vei[i].first + dx * igjen / l; f.y = vei[i].second + dy * igjen / l; f.gjor = Gjor::Gaar; f.mot = dx != 0 ? dx < 0 : til.x < fra.x; break;
			}
		}
		ut.push_back(f);
	}
	return ut;
}

// ------------------------------------------------ flokker
Leir Besok(const nabo::Flokk& f, int x, int y, const Fri& fri)
{
	Leir l{x - 1.3, y + 0.7, {}}; const double mx = x + 0.7, my = y + 0.6; int nr = 0;
	// en halv ring ved siden av vogna, og så en større. Den første snakker med bygda
	for (int ring = 1; ring < 8 && nr < int(f.hvem.size()); ++ring) for (int k = 0; k < 2 + ring * 2 && nr < int(f.hvem.size()); ++k)
	{
		const int i = (k + 1) / 2 * (k % 2 ? 1 : -1); const double vinkel = i * 0.62 / ring, px = mx + std::sin(vinkel) * ring * 1.9, py = my + std::cos(vinkel) * ring * 0.85; if (!fri(int(std::floor(px)), int(std::floor(py)))) continue;
		l.folk.push_back({f.hvem[size_t(nr)], px, py, nr % 3 == 2 ? Gjor::Sitter : nr % 3 ? Gjor::Prater : Gjor::Staar, px > mx}); ++nr;
	}
	return l;
}
std::vector<Figur> Rekke(const nabo::Flokk& f, const std::function<ferdsel::Punkt(double)>& ved, const Fri& vann, const Fri& stengt)
{
	constexpr double SE = 0.25; std::vector<Figur> ut; ut.reserve(f.hvem.size()); const auto vaat = [&](double x, double y) { return vann(int(std::floor(x)), int(std::floor(y))); }; const auto trangt = [&](double x, double y) { return vaat(x, y) || stengt(int(std::floor(x)), int(std::floor(y))); };
	for (size_t i = 0; i < f.hvem.size(); ++i)
	{
		const double bak = double((i + 1) / 2) * 1.1; const ferdsel::Punkt p = ved(bak), q = ved(bak + SE); double dx = p.x - q.x, dy = p.y - q.y; const double l = std::hypot(dx, dy); if (l < 1e-6) { dx = 1; dy = 0; } else { dx /= l; dy /= l; }
		double x = p.x, y = p.y; if (const double tvers = i == 0 ? 0 : (i % 2 ? -0.45 : 0.45); !trangt(x - dy * tvers, y + dx * tvers * 0.8)) { x -= dy * tvers; y += dx * tvers * 0.8; }
		if (!vaat(x, y)) ut.push_back({f.hvem[i], x, y, Gjor::Gaar, dx < 0});
	}
	return ut;
}
}
