// Prøver varene og farene i ørkenen, regnskogen, kildelandet og saltsletta: at ingen varer blir borte, at det råtner når det skal, at alt farlig varsler først, og at den som passer på seg selv, overlever.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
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
// Hele veien i bygda: folk settes i ørkenen, blir tørste, går ut av den selv, og tar med seg mat hjem
static void Regnskap(const Bygd& g, const std::string& hvor)
{
	for (int v = 0; v < VARER; ++v) { long long n = 0; for (auto& [id, t] : g.ting) n += t.varer[v]; for (auto& f : g.folk) if (f.vare == v) n += f.antall; KREV(n == g.laget[v] - g.brukt[v], hvor + ": varer er borte eller doblet"); }
	KREV(g.villmark.bod.Stemmer(), hvor + ": varene langt fra går ikke opp"); for (const auto& k : g.villmark.bod.kasser) KREV(k.hos < 0 || std::any_of(g.folk.begin(), g.folk.end(), [&](const Folk& f) { return f.id == k.hos; }), hvor + ": en som er borte, bærer på noe");
	for (const auto& [id, k] : g.villmark.kropper) KREV(std::any_of(g.folk.begin(), g.folk.end(), [&](const Folk& f) { return f.id == id; }), hvor + ": tørsten til en som er borte");
}
// Saltsletta ligger så langt ute at få rekker dit på én dag, så to settes der om morgenen
static void Settut(Bygd& g, int px, int py)
{
	const auto& b0 = g.ting.at(g.Alle(gard::Slag::Baal)[0]); if (!g.Kjent(px, py)) for (int i = 0; i <= 40; ++i) Juks::Avdekk(g, b0.x + (px - b0.x) * i / 40, b0.y + (py - b0.y) * i / 40, 40); // hele veien er kjent, så de finner hjem
	int n = 0; for (int d = 0; d < 30 && n < 2; ++d) for (int b = -d; b <= d && n < 2; ++b) for (int a = -d; a <= d && n < 2; ++a) if (std::max(std::abs(a), std::abs(b)) == d && g.BiomPaa(px + a, py + b) == Biom::Salt && g.Fri(px + a, py + b) && size_t(n) < g.folk.size()) { Folk& f = g.folk[size_t(n++)]; f.x = f.tx = px + a; f.y = f.ty = py + b; f.steg = 0; f.bane.clear(); }
}
// Den som bare har vært i regnskogen, varsles ikke om sandstorm
static void Falskstorm()
{
	Bygd g; g.NyVerden(1, Bygd::STOR); const int x = 8013, y = 8514; Juks::Avdekk(g, x, y, 80); KREV(g.BiomPaa(x, y) == Biom::Regnskog, "stormvarsel: stedet er ikke regnskog"); Folk& f = g.folk[1]; f.x = f.tx = x; f.y = f.ty = y; f.steg = 0; f.bane.clear(); g.tikk = 31; g.Tikk();
	KREV(!g.villmark.felt.empty(), "stormvarsel: feltet er ikke besøkt"); int falske = 0; for (const auto& [q, l] : g.villmark.felt) KREV(!g.KjentOrken(q), "stormvarsel: det er ingen kjent ørken der");
	for (int dag = 1; dag < 90; ++dag) { g.tikk = dag * DOGN - 1; for (Folk& a : g.folk) a.sult = tall::METT; g.hendelser.clear(); g.Tikk(); for (const Hendelse& h : g.hendelser) falske += h.tekst == villfare::Stormvarsel(); }
	KREV(!falske, "stormvarsel: varslet " + std::to_string(falske) + " ganger om storm ingen kan møte");
}
static void Ute(const Biom land)
{
	const bool orken = land == Biom::Orken, torr = orken || land == Biom::Salt, mat = orken || land == Biom::Regnskog; const char* const NAVN = orken ? "ørkenen" : land == Biom::Salt ? "saltsletta" : land == Biom::Kilder ? "kildelandet" : "regnskogen"; const int nok = land == Biom::Salt ? 5 : 10; int bitt = 0, feber = 0, brent = 0, saltet = 0; int turer = 0, plukket = 0, hjem = 0, storm = 0, verst = villfare::FULLT, spist = 0, doede = 0, bygder = 0;
	for (uint32_t fro_ = 1; fro_ <= 12 && bygder < nok; ++fro_)
	{
		Bygd g; g.NyVerden(fro_, Bygd::STOR); const std::string hvor = std::string(NAVN) + ", land " + std::to_string(fro_); const Kart& k = *g.Startkart(); const auto hj = g.Starthjorne();
		Kart::Punkt p; if (!FinnBiom(k, land, k.sx, k.sy, 0, {-500, -500}, {500, 500}, p)) continue;
		++bygder; Bygd to; bool harTo = false; const int px = p.x + hj.x, py = p.y + hj.y;
		for (int t = 1; t <= 12 * DOGN; ++t)
		{
			for (Bygd* q : {&g, harTo ? &to : nullptr}) if (q) { if (t % DOGN == 100 && q->Mat() < 30) q->GiVarer(q->Alle(gard::Slag::Lager)[0], KAAL, 20); if (t % DOGN == 100) for (size_t i = 0; i < 5 && i < q->folk.size(); ++i) q->folk[i].sult = tall::METT, q->GiOppgave(q->folk[i].id, px + int(i % 3) * 15, py + int(i) * 9); if (land == Biom::Salt && t % DOGN == 200) Settut(*q, px, py); q->Tikk(); }
			for (const Hendelse& h : g.hendelser) { hjem += h.tekst.find("came home with") != std::string::npos; storm += h.tekst == villfare::Stormvarsel(); doede += (h.tekst.find("thirst") != std::string::npos || h.tekst.find("snakebite") != std::string::npos) && h.slag == Hendelse::Dod; bitt += h.tekst.find("was bitten by a snake") != std::string::npos; feber += h.tekst.find("fever") != std::string::npos; brent += h.tekst.find("burned by a geyser") != std::string::npos; saltet += h.tekst.find("preserved with salt") != std::string::npos; }
			g.hendelser.clear(); to.hendelser.clear();
			for (const auto& [id, kropp] : g.villmark.kropper) verst = std::min(verst, kropp.vann); for (const Folk& f : g.folk) turer += t % 600 == 0 && g.BiomPaa(f.x, f.y) == land;
			if (t % 900 == 0) Regnskap(g, hvor); if (t == 4 * DOGN + 1234) { const std::string s = g.Lagre(); KREV(to.Last(s) && to.Lagre() == s, hvor + ": lagringen endret noe"); harTo = true; }
		}
		KREV(g.Lagre() == to.Lagre(), hvor + ": går annerledes etter lasting"); for (int s = 0; s < villvarer::SLAG; ++s) { plukket += int(g.villmark.bod.laget[s]); spist += int(g.villmark.bod.spist[s]); }
	}
	printf("  %d bygder: %d ganger ute i %s, %d plukket, %d turer hjem med noe, %d spist, %d stormvarsler, %d bitt, %d ganger feber, %d brent, %d ganger saltet, minste vannet %d, %d døde\n", bygder, turer, NAVN, plukket, hjem, spist, storm, bitt, feber, brent, saltet, verst, doede);
	KREV(bygder == nok && turer > 20 && plukket > (mat ? 60 : 15) && hjem > (mat ? 10 : 3) && (!mat || spist > 40) && (!orken || storm > 2) && (land == Biom::Regnskog ? bitt > 1 : torr || !bitt), "langt ute: for lite skjedde"); KREV(verst > 0 && !doede, "langt ute: folk som passer på seg selv, skal ikke gå tomme for vann eller dø av et bitt");
}

// Noen settes midt i ørkenen, og spilleren sender hen lenger inn hele tiden. Hen går likevel ut før vannet tar slutt, og med en gang det stormer. Den som blir holdt der, kan dø, men aldri uten varsel
static void Fanget()
{
	int ute = 0, inne = 0, stormet = 0, doede = 0;
	for (uint32_t fro_ = 1; fro_ <= 6; ++fro_) for (const bool uvaer : {false, true})
	{
		Bygd g; g.NyVerden(fro_, Bygd::STOR); const std::string hvor = "fanget, land " + std::to_string(fro_); const Kart& k = *g.Startkart(); const auto hj = g.Starthjorne(); Kart::Punkt p; if (!FinnBiom(k, Biom::Orken, k.sx, k.sy, 0, {-600, -600}, {600, 600}, p)) continue;
		const int px = p.x + hj.x, py = p.y + hj.y; for (int t = 0; t < 2 * DOGN && !g.Kjent(px, py); ++t) { for (Folk& f : g.folk) f.sult = tall::METT; if (t % 500 == 0) for (size_t i = 0; i < 4; ++i) g.GiOppgave(g.folk[i].id, px, py); g.Tikk(); }
		int x = -1, y = -1; for (int d = 0; d < 20 && x < 0; ++d) for (int b = -d; b <= d && x < 0; ++b) for (int a = -d; a <= d; ++a) if (g.Kjent(px + a, py + b) && g.Fri(px + a, py + b) && g.Toert(px + a, py + b)) { x = px + a; y = py + b; break; }
		if (x < 0) continue;
		int dag = g.Dag() + 1; if (uvaer) { for (int d = 1; d < 400; ++d) KREV(!g.Stormer(x, y, d) || g.Tid(d) != Aarstid::Vinter, "sandstorm i snøen"); while (dag < 400 && !g.Stormer(x, y, dag)) ++dag; } if (dag == 400) continue;
		g.tikk = (dag - 1) * DOGN + 200; Folk& f = g.folk[1]; const int id = f.id; g.GiOppgave(id, x, y); f.x = f.tx = x; f.y = f.ty = y; f.steg = 0; f.bane.clear(); { villfare::Kropp lite; if (!uvaer) lite.vann = 60; g.villmark.Sett(id, lite); } int minst = villfare::FULLT, ut = -1;
		for (int t = 0; t < 4000; ++t) { Folk& q = *g.Finn(id); q.sult = tall::METT; if (t % 300 == 299 && !g.Toert(q.x, q.y)) break; if (t % 300 == 0) g.GiOppgave(id, x, y); g.Tikk(); minst = std::min(minst, g.villmark.Kroppen(id).vann); if (ut < 0 && !g.Toert(g.Finn(id)->x, g.Finn(id)->y)) ut = t; }
		++(ut >= 0 ? ute : inne); stormet += uvaer; KREV(minst > 0, hvor + ": gikk tom for vann"); KREV(ut >= 0 && ut < (uvaer ? 600 : 1800), hvor + ": ble i ørkenen" + (uvaer ? " mens det stormet" : "")); Regnskap(g, hvor);
		// holdes fast uten vann
		if (uvaer) continue; villvarer::Sted s{villvarer::Slag::Daddel, 0, 9, 0}; villvarer::Plukk(s, g.villmark.bod, 3, id); const auto borte = g.villmark.bod.raatnet[0] + g.villmark.bod.Baerer(id); bool svimmel = false, kritisk = false; int varslet = -1; g.villmark.Sett(id, {}); g.hendelser.clear();
		for (int t = 0; t < 5 * DOGN && g.Finn(id); ++t)
		{
			Folk& q = *g.Finn(id); q.sult = tall::METT; q.x = q.tx = x; q.y = q.ty = y; q.steg = 0; q.bane.clear(); g.Tikk();
			for (const Hendelse& h : g.hendelser) if (h.folk == id && h.slag == Hendelse::Varsel) { svimmel |= h.tekst.find("dizzy") != std::string::npos; if (h.tekst.find("dying of thirst") != std::string::npos) { kritisk = true; varslet = varslet < 0 ? t : varslet; } }
			g.hendelser.clear(); if (!g.Finn(id)) { ++doede; KREV(svimmel && kritisk && t - varslet >= DOGN * 9 / 10, hvor + ": døde uten varsel i tide"); KREV(!g.graver.empty() && g.graver.back().av == person::Dodsfall::Torst && g.dode[int(person::Dodsfall::Torst)] == 1 && g.villmark.bod.raatnet[0] + g.villmark.bod.raatnet[1] >= borte && borte >= 3 && !g.villmark.bod.Baerer(id), hvor + ": graven og det hen bar"); }
		}
		Regnskap(g, hvor + ", etterpå"); Bygd h; KREV(h.Last(g.Lagre()) && h.Lagre() == g.Lagre(), hvor + ": lagringen etter dødsfallet");
	}
	printf("  Midt i ørkenen: %d gikk ut selv, %d ble, %d i sandstorm. %d av dem som ble holdt der, døde\n", ute, inne, stormet, doede); KREV(ute >= 10 && stormet >= 5 && doede >= 5, "fanget: for lite ble prøvd");
}

// Noen er bitt. Den som hviler, blir frisk, en legeplante gjør det fort, og den som må arbeide videre, kan dø, men aldri uten å ha vært i livsfare i et døgn
static void Bitt()
{
	int doede = 0;
	for (uint32_t fro_ = 1; fro_ <= 5; ++fro_) for (const int hva : {0, 1, 2}) // hviler, får en plante, arbeider
	{
		Bygd g; g.NyVerden(fro_, Bygd::STOR); const std::string hvor = "bitt, land " + std::to_string(fro_) + ", " + std::to_string(hva); const int id = g.folk[2].id; if (hva == 2) g.sykvalg = sykdom::Valg::Arbeid;
		villfare::Kropp k; villfare::Bit(k); g.villmark.Sett(id, k); if (hva == 1) { villvarer::Sted s{villvarer::Slag::Legeplante, 0, 3, 0}; villvarer::Plukk(s, g.villmark.bod, 3); } KREV(g.Feber(*g.Finn(id)).find("Snakebite") == 0, hvor + ": kortet sier ikke noe");
		int kritisk = -1, frisk = -1, seng = 0; for (int t = 0; t < 9 * DOGN && g.Finn(id) && frisk < 0; ++t)
		{
			for (Folk& f : g.folk) f.sult = tall::METT; g.Tikk(); const Folk* f = g.Finn(id); seng += f && f->plan.gjor == Gjor::Sov && !g.Natt(); if (f && !g.villmark.Kroppen(id).gift) frisk = t; if (t % 900 == 0) Regnskap(g, hvor);
			for (const Hendelse& h : g.hendelser) if (h.tekst.find("is dying from a snakebite") != std::string::npos && kritisk < 0) kritisk = t; g.hendelser.clear();
			if (!f) { ++doede; KREV(hva == 2 && kritisk >= 0 && t - kritisk >= DOGN * 9 / 10, hvor + ": døde uten varsel i tide"); KREV(g.graver.back().av == person::Dodsfall::Bitt, hvor + ": graven"); }
		}
		KREV(hva == 2 ? frisk < 0 && !g.Finn(id) : frisk >= 0 && seng > 200, hvor + ": ble ikke som ventet"); if (hva == 1) KREV(frisk < DOGN && g.villmark.bod.brukt[int(villvarer::Slag::Legeplante)] == 1, hvor + ": planten hjalp ikke fort nok");
		Regnskap(g, hvor + ", etterpå"); Bygd h; KREV(h.Last(g.Lagre()) && h.Lagre() == g.Lagre(), hvor + ": lagringen");
	}
	// feberen: den som er alvorlig syk, får en plante, og mygg gir ikke feber til den som er immun
	{ Bygd g; g.NyVerden(3, Bygd::STOR); villvarer::Sted s{villvarer::Slag::Legeplante, 0, 1, 0}; villvarer::Plukk(s, g.villmark.bod, 1); g.folk[1].syk = {60, 2, 0, 0, false}; const int id = g.folk[1].id; for (int t = 0; t < DOGN; ++t) g.Tikk(); KREV(!g.villmark.bod.Inne(villvarer::Slag::Legeplante) && g.Finn(id)->syk.tyngde < 60, "feberen: planten ble ikke brukt"); Regnskap(g, "feberen"); }
	{ Bygd g; g.NyVerden(4, Bygd::STOR); villvarer::Sted s{villvarer::Slag::Banan, 0, 12, 0}, salt{villvarer::Slag::Salt, 0, 3, 0}; villvarer::Plukk(s, g.villmark.bod, 12); villvarer::Plukk(salt, g.villmark.bod, 3); bool sagt = false; for (int t = 0; t < 8 * DOGN; ++t) { for (Folk& f : g.folk) f.sult = tall::METT; g.Tikk(); for (const Hendelse& h : g.hendelser) sagt |= h.tekst == "12 pieces of fruit preserved with salt"; g.hendelser.clear(); } KREV(sagt && g.villmark.bod.Inne(villvarer::Slag::Banan) == 12 && !g.villmark.bod.Inne(villvarer::Slag::Salt), "saltet frukt råtnet"); Regnskap(g, "saltet"); }
	sykdom::Syk a, b; b.immun = 9; KREV(sykdom::Stikk(a, 5) && !sykdom::Stikk(a, 5) && !sykdom::Stikk(b, 5) && sykdom::Stikk(b, 10), "mygg");
	printf("  Bitt: %d av 5 som måtte arbeide videre, døde. Alle som hvilte, ble friske\n", doede);
}

// Den som står ved en geysir, går unna mens den rumler. Den som blir holdt der, blir brent, men dør aldri av det
static void Geysirene()
{
	int trygge = 0, brent = 0;
	for (uint32_t fro_ = 1; fro_ <= 6; ++fro_)
	{
		Bygd g; g.NyVerden(fro_, Bygd::STOR); const std::string hvor = "geysiren, land " + std::to_string(fro_); const Kart& k = *g.Startkart(); const auto hj = g.Starthjorne(); Kart::Punkt p; if (!FinnBiom(k, Biom::Kilder, k.sx, k.sy, 0, {-600, -600}, {600, 600}, p)) continue;
		Juks::Avdekk(g, p.x + hj.x, p.y + hj.y, 60);
		int gx = -1, gy = -1; for (const auto& [id, t] : g.ting) if (t.slag == gard::Slag::Berg && g.BiomPaa(t.x, t.y) == Biom::Kilder && villfare::Steinen(k.fro, t.x - hj.x, t.y - hj.y) == villfare::Kildestein::Geysir && g.Fri(t.x, t.y + 1) && !g.Vann(t.x, t.y + 1)) { gx = t.x; gy = t.y; break; }
		if (gx < 0) continue; Juks::Avdekk(g, gx, gy, 14);
		for (const bool holdt : {false, true})
		{
			Folk& f = g.folk[1]; const int id = f.id; g.villmark.Sett(id, {}); f.x = f.tx = gx; f.y = f.ty = gy + 1; f.steg = 0; f.bane.clear(); while (g.VedGeysir(gx, gy + 1) != villfare::Geysir::Rolig) ++g.tikk; g.GiOppgave(id, gx, gy + 1); bool svidd = false;
			for (int t = 0; t < 900 && g.Finn(id); ++t) { Folk& q = *g.Finn(id); q.sult = tall::METT; if (holdt) { q.x = q.tx = gx; q.y = q.ty = gy + 1; q.steg = 0; q.bane.clear(); } else if (t % 100 == 0 && g.VedGeysir(gx, gy + 1) == villfare::Geysir::Rolig) g.GiOppgave(id, gx, gy + 1); g.Tikk(); svidd |= g.villmark.Kroppen(id).brent > 0; }
			KREV(g.Finn(id) && (holdt ? svidd : !svidd), hvor + (holdt ? ": ble ikke brent" : ": gikk ikke unna i tide")); (holdt ? brent : trygge) += holdt == svidd;
		}
		Regnskap(g, hvor);
	}
	printf("  Geysirene: %d gikk unna i tide, og %d som ble holdt der, ble brent\n", trygge, brent); KREV(trygge >= 4 && brent >= 4, "geysirene: for lite ble prøvd");
}

int main()
{
	Stedene(); Boden(); Landet(); Tur(); Morgener(); Falskstorm(); Lagring(); Ute(Biom::Orken); Ute(Biom::Regnskog); Ute(Biom::Kilder); Ute(Biom::Salt); Fanget(); Bitt(); Geysirene(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
