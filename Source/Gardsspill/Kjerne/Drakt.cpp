#include "Drakt.h"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace gard::drakt
{
static constexpr int LERRET = 76, MIDT = 30, HUDER = 5, STUBB = 254, FAST = 129;
static constexpr const char* ENDELSER[STILLINGER] = {"", "_b", "_m", "_1", "_2", "_f", "_o", "_s", "_t", "_x"};

Stilling FraEndelse(const std::string& e) { for (int i = 0; i < STILLINGER; ++i) if (e == ENDELSER[i]) return Stilling(i); return Stilling::Vanlig; }

bool LangtSkjegg(const std::string& s) { return s == "stort" || s == "flettet" || s == "langt" || s == "to_fletter"; }
static bool IHanden(const std::string& n) { return n == "kurv" || n == "dukke" || n == "bamse" || n == "tresverd" || n == "vindmolle" || n == "bok"; } // legges fra seg når armen er i bruk

std::string Drakt::Nokkel() const
{
	std::ostringstream o; const char* S = ",";
	o << kropp << hud << S << int(haar) << S << iris << S << leppe << S << bak << S << foran << S << skjegg << S << hatt << S << ansikt << S << oye << S << bryn << S << nese << S << munn << S << fregner << foflekk << smilehull << gammel << vekst << graa << S << rynker << tenner << erme << venstre << S << hoyre << S << bein << S << sko << S << kappe << rygg << S << hansker << S << int(monster) << int(monsterBunn);
	for (const auto* l : {&liv, &nede}) { o << '/'; for (const Plagg& p : *l) o << p.navn << p.ekstra << S; }
	for (const auto* l : {&hals, &pynt}) { o << '/'; for (const std::string& p : *l) o << p << S; }
	for (int f : farge) o << S << f;
	return o.str();
}

// ------------------------------------------------ filen
bool Lager::Les(const uint8_t* data, size_t n)
{
	grunn.clear(); toy.clear(); fast.clear(); deler.clear(); size_t i = 0;
	const auto Ord = [&] { while (i < n && (data[i] == ' ' || data[i] == '\n')) ++i; std::string s; while (i < n && data[i] != ' ' && data[i] != '\n') s += char(data[i++]); return s; };
	const auto Tall = [&] { const std::string s = Ord(); int v = 0; for (char c : s) { if (c < '0' || c > '9' || v > 100000) return -1; v = v * 10 + c - '0'; } return s.empty() ? -1 : v; };
	const auto Farge = [](const std::string& s, size_t p, Rgb& f) {
		int v = 0;
		for (size_t j = p; j < p + 6; ++j)
		{
			const char c = s[j]; v *= 16;
			if (c >= '0' && c <= '9') v += c - '0';
			else if (c >= 'a' && c <= 'f') v += c - 'a' + 10;
			else if (c >= 'A' && c <= 'F') v += c - 'A' + 10;
			else return false;
		}
		f = {uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; return true;
	};
	if (Ord() != "DELER1") return false;
	for (auto* r : {&grunn, &toy}) { const int k = Tall(); if (k < 0 || k > 100) return false; for (int j = 0; j < k; ++j) { Ord(); const std::string s = Ord(); if (s.size() != 42) return false; Rampe q; for (size_t t = 0; t < 7; ++t) if (!Farge(s, t * 6, q.t[t])) return false; r->push_back(q); } }
	const int f = Tall(); if (f < 0 || f > STUBB - FAST) return false; for (int j = 0; j < f; ++j) { const std::string s = Ord(); Rgb q; if (s.size() != 6 || !Farge(s, 0, q)) return false; fast.push_back(q); }
	const int k = Tall(); if (k < 1 || k > 5000 || int(grunn.size()) != HUDER + int(Haarfarge::Graa) + 1 || int(toy.size()) != TOYER) return false;
	struct Hode { std::string navn; Del d; size_t n; }; std::vector<Hode> h;
	for (int j = 0; j < k; ++j) { Hode q; q.navn = Ord(); q.d.x = Tall(); q.d.y = Tall(); q.d.b = Tall(); q.d.h = Tall(); const int m = Tall(); if (m < 0 || q.d.x < 0 || q.d.y < 0 || q.d.b < 1 || q.d.h < 1 || q.d.x + q.d.b > LERRET || q.d.y + q.d.h > LERRET) return false; q.n = size_t(m); h.push_back(q); }
	++i; // linjeskiftet etter siste hode
	for (Hode& q : h)
	{
		if (i + q.n > n) return false;
		for (size_t j = 0; j + 1 < q.n; j += 2) q.d.p.insert(q.d.p.end(), data[i + j], data[i + j + 1]);
		if (q.d.p.size() != size_t(q.d.b * q.d.h)) return false; i += q.n; deler[q.navn] = std::move(q.d);
	}
	return i == n;
}

// ------------------------------------------------ farger
Lager::Rgb Lager::Bland(Rgb a, Rgb b, double t) { const auto F = [t](int x, int y) { return uint8_t(std::clamp(int(std::floor(x + (y - x) * t + 0.5)), 0, 255)); }; return {F(a.r, b.r), F(a.g, b.g), F(a.b, b.b)}; }

// Hudtonene ligger som fem faste ramper fra lys til mørk. Alt imellom blandes
Lager::Rampe Lager::Hud(int v) const
{
	static constexpr int STED[HUDER] = {0, 22, 48, 76, 100}; v = std::clamp(v, 0, 100); int i = 0; while (i < HUDER - 2 && v > STED[i + 1]) ++i;
	Rampe r; for (int t = 0; t < 7; ++t) r.t[t] = Bland(grunn[size_t(i)].t[t], grunn[size_t(i + 1)].t[t], double(v - STED[i]) / (STED[i + 1] - STED[i])); return r;
}

// ------------------------------------------------ rekkefølgen på lagene, bakerst først
std::vector<Lager::Steg> Lager::Rekke(const Drakt& d, Stilling s) const
{
	const bool barn = d.kropp == 'c', sitt = s == Stilling::Sitt || s == Stilling::Doser, lukk = s == Stilling::Blunk || s == Stilling::Doser, snakk = s == Stilling::Snakk || s == Stilling::Skvett, skjort = d.bein == "kort" || d.bein == "lang";
	const std::string K(1, d.kropp), G = s == Stilling::Gaa1 ? "1" : s == Stilling::Gaa2 ? "2" : "0", E(1, d.erme), H = barn ? "c" : d.kropp == 'k' || d.kropp == 'l' || d.kropp == 'f' ? "k" : "m", L = skjort && !barn ? K + "s" : K, bein = barn && d.bein == "lang" ? "kort" : d.bein;
	const int ned = sitt ? barn ? 7 : 11 : 0; std::vector<Steg> r;
	const auto Legg = [&](const std::string& n, bool ekstra = false) { r.push_back({n, ekstra, ned}); };
	const auto Beina = [&]
	{
		if (sitt) { r.push_back({skjort ? "skjort_" + K + "_kort_s_" + d.sko : "bukse_" + K + "_s_" + d.sko}); return; }
		r.push_back({skjort ? "skjort_" + K + "_" + bein + "_" + G + "_" + d.sko : bein + "_" + K + "_" + G + "_" + d.sko});
		for (const Plagg& p : d.nede)
		{
			if (p.navn == "bord" || (p.navn == "forklened" && skjort)) { if (skjort) r.push_back({p.navn + "_" + K + "_" + bein + "_" + G, p.ekstra}); }
			else r.push_back({p.navn + "_" + K, p.ekstra});
		}
	};
	if (!d.rygg.empty()) Legg("rygg_" + d.rygg);
	if (d.kappe) Legg("kappe_" + K, true);
	if (!d.bak.empty()) Legg("bak_" + d.bak);
	if (!sitt) Beina();
	Legg("hals_" + K); Legg("liv_" + L); for (const Plagg& p : d.liv) Legg(p.navn + "_" + L, p.ekstra);
	const std::string v = barn ? "ned" : d.venstre, h = barn ? "ned" : d.hoyre; const bool strak = s == Stilling::Frem || s == Stilling::Opp || s == Stilling::Skvett;
	Legg(s == Stilling::Skvett ? "arm_" + K + "_skvett_" + E : "arm_" + K + "_" + v + "_v" + G + "_" + E); if (!strak) Legg("arm_" + K + "_" + h + "_h" + G + "_" + E);
	const auto Nr = [](int n) { return "_" + std::to_string(n); }; const bool iSkjegg = d.skjegg == "kort" || LangtSkjegg(d.skjegg), dekt = iSkjegg || d.skjegg == "bart" || d.skjegg == "hestesko";
	Legg("ansikt_" + H + Nr(d.ansikt)); Legg("kinn_" + H); if (d.fregner) Legg("fregner"); if ((d.gammel || d.rynker) && !barn) Legg("rynker"); if (d.smilehull && !iSkjegg) Legg("smilehull"); if (d.foflekk && !iSkjegg) Legg("foflekk"); if (!d.skjegg.empty()) Legg("skjegg_" + d.skjegg);
	Legg((dekt ? std::string("munn_s") : "munn_" + H + Nr(d.munn)) + (snakk ? "_snakk" : d.tenner && !barn ? "_tenner" : dekt ? "_smil" : ""));
	Legg("nese_" + H + Nr(d.nese)); Legg("oye_" + H + Nr(d.oye) + (lukk ? "_lukket" : "_aapne")); Legg("bryn_" + H + Nr(d.bryn) + (d.gammel && !barn ? "_gammel" : ""));
	const bool hijab = std::find(d.pynt.begin(), d.pynt.end(), "hijab") != d.pynt.end(); if (hijab) Legg("hijab"); else if (!d.foran.empty()) Legg("foran_" + d.foran);
	if (!d.hatt.empty()) Legg("hatt_" + d.hatt);
	for (const std::string& n : d.hals) Legg(n + "_" + K, n == "kappekrage");
	for (const std::string& n : d.pynt) if (n != "hijab" && !(IHanden(n) && strak)) Legg(n);
	if (strak) Legg("arm_" + K + (s == Stilling::Frem ? "_frem_" : "_opp_") + E);
	if (sitt) Beina();
	return r;
}
std::vector<std::string> Lager::Lag(const Drakt& d, Stilling s) const { std::vector<std::string> ut; for (const Steg& q : Rekke(d, s)) ut.push_back(q.navn); return ut; }

// ------------------------------------------------ alder
// Barn i ulik alder er det samme bildet med færre eller flere rader i kroppen og beina, så hodet, håret og pikslene er like store hele veien
static constexpr int KORTERE[] = {38, 43, 50, 51}, LENGRE[] = {37, 40, 43, 48, 50, 51}, UNG[] = {40, 45, 56, 60, 64}; // de to første fra foten i 58, og den nesten voksne fra en voksen med foten i 71
int Lengde(const Drakt& d) { return d.kropp != 'c' ? d.vekst ? 0 : -int(std::size(UNG)) : d.vekst == 0 ? -int(std::size(KORTERE)) : d.vekst == 2 ? int(std::size(LENGRE)) : 0; }
static Bilde Voks(const Bilde& b, int vekst, bool barn)
{
	if (vekst == 1) return b;
	Bilde u; u.b = b.b; u.fotx = b.fotx; u.foty = b.foty; const auto Er = [](const auto& l, int r) { return std::find(std::begin(l), std::end(l), r) != std::end(l); };
	for (int y = 0; y < b.h; ++y)
	{
		const int fot = barn ? 58 : 71, rad = y + fot - b.foty, n = !barn ? !Er(UNG, rad) : vekst == 0 ? !Er(KORTERE, rad) : 1 + Er(LENGRE, rad); if (rad <= fot) u.foty += n - 1;
		for (int i = 0; i < n; ++i) { u.rgba.insert(u.rgba.end(), b.rgba.begin() + y * b.b * 4, b.rgba.begin() + (y + 1) * b.b * 4); ++u.h; }
	}
	return u;
}
Lager::Rampe Lager::Graanet(const Drakt& d) const
{
	Rampe r = grunn[size_t(HUDER + int(d.haar))]; const Rampe& g = grunn[size_t(HUDER + int(Haarfarge::Graa))];
	if (d.graa > 0 && !d.gammel) for (int t = 0; t < 7; ++t) r.t[t] = Bland(r.t[t], g.t[t], d.graa / 100.0); return r;
}

// ------------------------------------------------ bildet
Bilde Lager::Tegn(const Drakt& d, Stilling s) const
{
	const Rgb blekk{0x17, 0x11, 0x1d}, mork{0x1b, 0x12, 0x22}, hvit{255, 255, 255}; Rgb F[PLASSER][8] = {}; const auto Hex = [](uint32_t v) { return Rgb{uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; };
	const auto Sett = [&](Plass p, const Rampe& r) { for (int t = 0; t < 7; ++t) F[int(p)][t] = r.t[t]; F[int(p)][7] = Bland(r.t[0], blekk, 0.55); };
	for (int p = 0; p < PLASSER; ++p) Sett(Plass(p), toy[size_t(std::clamp(d.farge[p], 0, TOYER - 1))]);
	const Rampe hud = Hud(d.hud), haar = Graanet(d); Sett(Plass::Hud, hud); Sett(Plass::Haar, haar); Sett(Plass::Haand, d.hansker < 0 ? hud : toy[size_t(d.hansker)]);
	Rgb* X = F[int(Plass::HudX)]; X[0] = Bland(hud.t[1], blekk, 0.35); X[1] = Bland(hud.t[4], Hex(0xf0506a), 0.36); X[2] = Bland(hud.t[4], Hex(0xf0506a), 0.18); X[3] = Bland(hud.t[2], Hex(0x8a2f35), 0.4);
	Rgb* O = F[int(Plass::Oye)]; O[1] = Hex(d.iris); O[0] = Bland(O[1], mork, 0.6); O[2] = Bland(O[1], hvit, 0.35);
	Rgb* P = F[int(Plass::Leppe)]; P[1] = Bland(Hex(d.leppe), hud.t[3], 0.25); P[2] = Bland(P[1], X[0], 0.45); P[3] = Bland(P[1], hvit, 0.4);
	F[int(Plass::HaarX)][0] = d.gammel ? haar.t[2] : Bland(haar.t[1], mork, 0.25 * (100 - d.graa) / 100);

	const bool barn = d.kropp == 'c'; const int H = barn ? 60 : LERRET, bakke = H - (barn ? 2 : 5), pynt = int(Plass::Pynt);
	std::vector<Rgb> f(LERRET * LERRET); std::vector<uint8_t> a(LERRET * LERRET);
	for (const Steg& q : Rekke(d, s))
	{
		const auto i = deler.find(q.navn); if (i == deler.end()) continue; const Del& e = i->second;
		for (int j = 0; j < e.h; ++j) for (int k = 0; k < e.b; ++k)
		{
			const int c = e.p[size_t(j * e.b + k)], x = e.x + k, y0 = e.y + j, y = y0 + q.ned; if (!c || y >= H || (q.ned && y >= bakke)) continue;
			const size_t n = size_t(y * LERRET + x);
			if (c == STUBB) { if (a[n]) f[n] = Bland(f[n], haar.t[1], (x + y) % 2 ? 0.42 : 0.28); continue; }
			const bool svak = d.rynker && !d.gammel && q.navn == "rynker"; const Rgb under = f[n];
			if (c >= FAST) { f[n] = fast[size_t(c - FAST)]; if (svak) f[n] = Bland(under, f[n], 0.5); a[n] = 1; continue; }
			int p = (c - 1) / 8, t = (c - 1) % 8; if (q.ekstra && p == int(Plass::Lag)) p = int(Plass::Ekstra);
			// mønsteret følger stoffet, ikke kroppen
			const Monster m = p == int(Plass::Topp) || (p == int(Plass::Arm) && d.farge[p] == d.farge[int(Plass::Topp)] && d.erme != 't') ? d.monster : p == int(Plass::Bunn) ? d.monsterBunn : Monster::Ingen; const auto Morkere = [&] { t = std::max(0, t - 1); };
			if (t < 7) switch (m)
			{
			case Monster::Rute: if ((x >> 2) & 1) Morkere(); if ((y0 >> 2) & 1) Morkere(); break;
			case Monster::Strikk: if ((x + (y0 & 1)) % 3 == 0) Morkere(); break;
			case Monster::Stripe: if ((y0 >> 1) % 3 == 0) p = pynt; break;
			case Monster::Prikk: if (y0 % 4 == 1 && (x + (y0 & 4)) % 6 == 0) { p = pynt; t = std::min(6, t + 1); } break;
			case Monster::Islender: { const int r = y0 - (barn ? 34 : 36); if (r == 0 || r == 4 || (r > 0 && r < 4 && (x + (r == 2 ? 1 : 0)) % (r == 2 ? 2 : 4) == 0)) p = pynt; if ((x + (y0 & 1)) % 3 == 0) Morkere(); break; }
			default: break;
			}
			f[n] = svak ? Bland(under, F[p][t], 0.5) : F[p][t]; a[n] = 1;
		}
	}
	// omrisset er blekk, tynt og likt overalt
	const auto Har = [&](int x, int y) { return x >= 0 && y >= 0 && x < LERRET && y < H && a[size_t(y * LERRET + x)]; };
	int x0 = LERRET, y0 = LERRET, x1 = -1, y1 = -1; std::vector<size_t> kant;
	for (int y = 0; y < H; ++y) for (int x = 0; x < LERRET; ++x) if (Har(x, y)) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); if (!Har(x - 1, y) || !Har(x + 1, y) || !Har(x, y - 1) || !Har(x, y + 1)) kant.push_back(size_t(y * LERRET + x)); }
	for (size_t n : kant) f[n] = blekk;
	Bilde u; if (x1 < 0) return u; u.b = x1 - x0 + 1; u.h = y1 - y0 + 1; u.fotx = MIDT - x0; u.foty = (barn ? 58 : 71) - y0; u.rgba.resize(size_t(u.b * u.h * 4));
	for (int y = 0; y < u.h; ++y) for (int x = 0; x < u.b; ++x) { const size_t n = size_t((y + y0) * LERRET + x + x0), m = size_t((y * u.b + x) * 4); if (a[n]) { u.rgba[m] = f[n].r; u.rgba[m + 1] = f[n].g; u.rgba[m + 2] = f[n].b; u.rgba[m + 3] = 255; } }
	return Voks(u, d.vekst, barn);
}

Bilde Lager::Omriss(const Bilde& b) const
{
	Bilde u; u.b = b.b + 2; u.h = b.h + 2; u.fotx = b.fotx + 1; u.foty = b.foty + 1; u.rgba.resize(size_t(u.b * u.h * 4));
	const auto Har = [&](int x, int y) { return x >= 0 && y >= 0 && x < b.b && y < b.h && b.rgba[size_t((y * b.b + x) * 4 + 3)]; };
	for (int y = 0; y < u.h; ++y) for (int x = 0; x < u.b; ++x) { const int X = x - 1, Y = y - 1; if (!Har(X, Y) && (Har(X - 1, Y) || Har(X + 1, Y) || Har(X, Y - 1) || Har(X, Y + 1))) std::fill_n(u.rgba.begin() + (y * u.b + x) * 4, 4, uint8_t(255)); }
	return u;
}
}
