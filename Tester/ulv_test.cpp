// Prøver ulvene: at de aldri går i lys eller tar barn, at første natt er mild, at fakler og vakter hjelper, og at ingen natt henger seg opp.
#include "../Source/Gardsspill/Kjerne/Ulv.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <sstream>
using namespace gard; using namespace gard::ulv;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
using H = Hendelse;
static uint32_t Tall(uint32_t a, uint32_t b) { uint32_t x = a * 2654435761u + b * 40503u; x ^= x >> 15; x *= 0x85EBCA6Bu; return x ^ (x >> 13); }
static std::string Tekstet(const Ulvene& u) { std::ostringstream o; Skriv(o, u); return o.str(); }

// En liten bygd i en lysning med skog rundt, lagt et stykke inn på et stort kart
struct Sted
{
	Land l; std::vector<Lys> lys; std::vector<uint8_t> kart; Naa n; uint32_t s; std::map<int, int> helse; int mx = 540, my = 335;
	int Slump(int k) { s = s * 1664525u + 1013904223u; return int((s >> 8) % uint32_t(k)); }
	explicit Sted(uint32_t fro, bool tomt = false) : s(fro)
	{
		l = {500, 300, 80, 70, std::vector<uint8_t>(80 * 70, 0)}; if (!tomt) for (int y = 300; y < 370; ++y) for (int x = 500; x < 580; ++x) l.stengt[l.R(x, y)] = Slump(100) < (Avst(x, y) < 14 ? 4 : 28);
		for (int y = my - 1; y <= my + 1; ++y) for (int x = mx - 1; x <= mx + 1; ++x) l.stengt[l.R(x, y)] = 0;
		n.mat.push_back({1, mx - 15, my - 2, 3, 2, 60}); n.mat.push_back({2, mx + 11, my + 8, 3, 2, 30}); for (const Mat& m : n.mat) for (int y = m.y - 1; y <= m.y + m.h; ++y) for (int x = m.x - 1; x <= m.x + m.b; ++x) l.stengt[l.R(x, y)] = 0;
		lys.push_back({mx, my, BAAL_LYS}); n.tapbare = 5; Tenn();
	}
	int Avst(int x, int y) const { return std::max(std::abs(x - mx), std::abs(y - my)); }
	void Tenn() { kart = Lyskart(l, lys); n.land = &l; n.lys = &kart; }
	En& Folk(int id, Rolle r, int x, int y) { En e; e.id = id; e.rolle = r; e.x = x; e.y = y; l.stengt[l.R(x, y)] = 0; n.folk.push_back(e); helse[id] = 100; return n.folk.back(); }
};
struct Natt { std::vector<H> alt; int tikk = 0; bool kom = false; int Antall(H::Slag s) const { int k = 0; for (const H& h : alt) k += h.slag == s; return k; } int Naar(H::Slag s) const { for (size_t i = 0; i < alt.size(); ++i) if (alt[i].slag == s) return int(i); return -1; } };

static Natt Spill(Sted& a, Ulvene& u, const Kveld& k, uint32_t slump, bool folkFlytter, bool lagre = false)
{
	Natt ut; std::vector<H> h; ut.kom = Start(u, k, a.n, a.mx, a.my, slump, h); if (!ut.kom) return ut; ut.alt = h; const std::string hvor = "natt " + std::to_string(slump); int mat = 0, igjen = 0; for (const Mat& m : a.n.mat) mat += m.mat; const int bestand = u.bestand; const bool tamt = u.tamt; Rapport r;
	while (u.ute && ut.tikk < 5000)
	{
		if (lagre && ut.tikk % 97 == 0) { std::istringstream i(Tekstet(u) + " 77"); Ulvene v; int etter = 0; KREV(Les(i, v) && v == u && i >> etter && etter == 77, hvor + ": lagres ikke likt"); u = v; }
		a.n.natt = ++ut.tikk < DOGN - NATT; h.clear(); const std::vector<Ulv> foer = u.ulver; Tikk(u, a.n, h);
		for (const Ulv& v : u.ulver) { if (v.gjor == Gjor::Borte || v.gjor == Gjor::Dod) continue; const auto f = std::find_if(foer.begin(), foer.end(), [&](const Ulv& q) { return q.id == v.id; }); const bool gikk = f->x != v.x || f->y != v.y; KREV(!gikk || (a.l.Inne(v.x, v.y) && !a.l.stengt[a.l.R(v.x, v.y)] && !a.kart[a.l.R(v.x, v.y)] && std::abs(f->x - v.x) + std::abs(f->y - v.y) == 1), hvor + ": en ulv gikk i lyset, gjennom noe eller for langt"); }
		for (const H& e : h)
		{
			const auto p = std::find_if(a.n.folk.begin(), a.n.folk.end(), [&](const En& q) { return q.id == e.hvem; });
			if (e.slag == H::Tok) { auto m = std::find_if(a.n.mat.begin(), a.n.mat.end(), [&](const Mat& q) { return q.id == e.hvem; }); KREV(m != a.n.mat.end() && e.tall > 0 && e.tall <= m->mat && e.tall <= TAR, hvor + ": tok mer enn det var"); m->mat -= e.tall; }
			if (e.slag == H::Bitt) { KREV(p != a.n.folk.end() && p->rolle != Rolle::Barn && !Trygg(a.n, *p) && !tamt && e.tall > 0 && e.tall <= p->helse, hvor + ": galt bitt"); p->helse -= e.tall; KREV(p->helse > 0 || std::any_of(h.begin(), h.end(), [&](const H& q) { return q.slag == H::Drept && q.hvem == p->id; }), hvor + ": døde uten beskjed"); }
			if (e.slag == H::Drept) KREV(p->helse == 0 && a.n.tapbare > 0, hvor + ": galt drap");
			if (e.slag == H::Skremt) KREV(p->rolle != Rolle::Barn && !Trygg(a.n, *p), hvor + ": den som er trygg, blir ikke skremt");
			if (e.slag == H::Slutt) r = u.rapport;
		}
		for (const H& e : h) if (e.slag == H::Drept) std::erase_if(a.n.folk, [&](const En& q) { return q.id == e.hvem; });
		if (folkFlytter && ut.tikk % 8 == 0) for (En& e : a.n.folk) { const int x = e.x + a.Slump(3) - 1, y = e.y + a.Slump(3) - 1; if (a.l.Inne(x, y) && !a.l.stengt[a.l.R(x, y)] && !e.taarn) { e.x = x; e.y = y; } if (a.Slump(200) == 0) e.inne = !e.inne; }
		ut.alt.insert(ut.alt.end(), h.begin(), h.end());
	}
	for (const Mat& m : a.n.mat) igjen += m.mat;
	KREV(!u.ute && u.ulver.empty(), hvor + ": natten tok aldri slutt"); KREV(mat - igjen == r.tatt && ut.Antall(H::Drept) <= 1 && ut.Antall(H::Drept) == (r.drept >= 0) && ut.Antall(H::Felt) == r.felt && u.bestand == bestand - r.felt && ut.Antall(H::Bitt) == r.bitt && ut.Antall(H::Varsel) == r.varslet && ut.Antall(H::Slutt) == 1 && ut.Antall(H::Varsel) <= 1, hvor + ": rapporten stemmer ikke");
	return ut;
}
static Ulvene Vant() { Ulvene u; u.netter = 1; return u; } // den milde natten er over
static const Kveld VINTER{30, true, 12, 100};

static void Kvelder()
{
	int ute[2] = {}, forste = 1 << 20; for (int vinter : {0, 1}) for (uint32_t fro = 0; fro < 200; ++fro) { Ulvene u; int sist = -100; for (int dag = 1; dag <= 60; ++dag) { const Kveld k{dag, vinter != 0, 10, 100}; if (!Kommer(u, k, Tall(fro, uint32_t(dag)))) continue; KREV(dag >= TIDLIGST && dag - sist >= HVILE, "for tidlig eller for tett"); sist = u.sist = dag; forste = std::min(forste, dag); ++ute[vinter]; } }
	KREV(ute[1] > ute[0] * 3 / 2 && ute[0] > 200, "flere netter om vinteren"); printf("  Netter med ulver på et år: %.1f ellers og %.1f om det alltid var vinter\n", ute[0] / 1000.0, ute[1] / 1000.0);
	Ulvene u; KREV(!Sjansen(u, {60, true, MINST_BYGD - 1, 100}) && !Sjansen(u, {60, true, 10, 0}) && Sjansen(u, {60, true, 10, 200}) > Sjansen(u, {60, true, 10, 100}), "vanskelighet"); u.bestand = 4; KREV(Sjansen(u, VINTER) < SJANSE_VINTER, "færre ulver"); for (int dag = 1; dag <= 8 * NY_ULV; ++dag) Kommer(u, {dag, false, 0, 100}, 1); KREV(u.bestand == BESTAND, "de blir flere igjen, men ikke for mange"); u.bestand = 1; KREV(!Sjansen(u, VINTER), "en ulv alene kommer ikke");
}

static void Lyset()
{
	int moerkt = 0, lyst = 0, snudde = 0;
	for (uint32_t fro = 1; fro <= 150; ++fro)
	{
		const std::string hvor = "lys " + std::to_string(fro); { Sted a(fro); if (fro % 3 == 0) for (int y = 300; y < 370; ++y) for (int x = 500; x < 580; ++x) if (a.Avst(x, y) == 33) a.l.stengt[a.l.R(x, y)] = 1; /* en dal som er stengt ute mot kanten */ const auto v = Utsatt(a.n, a.mx, a.my); Ulvene u = Vant(); const Natt n = Spill(a, u, VINTER, fro, false, fro % 5 == 0); if (n.kom) { for (const H& h : n.alt) if (h.slag == H::Tok) KREV(std::find(v.begin(), v.end(), h.hvem) != v.end(), hvor + ": tok mat som skulle være trygg"); moerkt += u.rapport.tatt; } }
		{ Sted a(fro); a.lys.push_back({a.mx - 14, a.my - 1, FAKKEL_LYS}); a.lys.push_back({a.mx + 12, a.my + 8, FAKKEL_LYS}); a.Tenn(); KREV(Utsatt(a.n, a.mx, a.my).empty(), hvor + ": faklene dekker maten"); Ulvene u = Vant(); const Natt n = Spill(a, u, VINTER, fro, false); lyst += u.rapport.tatt; snudde += n.Antall(H::Snudde); KREV(!n.kom || n.Antall(H::Snudde) == 1, hvor + ": skal snu"); }
	}
	KREV(moerkt > 300 && !lyst && snudde > 100, "fakler skal berge maten: " + std::to_string(moerkt) + " og " + std::to_string(lyst)); printf("  Mat tatt på 150 netter: %d uten fakler, %d med\n", moerkt, lyst);
	Sted a(1, true); Ulvene u; Natt n = Spill(a, u, VINTER, 4, false); KREV(n.kom && u.netter == 1 && u.rapport.kom == 2, "den første natten kommer to"); a.lys = {{a.mx, a.my, 100}}; a.Tenn(); std::vector<H> h; KREV(!Start(u, VINTER, a.n, a.mx, a.my, 4, h) && !u.ute && h.empty(), "er alt lyst, kommer de ikke"); KREV(!Start(u, VINTER, a.n, 5, 5, 4, h), "utenfor kartet"); Tikk(u, a.n, h); KREV(h.empty(), "ingen ulver, ingen hendelser");
	{ Sted b(1, true); Ulvene v = Vant(); std::vector<H> g; Start(v, VINTER, b.n, b.mx, b.my, 9, g); for (int i = 0; i < 40; ++i) Tikk(v, b.n, g); b.lys.push_back({b.mx, b.my, 60}); b.Tenn(); for (int i = 0; i < 40; ++i) Tikk(v, b.n, g); KREV(!v.ute, "tennes det lys rett ved dem, stikker de"); }
}

// Hele flokken eter av det siste i samme tikk, det blir morgen, og de gir opp når alt er lyst
static void Slutten()
{
	{ Sted a(1, true); a.n.mat = {{1, a.mx + 14, a.my, 1, 1, 4}}; Ulvene u = Vant(); std::vector<H> h; Start(u, VINTER, a.n, a.mx, a.my, 3, h); for (Ulv& v : u.ulver) { v.x = v.sistX = a.mx + 14; v.y = v.sistY = a.my; v.gjor = Gjor::Eter; v.maal = 1; v.vent = 0; v.tid = ETE - 1; } KREV(u.ulver.size() > 2, "en flokk"); h.clear(); Tikk(u, a.n, h); int n = 0; for (const H& e : h) if (e.slag == H::Tok) n += e.tall; KREV(n == 4, "sammen tar de ikke mer enn det som er der: " + std::to_string(n)); }
	{ Sted a(1, true); Ulvene u = Vant(); std::vector<H> h; Start(u, VINTER, a.n, a.mx, a.my, 3, h); int t = 0; for (; u.ute && t < 2000; ++t) { a.n.natt = t < 30; Tikk(u, a.n, h); } KREV(!u.rapport.tatt && t < 200, "om morgenen drar de rett hjem"); }
	{ Sted a(1, true); a.n.mat.clear(); Ulvene u = Vant(); std::vector<H> h; Start(u, VINTER, a.n, a.mx, a.my, 3, h); int t = 0; for (; u.ute && t < 5000; ++t) Tikk(u, a.n, h); KREV(t > LURER && t < LURER + 200, "de gir opp etter en stund: " + std::to_string(t)); }
}

static void Folk()
{
	int bitt = 0, dode = 0, felt = 0, skremt = 0, tamme = 0; for (uint32_t fro = 1; fro <= 400; ++fro)
	{
		Sted a(fro); const bool tamt = fro % 4 == 0; for (int i = 0; i < 9; ++i) { En& e = a.Folk(10 + i, i < 2 ? Rolle::Barn : i < 3 ? Rolle::Gammel : i < 5 ? Rolle::Vakt : Rolle::Voksen, a.mx + a.Slump(30) - 15, a.my + a.Slump(30) - 15); e.styrke = 80 + a.Slump(90); e.mot = a.Slump(100); e.vaaken = a.Slump(4); e.hund = !a.Slump(6); }
		a.n.tapbare = int(fro % 3); Ulvene u; if (!tamt) u = Vant(); const Natt n = Spill(a, u, VINTER, fro, true, fro % 7 == 0); bitt += u.rapport.bitt; dode += u.rapport.drept >= 0; felt += u.rapport.felt; skremt += n.Antall(H::Skremt); if (tamt) { ++tamme; KREV(!u.rapport.bitt && u.rapport.kom <= 2, "den første natten rører de ingen"); }
	}
	KREV(bitt > 50 && dode > 3 && felt > 3 && skremt > 100, "noe skal skje når folk går ute i mørket"); printf("  300 netter med ni folk ute i mørket: %d bitt, %d døde, %d ulver felt og %d skremte. %d milde netter\n", bitt, dode, felt, skremt, tamme);
	// inne, i lyset eller barn: ingenting skjer
	for (uint32_t fro = 1; fro <= 100; ++fro) { Sted a(fro); a.Folk(1, Rolle::Voksen, a.mx + 12, a.my).inne = true; a.Folk(2, Rolle::Voksen, a.mx + 2, a.my); a.Folk(3, Rolle::Barn, a.mx + 12, a.my + 6); Ulvene u = Vant(); const Natt n = Spill(a, u, VINTER, fro, false); KREV(!n.Antall(H::Bitt) && !n.Antall(H::Skremt) && !n.Antall(H::Varsel), "de som er trygge"); }
	// en som ligger alene ute og ikke kan dø, overlever
	int laveste = 100; for (uint32_t fro = 1; fro <= 100; ++fro) { Sted a(fro, true); a.Folk(1, Rolle::Gammel, a.mx + 14, a.my); a.n.tapbare = 0; Ulvene u = Vant(); Spill(a, u, VINTER, fro, false); KREV(a.n.folk.size() == 1 && a.n.folk[0].helse > 0, "de siste dør ikke"); laveste = std::min(laveste, a.n.folk[0].helse); } KREV(laveste < 30, "men de blir hardt skadet");
}

static void Vakter()
{
	int tatt[4] = {}, varsel[4] = {}, tidlig[4] = {}; for (uint32_t fro = 1; fro <= 150; ++fro) for (int t = 0; t < 4; ++t)
	{
		Sted a(fro, true); if (t) { En& e = a.Folk(1, Rolle::Vakt, a.mx + 9, a.my + 6); e.taarn = t > 1; e.vaaken = t != 3; e.styrke = 130; } Ulvene u = Vant(); const Natt n = Spill(a, u, VINTER, fro, false); tatt[t] += u.rapport.tatt; varsel[t] += n.Antall(H::Varsel);
		tidlig[t] += n.Naar(H::Varsel) >= 0 && (n.Naar(H::Tok) < 0 || n.Naar(H::Varsel) < n.Naar(H::Tok)); KREV(t < 2 || !n.Antall(H::Bitt), "vakten i tårnet er trygg");
	}
	KREV(!varsel[0] && !varsel[3] && varsel[1] <= varsel[2] && tidlig[2] > 120 && tidlig[2] > tidlig[1] * 5 / 4 && tatt[2] < tatt[0] / 2 && tatt[3] == tatt[0], "vaktene hjelper ikke som de skal"); printf("  Mat tatt på 150 netter i åpent land: %d uten vakt, %d med vakt på bakken, %d med vakt i tårn, %d når vakten sover. Varslet før maten ble tatt: %d på bakken og %d i tårn\n", tatt[0], tatt[1], tatt[2], tatt[3], tidlig[1], tidlig[2]);
	Sted a(2, true); a.Folk(1, Rolle::Voksen, a.mx + 1, a.my).hund = true; Ulvene u = Vant(); a.n.mat = {{1, a.mx + 8, a.my, 1, 1, 9}}; KREV(Spill(a, u, VINTER, 3, false).Antall(H::Varsel) == 1, "hunden hører dem");
}

static void Resten()
{
	for (int i = 0; i < int(H::Antall); ++i) { const std::string t = Tekst(H{H::Slag(i), 1, 3, 0, 0}, "Ida"); KREV(t.size() < 60 && (t.empty() == (i == H::Kommer || i == H::Slutt)), "tekst " + std::to_string(i)); }
	Rapport r; r.kom = 3; r.tatt = 6; KREV(Tekst(r) == "3 wolves came in the night. They took 6 food", Tekst(r)); r.kom = 1; r.tatt = 0; KREV(Tekst(r, "Bo") == "1 wolf came in the night and killed Bo. They got no food", Tekst(r, "Bo"));
	Sted a(7); Ulvene u = Vant(); std::vector<H> h; Start(u, VINTER, a.n, a.mx, a.my, 7, h); for (int i = 0; i < 60; ++i) Tikk(u, a.n, h);
	const std::string hel = Tekstet(u); for (size_t n = 0; n + 1 < hel.size(); ++n) for (char c : {'9', '-', ' '}) { std::string rar = hel; rar[n] = c; std::istringstream i(rar); Ulvene v; if (Les(i, v)) { std::vector<H> g; for (int t = 0; t < 50; ++t) Tikk(v, a.n, g); } ++sjekker; std::istringstream j(hel.substr(0, n)); Les(j, v); }
	double verst = 0; for (uint32_t fro = 1; fro <= 10; ++fro) { Sted b(fro); Ulvene v = Vant(); v.bestand = 8; std::vector<H> g; if (!Start(v, {30, true, 60, 100}, b.n, b.mx, b.my, fro, g)) continue; while (v.ute) { const auto t = std::chrono::steady_clock::now(); Tikk(v, b.n, g); verst = std::max(verst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count()); b.n.natt = v.tikk < 900; } }
	printf("  Verste tikk med seks ulver: %.2f ms\n", verst);
}

int main() { Kvelder(); Lyset(); Slutten(); Folk(); Vakter(); Resten(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
