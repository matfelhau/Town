// Prøver varene og farene i ørkenen, regnskogen, kildelandet og saltsletta: at ingen varer blir borte, at det råtner når det skal, at alt farlig varsler først, og at den som passer på seg selv, overlever.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <cstdio>
#include <map>
#include <sstream>
using namespace gard;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static uint32_t fro = 1; static uint32_t Slump() { fro = fro * 1664525u + 1013904223u; return fro ^ (fro >> 13); } static int Kast(int n) { return int(Slump() % uint32_t(n)); }
template <class T, class L> static bool Likt(const T& t, const L& les) { std::stringstream s; Skriv(s, t); T u; if (!les(s, u) || !(t == u)) return false; std::string x = s.str(); for (size_t n = 0; n + 2 < x.size(); n += 3) { std::stringstream k(x.substr(0, n)); T v; (void)les(k, v); } return true; } // en avkuttet lagring skal ikke krasje

static void Stedene()
{
	using namespace villvarer; using villvarer::Slag; int n[SLAG] = {}; std::array<int, ALLE_BIOMER> tomt{}, fullt{}; tomt[int(Biom::Skog)] = FELTB * FELTH; KREV(villvarer::Stedene(1, 3, 4, tomt).empty(), "steder: skogen har ingen");
	for (const Biom b : {Biom::Orken, Biom::Regnskog, Biom::Kilder, Biom::Salt}) for (int f = 0; f < 200; ++f)
	{
		fullt = {}; fullt[size_t(b)] = FELTB * FELTH; const auto l = villvarer::Stedene(7, f, -f, fullt); KREV(l == villvarer::Stedene(7, f, -f, fullt), "steder: samme felt skal gi det samme");
		for (Sted s : l) { ++n[int(s.slag)]; KREV(Om(s.slag).biom == b && s.igjen > 0 && s.igjen <= Om(s.slag).fullt, "steder: feil land eller mengde"); KREV(Likt(s, [](std::istream& i, Sted& u) { return Les(i, u); }), "steder: lagring"); }
	}
	for (int s = 0; s < SLAG; ++s) { KREV(n[s] > 300 && n[s] < 800, std::string("steder: ") + Navn(Slag(s)) + " finnes " + std::to_string(n[s]) + " ganger"); KREV(*Navn(Slag(s)) && *Hjelp(Slag(s)) && int(Om(Slag(s)).slag) == s, "steder: tabellen er i feil rekkefølge"); }
	{ Sted s{Slag::Daddel, 0, 0, 0}; for (int i = 0; i < 40; ++i) NyMorgen(s, true); KREV(s.igjen == 0, "vekst: dadlene vokser om vinteren"); for (int i = 0; i < 40; ++i) NyMorgen(s, false); KREV(s.igjen == Om(s.slag).fullt, "vekst: dadlene kom ikke igjen"); }
	{ Sted s{Slag::Svovel, 0, 3, 0}; for (int i = 0; i < 100; ++i) NyMorgen(s, false); KREV(s.igjen == 3, "vekst: svovelet skal ikke komme igjen"); }
}

static void Boden()
{
	using namespace villvarer; using villvarer::Slag;
	{ // salt gjør at bananene holder
		Bod b; Sted f{Slag::Banan, 0, 16, 0}, s{Slag::Salt, 0, 40, 0}; Plukk(f, b, 16); Plukk(s, b, 2); KREV(Salt(b, Slag::Banan, 16) == 10 && !b.Antall(Slag::Salt), "salt: én salt skal holde til fem"); KREV(!Salt(b, Slag::Banan, 1) && !Salt(b, Slag::Daddel, 1), "salt: uten salt, eller for det som holder seg selv");
		int raatt = 0; for (int i = 0; i < Om(Slag::Banan).holder; ++i) raatt += NyMorgen(b); KREV(raatt == 6 && b.Antall(Slag::Banan) == 10, "råte: de usaltede skal råtne nå, og ikke de andre"); for (int i = 0; i < SALTET; ++i) NyMorgen(b); KREV(!b.Antall(Slag::Banan) && b.Stemmer(), "råte: det saltede holder seg for lenge");
	}
	for (int runde = 0; runde < 300; ++runde)
	{
		Bod b, k; std::vector<Sted> l; for (int i = 0; i < 12; ++i) { const Slag s = Slag(i % SLAG); l.push_back({s, 0, Om(s).fullt, 0}); } bool kopi = false;
		for (int i = 0; i < 200; ++i)
		{
			const int hva = Kast(6), n = Kast(9); const Slag s = Slag(Kast(SLAG)); const int hatt = b.Antall(s); auto gjor = [&](Bod& q, std::vector<Sted>& p) { if (hva < 2) { Plukk(p[size_t(n)], q, n); return 0; } if (hva < 4) return Ta(q, s, n, hva == 2 ? Til::Spist : Til::Brukt); if (hva == 4) return Salt(q, s, n); return NyMorgen(q); };
			std::vector<Sted> l2 = l; const int fikk = gjor(b, l); if (kopi) { gjor(k, l2); KREV(k == b, "bod: går annerledes etter lasting"); } if (hva == 2 || hva == 3) KREV(fikk == std::min(n, hatt) && b.Antall(s) == hatt - fikk, "bod: tok feil antall"); if (hva == 5) for (Sted& q : l) NyMorgen(q, Kast(2));
			KREV(b.Stemmer(), "bod: varer er blitt borte eller doblet"); if (i % 50 == 49) { KREV(Likt(b, [](std::istream& f, Bod& u) { return Les(f, u); }), "bod: lagring"); k = b; kopi = true; }
		}
	}
	{ Bod b; std::stringstream s("0 0 "); KREV(Les(s, b), "bod: en lagring fra før varene kom"); std::stringstream t("1 5 0 0 0 0 "); KREV(!Les(t, b), "bod: et regnskap som ikke går opp, skal ikke lastes"); }
}

static void Landet()
{
	using namespace villfare; int dager = 0, storm = 0;
	for (int f = -30; f < 30; f += 3) for (int d = 1; d < 600; ++d) { const bool s = Storm(5, f, -f, d); ++dager; storm += s; KREV(!s || !Storm(5, f, -f, d + 1), "storm: to dager på rad"); KREV(Varsel(5, f, -f, d) == Storm(5, f, -f, d + 1), "storm: uten varsel"); }
	KREV(!Storm(5, 0, 0, 1) && storm * 100 > dager * 5 && storm * 100 < dager * 10, "storm: " + std::to_string(storm) + " av " + std::to_string(dager)); KREV(Storm(5, -1, -1, 40) == Storm(5, -STORMCELLE, -STORMCELLE, 40), "storm: samme celle, også under null");
	long long sprut = 0, alt = 0; for (int g = 0; g < 40; ++g) { Geysir foer = Geysiren(9, g * 7, -g, 0); int rumlet = 0; for (long long t = 1; t < 6000; ++t) { const Geysir n = Geysiren(9, g * 7, -g, t); ++alt; sprut += n == Geysir::Spruter; if (n == Geysir::Spruter && foer != n && t > GEYSIR_RUMLER) KREV(rumlet == GEYSIR_RUMLER, "geysir: spruter uten å rumle først"); rumlet = n == Geysir::Rumler ? rumlet + 1 : n == foer ? rumlet : 0; foer = n; } }
	int slag[4] = {}; for (int i = 0; i < 5000; ++i) ++slag[int(Steinen(9, i, i / 7))]; KREV(slag[0] > 800 && slag[1] > 800 && slag[2] > 800 && slag[3] > 1700, "steinene i kildelandet");
	KREV(sprut * 100 > alt * 4 && sprut * 100 < alt * 14, "geysir: spruter for ofte eller for sjelden"); KREV(Hett(Biom::Orken, false, false) && !Hett(Biom::Orken, false, true) && !Hett(Biom::Skog, false, false), "varme");
	KREV(Syn(Biom::Orken, true, 50, false) < 50 && Syn(Biom::Skog, true, 50, false) == 100 && Syn(Biom::Salt, false, 50, false) < 100 && Syn(Biom::Salt, false, 10, false) == 100, "syn"); KREV(!Drikkelig(Biom::Salt) && !Drikkelig(Biom::Kilder) && Drikkelig(Biom::Orken), "vannet");
}

// En tur ut til et sted og hjem igjen. Den som følger Snu, skal alltid komme fram med vann igjen, også når det blir storm, og den som ikke gjør det, skal merke det lenge før det er farlig
static void Tur()
{
	using namespace villfare; int verst = FULLT, lengst = 0;
	for (int runde = 0; runde < 20000; ++runde)
	{
		const bool gammel = Kast(3) == 0; const Biom b = Kast(2) ? Biom::Orken : Kast(2) ? Biom::Salt : Biom::Regnskog; Kropp k; double borte = 0; int del = 0;
		for (;; ++del) { Ute u{b, false, false, del >= 12 && runde % 5 == 0, false, Kast(2) == 0, gammel}; if (Snu(k, u, int(borte * DEL)) || (runde % 5 == 0 && del == 11)) break; borte += u.arbeider ? 0 : Fart(k, u.storm) / 100.0; Gaa(k, u); if (del > 100) break; } // med stormen i morgen går man hjem i dag
		lengst = std::max(lengst, del); while (borte > 0) { const Ute u{b, false, false, false, false, false, gammel}; borte -= Fart(k, false) / 100.0; Gaa(k, u); } verst = std::min(verst, k.vann); KREV(k.vann > 0, "tur: kom hjem uten vann");
	}
	KREV(lengst >= 6, "tur: kommer ikke langt nok til å finne noe"); printf("  Den lengste turen varte %d deler, med tolv i døgnet, før det var på tide å snu, og det minste vannet noen hadde hjemme, var %d\n", lengst, verst);
	Kropp k; Ute u{Biom::Orken, false, false, true, false, true, true}; int trinn = 0, naar[4] = {}; for (int i = 1; i < 60; ++i) { Gaa(k, u); const int t = int(Torsten(k)); KREV(t <= trinn + 1, "tørst: hoppet over et varsel"); if (t > trinn) { trinn = t; naar[t] = i; } } KREV(trinn == 3 && naar[1] < naar[2] && naar[2] < naar[3], "tørst: varslene kom ikke"); Drikk(k); KREV(k == Kropp{}, "tørst: vann skal hjelpe med en gang");
	KREV(Forbruk({Biom::Orken}) == 2 * Forbruk({Biom::Skog}) && Forbruk({Biom::Orken, true}) == Forbruk({Biom::Skog}), "tørst: dobbelt i varmen, og ikke om vinteren");
	KREV(Bittfare(Biom::Skog, false, false) == 0 && Bittfare(Biom::Regnskog, false, true) < Bittfare(Biom::Regnskog, false, false) && Myggfare(Biom::Regnskog, false, true, true) < Myggfare(Biom::Regnskog, false, true, false), "slanger og mygg");
}

// Små bygder som blir bitt og går tomme for vann
static void Morgener()
{
	using namespace villfare; int bitt = 0, dodHvil = 0, dodArbeid = 0;
	for (int runde = 0; runde < 4000; ++runde)
	{
		const bool hviler = runde % 2 == 0, planter = runde % 4 < 2 && Kast(2); const int N = 2 + Kast(7), barn = Kast(3); std::vector<Kropp> kropp(static_cast<size_t>(N + barn)); std::vector<bool> borte(size_t(N + barn)); std::map<int, int> kritisk; int voksne = N;
		for (int dag = 1; dag <= 24; ++dag)
		{
			std::vector<En> alle; for (int i = 0; i < N + barn; ++i) if (!borte[size_t(i)]) { if (!kropp[size_t(i)].gift && Kast(100) < 6) { Bit(kropp[size_t(i)]); ++bitt; } if (Kast(40) == 0) Brenn(kropp[size_t(i)]); alle.push_back({i, &kropp[size_t(i)], i >= N, i % 4 == 0, hviler, planter}); }
			const std::vector<Kropp> foer = kropp; const bool alt = Kast(5) == 0; const Morgen m = NyMorgen(alle, alt);
			for (const En& e : alle) { const size_t i = size_t(e.id); KREV(int(Giften(kropp[i])) <= std::max(1, int(Giften(foer[i])) + 1), "gift: hoppet over et varsel"); kritisk[e.id] = Giften(kropp[i]) == villfare::Trinn::Kritisk ? kritisk[e.id] + 1 : 0; if (planter && foer[i].gift) KREV(kropp[i].gift < foer[i].gift, "gift: legeplanten hjalp ikke"); KREV(Likt(kropp[i], [](std::istream& f, Kropp& u) { return Les(f, u); }), "kropp: lagring"); }
			if (m.dod >= 0) { KREV(!alt && voksne > tall::MINST_FOLK, "død: når noen alt er død, eller av de to siste"); KREV(kritisk[m.dod] >= 2 && m.av == Av::Gift, "død: uten varsel"); borte[size_t(m.dod)] = true; voksne -= m.dod < N; ++(hviler ? dodHvil : dodArbeid); }
		}
	}
	KREV(!dodHvil && dodArbeid > 10, "gift: den som hviler, skal overleve, og den som aldri gjør det, kan dø. " + std::to_string(dodHvil) + " og " + std::to_string(dodArbeid)); printf("  %d bitt. Ingen av dem som hvilte, døde, og %d av dem som arbeidet hver dag\n", bitt, dodArbeid);
	{ // tørst: et helt døgn uten vann, høyst én om dagen, og barn sist
		Kropp a, b, c, d; std::vector<En> l{{1, &a, true}, {2, &b}, {3, &c}, {4, &d}}; const Ute u{Biom::Orken}; for (Kropp* k : {&a, &b, &c}) k->vann = 0; for (int i = 0; i < UTTORKET - 1; ++i) for (Kropp* k : {&a, &b, &c}) Gaa(*k, u); KREV(NyMorgen(l, false).dod < 0, "tørst: død for tidlig"); for (Kropp* k : {&a, &b, &c}) Gaa(*k, u);
		const Morgen m = NyMorgen(l, false); KREV(m.dod == 2 && m.av == Av::Torst, "tørst: feil person"); l.erase(l.begin() + 1); KREV(NyMorgen(l, false).dod < 0, "tørst: de to siste voksne"); KREV(!Tekst("Ida", a).empty() && Tekst("Ida", Kropp{}).empty() && *Raad(Av::Torst) && *Raad(Av::Gift) && *Stormvarsel(), "tekst");
	}
}

// Det bygda husker, blir med i lagringen, og bare når det er noe å huske
static void Lagring()
{
	Bygd g, h; g.NyVerden(3, 41); KREV(g.villmark.Tom() && g.Lagre().find("VILLMARK") == std::string::npos, "lagring: ingenting å lagre"); std::array<int, ALLE_BIOMER> r{}; r[int(Biom::Regnskog)] = FELTB * FELTH;
	auto& v = g.villmark; int plukket = 0; for (int f = 0; f < 6; ++f) for (auto& s : v.Vokser(3, {f, -9}, r)) plukket += villvarer::Plukk(s, v.bod, 5); const auto* igjen = &v.Vokser(3, {0, -9}, {}); const auto* der = &v.felt[{0, -9}]; KREV(plukket > 0 && igjen == der && v.felt.size() == 6, "tilstand: feltet lages bare én gang"); v.NyMorgen(false);
	villfare::Kropp k; villfare::Bit(k); v.Sett(4, k); v.Sett(5, k); v.Sett(5, {}); KREV(v.kropper.size() == 1 && v.Kroppen(4) == k && v.Kroppen(9) == villfare::Kropp{}, "tilstand: bare de som ikke er friske");
	KREV(g.Lagre().find("DEL DODE ") == std::string::npos, "lagring: ingen er døde"); g.dode[int(person::Dodsfall::Bitt)] = 3; g.dode[0] = 2;
	const std::string s = g.Lagre(); KREV(h.Last(s) && h.dode[int(person::Dodsfall::Bitt)] == 3 && h.dode[0] == 2 && h.villmark == v && h.Lagre() == s, "lagring: kom ikke tilbake likt"); KREV(Likt(v, [](std::istream& i, villmark::Tilstand& u) { return Les(i, u); }), "lagring: avkuttet"); Bygd tom; tom.NyVerden(4, 41); KREV(h.Last(tom.Lagre()) && h.villmark.Tom(), "lagring: det gamle blir hengende igjen");
}

int main()
{
	Stedene(); Boden(); Landet(); Tur(); Morgener(); Lagring(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
