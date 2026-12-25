// Prøver stokken som går fra dør til dør: hvem som setter merke, motstokken, juks, og hva lederen svarer. Så i ekte byer. Med ordet «maal» følges tolv byer i åtte år.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <sstream>
using namespace gard; using namespace gard::stotte; using person::Aarsak; using person::Akse; using styre::Form; using styre::Omraade; using H = stotte::Hendelse;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL (%d): %s\n", __LINE__, std::string(s).c_str()); } while (0)

// En by med n voksne der 1 leder, to i hvert hus
struct By
{
	std::vector<person::Person> hvem; std::vector<Borger> v; std::map<int, int> hjem; Styret s; Byen b; stotte::Tilstand t; int dag = 100; std::vector<H> alt;
	explicit By(int n, Form form = Form::Eldste) : hvem(size_t(n))
	{
		for (int i = 0; i < n; ++i) { Borger p; p.id = i + 1; p.hvem = &hvem[size_t(i)]; hvem[size_t(i)].saer = uint32_t(i) * 77u + 5u; p.alder = 500; v.push_back(p); hjem[i + 1] = 200 + i / 2; s.folk[i + 1] = {}; }
		s.form = form; s.ledere = {1}; s.dag = dag; s.valgdag = 10000; b.folk = n; b.senger = n; b.matdager = 20; b.veddager = 20; b.vinterOm = 9;
	}
	void Tillit(int n) { for (auto& [id, h] : s.folk) h.tillit = n; }
	void Stokken(Sak q, int eier) { t.sak = q; t.fra = dag; t.for_ = {}; t.for_.eier = eier; t.for_.spurt = t.for_.merker = {eier}; }
	stotte::Dagen Dag(uint32_t slump, const std::vector<styre::Hendelse>& nytt = {}) { ++dag; s.dag = dag; auto d = Morgen(t, s, nytt, v, hjem, b, dag, slump); alt.insert(alt.end(), d.hendt.begin(), d.hendt.end()); return d; }
	int Runde(uint32_t slump) { int n = 0; for (int id : {t.for_.eier, t.mot.eier}) for (int i = 0; i < PER_DAG; ++i) if (const auto l = Igjen(t, id, hjem); !l.empty()) { Besok(t, id, l[0], false, v, hjem, s, b, slump + uint32_t(i)); ++n; } return n; }
	int Antall(H::Slag q) const { int n = 0; for (const H& h : alt) n += h.slag == q; return n; }
};
static uint32_t Tall(uint32_t a, int b) { uint32_t x = a * 2654435761u + uint32_t(b) * 40503u; return x ^ (x >> 15); }
constexpr Sak LEDER{Sak::Leder, 0, 0};

static void Merkene()
{
	{ By g(12); g.Tillit(-60); g.Stokken(LEDER, 3); g.t.for_.spurt = {3}; KREV(Besok(g.t, 3, 5, false, g.v, g.hjem, g.s, g.b, 1) >= 2 && g.t.for_.spurt.size() == 3 && g.t.for_.idag == 1, "dør til dør: hele familien svarer"); KREV(!Besok(g.t, 3, 6, false, g.v, g.hjem, g.s, g.b, 1), "ingen blir spurt to ganger"); }
	{ By g(12); g.Tillit(0); g.Stokken(LEDER, 3); KREV(!Besok(g.t, 3, 5, false, g.v, g.hjem, g.s, g.b, 1), "den som er uenig, setter ikke merke"); person::Endre(g.hvem[6], 3, "N", 60, Aarsak::Hjelp, 1); KREV(Besok(g.t, 3, 7, false, g.v, g.hjem, g.s, g.b, 1) == 1 && g.t.for_.merker.back() == 7, "en venn gjør det av vennskap"); g.s.folk[9].tillit = 80; person::Endre(g.hvem[8], 3, "N", 60, Aarsak::Hjelp, 1); KREV(!Besok(g.t, 3, 9, false, g.v, g.hjem, g.s, g.b, 1), "men ikke når hen er helt imot"); }
	{ By g(12); g.Tillit(-60); person::Endre(g.hvem[4], 3, "N", -60, Aarsak::Krangel, 1); g.Stokken(LEDER, 3); KREV(Besok(g.t, 3, 5, false, g.v, g.hjem, g.s, g.b, 1) == 1, "en uvenn gjør det ikke"); KREV(Besok(g.t, 3, 7, true, g.v, g.hjem, g.s, g.b, 1) <= 1, "og ikke den hen kranglet med"); }
	{ By g(12); g.Tillit(-60); g.Stokken(LEDER, 3); Besok(g.t, 3, 1, false, g.v, g.hjem, g.s, g.b, 1); for (int id : g.t.for_.merker) KREV(id != 1, "lederen setter ikke merke mot seg selv"); }
	{ By g(12); g.Stokken(LEDER, 3); g.t.mot.eier = 5; g.t.mot.spurt = g.t.mot.merker = {5, 7}; g.Tillit(-60); Besok(g.t, 3, 7, false, g.v, g.hjem, g.s, g.b, 1); for (int id : g.t.for_.merker) KREV(id != 7, "ingen setter merke på begge"); }
	{ By g(12); g.Stokken(LEDER, 3); for (int i = 0; i < PER_DAG; ++i) Besok(g.t, 3, Igjen(g.t, 3, g.hjem)[0], false, g.v, g.hjem, g.s, g.b, 1); KREV(Igjen(g.t, 3, g.hjem).empty(), "bare noen få dører om dagen"); g.Dag(1); KREV(!Igjen(g.t, 3, g.hjem).empty(), "og flere i morgen"); g.t.svar = 200; KREV(Igjen(g.t, 3, g.hjem).empty() && !Samler(g.t, 3), "ingen går runden mens lederen tenker"); }
}

static void Runden()
{
	int begynte = 0, nok = 0, ja = 0, motstokk = 0, juks = 0, brent = 0, forfaa = 0; for (uint32_t i = 0; i < 400; ++i)
	{
		By g(20, i % 2 ? Form::Krone : Form::Eldste); g.Tillit(-45); for (int id = 13; id <= 20; ++id) g.s.folk[id].tillit = 40; g.hvem[3].trekk[int(Akse::Mot)] = 1; g.s.mest = 0; g.s.byttet = g.dag; for (int id = 5; id < 9; ++id) for (int k = 2; k < 9; ++k) if (k != id) person::Endre(g.hvem[size_t(id - 1)], k, "N", 60, Aarsak::Ingen, 1);
		for (int d = 0; d < 50 && g.alt.size() < 40; ++d) { const auto foer = g.s.folk; const auto ledere = g.s.ledere; const bool haddeSvar = g.t.svar > 0; const auto merker = g.t.for_.merker; const auto dagen = g.Dag(Tall(i, d)); g.Runde(Tall(i + 500, d)); for (const H& h : dagen.hendt) { if (h.slag == H::Begynner) KREV(ledere != std::vector<int>{h.a}, "lederen begynner ikke selv"); if (h.slag == H::Nok) KREV(h.tall * styre::DEL >= 20 && g.t.svar == g.dag + SVARER, "en tredel er nok"); if (h.slag == H::Ja || h.slag == H::Nei || h.slag == H::Brent) KREV(haddeSvar && g.t.sak.slag == Sak::Ingen, "svaret kommer etter fristen"); if (h.slag == H::Brent) { KREV(i % 2, "bare en som styrer alene, brenner stokken"); int sint = 0; for (int id : merker) sint += g.s.folk[id].tillit < foer.at(id).tillit; KREV(sint > 0, "uroen vokser når kongen sier nei"); } } }
		begynte += g.Antall(H::Begynner) > 0; nok += g.Antall(H::Nok); ja += g.Antall(H::Ja); motstokk += g.Antall(H::Motstokk); juks += g.Antall(H::Juks); brent += g.Antall(H::Brent); forfaa += g.Antall(H::ForFaa);
	}
	printf("Av 400 misfornøyde byer begynte noen i %d. %d ganger var det nok merker: %d ja og %d brent av lederen. %d motstokker, %d ganger juks, %d ganger for få\n", begynte, nok, ja, brent, motstokk, juks, forfaa); KREV(begynte > 350 && nok > 200 && ja > 50 && brent > 20 && motstokk > 50 && juks > 3, "alt skal kunne skje");
	{ By g(20); g.Stokken(LEDER, 3); g.t.for_.spurt = g.t.for_.merker = {3, 4, 5, 6, 7, 8, 9}; g.t.mot.eier = 10; g.t.mot.spurt = g.t.mot.merker = {10, 11, 12, 13, 14, 15, 16}; g.t.svar = g.dag + 1; g.Tillit(-90); g.Dag(1); KREV(g.Antall(H::Mot) == 1 && g.s.ledere == std::vector<int>{1} && g.t.sak.slag == Sak::Ingen, "er motstokken like full, blir alt som før"); }
	{ By g(20); g.Stokken(LEDER, 3); for (int d = 0; d < RUNDE; ++d) g.Dag(Tall(5, d)); KREV(g.Antall(H::ForFaa) == 1 && g.t.slutt == g.dag, "uten nok merker er det over"); for (int d = 0; d < MELLOM - 1; ++d) { g.Tillit(-90); g.Dag(Tall(6, d)); KREV(g.t.sak.slag == Sak::Ingen, "det er en pause før neste"); } }
	{ By g(20); g.Stokken(LEDER, 3); std::erase_if(g.v, [](const Borger& p) { return p.id == 3; }); g.Dag(1); KREV(g.t.sak.slag == Sak::Ingen && g.alt.empty(), "dør den som samler, er det over"); }
	{ By g(20); g.Tillit(-90); g.Stokken(LEDER, 3); g.t.for_.spurt = g.t.for_.merker = {3, 4, 5, 6, 7, 8, 9}; g.Dag(1, {{styre::Hendelse::NyLeder, 2}}); KREV(g.t.sak.slag == Sak::Ingen, "har byen alt fått en ny leder, er saken borte"); }
	{ By g(MINST_FOLK - 1); g.Tillit(-90); for (int d = 0; d < 60; ++d) g.Dag(Tall(8, d)); KREV(g.t.sak.slag == Sak::Ingen, "i en liten leir trengs ingen stokk"); }
	int sett = 0; for (uint32_t i = 0; i < 300; ++i) { By g(20); g.Stokken(LEDER, 3); g.t.for_.spurt = g.t.for_.merker = {3, 4, 5, 6, 7, 8}; g.t.for_.juks = 5; g.t.fra -= LEVERES; g.Dag(Tall(i, 2)); sett += g.Antall(H::Juks); KREV(g.Antall(H::Juks) + g.Antall(H::Nok) == 1 && (g.Antall(H::Juks) == 0 || g.t.sak.slag == Sak::Ingen), "to merker fra samme hånd kan ødelegge alt"); } KREV(sett > 150 && sett < 210, "juks oppdages for ofte eller sjelden: " + std::to_string(sett));
}

// En endring i det lederen velger, og i styreformen
static void Svarene()
{
	int ja = 0; for (int merker = 7; merker <= 20; ++merker) { By g(20); const Sak q{Sak::Valg, int(Omraade::Mat), 1}; g.b.folkene.fill(true); g.Stokken(q, 3); g.t.for_.spurt.clear(); for (int id = 2; int(g.t.for_.spurt.size()) < merker && id <= 20; ++id) g.t.for_.spurt.push_back(id); g.t.for_.merker = g.t.for_.spurt; g.t.svar = g.dag + 1; g.Dag(1); KREV(g.Antall(H::Ja) + g.Antall(H::Nei) == 1, "lederen må svare"); if (g.Antall(H::Ja)) { ++ja; KREV(g.t.omraade == int(Omraade::Mat), "og holder det"); g.Dag(2); KREV(g.s.valg[size_t(Omraade::Mat)] == 1, "valget gjelder dagen etter"); g.s.siden = g.dag + 1; ++g.dag; g.Dag(2); KREV(g.t.omraade < 0, "en ny leder er ikke bundet"); } }
	printf("Med 7 til 20 merker av 20 fikk folk viljen sin %d av 14 ganger\n", ja); KREV(ja > 3 && ja < 14, "flere merker skal veie mer");
	{ By g(30); g.s.mest = 30; g.b.folk = 30; const Sak q{Sak::Form, int(Form::Ordforer), 0}; g.Stokken(q, 3); g.t.for_.spurt.clear(); for (int id = 3; id < 14; ++id) g.t.for_.spurt.push_back(id); g.t.for_.merker = g.t.for_.spurt; g.t.fra -= LEVERES; g.Dag(1); KREV(g.s.forslag.til == Form::Ordforer && g.s.forslag.av == 3 && g.Antall(H::Nok) == 1, "nok merker blir et forslag byen stemmer over"); const auto d = g.s; g.s.forslag = {}; g.Dag(1, {{styre::Hendelse::Avvist, 3, 0, Form::Ordforer}}); KREV(g.t.sak.slag == Sak::Ingen && !g.Antall(H::Brent), "byen sa nei"); g.s = d; }
	{ By g(20); g.Tillit(-90); g.Stokken(LEDER, 3); g.t.for_.spurt = g.t.for_.merker = {3, 4, 5, 6, 7, 8, 9}; g.t.svar = g.dag + 1; const auto d = g.Dag(1); KREV(g.Antall(H::Ja) == 1 && g.s.ledere.size() == 1 && g.s.ledere[0] != 1 && !d.styret.empty(), "en leder nesten ingen stoler på, må gå"); }
	{ By g(20); g.Tillit(50); g.Stokken(LEDER, 3); g.t.for_.spurt = g.t.for_.merker = {3, 4, 5, 6, 7, 8, 9}; g.t.svar = g.dag + 1; g.Dag(1); KREV(g.Antall(H::Nei) == 1 && g.s.ledere == std::vector<int>{1} && g.s.folk[4].tillit == 50, "ellers blir hen, og de eldste gjør ingen sintere"); }
}

static void Lagringen()
{
	By g(20); g.Stokken({Sak::Valg, 1, 2}, 3); g.t.for_.spurt = {3, 4, 5}; g.t.for_.merker = {3, 5}; g.t.for_.juks = 5; g.t.mot.eier = 7; g.t.mot.spurt = g.t.mot.merker = {7}; g.t.omraade = 2; g.t.valg = 1; g.t.holder = 105;
	std::ostringstream o; Skriv(o, g.t); { std::istringstream i(o.str()); stotte::Tilstand u; KREV(Les(i, u) && u == g.t, "lagring: noe ble borte"); } const std::string s = o.str(); for (size_t n = 0; n + 1 < s.size(); ++n) if (s[n] == ' ') { std::istringstream i(s.substr(0, n)); stotte::Tilstand u; KREV(!Les(i, u) && u.Tom(), "lagring: en avkuttet fil skal avvises"); }
	std::set<std::string> ulike; for (int k = 0; k < H::Antall; ++k) { H h; h.slag = H::Slag(k); h.tall = 12; h.sak = {Sak::Valg, 5, 1}; const std::string x = Tekst(h, "Astrid", "Bo"); KREV(!x.empty() && x.size() < 80, "tekst: tom eller for lang: " + x); ulike.insert(x); } KREV(ulike.size() == H::Antall, "tekst: like");
	for (int o2 = 0; o2 < styre::OMRAADER; ++o2) for (int x = 0; x < styre::Valgene(Omraade(o2)); ++x) KREV(Tekst(Sak{Sak::Valg, o2, x}).size() > 6, "tekst: en sak mangler navn");
}

static int Sagt(const Bygd& g, const char* s) { int n = 0; for (const auto& h : g.hendelser) n += h.tekst.find(s) != std::string::npos; return n; }
static void IBygda()
{
	int merker = 0, besokt = 0, gaar = 0; for (uint32_t fro = 1; fro <= 3; ++fro)
	{
		Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 14; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); const auto dag = [&](int n) { for (int i = 0; i < n * DOGN; ++i) { if (i % 400 == 0) for (const Vare v : {KAAL, FISK, VED}) Juks::Gi(g, v, 100); g.Tikk(); for (const Folk& f : g.folk) gaar += g.Gjoremaal(f).find("oor to door") != std::string::npos || g.Gjoremaal(f).find("for a mark") != std::string::npos; } };
		dag(2); int hvem = -1; for (const Folk& f : g.folk) if (!f.barn && !styre::Leder(g.styret, f.id)) hvem = f.id; g.stotten = {}; g.stotten.sak = LEDER; g.stotten.fra = g.Dag(); g.stotten.for_.eier = hvem; g.stotten.for_.spurt = g.stotten.for_.merker = {hvem}; for (auto& [id, h] : g.styret.folk) h.tillit = -50;
		const std::string s = g.Lagre(); Bygd k; KREV(s.find("STOTTE") != std::string::npos && k.Last(s) && k.stotten == g.stotten && k.Lagre() == s, "bygd: noe ble borte i lagringen"); for (int i = 0; i < DOGN; ++i) { g.Tikk(); k.Tikk(); } KREV(g.Lagre() == k.Lagre(), "bygd: går annerledes etter lasting");
		besokt += int(g.stotten.for_.spurt.size()) - 1; dag(2); merker += Sagt(g, " marks on the stick") + int(g.stotten.for_.merker.size()) > 1; long long n[VARER] = {}; for (const auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v) n[v] += t.varer[v]; for (const Folk& f : g.folk) if (f.antall) n[f.vare] += f.antall; for (int v = 0; v < VARER; ++v) KREV(n[v] == g.laget[v] - g.brukt[v], "bygd: regnskapet stemmer ikke");
	}
	printf("I tre bygder ble %d spurt den første dagen, og %d fikk flere merker\n", besokt, merker); KREV(besokt >= 6 && merker >= 2 && gaar > 100, "bygd: skal gå fra dør til dør så det synes");
}

static void Aarene(int byer, int aar)
{
	const char* const Q[] = {"goes door to door", "has cut a stick too", " marks on the stick. Now", "cut two marks", "marks were enough", "The answer to", "in the fire", "Nothing changes", "It was not enough"}; int n[9] = {}, leder = 0; for (int i = 1; i <= byer; ++i)
	{
		Bygd g; g.NyVerden(uint32_t(i) * 7919u, 41); if (i % 2) g.selvstyre = selvstyre::Oppsett(selvstyre::Nivaa::Film); Provespiller p; int dag = 0; for (int t = 0; t < aar * 4 * AARSDAGER * DOGN; ++t) { p.Tikk(g, 100); g.Tikk(); if (g.Dag() != dag) { dag = g.Dag(); for (int k = 0; k < 9; ++k) n[k] += Sagt(g, Q[k]); leder += Sagt(g, "no longer leads us"); } g.hendelser.clear(); }
	}
	printf("%d byer i %d år: %d begynte, %d motstokker, %d nok merker, %d juks, %d ja, %d nei, %d brent, %d like mange mot, %d for få. %d ledere avsatt\n", byer, aar, n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7], n[8], leder);
}

int main(int argc, char** argv)
{
	if (argc > 1) { Aarene(12, 8); return 0; }
	Merkene(); Runden(); Svarene(); Lagringen(); IBygda();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
