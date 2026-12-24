// Prøver den faste handelen: hva som skal til, at de kommer hver årstid, hva som skjer når noen ikke holder ord, nytt om hva byene mangler, regnskapet og lagringen. Kjør fra roten av repoet.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Saker.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace gard; using namespace gard::byhandel;
using nabo::Nyhet; using nabo::Aerend; using nabo::Bygda; using nabo::GODS; using byskjerm::Svar;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)

// To byer en dagsreise unna, som er venner med hverandre
static Verden To()
{
	Verden v; v.byer.resize(2); v.vet.resize(2); const char* navn[] = {"Oakrest", "Larkfield"};
	for (int i = 0; i < 2; ++i) { nabo::By& b = v.byer[size_t(i)]; b.navn = navn[i]; b.lever = b.kjenner = true; b.tillit = 30; b.x = 400 + i * 100; b.hus = 5; b.handel = 0; for (int j = 0; j < 20; ++j) b.folk.push_back({uint32_t(i + 1), j + 1, 30, Biom::Skog}); b.nesteNr = 21; b.naboer = {1 - i}; const int lager[] = {600, 200, 60}; for (int g = 0; g < GODS; ++g) { b.lager[g] = lager[g]; v.laget[g] += lager[g]; } nabo::Vet& k = v.vet[size_t(i)]; k.dag = 1; k.sett = k.lever = k.kjenner = true; k.tillit = 30; k.folk = 20; }
	v.kom = 40; v.Venn(0, 1) = 60; return v;
}
static Bygda Vi(int dag) { Bygda b; b.dag = dag; b.folk = 12; b.voksne = 10; for (int& g : b.lager) g = 200; return b; }
static std::string Alt(const Byhandel& a) { std::ostringstream o; Skriv(o, a); return o.str(); }
static int Antall(const std::vector<Nytt>& l, Nytt::Slag s) { return int(std::count_if(l.begin(), l.end(), [&](const Nytt& n) { return n.slag == s; })); }
static const Vilkaar VED_FOR_MAT = {nabo::Ved, nabo::Mat, 12, 5};
static bool Avtal(Byhandel& b, Verden& v, int by, int dag, Vilkaar k = VED_FOR_MAT) { Spoer(b, by, 99, k); return Svaret(b, v, by, dag).slag == Nytt::Ja; }
static void Varene(const Verden& v, const std::string& hvor) { for (int g = 0; g < GODS; ++g) { long long n = 0; for (const nabo::By& b : v.byer) n += b.lager[g]; for (const nabo::Flokk& f : v.flokker) n += f.gods[g]; KREV(n == v.laget[g] - v.brukt[g] + v.inn[g] - v.ut[g], hvor + ": en vare forsvant eller ble doblet"); } }

static void Reglene()
{
	{
		Byhandel b; Verden v = To(); const Bygda vi = Vi(1); KREV(Hindrer(b, v, vi, 0) == Hinder::Ingen, "alt er i orden"); v.vet[0].tillit = TILLIT - 1; KREV(Hindrer(b, v, vi, 0) == Hinder::Tillit, "de må stole på oss"); v.vet[0].kjenner = false; KREV(Hindrer(b, v, vi, 0) == Hinder::Ukjent, "de må kjenne oss"); v = To();
		v.byer[0].x = (LANGT + 1) * nabo::DAGSREISE; KREV(Hindrer(b, v, vi, 0) == Hinder::Langt, "for langt"); v = To(); Spoer(b, 0, 7, VED_FOR_MAT); KREV(Hindrer(b, v, vi, 0) == Hinder::Underveis && ErSpurt(b, 7) && !ErSpurt(b, 8), "noen er på vei"); b = {}; b.mistenksom[0] = 2; KREV(Hindrer(b, v, vi, 0) == Hinder::Mistenksom && Hindrer(b, v, Vi(2), 0) == Hinder::Ingen, "mistenksomheten går over");
		b = {}; v = To(); v.byer[0].angrep = 1; KREV(Hindrer(b, v, vi, 0) == Hinder::Angrep && Hindrer(b, v, Vi(1 + nabo::ETTER_ANGREP), 0) == Hinder::Ingen, "de som nettopp har angrepet, får ingen avtale"); b.avtaler[0].v = VED_FOR_MAT; b.avtaler[0].neste = 20; int over = 0; for (const Nytt& n : NyMorgen(b, v, Vi(2))) over += n.slag == Nytt::Over && n.by == 0; KREV(over == 1 && b.avtaler.empty() && b.mistenksom.empty(), "avtalen er over når de har angrepet, og det er ikke vår skyld");
		for (int h = 1; h < int(Hinder::Antall); ++h) KREV(*Tekst(Hinder(h)), "et hinder uten tekst");
	}
	{
		// prisen følger det bygda vet, ikke det som er sant
		Byhandel b; Verden v = To(); const int vanlig = Pris(b, v, 0, nabo::Ved, 12, nabo::Mat, 1); KREV(vanlig == 5, "vanlig pris: " + std::to_string(vanlig)); b.mangler[0] = {1, nabo::Ved, nabo::Mat}; KREV(Pris(b, v, 0, nabo::Ved, 12, nabo::Mat, 1) > 2 * vanlig, "de mangler ved og har mye mat"); KREV(Pris(b, v, 0, nabo::Ved, 12, nabo::Mat, 2 + GAMMELT) == vanlig, "for gammelt nytt"); b = {}; v.byer[0].lager[nabo::Ved] = 0; KREV(Pris(b, v, 0, nabo::Ved, 12, nabo::Mat, 1) == vanlig, "prisen viser noe ingen har fortalt");
		v.vet[0].alliert = true; KREV(Pris(b, v, 0, nabo::Ved, 12, nabo::Mat, 1) > vanlig, "allierte gir mer");
	}
	{
		const auto svar = [](auto endre, Vilkaar k = VED_FOR_MAT) { Byhandel b; Verden v = To(); endre(b, v); Spoer(b, 0, 7, k); const Nytt n = Svaret(b, v, 0, 5); KREV((n.slag == Nytt::Ja) == (n.hvorfor == Avslag::Ingen) && b.avtaler.count(0) == size_t(n.slag == Nytt::Ja) && b.spurt.empty() && !Tekst(v, n).empty(), "svaret henger ikke sammen"); return n.hvorfor; };
		KREV(svar([](auto&, auto&) {}) == Avslag::Ingen, "de sier ja"); KREV(svar([](auto&, Verden& v) { v.byer[0].lever = false; }) == Avslag::Borte, "ingen bor der"); KREV(svar([](auto&, Verden& v) { v.byer[0].tillit = -5; }) == Avslag::Tillit, "de stoler ikke på oss lenger"); KREV(svar([](Byhandel& b, auto&) { b.mistenksom[0] = 9; }) == Avslag::Tillit, "de har hørt om et brudd");
		KREV(svar([](auto&, Verden& v) { v.byer[0].lager[nabo::Mat] = 150; }) == Avslag::Lager, "de gir ikke bort mat de trenger"); KREV(svar([](auto&, auto&) {}, {nabo::Ved, nabo::Mat, 4, 20}) == Avslag::Pris, "for dårlig pris");
	}
	{
		Verden v = To(); for (int s = 0; s <= int(Nytt::Mangler); ++s) { Nytt n; n.slag = Nytt::Slag(s); n.by = 0; n.v = VED_FOR_MAT; KREV(Tekst(v, n).find("Oakrest") != std::string::npos && int(Slaget(n)) >= int(Nyhet::Avtalt), "en beskjed uten tekst"); }
	}
}

// Et år med to like byer: hver årstid kommer de, og begge sider får det som er avtalt
static void Aaret()
{
	Byhandel b; Verden v = To(); KREV(Avtal(b, v, 0, 1), "avtalen"); Bygda vi = Vi(1); int byttet = 0, sist = 1, ute = 0;
	for (int d = 2; d <= 1 + nabo::AAR; ++d)
	{
		vi.dag = d; vi.tid = d / tall::AARSDAGER % 4; std::vector<Nytt> l = Frist(b, v, vi); nabo::NyMorgen(v, vi); for (const auto& n : NyMorgen(b, v, vi)) l.push_back(n); for (const auto& n : Bytt(b, v, vi)) l.push_back(n); Varene(v, "dag " + std::to_string(d));
		for (const Nytt& n : l) { if (n.slag == Nytt::Byttet) { KREV(d - sist == HVER, "de skal komme hver årstid"); sist = d; ++byttet; vi.lager[n.v.gir] -= n.v.girAntall; vi.lager[n.v.faar] += n.v.faarAntall; } KREV(n.slag != Nytt::Sviktet, "ingen har brutt avtalen"); ute += n.slag == Nytt::Uteble; }
	}
	KREV(byttet == 4 && !ute, "fire bytter i året, ikke " + std::to_string(byttet)); KREV(vi.lager[nabo::Ved] == 200 - 48 && vi.lager[nabo::Mat] == 220 && v.inn[nabo::Ved] == 48 && v.ut[nabo::Mat] == 20, "varene stemmer ikke med avtalen"); KREV(b.avtaler[0].handler == 4 && v.byer[0].tillit > 30, "de stoler mer på oss");
	KREV(Slutt(b, 0, true) && !Slutt(b, 0, true), "si fra én gang"); int ferdig = 0; for (int d = vi.dag + 1; d < vi.dag + 5; ++d) { Bygda i = vi; i.dag = d; nabo::NyMorgen(v, i); NyMorgen(b, v, i); ferdig += Antall(Bytt(b, v, i), Nytt::Ferdig); } KREV(ferdig == 1 && b.avtaler.empty() && b.mistenksom.empty(), "slutter som venner");
}

static void Brudd()
{
	{
		// bygda har ikke det den lovet. De venter en natt, og går så hjem med varene sine
		Byhandel b; Verden v = To(); Avtal(b, v, 0, 1); Avtal(b, v, 1, 1, {nabo::Stein, nabo::Mat, 4, 3}); int svik = 0, dagen = 0, venter = 0; for (int d = 2; d < 9; ++d) { Bygda vi = Vi(d); vi.lager[nabo::Ved] = 11; const auto l = Frist(b, v, vi); if (Antall(l, Nytt::Sviktet)) { ++svik; dagen = d; KREV(v.byer[0].tillit <= 31 - SVIKET && v.byer[1].tillit < 40, "de skal stole mindre på oss, og vennene deres også"); } nabo::NyMorgen(v, vi); NyMorgen(b, v, vi); if (const auto a = b.avtaler.find(0); a != b.avtaler.end()) { venter += a->second.venter == d; if (a->second.venter == d) { const auto s = saker::Venter(v, vi, -1, 0, &b); KREV(!s.empty() && s[0].ark == byskjerm::Ark::Fast && s[0].by == 0, "det skal stå en lapp"); } } Bytt(b, v, vi); Varene(v, "brudd"); }
		KREV(svik == 1 && venter == 1 && dagen == 1 + HVER + 1, "de venter til neste morgen, og bruddet kommer dagen etter"); KREV(!b.avtaler.count(0) && b.avtaler.count(1) && v.inn[nabo::Ved] == 0, "bare den avtalen er brutt, og ingen fikk varer"); KREV(Hindrer(b, v, Vi(dagen + 1), 0) == Hinder::Mistenksom && b.mistenksom[0] - b.mistenksom[1] == MISTENKSOM - NABOER_MISTENKSOMME, "de husker det lenge, og vennene halvparten så lenge");
	}
	{
		// de rekker det i siste liten
		Byhandel b; Verden v = To(); Avtal(b, v, 0, 1); for (int d = 2; d <= 1 + HVER; ++d) { Bygda vi = Vi(d); vi.lager[nabo::Ved] = 0; Frist(b, v, vi); nabo::NyMorgen(v, vi); NyMorgen(b, v, vi); KREV(Bytt(b, v, vi).empty(), "byttet uten varer"); } KREV(b.avtaler[0].venter == 1 + HVER && Antall(Bytt(b, v, Vi(1 + HVER)), Nytt::Byttet) == 1 && Bytt(b, v, Vi(1 + HVER)).empty(), "de får det så snart vi har det, én gang");
		Bygda sulten = Vi(1); sulten.lager[nabo::Mat] = sulten.folk * nabo::MAT_VOKSEN + 3; KREV(!KanGi(sulten, {nabo::Mat, nabo::Ved, 4, 4}) && KanGi(sulten, {nabo::Ved, nabo::Mat, 4, 4}), "ingen gir bort maten de trenger i dag");
	}
	{
		// de kan ikke komme. Bygda får ikke vite hvorfor, og ingen får skylden
		Byhandel b; Verden v = To(); Avtal(b, v, 0, 1); int uteble = 0, over = 0; for (int d = 2; d < 12; ++d) { v.byer[0].lager[nabo::Mat] = 40; const auto l = NyMorgen(b, v, Vi(d)); uteble += Antall(l, Nytt::Uteble); over += Antall(l, Nytt::Over); } KREV(uteble == UTEBLIR && over == 1 && b.avtaler.empty() && b.mistenksom.empty() && v.byer[0].tillit == 30, "de sluttet å komme");
	}
	{
		Byhandel b; Verden v = To(); Avtal(b, v, 0, 1); nabo::Flokk f; f.id = 50; f.aerend = Aerend::Angrep; f.fra = nabo::VI; f.til = 0; f.hjem = true; v.flokker.push_back(f); KREV(Antall(NyMorgen(b, v, Vi(2)), Nytt::Krig) == 1 && b.avtaler.empty() && b.mistenksom.count(0) && b.mistenksom.count(1), "den som angriper, bryter avtalen");
	}
}

static void Mangler()
{
	Byhandel b; Verden v = To(); v.byer[0].lager[nabo::Ved] = 5; v.byer[1].lager[nabo::Stein] = 0; auto l = NyMorgen(b, v, Vi(2)); KREV(Antall(l, Nytt::Mangler) == 1 && l[0].by == 0 && l[0].v.gir == nabo::Ved && Vet(b, 0, 2).mangler == nabo::Ved && Vet(b, 1, 2).mangler == nabo::Stein, "én beskjed om dagen, om den nærmeste");
	v.byer[0].lager[nabo::Ved] = 900; KREV(NyMorgen(b, v, Vi(3)).empty() && Vet(b, 0, 3).mangler == nabo::Ved, "uten noe nytt vet ingen at det har snudd"); v.vet[0].dag = 4; NyMorgen(b, v, Vi(4)); KREV(Vet(b, 0, 4).mangler != nabo::Ved && Vet(b, 0, 4).mye == nabo::Ved, "nytt nytt gjelder"); KREV(Vet(b, 0, 5 + GAMMELT).dag < 0, "gammelt nytt glemmes");
}

static void Lagringen()
{
	Byhandel b; Verden v = To(); Avtal(b, v, 0, 1); b.avtaler[0].slutt = true; b.avtaler[0].venter = 4; Spoer(b, 1, 12, {nabo::Mat, nabo::Stein, 8, 3}); b.mistenksom[1] = 30; b.mangler[1] = {3, nabo::Ved, -1}; const std::string s = Alt(b); std::istringstream i(s); Byhandel c; KREV(Les(i, c, 2) && b == c && Alt(c) == s, "lagringen er lik");
	{ std::istringstream j(s); Byhandel d; KREV(!Les(j, d, 1) && d.Tom(), "en by som ikke finnes"); } for (size_t n = 0; n + 2 < s.size(); ++n) { std::istringstream j(s.substr(0, n)); Byhandel d; if (!Les(j, d, 2)) KREV(d.Tom(), "en ødelagt lagring skal ikke endre noe"); }
}

// ------------------------------------------------ i en hel bygd
static void Dag(Bygd& g, bool ved = true) { for (const Vare q : {VED, KAAL, FISK, STEIN}) if (ved || q != VED) Juks::Gi(g, q, 15); const int til = (g.tikk / DOGN + 1) * DOGN + 40; while (g.tikk < til) g.Tikk(); g.hendelser.clear(); }
static void Regnskap(const Bygd& g, const std::string& hvor) { for (int q = 0; q < VARER; ++q) KREV(Juks::Avvik(g, Vare(q)) == 0, hvor + ": en vare forsvant eller ble doblet"); }
static void Bygda_()
{
	int ja = 0, byttet = 0, svik = 0, nei = 0;
	for (uint32_t fro = 1; fro <= 8; ++fro)
	{
		const std::string hvor = "bygd " + std::to_string(fro); Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 8; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); { const Ting& t = g.ting.at(g.Alle(Slag::Baal)[0]); for (int r = 3, n = 0; r < 12 && n < 4; ++r) for (int x = -r; x <= r && n < 4; x += 5) if (Juks::Sett(g, Slag::Hus, t.x + x, t.y + r) >= 0) ++n; }
		if (g.utland.byer.empty() || !Juks::Byvenn(g, 0, 30)) { KREV(false, hvor + ": ingen by"); continue; } KREV(g.Lagre().find("DEL BYHANDEL") == std::string::npos, hvor + ": delen er bare med når det er noe å lagre");
		nabo::By& by = g.utland.byer[0]; by.lager[nabo::Mat] += 800; g.utland.laget[nabo::Mat] += 800; g.utland.brukt[nabo::Stein] += by.lager[nabo::Stein]; by.lager[nabo::Stein] = 0; Juks::Gi(g, STEIN, 20);
		// gjennom siden på skjermen
		const nabo::Bygda vi = g.Vi(); byskjerm::Omgivelser o; o.handel = [&](int b, const Vilkaar& v, bool s) { return g.Handelssiden(b, v, s); }; byskjerm::Valg q; q.by = 0; q.side = byskjerm::Ark::Fast; q.fast = {nabo::Stein, nabo::Mat, 8, 1}; const byskjerm::Handelsside p = g.Handelssiden(0, q.fast, true); KREV(p.ja + p.nei == vi.voksne && int(p.stemmer.size()) == vi.voksne && !p.avtale, hvor + ": alle voksne skal si noe"); if (!p.hvorfor.empty()) { KREV(p.nei >= p.ja, hvor + ": " + p.hvorfor); ++nei; continue; }
		for (const auto& k : byskjerm::Lag(g.utland, vi, g.dagbok, q, o).knapper) if (k.b == 100) { o.musx = k.x + 5; o.musy = k.y + 5; } const Svar u = byskjerm::Klikk(g.utland, vi, g.dagbok, q, o); KREV(u.hva == Svar::Sendt && u.fast && u.v == p.v, hvor + ": ingen ble sendt"); g.Gjennomfor(u); KREV(g.Ute() == 1 && !g.Handelssiden(0, q.fast, false).hvorfor.empty(), hvor + ": noen er på vei"); KREV(!g.Pakten(0).underveis, hvor + ": det er ikke spørsmålet om en allianse");
		Bygd to; const std::string s = g.Lagre(); KREV(s.find("DEL BYHANDEL 1 ") != std::string::npos && to.Last(s) && to.Lagre() == s, hvor + ": lagringen er ikke lik"); for (int d = 0; d < 6 && g.Ute(); ++d) { Dag(g); Dag(to); Regnskap(g, hvor); } KREV(g.Lagre() == to.Lagre(), hvor + ": en lagret bygd går ikke likt videre");
		if (!g.byhandel.avtaler.count(0)) continue; ++ja; KREV(g.allianser.pakter.empty(), hvor + ": det ble en allianse i stedet"); const long long foer = g.teller.handler; for (int d = 0; d < 8; ++d) { Dag(g); Regnskap(g, hvor); } for (const auto& l : g.bynytt) byttet += l.slag == Nyhet::Avtalt; KREV(!g.byhandel.avtaler.count(0) || g.byhandel.avtaler[0].handler == 0 || g.teller.handler > foer, hvor + ": byttet er ikke telt");
		{ const std::string t = g.Lagre(); Bygd c; KREV(c.Last(t) && c.Lagre() == t && c.byhandel == g.byhandel, hvor + ": avtalen skal være med i lagringen"); }
		// uten stein i lageret er ordet brutt
		if (!g.byhandel.avtaler.count(0)) continue; g.bynytt.clear(); for (int d = 0; d < 6 && g.byhandel.avtaler.count(0); ++d) { Juks::Ta(g, STEIN, 100000); const int til = (g.tikk / DOGN + 1) * DOGN + 40; for (const Vare w : {VED, KAAL, FISK}) Juks::Gi(g, w, 15); while (g.tikk < til) { g.Tikk(); } Regnskap(g, hvor); } for (const auto& l : g.bynytt) svik += l.slag == Nyhet::Brutt_avtale && l.ord.find("broke") != std::string::npos;
	}
	printf("  %d avtaler, %d nei fra de voksne, %d beskjeder om bytter, %d brudd\n", ja, nei, byttet, svik); KREV(ja >= 7 && byttet >= 8 && svik >= 3, "for lite skjedde");
}

int main()
{
	std::ifstream i("Content/Bilder/folk.txt"); std::stringstream s; s << i.rdbuf(); auto k = std::make_shared<katalog::Katalog>(); if (k->Les(s.str())) Bygd::Deler = k; else KREV(false, "fant ikke folk.txt. Kjør fra prosjektroten");
	Reglene(); Aaret(); Brudd(); Mangler(); Lagringen(); Bygda_(); printf("fasthandel: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
