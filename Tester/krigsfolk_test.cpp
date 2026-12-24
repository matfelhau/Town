// Prøver folk i krig: hvem som nekter, brev som kommer fram eller blir gjemt, minner som slipper, fanger, legen, flukt, vennskap som stopper krigen, og steinen. Til slutt mange år med tilfeldige kriger.
#include "../Source/Gardsspill/Kjerne/Krigsfolk.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::krigsfolk; using person::Aarsak; using person::Akse; using person::Saer;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
using H = Hendelse;
constexpr int BY = 4; static const Fremmed ULF{77, 5};
static uint32_t rng = 1; static int Kast(int n) { rng = rng * 1664525u + 1013904223u; return int((rng >> 8) % uint32_t(n)); }

// 1 og 2 er et par, 3 er barnet deres, 4 er nær venn av 1, og resten kjenner dem ikke
struct Bygda
{
	std::vector<Person> hvem; std::vector<En> alle; Hevner h; Krigsfolk k; int dag = 1;
	explicit Bygda(int n = 12, uint32_t fro = 1) : hvem(size_t(n))
	{
		k.rng = fro; for (int i = 0; i < n; ++i) { En e; e.id = i + 1; e.navn = "N" + std::to_string(i + 1); e.hvem = &hvem[size_t(i)]; alle.push_back(e); }
		E(1).partner = 2; E(2).partner = 1; E(1).barn = E(2).barn = {3}; E(3).foreldre = {1, 2}; E(3).voksen = false; person::Endre(*E(1).hvem, 4, "N4", 90, Aarsak::Ingen, 1); person::Endre(*E(4).hvem, 1, "N1", 90, Aarsak::Ingen, 1);
	}
	En& E(int id) { return *std::find_if(alle.begin(), alle.end(), [&](const En& e) { return e.id == id; }); }
	int& T(int id, Akse a) { return E(id).hvem->trekk[int(a)]; }
	int Liker(int a, int b) { const auto i = E(a).hvem->kjente.find(b); return i == E(a).hvem->kjente.end() ? 0 : i->second.tall; }
	std::vector<H> Dager(int n) { std::vector<H> ut; while (n--) { const auto m = NyMorgen(k, alle, h, ++dag); ut.insert(ut.end(), m.begin(), m.end()); } return ut; }
	void Ta(int id) { std::erase_if(alle, [&](const En& e) { return e.id == id; }); Borte(k, id); hevn::Borte(h, id); }
};
static int Antall(const std::vector<H>& v, H::Slag s) { return int(std::count_if(v.begin(), v.end(), [&](const H& h) { return h.slag == s; })); }
static std::string Tatt(const Krigsfolk& k) { std::ostringstream o; Skriv(o, k); return o.str(); }

static void Nekter()
{
	int redd = 0, modig = 0, sint = 0, hjemme = 0; for (uint32_t f = 1; f <= 300; ++f)
	{
		std::vector<int> n; { Bygda b(12, f); b.T(1, Akse::Mot) = -1; b.T(7, Akse::Mot) = 1; const auto ut = Kalt(b.k, b.alle, b.h, {1, 3, 7}, BY, false, 1, n); const bool en = std::count(n.begin(), n.end(), 1); redd += en; modig += int(std::count(n.begin(), n.end(), 7)); KREV(std::count(n.begin(), n.end(), 3) == 1, "barn er aldri med");
			KREV(Antall(ut, H::Nekter) == en && Antall(ut, H::Skjuler) == en, "noen skjuler den som nekter"); KREV((b.Liker(7, 1) < 0) == en && b.Liker(5, 1) == 0 && b.Liker(4, 1) == 90, "de modige kaller den feig, men ikke vennene"); }
		{ Bygda b(12, f); b.T(1, Akse::Mot) = -1; b.h.folk[1].by[BY] = hevn::HEVN; Kalt(b.k, b.alle, b.h, {1}, BY, false, 1, n); sint += int(n.size()); }
		{ Bygda b(12, f); b.T(1, Akse::Mot) = -1; Kalt(b.k, b.alle, b.h, {1}, BY, true, 1, n); hjemme += int(n.size()); }
	}
	KREV(redd > 70 && redd < 140 && !modig && !sint && hjemme < redd / 2 && hjemme > 0, "nekter: " + std::to_string(redd) + " " + std::to_string(modig) + " " + std::to_string(sint) + " " + std::to_string(hjemme));
}

static void Brevene()
{
	{ Bygda b; Dro(b.k, 9, BY, {1}, b.dag, 4); const auto ut = b.Dager(4); KREV(Antall(ut, H::BrevLest) == 1 && Humor(b.k, 7, b.dag).poeng > 0, "et brev skal glede"); const auto x = std::find_if(ut.begin(), ut.end(), [](const H& h) { return h.slag == H::BrevLest; }); KREV(x != ut.end() && x->a == 2 && x->b == 1 && x->by == BY, "brevet går til den nærmeste"); KREV(KomHjem(b.k, b.alle, 9, b.dag).empty() && b.k.ute.empty() && b.k.post.empty(), "ingen brev etter at de er hjemme"); }
	{ Bygda b; b.T(2, Akse::Selskap) = -1; Dro(b.k, 9, BY, {1}, b.dag, 4); const auto ut = b.Dager(4); KREV(!Antall(ut, H::BrevLest) && Humor(b.k, 3, b.dag).poeng > 0 && !Humor(b.k, 7, b.dag).poeng, "den stille leser bare for familien"); }
	// 1 faller. Den som åpner brevet, er 2
	{ Bygda b; Dro(b.k, 9, BY, {1, 5}, b.dag, 4); b.Dager(1); Falt(b.k, 9, 1, "N1", BY, b.dag); b.Ta(1); KREV(!Kjent(b.k, 1), "ingen vet det ennå"); const auto ut = b.Dager(3); KREV(Antall(ut, H::BrevLest) >= 1 && Kjent(b.k, 1), "brevet forteller det"); }
	{ Bygda b; b.T(2, Akse::Mot) = -1; Dro(b.k, 9, BY, {1, 5}, b.dag, 4); b.Dager(1); Falt(b.k, 9, 1, "N1", BY, b.dag); b.Ta(1); const auto ut = b.Dager(3); KREV(Antall(ut, H::BrevGjemt) == 1 && !Kjent(b.k, 1) && Humor(b.k, 2, b.dag).poeng < 0, "den som gruer seg, gjemmer det"); KREV(Tekst(ut.front(), "A", "B", "C").empty() || ut.front().slag != H::BrevGjemt, "spilleren får ikke vite det");
		const auto hjem = KomHjem(b.k, b.alle, 9, b.dag); KREV(Antall(hjem, H::Funnet) == 1 && Kjent(b.k, 1) && b.Liker(3, 2) < 0 && b.k.gjemt.empty(), "alt kommer fram når de er hjemme"); }
	{ Bygda b; Dro(b.k, 9, BY, {1, 5}, b.dag, 1); Falt(b.k, 9, 1, "N1", BY, 2); b.Ta(1); b.Ta(2); KomHjem(b.k, b.alle, 9, 3); KREV(Kjent(b.k, 1) && b.k.falne.size() == 1, "alle vet det når flokken er hjemme"); KREV(KomHjem(b.k, b.alle, 9, 3).empty(), "en ukjent flokk"); }
}

static void Minnene()
{
	Bygda b; const auto ut = EtterSlag(b.k, b.alle, {{4, 1, 0, 0, false, false}, {5, 1, 0, HELT, true, false}, {6, 0, 0, 0, false, true}, {1, 5, 5, 5, true, true}}, {1}, BY, b.dag); KREV(Tyngde(b.k, 4) == DREPTE + VENN_FALT && Tyngde(b.k, 5) == DREPTE + SAARET && Tyngde(b.k, 6) == GJEMTE && !Tyngde(b.k, 1) && !Tyngde(b.k, 7), "minner: tyngden");
	KREV(Skvetter(b.k, 4) && !Skvetter(b.k, 6) && Antall(ut, H::Helt) == 1 && Humor(b.k, 5, b.dag).poeng > 0 && b.Liker(7, 5) > 0, "helten blir feiret"); int natt = 0; for (int i = 0; i < 1000; ++i) { natt += Vaakner(b.k, 4); KREV(!Vaakner(b.k, 6), "lette minner vekker ingen"); } KREV(natt > 200 && natt < 500, "våkner noen netter");
	int uten = 0, med = 0; Bygda c; c.k.minner[7] = {60, 60}; c.k.minner[1] = {60, 60}; int bedre = 0; while (Tyngde(c.k, 7) && uten < 500) { bedre += Antall(c.Dager(1), H::Bedre); ++uten; if (Tyngde(c.k, 1)) ++med; } KREV(uten == 60 && med < 45 && bedre == 2, "det går fortere med noen å snakke med: " + std::to_string(uten) + " og " + std::to_string(med));
	Bygda d; d.E(5).hvem->saertrekk = Saer::StilleHelt; const auto s = EtterSlag(d.k, d.alle, {{5, 0, 0, HELT, false, false}}, {}, BY, 1); KREV(Antall(s, H::StilleHelt) == 1 && Humor(d.k, 5, 1).poeng < 0, "den stille helten vil være i fred"); d.Dager(HELT_DAGER + 1); KREV(!Humor(d.k, 5, d.dag).poeng, "feiringen går over");
	Bygda m; m.T(4, Akse::Mot) = 1; m.T(5, Akse::Mot) = -1; EtterSlag(m.k, m.alle, {{4, 2, 0, 0, false, false}, {5, 2, 0, 0, false, false}}, {}, BY, 1); KREV(Tyngde(m.k, 4) < Tyngde(m.k, 5), "de modige tåler mer");
}

static void Fangene()
{
	Bygda b; b.h.folk[6].by[BY] = 80; b.T(7, Akse::Selskap) = 1; b.E(8).hvem->saertrekk = Saer::Gavmild; Slaass(b.k, BY, 1); NyFange(b.k, ULF, "Ulf", BY, true, 1); NyFange(b.k, ULF, "Ulf", BY, true, 1); KREV(b.k.fanger.size() == 1, "bare én gang");
	KREV(Antall(Lege(b.k, b.alle, b.h, ULF, 6, 1), H::VilIkke) == 1 && b.Liker(7, 6) < 0, "den som er for sint, sier nei"); KREV(Antall(Lege(b.k, b.alle, b.h, ULF, 5, 1), H::Hjelper) == 1 && b.Liker(6, 5) < 0 && b.Liker(7, 5) > 0 && !b.Liker(9, 5), "legen: noen liker det, og noen ikke"); KREV(Lege(b.k, b.alle, b.h, ULF, 7, 1).empty(), "er alt hjulpet");
	for (int d = 0; d < 9; ++d) { KREV(Behandle(b.k, ULF, true, true), "stell"); b.Dager(1); } KREV(b.k.fanger[0].helse == 100 && b.k.fanger[0].trives >= TRIVES, "frisk og trives"); const auto ut = Fred(b.k, b.alle, BY, b.dag); KREV(Antall(ut, H::Blir) == 1 && b.k.fanger.empty() && Antall(ut, H::Fred) == 1, "vil bli boende"); KREV(Fred(b.k, b.alle, BY, b.dag).empty(), "bare én fred");
	Bygda c; NyFange(c.k, ULF, "Ulf", BY, true, 1); KREV(Antall(c.Dager(3), H::Dode) == 0 && Antall(c.Dager(2), H::Dode) == 1 && c.k.fanger.empty(), "uten hjelp dør en såret, men ikke med en gang");
	Bygda d; NyFange(d.k, ULF, "Ulf", BY, false, 1); int romt = 0; for (int i = 0; i < 12; ++i) { Behandle(d.k, ULF, false, false); romt += Antall(d.Dager(1), H::Rommer); } KREV(romt == 1, "den som blir behandlet dårlig, rømmer");
	Bygda e; Slaass(e.k, BY, 1); NyFange(e.k, ULF, "Ulf", BY, false, 1); KREV(Antall(Fred(e.k, e.alle, BY, 2), H::Hjem) == 1, "ellers går de hjem");
}

static void Resten()
{
	{ Bygda b; const Stemmer god = Flukt(b.alle, b.h, BY, 3, 2, 60), sulten = Flukt(b.alle, b.h, BY, 12, 0, 3); KREV(god.Slippes() && !sulten.Slippes() && god.ja + god.nei == 11, "flukt: maten og barna teller"); for (const En& e : b.alle) b.h.folk[e.id].by[BY] = 90; KREV(!Flukt(b.alle, b.h, BY, 3, 0, 60).Slippes() && !Flukt(b.alle, b.h, BY, 0, 0, 9).Slippes(), "flukt: de fra en by de hater, slipper ikke inn"); }
	{ Bygda b; Mottok(b.k, b.alle, b.h, BY, {{ULF, "Ulf"}}); KREV(b.k.venner.size() == 1, "en ny venn"); const int hvem = b.k.venner[0].hvem; for (int i = 0; i < 4; ++i) Mottok(b.k, b.alle, b.h, BY, {{ULF, "Ulf"}}); KREV(b.k.venner.size() == 1 && b.k.venner[0].hvem == hvem && b.k.venner[0].tall >= VENN_UTE, "den samme vennen hver gang");
		KREV(!Antall(b.Dager(20), H::Unnskyld), "ingen krig, og ingen unnskyldning"); Slaass(b.k, BY, b.dag); KREV(Krig(b.k, BY, b.dag) && !Krig(b.k, BY + 1, b.dag), "krig"); int n = 0; for (uint32_t f = 1; f <= 200; ++f) { Bygda c; c.k = b.k; c.k.rng = f; c.dag = b.dag; n += Antall(c.Dager(KRIG - 1), H::Unnskyld) > 0; c.k = b.k; } KREV(n > 80 && n < 200, "stille fred: " + std::to_string(n)); Bygda c; c.k = b.k; c.dag = b.dag; for (const En& e : c.alle) c.h.folk[e.id].by[BY] = 90; KREV(!Antall(c.Dager(KRIG - 1), H::Unnskyld), "de som er rasende, sier ikke unnskyld"); KREV(Antall(c.Dager(2), H::Fred) == 1, "en krig ingen fører, tar slutt"); }
	{ Bygda b; Slaass(b.k, BY, 1); Falt(b.k, -1, 5, "Tor", BY, 1); Falt(b.k, -1, 6, "", BY, 1); Slaass(b.k, 2, 1); KREV(!Antall(Fred(b.k, b.alle, BY, 2), H::Stein), "steinen venter til all krig er over"); const auto ut = Fred(b.k, b.alle, 2, 3); KREV(Antall(ut, H::Stein) == 1 && ut.back().tall == 2 && b.k.stein.size() == 2 && b.k.falne.empty() && b.k.stein[0].navn == "Tor", "steinen får navnene"); }
	{ Bygda b; Dro(b.k, 9, BY, {4, 5, 6, 7}, 1, 3); KREV(Antall(b.Dager(1), H::Overtar) == 1 && Hjelp(b.k, false, 80) == GAMMELHAND && Hjelp(b.k, true, 10) == BARNEHAND && !Hjelp(b.k, true, 2) && !Antall(b.Dager(1), H::Overtar), "barn og gamle tar over"); KomHjem(b.k, b.alle, 9, b.dag); b.Dager(1); KREV(!Hjelp(b.k, false, 80), "og slutter når de voksne er hjemme"); }
	{ Bygda b; for (int i = 0; i < 5; ++i) Ov(b.k); KREV(b.k.ovelse == 100, "øvelse"); b.Dager(30); KREV(b.k.ovelse == 70, "glemmes sakte"); }
}

// Mange år der alt skjer om hverandre. Ingen skal være to steder, og det lagrede skal gå likt videre
static void MangeAar()
{
	int hendt[int(H::Antall)] = {}; size_t mest = 0;
	for (uint32_t fro = 1; fro <= 60; ++fro)
	{
		rng = fro * 91 + 3; Bygda b(20, fro), c(20, fro); int flokk = 0, fange = 0; for (int i = 1; i <= 20; ++i) for (const Akse a : {Akse::Mot, Akse::Selskap}) b.T(i, a) = c.T(i, a) = Kast(3) - 1;
		for (int d = 0; d < 600; ++d)
		{
			std::vector<H> ut; const int hva = Kast(14), by = Kast(3), id = b.alle[size_t(Kast(int(b.alle.size())))].id; const uint32_t naa = rng;
			for (Bygda* x : {&b, &c})
			{
				rng = naa; std::vector<H> u; const auto med = [&](const std::vector<H>& v) { u.insert(u.end(), v.begin(), v.end()); };
				if (hva == 0 && x->k.ute.empty()) { std::vector<int> n, kan; for (int i = 0; i < 6; ++i) if (const En& e = x->alle[size_t(Kast(int(x->alle.size())))]; !std::count(kan.begin(), kan.end(), e.id)) kan.push_back(e.id); med(Kalt(x->k, x->alle, x->h, kan, by, false, x->dag, n)); std::erase_if(kan, [&](int i) { return std::count(n.begin(), n.end(), i) > 0; }); if (!kan.empty()) Dro(x->k, flokk + 1, by, kan, x->dag, 1 + Kast(3)); }
				if (hva == 1 && !x->k.ute.empty()) { const Ute w = x->k.ute[0]; if (x->alle.size() > 10 && !w.hvem.empty()) { const int f = w.hvem[0]; Falt(x->k, w.flokk, f, x->E(f).navn, w.by, x->dag); med(EtterSlag(x->k, x->alle, {{w.hvem.back(), 1, Kast(2), Kast(5), Kast(2) == 0, false}}, {f}, w.by, x->dag)); x->Ta(f); } }
				if (hva == 2 && !x->k.ute.empty()) med(KomHjem(x->k, x->alle, x->k.ute[0].flokk, x->dag));
				if (hva == 3) NyFange(x->k, {9, fange + 1}, "Una Lind", by, Kast(2) == 0, x->dag);
				if (hva == 4 && !x->k.fanger.empty()) med(Lege(x->k, x->alle, x->h, x->k.fanger.back().hvem, id, x->dag));
				if (hva == 5) Mottok(x->k, x->alle, x->h, by, {{{uint32_t(by) + 1, 1 + Kast(4)}, "Ulf"}}); if (hva == 6) Slaass(x->k, by, x->dag); if (hva == 7) med(Fred(x->k, x->alle, by, x->dag)); if (hva == 8) x->h.folk[id].by[by] = Kast(100); if (hva == 9) Ov(x->k);
				for (const Fange& f : std::vector<Fange>(x->k.fanger)) Behandle(x->k, f.hvem, f.hvem.nr % 3 != 0, true);
				med(x->Dager(1)); if (x == &b) ut = u; else { KREV(u.size() == ut.size(), "de to skal oppleve det samme"); }
			}
			flokk += hva == 0; fange += hva == 3; KREV(b.k == c.k, "samme start, samme utfall"); if (d % 37 == 0) { std::istringstream i(Tatt(c.k)); Krigsfolk l; KREV(Les(i, l) && l == c.k, "lagring"); c.k = l; }
			std::set<int> sett; for (const Ute& u : b.k.ute) for (const int i : u.hvem) KREV(sett.insert(i).second && std::any_of(b.alle.begin(), b.alle.end(), [&](const En& e) { return e.id == i; }), "ingen er i to flokker, og ingen døde er ute");
			for (const auto& [i, m] : b.k.minner) KREV(m.tyngde > 0 && m.tyngde <= 100, "tyngden"); for (const Fange& f : b.k.fanger) KREV(f.helse > 0 && f.helse <= 100, "fangens helse"); mest = std::max(mest, b.k.post.size() + b.k.gjemt.size());
			for (const H& x : ut) { ++hendt[int(x.slag)]; const std::string t = Tekst(x, "Ann", "Bo", "Oakrest"); KREV(t.empty() == (x.slag == H::BrevGjemt) && t.find("  ") == std::string::npos, "tekst"); }
		}
	}
	const std::string hel = Tatt([] { Krigsfolk k; k.krig[2] = 4; k.minner[3] = {20, 40}; k.falne.push_back({"Tor", 2, 3}); return k; }()); for (size_t n = 0; n + 2 < hel.size(); ++n) { std::istringstream i(hel.substr(0, n)); Krigsfolk k; k.ovelse = 7; KREV(!Les(i, k) && k.ovelse == 7, "en halv fil skal avvises"); }
	for (int s = 0; s < int(H::Antall); ++s) KREV(hendt[s] > 0, "aldri hendt: " + std::to_string(s)); KREV(mest < 40, "post og gjemte brev hoper seg opp"); printf("  hendelser på 60 x 50 år:"); for (const int n : hendt) printf(" %d", n); printf("\n");
}

int main() { Nekter(); Brevene(); Minnene(); Fangene(); Resten(); MangeAar(); printf("krigsfolk: %lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0; }
