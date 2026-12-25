#include "Ulv.h"
#include <algorithm>
#include <cstdlib>
#include <istream>
#include <ostream>

namespace gard::ulv
{
static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
static_assert(HVILE >= 1 && SKADE < 50 && TIDLIGST > 1, "ingen skal dø av ett bitt, og ikke den første natten");

static uint32_t Bland(uint32_t z) { z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; return z ^ (z >> 16); }
static int Kast(uint32_t& s, int n) { s += 0x9E3779B9u; return int(Bland(s) % uint32_t(n)); }
static int Avst(int a, int b, int c, int d) { return std::max(std::abs(a - c), std::abs(b - d)); }

// ------------------------------------------------ når de kommer
int Sjansen(const Ulvene& u, const Kveld& k)
{
	if (u.ute || k.dag < TIDLIGST || k.folk < MINST_BYGD || k.dag - u.sist < HVILE || u.bestand < 2) return 0;
	return std::clamp((k.vinter ? SJANSE_VINTER : SJANSE) * k.fare / 100 * std::min(u.bestand, BESTAND) / BESTAND, 0, 90);
}

bool Kommer(Ulvene& u, const Kveld& k, uint32_t slump)
{
	if (u.bestand >= BESTAND) u.nyUlv = k.dag; else if (k.dag - u.nyUlv >= NY_ULV) { ++u.bestand; u.nyUlv = k.dag; }
	uint32_t s = slump; return Kast(s, 100) < Sjansen(u, k);
}

std::vector<uint8_t> Lyskart(const Land& l, const std::vector<Lys>& lys)
{
	std::vector<uint8_t> ut(size_t(l.B) * size_t(l.H), 0);
	for (const Lys& a : lys) for (int y = std::max(l.y, a.y - a.radius); y <= std::min(l.y + l.H - 1, a.y + a.radius); ++y) for (int x = std::max(l.x, a.x - a.radius); x <= std::min(l.x + l.B - 1, a.x + a.radius); ++x)
		if ((x - a.x) * (x - a.x) + (y - a.y) * (y - a.y) <= a.radius * a.radius + a.radius) ut[l.R(x, y)] = 1;
	return ut;
}

static bool Mork(const Naa& n, int x, int y) { return n.land->Inne(x, y) && !n.land->stengt[n.land->R(x, y)] && !(*n.lys)[n.land->R(x, y)]; } // hit kan en ulv gå
bool Trygg(const Naa& n, const En& e) { return e.inne || e.taarn || (n.land->Inne(e.x, e.y) && (*n.lys)[n.land->R(e.x, e.y)]); }

// Går utover fra ett sted gjennom mørket, til et sted der f er sann. Gir banen dit med det nærmeste skrittet sist
template <class F> static bool Finn(const Naa& n, int x, int y, std::vector<int>& bane, F f)
{
	const Land& l = *n.land; bane.clear(); if (!l.Inne(x, y)) return false;
	static thread_local std::vector<int> fra; fra.assign(l.stengt.size(), -2); std::vector<int> ko{int(l.R(x, y))}; fra[size_t(ko[0])] = -1;
	for (size_t i = 0; i < ko.size(); ++i)
	{
		const int r = ko[i], a = l.x + r % l.B, b = l.y + r / l.B; if (f(a, b)) { for (int q = r; fra[size_t(q)] >= 0; q = fra[size_t(q)]) bane.push_back(q); return true; }
		for (int d = 0; d < 4; ++d) { const int c = a + DX[d], e = b + DY[d]; if (Mork(n, c, e) && fra[l.R(c, e)] == -2) { fra[l.R(c, e)] = r; ko.push_back(int(l.R(c, e))); } }
	}
	return false;
}
static bool VedMat(const Mat& m, int x, int y) { return x >= m.x - 1 && x <= m.x + m.b && y >= m.y - 1 && y <= m.y + m.h && (x >= m.x && x < m.x + m.b ? true : y >= m.y && y < m.y + m.h); } // på maten eller langs en side

// ------------------------------------------------ en natt
// Rutene i utsnittet ulvene kan komme fra: mørke, og passe langt å gå fra bålet
static std::vector<int> Skogkant(const Naa& n, int midtX, int midtY)
{
	const Land& l = *n.land; if (!l.Inne(midtX, midtY)) return {};
	// alle ruter man kan gå til fra bålet, uansett lys, og hvor langt det er
	std::vector<int> skritt(l.stengt.size(), -1); std::vector<int> ko; for (int r = 0; r < 4 && ko.empty(); ++r) for (int y = midtY - r; y <= midtY + r; ++y) for (int x = midtX - r; x <= midtX + r; ++x) if (l.Inne(x, y) && !l.stengt[l.R(x, y)] && skritt[l.R(x, y)] < 0) { skritt[l.R(x, y)] = 0; ko.push_back(int(l.R(x, y))); }
	int lengst = 0; for (size_t i = 0; i < ko.size(); ++i) { const int r = ko[i]; lengst = skritt[size_t(r)]; for (int d = 0; d < 4; ++d) { const int x = l.x + r % l.B + DX[d], y = l.y + r / l.B + DY[d]; if (l.Inne(x, y) && !l.stengt[l.R(x, y)] && skritt[l.R(x, y)] < 0) { skritt[l.R(x, y)] = skritt[size_t(r)] + 1; ko.push_back(int(l.R(x, y))); } } }
	const int langt = std::min(KOMMER_FRA, lengst); std::vector<int> ut; for (int r : ko) if (skritt[size_t(r)] >= langt * 3 / 4 && skritt[size_t(r)] <= langt && Mork(n, l.x + r % l.B, l.y + r / l.B)) ut.push_back(r);
	return ut;
}

bool Start(Ulvene& u, const Kveld& k, const Naa& n, int midtX, int midtY, uint32_t slump, std::vector<Hendelse>& ut)
{
	const Land& l = *n.land; if (u.ute || !l.Inne(midtX, midtY)) return false;
	const std::vector<int> mulig = Skogkant(n, midtX, midtY);
	if (mulig.empty()) return false;
	u.rng = slump; const int r = mulig[size_t(Kast(u.rng, int(mulig.size())))]; u.fraX = l.x + r % l.B; u.fraY = l.y + r / l.B;
	u.tamt = u.netter == 0; ++u.netter; u.sist = k.dag; u.tikk = 0; u.ute = true; u.varslet = false; u.ulver.clear(); u.skremt.clear(); u.rapport = {};
	const int antall = std::min({u.bestand, FLEST, u.tamt ? 2 : 2 + k.folk / 8 + (k.vinter ? 1 : 0)});
	for (int i = 0; i < antall; ++i) { Ulv v; v.id = i + 1; v.x = v.sistX = u.fraX; v.y = v.sistY = u.fraY; v.vent = 1 + i * 2 * GANG; v.mot = 80 + Kast(u.rng, 41); u.ulver.push_back(v); } // de kommer på rekke
	u.rapport.kom = antall; ut.push_back({Hendelse::Kommer, -1, antall, u.fraX, u.fraY}); ut.push_back({Hendelse::Hyl, -1, 0, u.fraX, u.fraY}); return true; // hylet er det eneste varselet uten vakt, så det kommer før noen kan bli bitt
}

static void Flykt(Ulv& v) { v.gjor = Gjor::Flykter; v.bane.clear(); v.maal = -1; v.tid = 0; v.vent = std::min(v.vent, FLUKT); }
static bool Her(const Ulv& v) { return v.gjor != Gjor::Dod && v.gjor != Gjor::Borte; }

// Et skritt langs banen. false når den ikke har noen, eller når noe er bygget eller tent i veien
static bool Skritt(Ulv& v, const Naa& n, int fart)
{
	if (v.bane.empty()) return false;
	const Land& l = *n.land; const int r = v.bane.back(), x = l.x + r % l.B, y = l.y + r / l.B; if (!Mork(n, x, y) || Avst(x, y, v.x, v.y) > 1) { v.bane.clear(); return false; }
	v.bane.pop_back(); v.sistX = v.x; v.sistY = v.y; v.x = x; v.y = y; v.vent = fart; return true;
}

static void Vakthold(Ulvene& u, const Naa& n, std::vector<Hendelse>& ut)
{
	for (const En& e : n.folk)
	{
		const bool vakt = e.rolle == Rolle::Vakt && e.vaaken && !e.inne; const int syn = std::max(vakt ? (e.taarn ? SYN_TAARN : SYN_BAKKEN) : 0, e.hund && !e.inne ? SYN_HUND : 0);
		const bool jager = vakt || (e.rolle == Rolle::Voksen && e.vaaken && !e.inne && e.mot >= MODIG); if (!syn && !jager) continue;
		for (Ulv& v : u.ulver)
		{
			if (!Her(v)) continue;
			const int d = Avst(e.x, e.y, v.x, v.y); if (d <= syn && !u.varslet) { u.varslet = u.rapport.varslet = true; ut.push_back({Hendelse::Varsel, e.id, 0, v.x, v.y}); }
			if (!jager || v.gjor == Gjor::Flykter || d > REDD_FOR) continue;
			v.mot -= (vakt ? MOT_VAKT : MOT_ANDRE) * e.styrke / 100; if (v.mot <= 0) { ut.push_back({Hendelse::Jaget, e.id, 0, v.x, v.y}); Flykt(v); }
		}
	}
}

static const En* Bytte(const Naa& n, const Ulv& v) // den nærmeste de tør å gå mot
{
	const En* b = nullptr; for (const En& e : n.folk) if (e.rolle != Rolle::Barn && !Trygg(n, e) && Avst(e.x, e.y, v.x, v.y) <= JAKT && (!b || Avst(e.x, e.y, v.x, v.y) < Avst(b->x, b->y, v.x, v.y))) b = &e; return b;
}
static bool Skrem(Ulvene& u, const En& e, const Ulv& v, std::vector<Hendelse>& ut)
{
	if (std::find(u.skremt.begin(), u.skremt.end(), e.id) != u.skremt.end()) return false;
	u.skremt.push_back(e.id); ut.push_back({Hendelse::Skremt, e.id, 0, v.x, v.y}); return true;
}

static void Bit(Ulvene& u, const Naa& n, Ulv& v, const En& e, std::vector<Hendelse>& ut)
{
	int alt = 0; for (const Hendelse& h : ut) if (h.slag == Hendelse::Bitt && h.hvem == e.id) alt += h.tall; // flere kan bite i samme tikk
	int skade = SKADE - 7 + Kast(u.rng, 15); v.vent = BITT; const int igjen = e.helse - alt; if (igjen <= 0) return;
	if (skade >= igjen) { if (u.rapport.drept < 0 && n.tapbare > 0) { u.rapport.drept = e.id; ++u.rapport.bitt; ut.push_back({Hendelse::Bitt, e.id, igjen, v.x, v.y}); ut.push_back({Hendelse::Drept, e.id, 0, v.x, v.y}); for (Ulv& a : u.ulver) if (Her(a)) Flykt(a); return; } skade = igjen - 1; } // blir liggende, og ulvene mister interessen
	if (skade > 0) { ++u.rapport.bitt; ut.push_back({Hendelse::Bitt, e.id, skade, v.x, v.y}); }
	if (igjen - skade <= 15) { Flykt(v); return; }
	// den som blir bitt, slår fra seg
	v.liv -= (15 + Kast(u.rng, 40)) * e.styrke / 100; v.mot -= 5 * e.styrke / 100;
	if (v.liv <= 0) { v.gjor = Gjor::Dod; v.bane.clear(); --u.bestand; ++u.rapport.felt; ut.push_back({Hendelse::Felt, e.id, 0, v.x, v.y}); for (Ulv& a : u.ulver) if (Her(a)) { a.mot -= 40; if (a.mot <= 0) Flykt(a); } }
	else if (v.liv < 20 || v.mot <= 0) Flykt(v);
}

static void Ulven(Ulvene& u, const Naa& n, Ulv& v, std::vector<int>& tatt, std::vector<Hendelse>& ut)
{
	const Land& l = *n.land; if (v.vent > 0) { --v.vent; return; }
	if (!l.Inne(v.x, v.y)) { v.gjor = Gjor::Borte; return; }
	if (!n.natt && v.gjor != Gjor::Flykter) Flykt(v);
	if (v.gjor != Gjor::Flykter && !Mork(n, v.x, v.y)) Flykt(v); // noen tente lys rett ved den
	if (v.gjor == Gjor::Flykter)
	{
		if (v.x == u.fraX && v.y == u.fraY) { v.gjor = Gjor::Borte; return; }
		if (v.bane.empty() && !Finn(n, v.x, v.y, v.bane, [&](int x, int y) { return x == u.fraX && y == u.fraY; })) { v.gjor = Gjor::Borte; return; } // er veien stengt, finner den en annen vei ut
		Skritt(v, n, FLUKT); return;
	}
	if (!u.tamt) if (const En* e = Bytte(n, v))
	{
		Skrem(u, *e, v, ut);
		if (Avst(e->x, e->y, v.x, v.y) <= 1) { v.gjor = Gjor::Jakter; v.maal = e->id; v.tid = 0; Bit(u, n, v, *e, ut); return; }
		if (Finn(n, v.x, v.y, v.bane, [&](int x, int y) { return Avst(x, y, e->x, e->y) <= 1; }) && int(v.bane.size()) <= 3 * JAKT) { v.gjor = Gjor::Jakter; v.maal = e->id; v.tid = 0; Skritt(v, n, GANG); return; }
		v.bane.clear();
	}
	if (v.gjor == Gjor::Jakter) { v.gjor = Gjor::Lusker; v.maal = -1; v.bane.clear(); }
	// maten: det nærmeste stedet i mørket der det er mer igjen enn de andre tar
	const auto ledig = [&](const Mat& m) { int k = m.mat; for (size_t i = 0; i + 1 < tatt.size(); i += 2) if (tatt[i] == m.id) k -= tatt[i + 1]; return k; };
	if (v.gjor == Gjor::Eter)
	{
		const auto m = std::find_if(n.mat.begin(), n.mat.end(), [&](const Mat& a) { return a.id == v.maal; }); if (m == n.mat.end() || ledig(*m) <= 0) { v.gjor = Gjor::Lusker; v.tid = 0; return; }
		if (++v.tid < ETE) return;
		v.baerer = std::min(TAR, ledig(*m)); tatt.push_back(m->id); tatt.push_back(v.baerer); u.rapport.tatt += v.baerer; ut.push_back({Hendelse::Tok, m->id, v.baerer, v.x, v.y}); Flykt(v); return;
	}
	if (v.bane.empty())
	{
		int hvilken = -1; const bool fant = Finn(n, v.x, v.y, v.bane, [&](int x, int y) { for (const Mat& m : n.mat) if (VedMat(m, x, y) && ledig(m) > 0) { hvilken = m.id; return true; } return false; });
		if (!fant) { v.gjor = Gjor::Lurer; v.vent = 20; if ((v.tid += 21) >= LURER) Flykt(v); return; }
		v.maal = hvilken; v.gjor = Gjor::Lusker; if (v.bane.empty()) { v.gjor = Gjor::Eter; v.tid = 0; return; }
	}
	Skritt(v, n, GANG); 
}

void Tikk(Ulvene& u, const Naa& n, std::vector<Hendelse>& ut)
{
	if (!u.ute) return;
	++u.tikk; Vakthold(u, n, ut);
	std::vector<int> tatt; for (Ulv& v : u.ulver) if (Her(v)) Ulven(u, n, v, tatt, ut);
	// i den første natten blir folk som er ute, skremt, men ikke bitt
	if (u.tamt) for (const Ulv& v : u.ulver) if (Her(v) && v.gjor != Gjor::Flykter) if (const En* e = Bytte(n, v)) Skrem(u, *e, v, ut);
	for (const Ulv& v : u.ulver) if (Her(v)) return;
	u.ute = false; u.ulver.clear(); if (!u.rapport.tatt && !u.rapport.bitt && !u.rapport.felt) ut.push_back({Hendelse::Snudde, -1, 0, u.fraX, u.fraY});
	ut.push_back({Hendelse::Slutt, -1, u.rapport.tatt, u.fraX, u.fraY});
}

std::vector<int> Utsatt(const Naa& n, int midtX, int midtY)
{
	// det mørke landet som henger sammen med stedene de kommer fra
	const Land& l = *n.land; std::vector<uint8_t> naas(l.stengt.size(), 0); std::vector<int> ko; const auto til = [&](int x, int y) { if (Mork(n, x, y) && !naas[l.R(x, y)]) { naas[l.R(x, y)] = 1; ko.push_back(int(l.R(x, y))); } };
	for (int r : Skogkant(n, midtX, midtY)) til(l.x + r % l.B, l.y + r / l.B);
	for (size_t i = 0; i < ko.size(); ++i) for (int d = 0; d < 4; ++d) til(l.x + ko[i] % l.B + DX[d], l.y + ko[i] / l.B + DY[d]);
	std::vector<int> ut; for (const Mat& m : n.mat) { bool naa = false; for (int y = m.y - 1; y <= m.y + m.h; ++y) for (int x = m.x - 1; x <= m.x + m.b; ++x) naa |= l.Inne(x, y) && VedMat(m, x, y) && naas[l.R(x, y)]; if (naa && m.mat > 0) ut.push_back(m.id); }
	return ut;
}

// ------------------------------------------------ lagring
void Skriv(std::ostream& o, const Ulvene& u)
{
	o << ' ' << u.bestand << ' ' << u.netter << ' ' << u.sist << ' ' << u.nyUlv << ' ' << u.rng << ' ' << u.tikk << ' ' << u.ute << ' ' << u.varslet << ' ' << u.tamt << ' ' << u.fraX << ' ' << u.fraY;
	o << ' ' << u.rapport.kom << ' ' << u.rapport.tatt << ' ' << u.rapport.felt << ' ' << u.rapport.bitt << ' ' << u.rapport.drept << ' ' << u.rapport.varslet;
	o << ' ' << u.skremt.size(); for (int id : u.skremt) o << ' ' << id;
	o << ' ' << u.ulver.size(); for (const Ulv& v : u.ulver) { o << ' ' << v.id << ' ' << v.x << ' ' << v.y << ' ' << v.liv << ' ' << v.mot << ' ' << int(v.gjor) << ' ' << v.vent << ' ' << v.tid << ' ' << v.maal << ' ' << v.baerer << ' ' << v.sistX << ' ' << v.sistY << ' ' << v.bane.size(); for (int r : v.bane) o << ' ' << r; }
}
bool Les(std::istream& i, Ulvene& u)
{
	u = {}; size_t n = 0; Rapport& r = u.rapport; if (!(i >> u.bestand >> u.netter >> u.sist >> u.nyUlv >> u.rng >> u.tikk >> u.ute >> u.varslet >> u.tamt >> u.fraX >> u.fraY >> r.kom >> r.tatt >> r.felt >> r.bitt >> r.drept >> r.varslet >> n) || u.bestand < 0 || u.bestand > 1000 || n > 100000) return false;
	while (n--) { int id = 0; if (!(i >> id)) return false; u.skremt.push_back(id); }
	if (!(i >> n) || n > 100) return false;
	while (n--)
	{
		Ulv v; int g = 0; size_t b = 0; if (!(i >> v.id >> v.x >> v.y >> v.liv >> v.mot >> g >> v.vent >> v.tid >> v.maal >> v.baerer >> v.sistX >> v.sistY >> b) || g < 0 || g > int(Gjor::Borte) || b > 1000000) return false;
		v.gjor = Gjor(g); while (b--) { int q = 0; if (!(i >> q) || q < 0) return false; v.bane.push_back(q); }
		u.ulver.push_back(v);
	}
	return true;
}

// ------------------------------------------------ tekst
std::string Tekst(const Hendelse& h, const std::string& navn)
{
	switch (h.slag)
	{
	case Hendelse::Varsel: return navn + " has seen wolves";
	case Hendelse::Hyl: return "Wolves are howling nearby";
	case Hendelse::Tok: return "Wolves took " + std::to_string(h.tall) + " food";
	case Hendelse::Skremt: return navn + " was scared by wolves";
	case Hendelse::Bitt: return navn + " was bitten by a wolf";
	case Hendelse::Drept: return navn + " was killed by wolves";
	case Hendelse::Felt: return navn + " brought down a wolf";
	case Hendelse::Jaget: return navn + " drove off a wolf";
	case Hendelse::Snudde: return "The wolves turned back";
	default: return "";
	}
}
std::string Tekst(const Rapport& r, const std::string& drept)
{
	std::string s = std::to_string(r.kom) + (r.kom == 1 ? " wolf" : " wolves") + " came in the night"; if (!drept.empty()) s += " and killed " + drept;
	s += r.tatt ? ". They took " + std::to_string(r.tatt) + " food" : ". They got no food"; return s;
}
}
