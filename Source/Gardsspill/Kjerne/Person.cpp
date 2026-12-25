#include "Person.h"
#include "Familie.h"
#include <algorithm>
#include <tuple>
#include <cstdlib>
#include <istream>
#include <ostream>

namespace gard::person
{
static_assert(KRANGEL_BUNN > FARE_TALL && KRANGEL_BUNN <= -NAER, "krangler kan gi fiender, men aldri fare");
static_assert(NATT + TIME <= DOGN, "den som er sein, må rekke å legge seg");
static_assert(FARE_DAGER >= HAT_DAGER + 2 && HAT_DAGER >= 2, "spilleren skal ha tid til å gripe inn");
static_assert(HVILE > tall::AARSDAGER, "ingen skal glemme jorda om vinteren");

// Ett tall utenfra blir til så mange kast som trengs
struct Terning
{
	uint32_t s;
	int Kast(int n) { s += 0x9E3779B9u; uint32_t z = s; z = (z ^ (z >> 16)) * 0x85EBCA6Bu; z = (z ^ (z >> 13)) * 0xC2B2AE35u; z ^= z >> 16; return int(z % uint32_t(n)); }
};
static uint32_t Tall(const std::string& s) { uint32_t h = 2166136261u; for (char c : s) h = (h ^ uint8_t(c)) * 16777619u; return h; }
static int T(const Person& p, Akse a) { return p.trekk[int(a)]; }

// Prosent fart et trekk gir i hvert fag. Den andre siden av motsetningen gir det samme med motsatt fortegn
static const int PASSER[AKSER][FAG] = {
	//      -  Hogg Gruve Fiske Dyrk Bygg Baer Sank Skog Utf  Smi Kokk Jakt Vakt Gjet
	{0,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5,  5}, // flid
	{0,  3,  6, -4, -5, -3,  0, -3,  0, 10, -5, -5, 10, 10, -3}, // mot
	{0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0}, // selskap: kommer an på hvem som er der
	{0,  4, -3,  5,  0, -4,  0,  6,  6,  5, -6, -6,  5,  0,  4}, // ute
	{0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0}, // lære: endrer øvelsen
	{0,  5,  6, -4, -3,  4,  0, -5,  0, -4,  6,  0, -4,  4, -4}, // kropp
};

// ------------------------------------------------ hvem noen er
struct Fast { const char* figur; int trekk[AKSER]; Fag liker, ogsaa, misliker, kan; int ferdighet; Saer saer; int rytme; };
static const std::vector<Fast>& Faste()
{
	// flid, mot, selskap, ute, lære, kropp. De fire første kan det samme som før
	static const std::vector<Fast> V = {
		{"ida", {1, 0, 0, 0, 0, 1}, Fag::Bygg, Fag::Baer, Fag::Fiske, Fag::Bygg, 3000, Saer::Ingen, 1},
		{"ada", {0, 0, -1, 1, -1, 0}, Fag::Fiske, Fag::Ingen, Fag::Baer, Fag::Fiske, 6000, Saer::Ingen, 1},
		{"rosa", {0, 0, 1, -1, 0, 0}, Fag::Dyrk, Fag::Kokk, Fag::Gruve, Fag::Dyrk, 2500, Saer::Gavmild, 1},
		{"edda", {-1, 0, 0, -1, -1, 0}, Fag::Dyrk, Fag::Kokk, Fag::Hogg, Fag::Dyrk, 3000, Saer::Ryddig, 1},
		{"liv", {0, -1, -1, 1, 0, 0}, Fag::Dyrk, Fag::Sank, Fag::Gruve, Fag::Dyrk, 2000, Saer::StilleHelt, -1},
		{"una", {-1, 0, 1, 0, 0, -1}, Fag::Baer, Fag::Gjet, Fag::Fiske, Fag::Baer, 2500, Saer::Ingen, -1},
		{"mira", {1, 1, 0, 0, 1, 0}, Fag::Gruve, Fag::Smi, Fag::Dyrk, Fag::Gruve, 3000, Saer::Rotete, -1},
		{"freya", {0, 1, 1, 0, 0, 1}, Fag::Hogg, Fag::Vakt, Fag::Dyrk, Fag::Hogg, 2500, Saer::Sein, 1},
		{"noor", {0, 0, -1, 0, 1, 0}, Fag::Fiske, Fag::Utforsk, Fag::Hogg, Fag::Fiske, 2000, Saer::Ingen, -1},
		{"signe", {0, 0, -1, 1, 0, -1}, Fag::Fiske, Fag::Jakt, Fag::Bygg, Fag::Fiske, 2500, Saer::StilleHelt, 1},
		{"yara", {0, -1, 0, 1, 0, 0}, Fag::Dyrk, Fag::Sank, Fag::Gruve, Fag::Dyrk, 3000, Saer::Gavmild, 1},
		{"astrid", {1, -1, 0, -1, 0, 0}, Fag::Bygg, Fag::Kokk, Fag::Fiske, Fag::Bygg, 2500, Saer::Ryddig, 1},
		{"bo", {0, 0, 1, 1, 0, 1}, Fag::Hogg, Fag::Skogvokt, Fag::Gruve, Fag::Hogg, 6000, Saer::Gavmild, 1},
		{"ned", {0, -1, 0, 0, 1, 0}, Fag::Dyrk, Fag::Gjet, Fag::Gruve, Fag::Dyrk, 5000, Saer::Morkredd, 1},
		{"tor", {0, 0, -1, 0, -1, 1}, Fag::Bygg, Fag::Smi, Fag::Dyrk, Fag::Bygg, 3000, Saer::StilleHelt, 1},
		{"finn", {1, 0, 1, 0, 0, 0}, Fag::Dyrk, Fag::Gjet, Fag::Fiske, Fag::Dyrk, 3000, Saer::Ingen, 1},
		{"sam", {0, 0, 1, 0, 0, -1}, Fag::Baer, Fag::Utforsk, Fag::Dyrk, Fag::Baer, 2500, Saer::Rotete, -1},
		{"jo", {0, -1, 0, 0, -1, 0}, Fag::Bygg, Fag::Smi, Fag::Hogg, Fag::Bygg, 3000, Saer::Rotete, 1},
		{"leo", {0, 1, 0, 0, 0, -1}, Fag::Gruve, Fag::Jakt, Fag::Fiske, Fag::Gruve, 2000, Saer::Ingen, -1},
		{"erik", {0, 1, 0, 1, 0, 1}, Fag::Gruve, Fag::Jakt, Fag::Bygg, Fag::Gruve, 2500, Saer::Ingen, -1},
		{"kai", {-1, 0, -1, 0, 0, 0}, Fag::Fiske, Fag::Skogvokt, Fag::Baer, Fag::Fiske, 2500, Saer::Sein, -1},
		{"omar", {0, -1, 1, -1, 0, 0}, Fag::Baer, Fag::Kokk, Fag::Hogg, Fag::Baer, 2000, Saer::Gavmild, -1},
		{"nils", {-1, 0, 1, 1, 0, 0}, Fag::Hogg, Fag::Gjet, Fag::Bygg, Fag::Hogg, 2000, Saer::Morkredd, -1},
		{"mateo", {0, 0, 0, -1, 1, 0}, Fag::Bygg, Fag::Smi, Fag::Gruve, Fag::Bygg, 2000, Saer::Sein, -1}};
	return V;
}

static void LaerAlt(Person& p, Fag f, int n) { p.ferdighet[int(f)] = p.topp[int(f)] = std::clamp(n, 0, TAK); }

// Et eget trekk på en motsetning som ikke er brukt
static void EgetTrekk(Person& p, Terning& t)
{
	int ledig[AKSER], n = 0; for (int a = 0; a < AKSER; ++a) if (!p.trekk[a]) ledig[n++] = a;
	if (n) p.trekk[ledig[t.Kast(n)]] = t.Kast(2) ? 1 : -1;
}

// Smaken følger trekkene, med litt tilfeldighet. Det første og det man misliker, er alltid noe som finnes i spillet i dag
static void Smak(Person& p, Terning& t)
{
	int poeng[FAG] = {}; for (int f = 1; f < FAG; ++f) { for (int a = 0; a < AKSER; ++a) poeng[f] += p.trekk[a] * PASSER[a][f]; poeng[f] = poeng[f] * 100 + t.Kast(1200); }
	const auto best = [&](int til, int vei) { int b = 0; for (int f = 1; f < til; ++f) if (f != p.liker[0] && (!b || poeng[f] * vei > poeng[b] * vei)) b = f; return b; };
	p.liker[0] = best(FAG_NAA, 1); p.misliker = best(FAG_NAA, -1);
	poeng[p.misliker] = -(1 << 20); p.liker[1] = best(FAG, 1);
}

// Halvparten er flinke til noe de aldri har prøvd
static void Skjult(Person& p, Terning& t)
{
	if (t.Kast(2)) return;
	int n = 0; for (int f = 1; f < FAG_NAA; ++f) if (f != p.liker[0] && t.Kast(++n) == 0) p.talent = f;
}

Person FraFigur(const std::string& figur, const std::string& navn)
{
	Person p; p.saer = Tall(navn);
	for (const Fast& f : Faste()) if (figur == f.figur)
	{
		std::copy(f.trekk, f.trekk + AKSER, p.trekk); p.liker[0] = int(f.liker); p.liker[1] = int(f.ogsaa); p.misliker = int(f.misliker); LaerAlt(p, f.kan, f.ferdighet); p.saertrekk = f.saer; p.rytme = f.rytme; Terning t{Tall(figur)}; Skjult(p, t); return p;
	}
	Terning t{p.saer}; const int n = TREKK_MIN + t.Kast(TREKK_MAKS - TREKK_MIN + 1); for (int i = 0; i < n; ++i) EgetTrekk(p, t);
	Smak(p, t); p.rytme = t.Kast(2) ? 1 : -1; if (t.Kast(2)) p.saertrekk = Saer(1 + t.Kast(int(Saer::Antall) - 1)); Skjult(p, t); return p;
}

Person NyttBarn(const Person& a, const Person& b, const std::string& navn, uint32_t slump)
{
	Terning t{slump}; Person p; p.saer = Tall(navn);
	const int arv = TREKK_MIN - 1 + t.Kast(TREKK_MAKS - TREKK_MIN + 1);
	for (int i = 0; i < arv; ++i)
	{
		std::vector<std::pair<int, int>> valg; for (const Person* f : {&a, &b}) for (int k = 0; k < AKSER; ++k) if (f->trekk[k] && !p.trekk[k]) valg.push_back({k, f->trekk[k]});
		if (valg.empty()) EgetTrekk(p, t); else { const auto v = valg[size_t(t.Kast(int(valg.size())))]; p.trekk[v.first] = v.second; }
	}
	EgetTrekk(p, t); Smak(p, t);
	// samme arv som evnene hadde: mellom foreldrene, og halvparten av øvelsen
	std::vector<int> x, y; for (int f = 0; f < FAG; ++f) { x.push_back(100 + a.ferdighet[f] / 100); y.push_back(100 + b.ferdighet[f] / 100); }
	const std::vector<int> e = familie::ArvEvner(x, y, uint32_t(t.Kast(1 << 30))); for (int f = 1; f < FAG; ++f) LaerAlt(p, Fag(f), FraEvne(e[size_t(f)]));
	p.rytme = t.Kast(100) < 80 ? (t.Kast(2) ? a : b).rytme : t.Kast(2) ? 1 : -1;
	const int k = t.Kast(100); p.saertrekk = k < 45 ? (t.Kast(2) ? a : b).saertrekk : k < 70 ? Saer(1 + t.Kast(int(Saer::Antall) - 1)) : Saer::Ingen;
	Skjult(p, t); if (const int arvet = (t.Kast(2) ? a : b).talent; arvet && arvet != p.liker[0] && t.Kast(3) == 0) p.talent = arvet;
	return p;
}

int FraEvne(int evne) { return std::clamp((evne - 100) * 100, 0, TAK); }
void SettEvner(Person& p, const std::vector<int>& evne) { for (int f = 1; f < FAG; ++f) LaerAlt(p, Fag(f), f < int(evne.size()) ? FraEvne(evne[size_t(f)]) : 0); }

// ------------------------------------------------ arbeid
static int Smaker(const Person& p, Fag f) { return f == Fag::Ingen ? 0 : p.liker[0] == int(f) || p.liker[1] == int(f) ? 1 : p.misliker == int(f) ? -1 : 0; }

static int FartMed(const Person& p, Fag f, const Sted& s, int humor, bool skjult)
{
	int pst = Smaker(p, f) * LIKER_FART + (std::clamp(humor, 0, 100) - 50) * HUMOR_FART / 50;
	for (int a = 0; a < AKSER; ++a) pst += p.trekk[a] * PASSER[a][int(f)];
	if (s.folk > 0) pst -= T(p, Akse::Selskap) * 4;                           // den pratsomme prater når det er noen der, og den stille lar seg ikke forstyrre
	pst += p.rytme * (s.klokke < 35 ? RYTME_FART : s.klokke > 100 ? -VAAKEN_FART : s.klokke > 65 ? -RYTME_FART : 0);
	if (p.saertrekk == Saer::StilleHelt) pst += p.overset ? -8 : 4;
	if (p.talent == int(f) && f != Fag::Ingen && (skjult || p.talentKjent)) pst += TALENT_FART;
	pst += T(p, Akse::Ute) * (s.langtUnna ? 5 : 0);
	if (T(p, Akse::Laere) < 0 && p.ferdighet[int(f)] >= 4000) pst += 4;       // den stødige er jevn når arbeidet er lært
	pst += 3 * (std::min(s.venner, 2) - std::min(s.uvenner, 2));
	return (100 + p.ferdighet[int(f)] / 100) * (100 + std::clamp(pst, FART_MIN, FART_MAKS)) / 100;
}

int Fart(const Person& p, Fag f, const Sted& s, int humor) { return FartMed(p, f, s, humor, true); }
int Egnet(const Person& p, Fag f) { return FartMed(p, f, Sted(), 50, false); }
int Gangfart(const Person& p, Fag f) { return 100 + (T(p, Akse::Kropp) < 0 ? 12 : 0) + (f == Fag::Baer ? p.ferdighet[int(f)] * 15 / TAK + Smaker(p, f) * 3 + (p.saertrekk == Saer::Rotete ? 6 : p.saertrekk == Saer::Ryddig ? -3 : 0) : 0); }
int Baerer(const Person& p, int plass) { return T(p, Akse::Kropp) > 0 ? std::max(plass, BAERER_STERK) : plass; }
int Matlyst(const Person& p) { return 100 + 6 * T(p, Akse::Flid) + (T(p, Akse::Kropp) > 0 ? 6 : 0) - (p.sultetBarn >= SULTET_BARN ? SPARER : 0); }
int Rekkevidde(const Person& p) { return 100 + 20 * T(p, Akse::Mot) + 10 * T(p, Akse::Ute); }
int Pratelyst(const Person& p) { return 100 + 50 * T(p, Akse::Selskap); }

int Laerefart(const Person& p, Fag f)
{
	const int s = Smaker(p, f), l = T(p, Akse::Laere);
	return (100 + s * 20) * (l > 0 ? 140 : l < 0 ? 85 : 100) / 100 * (p.talent == int(f) && f != Fag::Ingen ? 3 : 2) / 2;
}

Nytt Ov(Person& p, Fag f, int dag)
{
	if (f <= Fag::Ingen || f >= Fag::Antall) return Nytt::Ingen;
	int &n = p.ferdighet[int(f)], &t = p.topp[int(f)]; const bool var = t >= MESTER; p.hvile[int(f)] = 0;
	// det man har kunnet før, kommer dobbelt så fort tilbake
	n = std::min(TAK, n + std::max(1, OVELSE * (TAK * 5 / 4 - n) / (TAK * 5 / 4) * Laerefart(p, f) * (n < t ? 2 : 1) / 100)); t = std::max(t, n);
	if (!var && t >= MESTER) { Husk(p, Minne::Mester, dag, "", int(f)); return Nytt::Mester; }
	if (p.talent != int(f) || p.talentKjent || t < TALENT_VISES) return Nytt::Ingen;
	p.talentKjent = true; Husk(p, Minne::Talent, dag, "", int(f)); return Nytt::Talent;
}

// ------------------------------------------------ vaner
Tid Arbeidstid(const Person& p) { const int n = p.saertrekk == Saer::Sein ? TIME : 0; return {n, NATT + n}; }
bool Tor(const Person& p, const Sted& s) { return p.saertrekk != Saer::Morkredd || !s.ute || s.klokke < 100 || s.venner > 0; }
bool Sovner(const Person& p, const Sted& s, uint32_t slump) { return p.rytme > 0 && s.klokke > 100 && Terning{slump}.Kast(100) < (s.folk > 0 ? 15 : 35); }
bool PaaPlass(const Person& p, uint32_t slump) { return p.saertrekk != Saer::Rotete || Terning{slump}.Kast(100) >= 30; }
bool DelerMat(const Person& p, int mett, Forhold til, int mettAndre) { return (p.saertrekk == Saer::Gavmild || p.deler) && mett >= tall::SULT_SVAK && mettAndre < tall::SULT_SVAK && til > Forhold::Uvenn; }

void Delte(Person& giver, int idG, const std::string& navnG, Person& faar, int idF, const std::string& navnF, int dag)
{
	if (idG == idF) return;
	Endre(faar, idG, navnG, 20, Aarsak::Hjelp, dag); Endre(giver, idF, navnF, 6, Aarsak::Hjelp, dag); Takk(giver, dag);
}
bool SaaDeling(Person& venn, int idGiver) { if (venn.deler || venn.saertrekk == Saer::Gavmild || Til(venn, idGiver) < Forhold::Venn) return false; venn.deler = true; return true; }
void Takk(Person& p, int dag) { p.takk = dag; p.overset = false; }

bool StorHendelse(Person& p, int dag, uint32_t slump)
{
	int& flid = p.trekk[int(Akse::Flid)]; if (flid >= 0 || p.motlosFra) return false;
	const int k = Terning{slump}.Kast(100); if (k >= 50) return false;
	if (k < 35) flid = 1; else p.motlosFra = std::max(1, dag);
	Husk(p, Minne::Vendte, dag, "", k < 35 ? 1 : -1); return true;
}

void NyDag(Person& p, int dag)
{
	const int l = T(p, Akse::Laere);
	for (int f = 1; f < FAG; ++f)
	{
		if (++p.hvile[f] <= HVILE) continue;
		p.hvile[f] = HVILE + 1; const int bunn = p.topp[f] * HUSKER / 100; if (l >= 0 && p.ferdighet[f] > bunn) p.ferdighet[f] = std::max(bunn, p.ferdighet[f] - GLEMMER * (l > 0 ? 2 : 1)); // den stødige glemmer ingenting
	}
	if (!p.takk) p.takk = dag;
	p.overset = p.saertrekk == Saer::StilleHelt && dag - p.takk > TAKK_DAGER;
	for (auto& [id, k] : p.kjente)
	{
		k.hat = k.nivaa == Forhold::Fiende ? k.hat + 1 : std::max(0, k.hat - 2);
		if (k.tall < 0 && dag - k.sist >= NAG_HVILE) Endre(p, id, k.navn, 1, Aarsak::Ingen, dag);
	}
}

// ------------------------------------------------ humør
std::vector<Grunn> Grunner(const Person& p, const Tilstand& t)
{
	std::vector<Grunn> g; const int ute = T(p, Akse::Ute), sosial = T(p, Akse::Selskap), flid = T(p, Akse::Flid);
	const auto legg = [&](int n, std::string s) { if (n < 0 && flid < 0) n = n * 3 / 4; /* den bedagelige tar det med ro */ if (n) g.push_back({n, std::move(s)}); };
	if (t.mett < tall::SULT_SVAK) legg(-25, "Starving"); else if (t.mett < tall::SULT_SPISER) legg(-10, "Hungry"); else if (t.mett >= tall::METT * 6 / 10) legg(5, "Well fed");
	if (t.kald) legg(ute > 0 ? -9 : -16, "Freezing at night"); else if (t.vinter) legg(5, "Warm in winter");
	if (t.eget) legg(ute < 0 ? 12 : 8, "Has a home"); else if (t.seng) legg(3, "Sleeps indoors"); else legg(ute > 0 ? -2 : ute < 0 ? -11 : -7, "Sleeps outside");
	if (t.partner) legg(8, "In love");
	if (t.barn > 0) legg(4, "Proud parent");
	if (p.helse < SVAK) legg(-12, "Feels weak"); else if (p.helse < FRISK) legg(-5, "Feels unwell");
	if (const int v = Venner(p)) legg(std::min(v, 2) * (sosial > 0 ? 6 : 4), v > 1 ? "Has good friends" : "Has a good friend"); else if (sosial > 0) legg(-6, "Longs for a friend");
	if (const int u = Uvenner(p)) legg(-4 * std::min(u, 2), u > 1 ? "Has rivals here" : "Has a rival here");
	for (const auto& [id, k] : p.kjente) if (k.nivaa == Forhold::Fiende && k.hat >= HAT_DAGER) { legg(-12, "Consumed by hatred"); break; }
	if (p.overset) legg(-8, "Feels unnoticed");
	if (p.motlosFra && t.dag - p.motlosFra < MOTLOS) legg(-8, "Has lost heart");
	if (t.fag == Fag::Ingen) legg(flid * -6, flid > 0 ? "Nothing useful to do" : "Enjoys free time");
	else
	{
		const int s = Smaker(p, t.fag); legg(s * 10, s > 0 ? "Likes the work" : "Dislikes the work");
		if (p.ferdighet[int(t.fag)] >= MESTER) legg(5, "Proud of their work");
		if (t.pratsomme > 0) legg(4, "Good company at work");
		if (sosial > 0 && !t.kolleger) legg(-4, "Lonely at work");
	}
	if (const int igjen = SORG - (t.dag - p.tapDag); p.tap > 0 && igjen > 0) legg(-((p.tap * std::min(igjen, SORG) + SORG - 1) / SORG), (p.tapDod ? "Mourns " : "Misses ") + p.tapNavn);
	std::stable_sort(g.begin(), g.end(), [](const Grunn& a, const Grunn& b) { return std::abs(a.poeng) > std::abs(b.poeng); });
	return g;
}

int Humor(const std::vector<Grunn>& g) { int n = 50; for (const Grunn& x : g) n += x.poeng; return std::clamp(n, 0, 100); }
int Taalmod(int humor) { return 100 + std::clamp(humor - 50, 0, 50); }

// ------------------------------------------------ vennskap
int Kjemi(const Person& a, const Person& b)
{
	int n = Terning{a.saer ^ b.saer}.Kast(101) - 50; // blandingen er lik begge veier
	for (int k = 0; k < AKSER; ++k) n += 18 * a.trekk[k] * b.trekk[k];
	n += 6 * (T(a, Akse::Selskap) + T(b, Akse::Selskap));
	for (int f : a.liker) if (f && (f == b.liker[0] || f == b.liker[1])) n += 8;
	return n;
}

Forhold Til(const Person& p, int id) { const auto i = p.kjente.find(id); return i == p.kjente.end() ? Forhold::Bekjent : i->second.nivaa; }
int Venner(const Person& p) { int n = 0; for (const auto& [id, k] : p.kjente) n += k.nivaa >= Forhold::Venn; return n; }
int Uvenner(const Person& p) { int n = 0; for (const auto& [id, k] : p.kjente) n += k.nivaa <= Forhold::Uvenn; return n; }

// Nivået henger litt igjen, så to som ligger på grensen, ikke blir venner og uvenner annenhver dag
static Forhold Nivaaet(int n, Forhold var)
{
	const auto over = [&](int grense, Forhold f) { return n >= grense - (var >= f ? SLINGRING : 0); }; const auto under = [&](int grense, Forhold f) { return n <= grense + (var <= f ? SLINGRING : 0); };
	return over(NAER, Forhold::NaerVenn) ? Forhold::NaerVenn : over(VENN, Forhold::Venn) ? Forhold::Venn : under(-NAER, Forhold::Fiende) ? Forhold::Fiende : under(-VENN, Forhold::Uvenn) ? Forhold::Uvenn : Forhold::Bekjent;
}

bool Endre(Person& p, int id, const std::string& navn, int poeng, Aarsak a, int dag)
{
	Bekjent& k = p.kjente[id]; k.navn = navn; const int for_ = k.tall; k.tall = std::clamp(k.tall + poeng, -100, 100); if (poeng < 0) k.sist = dag;
	if ((for_ < 0) != (k.tall < 0) || !k.tall) { k.aarsak = Aarsak::Ingen; k.vekt = 0; }
	if (a != Aarsak::Ingen && (poeng < 0) == (k.tall < 0) && std::abs(poeng) >= k.vekt) { k.aarsak = a; k.vekt = std::abs(poeng); }
	const Forhold var = k.nivaa; k.nivaa = Nivaaet(k.tall, var); if (k.nivaa == var) return false;
	if (k.nivaa <= Forhold::Uvenn && k.nivaa < var) { Husk(p, k.nivaa == Forhold::Fiende ? Minne::Fiende : Minne::Uvenn, dag, navn, int(k.aarsak)); k.venn = false; }
	else if (var <= Forhold::Uvenn && k.nivaa >= Forhold::Bekjent) Husk(p, Minne::Forsont, dag, navn);
	else if (k.nivaa >= Forhold::Venn && !k.venn) { Husk(p, Minne::Venn, dag, navn); k.venn = true; }
	return true;
}

// Dit forholdet søker når ingenting annet skjer. Bare uenighet gjør ingen til fiender
static int Maal(int kjemi) { return std::clamp(15 + kjemi * 3 / 2, -VENN - 5, 95); }

void FraKjent(Person& a, int idA, const std::string& navnA, Person& b, int idB, const std::string& navnB, int kjent)
{
	Bekjent k; k.tall = Maal(Kjemi(a, b)) * std::clamp(kjent, 0, familie::PAR_KJENT) / familie::PAR_KJENT; k.nivaa = Nivaaet(k.tall, Forhold::Bekjent); k.venn = k.nivaa >= Forhold::Venn; if (k.tall < 0) k.aarsak = Aarsak::Ulike;
	if (!k.tall || idA == idB) return;
	k.navn = navnB; a.kjente[idB] = k; k.navn = navnA; b.kjente[idA] = k;
}

bool Prat(Person& a, int idA, const std::string& navnA, int humorA, Person& b, int idB, const std::string& navnB, int humorB, int dag, uint32_t slump)
{
	if (idA == idB) return false;
	Terning t{slump}; const int maal = Maal(Kjemi(a, b));
	int fare = 2; for (int h : {humorA, humorB}) fare += h < 20 ? 15 : h < 35 ? 7 : 0; // prosent
	for (Forhold f : {Til(a, idB), Til(b, idA)}) fare += f == Forhold::Fiende ? 10 : f == Forhold::Uvenn ? 4 : f >= Forhold::Venn ? -1 : 0;
	for (const Person* p : {&a, &b}) if (T(*p, Akse::Flid) < 0) fare = fare * 2 / 3; // den bedagelige lar seg ikke hisse opp
	if (t.Kast(100) < fare) 
	{
		const auto en = [&](Person& p, int id, const std::string& navn) { const auto i = p.kjente.find(id); const int naa = i == p.kjente.end() ? 0 : i->second.tall; Endre(p, id, navn, -std::clamp(naa - KRANGEL_BUNN, 0, KRANGEL), Aarsak::Krangel, dag); };
		en(a, idB, navnB); en(b, idA, navnA); return true;
	}
	const int bonus = t.Kast(5); // fiender blir ikke venner av å prate. Det må gå over, eller en venn må megle
	const auto en = [&](Person& p, int id, const std::string& navn)
	{
		const auto i = p.kjente.find(id); const int naa = i == p.kjente.end() ? 0 : i->second.tall, igjen = maal - naa;
		const int n = igjen > 0 ? std::min(igjen, i != p.kjente.end() && i->second.nivaa == Forhold::Fiende ? 0 : 6 + bonus) : -std::min(-igjen, naa > 0 ? 2 : 6 + bonus); if (n) Endre(p, id, navn, n, n < 0 && naa <= 0 ? Aarsak::Ulike : Aarsak::Ingen, dag);
	};
	en(a, idB, navnB); en(b, idA, navnA); if (Til(b, idA) >= Forhold::Venn) Takk(a, dag);
	if (Til(a, idB) >= Forhold::Venn) Takk(b, dag);
	return false;
}

bool KanForsones(const Person& p, int id, int dag) { const auto i = p.kjente.find(id); return i != p.kjente.end() && i->second.nivaa == Forhold::Uvenn && i->second.aarsak != Aarsak::Svik && i->second.aarsak != Aarsak::Krig && dag - i->second.sist >= NAG_HVILE; }

bool Forsones(Person& a, int idA, const std::string& navnA, Person& b, int idB, const std::string& navnB, int dag, uint32_t slump)
{
	// den ene kan ha gitt seg alt, men begge må være klare
	const auto klar = [&](const Person& p, int id) { return Til(p, id) > Forhold::Uvenn || KanForsones(p, id, dag); };
	if (idA == idB || (Til(a, idB) > Forhold::Uvenn && Til(b, idA) > Forhold::Uvenn) || !klar(a, idB) || !klar(b, idA) || Kjemi(a, b) < KAN_GJORE_OPP || Terning{slump}.Kast(100) >= GJOR_OPP) return false;
	for (auto [p, id, navn] : {std::tuple{&a, idB, &navnB}, std::tuple{&b, idA, &navnA}}) if (const int n = p->kjente[id].tall; n < 0) Endre(*p, id, *navn, 5 - n, Aarsak::Ingen, dag);
	return true;
}

bool KanForelske(const Person& a, int idA, const Person& b, int idB, int dag) { return idA != idB && Til(a, idB) >= Forhold::Venn && Til(b, idA) >= Forhold::Venn && !Sorger(a, dag) && !Sorger(b, dag); }

Trussel Trusselen(const Person& p, int id, int humor)
{
	const auto i = p.kjente.find(id); if (i == p.kjente.end()) return Trussel::Ingen;
	const Bekjent& k = i->second; if (k.nivaa != Forhold::Fiende) return Trussel::Ingen;
	// venner å snakke med og et rolig eller forsiktig sinn holder igjen, og da tar det lengre tid
	const int brems = 100 + 25 * std::min(Venner(p), 2) + (T(p, Akse::Flid) < 0 ? 50 : 0) + (T(p, Akse::Mot) < 0 ? 50 : 0);
	if (k.hat * 100 >= FARE_DAGER * brems && k.tall <= FARE_TALL && humor < FARE_HUMOR + std::clamp(k.hat - FARE_DAGER * brems / 100, 0, FARE_GAMMEL)) return Trussel::Fare;
	return k.hat * 100 >= HAT_DAGER * brems ? Trussel::Hat : Trussel::Nag;
}

// ------------------------------------------------ alder og helse
int Skropelig(const Person& p) { return familie::ALDER_GAMMEL + SKROPELIG + Terning{p.saer ^ 0x5EEDu}.Kast(SKROPELIG_ULIKT + 1); }
Livsfase Fase(const Person& p, int alder) { return alder < familie::VOKSEN_ALDER ? Livsfase::Barn : alder < familie::ALDER_GAMMEL ? Livsfase::Voksen : alder < Skropelig(p) ? Livsfase::Gammel : Livsfase::Skropelig; }

void NyHelse(Person& p, const Tilstand& t, int alder)
{
	const Livsfase f = Fase(p, alder); int n = 0; if (f == Livsfase::Barn && t.mett < tall::SULT_SVAK) ++p.sultetBarn; // harde år setter spor
	if (t.mett < tall::SULT_SVAK) n -= 12; else if (t.mett < tall::SULT_SPISER) n -= 3;
	if (t.kald) n -= T(p, Akse::Ute) > 0 ? 7 : 10;
	if (!n) n = t.seng ? 10 : 6; else if (f >= Livsfase::Gammel) n = n * 5 / 4;
	const int tak = f == Livsfase::Skropelig ? FRISK - 5 : 100; // den skrøpelige blir aldri helt frisk igjen, og det synes
	p.helse = std::clamp(n > 0 ? std::max(p.helse - 5, std::min(p.helse + n, tak)) : p.helse + std::max(n, -20), 0, 100);
}

int Kraft(const Person& p, int alder) { return std::max(50, (p.helse >= FRISK ? 100 : 60 + p.helse * 40 / FRISK) * (Fase(p, alder) == Livsfase::Skropelig ? 85 : 100) / 100); }

// ------------------------------------------------ livshistorie
// Det som betyr minst, går ut først, og av to like det eldste
void Forkort(std::vector<Minne>& historie, int antall)
{
	//                         Kom Født Voksen Venn Uvenn Fiende Forsont Par Barn Mistet Døde Vinter Hard Mester Død Drepte Meglet Dom Talent Vendte Skam Sverget Hevnet Angret
	static const int VEKT[] = {9, 9, 5, 2, 1, 6, 2, 8, 7, 3, 7, 3, 5, 6, 10, 9, 4, 9, 5, 5, 8, 9, 7, 6}; static_assert(sizeof VEKT / sizeof *VEKT == Minne::Antall);
	while (int(historie.size()) > antall) historie.erase(std::min_element(historie.begin(), historie.end(), [&](const Minne& a, const Minne& b) { return VEKT[a.slag] < VEKT[b.slag]; }));
}

void Husk(Person& p, Minne::Slag slag, int dag, const std::string& navn, int tall)
{
	Minne m; m.slag = slag; m.dag = dag; m.tall = tall; m.navn = navn; p.historie.push_back(m);
	Forkort(p.historie, MINNER);
}

void Vaar(Person& p, int dag, bool hard)
{
	if (++p.vintre == 1 || hard) Husk(p, hard ? Minne::HardVinter : Minne::Vinter, dag);
}

static void Savn(Person& p, int id, const std::string& navn, Baand b, int dag, bool dod, int tall)
{
	const Forhold f = Til(p, id); p.kjente.erase(id);
	// partner og familie sørges over selv om man var uvenner
	int ny = b == Baand::Partner || b == Baand::Barn ? 24 : b == Baand::Familie ? 18 : f == Forhold::NaerVenn ? 14 : f == Forhold::Venn ? 8 : 0; if (!ny) return;
	if (dod) ny = ny * 5 / 4;
	Husk(p, dod ? Minne::Dode : Minne::Mistet, dag, navn, tall);
	const int igjen = p.tap * std::clamp(SORG - (dag - p.tapDag), 0, SORG) / SORG;
	if (ny >= igjen) { p.tap = ny; p.tapDag = dag; p.tapNavn = navn; p.tapDod = dod; } // det tyngste savnet er det man kjenner
}
void Dro(Person& p, int id, const std::string& navn, Baand b, int dag) { Savn(p, id, navn, b, dag, false, -1); }
void Dode(Person& p, int id, const std::string& navn, Baand b, Dodsfall d, int dag) { Savn(p, id, navn, b, dag, true, int(d)); }
bool Sorger(const Person& p, int dag) { return p.tap > 0 && dag - p.tapDag < SORG; }
void Avslutt(Person& p, Dodsfall d, int dag) { Husk(p, Minne::Dod, dag, "", int(d)); }

// ------------------------------------------------ tekst
const char* Trekknavn(Akse a, int side)
{
	static const char* const N[AKSER][2] = {{"Easygoing", "Hardworking"}, {"Careful", "Brave"}, {"Quiet", "Sociable"}, {"Homebody", "Outdoorsy"}, {"Steady", "Curious"}, {"Nimble", "Strong"}};
	return a < Akse::Flid || a >= Akse::Antall || !side ? "" : N[int(a)][side > 0];
}

const char* Trekkhjelp(Akse a, int side)
{
	static const char* const N[AKSER][2] = {
		{"Works a little slower, but eats less and takes troubles lightly", "Works faster, but eats more and hates being idle"},
		{"Good with crops and crafts, slower in the mine", "Good in the mine and on the hunt, slower with crops"},
		{"Is not distracted by others, but keeps to themselves", "Cheers up the others and makes friends easily, but works less in company"},
		{"Good at building and cooking, and loves having a home", "Good in the woods and by the water, and bears the cold better"},
		{"Learns slower, but never forgets", "Learns fast, but forgets fast too"},
		{"Walks faster and is good at fishing and gathering", "Carries more and is good at heavy work but eats more"}};
	return a < Akse::Flid || a >= Akse::Antall || !side ? "" : N[int(a)][side > 0];
}

const char* Saernavn(Saer s)
{
	static const char* const N[] = {"", "Afraid of the dark", "Tidy", "Messy", "Quiet hero", "Generous", "Always late"}; static_assert(sizeof N / sizeof *N == size_t(Saer::Antall));
	return s < Saer::Ingen || s >= Saer::Antall ? "" : N[int(s)];
}

const char* Saerhjelp(Saer s)
{
	static const char* const N[] = {"", "Will not work outside after sunset without a friend", "Always puts goods in their place, but takes a little longer", "Carries goods faster, but sometimes drops goods at the door", "Works hard without a word, but gives up if no one says thanks", "Gives food to those who are starving", "Starts an hour late and stays an hour longer"}; static_assert(sizeof N / sizeof *N == size_t(Saer::Antall));
	return s < Saer::Ingen || s >= Saer::Antall ? "" : N[int(s)];
}

const char* Rytmenavn(int r) { return r > 0 ? "Early bird" : r < 0 ? "Night owl" : ""; }
const char* Rytmehjelp(int r) { return r > 0 ? "Works best in the morning, and may doze off on night watch" : r < 0 ? "Works best late in the day, and stays awake at night" : ""; }

const char* Fagnavn(Fag f)
{
	static const char* const N[FAG] = {"", "Woodcutting", "Mining", "Fishing", "Farming", "Building", "Carrying", "Gathering", "Forestry", "Exploring", "Smithing", "Cooking", "Hunting", "Guarding", "Herding"};
	return f < Fag::Ingen || f >= Fag::Antall ? "" : N[int(f)];
}

const char* Nivaa(int n) { return n >= MESTER ? "Master" : n >= 6500 ? "Expert" : n >= 4000 ? "Skilled" : n >= 1500 ? "Apprentice" : "Beginner"; }
const char* Humornavn(int h) { return h >= 80 ? "Joyful" : h >= 60 ? "Happy" : h >= 40 ? "Content" : h >= 20 ? "Unhappy" : "Miserable"; }

const char* Helsenavn(int h) { return h >= FRISK ? "Healthy" : h >= SVAK ? "Unwell" : h >= KRITISK ? "Weak" : "Critical"; }
const char* Forholdnavn(Forhold f) { return f == Forhold::Fiende ? "Enemy" : f == Forhold::Uvenn ? "Rival" : f == Forhold::Venn ? "Friend" : f == Forhold::NaerVenn ? "Close friend" : "Acquaintance"; }
const char* Trusseltekst(Trussel t) { return t == Trussel::Nag ? "Holds a grudge" : t == Trussel::Hat ? "Consumed by hatred" : t == Trussel::Fare ? "Could do something terrible" : ""; }

const char* Aarsaktekst(Aarsak a)
{
	static const char* const N[] = {"", "over nothing at all", "after a quarrel", "out of jealousy", "over food", "after a betrayal", "after getting help", "after working together", "for what they did in the war", "over a house", "over a bad trade", "and no one knows why"}; static_assert(sizeof N / sizeof *N == size_t(Aarsak::Antall));
	return a < Aarsak::Ingen || a >= Aarsak::Antall ? "" : N[int(a)];
}

static std::string Dodstekst(int d)
{
	static const char* const N[] = {" to old age", " to hunger", " to the cold", " to sickness", " in an attack", " to murder", " to thirst", " to a snakebite", " to wolves"}; static_assert(sizeof N / sizeof *N == size_t(Dodsfall::Antall));
	return d < 0 || d >= int(Dodsfall::Antall) ? "" : N[d];
}

std::string Tekst(const Minne& m)
{
	switch (m.slag)
	{
	case Minne::Kom: return "Came to town";
	case Minne::Fodt: return "Was born here";
	case Minne::Voksen: return "Grew up";
	case Minne::Venn: return "Became friends with " + m.navn;
	case Minne::Uvenn: return "Fell out with " + m.navn + (*Aarsaktekst(Aarsak(m.tall)) ? " " : "") + Aarsaktekst(Aarsak(m.tall));
	case Minne::Fiende: return "Came to hate " + m.navn + (*Aarsaktekst(Aarsak(m.tall)) ? " " : "") + Aarsaktekst(Aarsak(m.tall));
	case Minne::Forsont: return "Made peace with " + m.navn;
	case Minne::Par: return "Fell in love with " + m.navn;
	case Minne::Barn: return "Had a child, " + m.navn;
	case Minne::Mistet: return "Said goodbye to " + m.navn;
	case Minne::Dode: return "Lost " + m.navn + Dodstekst(m.tall);
	case Minne::Dod: return m.tall == int(Dodsfall::Alder) ? "Died of old age" : "Died" + Dodstekst(m.tall);
	case Minne::Drepte: return "Killed " + m.navn;
	case Minne::Talent: return std::string("Discovered a gift for ") + Fagnavn(Fag(m.tall));
	case Minne::Vendte: return m.tall > 0 ? "Turned over a new leaf" : "Lost heart";
	case Minne::Skam: return "Did something terrible in the war";
	case Minne::Sverget: return "Swore to avenge " + m.navn;
	case Minne::Angret: return "Helped blame " + m.navn + ", who was innocent";
	case Minne::Hevnet: return "Saw " + m.navn + " avenged";
	case Minne::Meglet: return "Made peace between others";
	case Minne::Dom: return m.tall == 0 ? "Was forgiven by the town" : m.tall == 1 ? "Had to make amends for " + m.navn : "Was sent away";
	case Minne::Vinter: return "Got through the first winter";
	case Minne::HardVinter: return "Got through a hard winter";
	case Minne::Mester: return std::string("Mastered ") + Fagnavn(Fag(m.tall));
	default: return "";
	}
}

// ------------------------------------------------ lagring. Alt er skilt med mellomrom, så et tomt navn skrives som en strek, og mellomrom i navn som _
void Skriv(std::ostream& o, const Person& p)
{
	const auto ord = [](std::string s) { std::replace(s.begin(), s.end(), ' ', '_'); return s.empty() ? std::string("-") : s; };
	o << AKSER << ' '; for (int t : p.trekk) o << t << ' ';
	o << p.liker[0] << ' ' << p.liker[1] << ' ' << p.misliker << ' ' << FAG << ' '; for (int f = 0; f < FAG; ++f) o << p.ferdighet[f] << ' ' << p.topp[f] << ' ' << p.hvile[f] << ' ';
	o << int(p.saertrekk) << ' ' << p.rytme << ' ' << p.talent << ' ' << p.talentKjent << ' ' << p.takk << ' ' << p.overset << ' ' << p.sultetBarn << ' ' << p.deler << ' ' << p.motlosFra << ' ';
	o << p.saer << ' ' << p.helse << ' ' << p.tap << ' ' << p.tapDag << ' ' << p.tapDod << ' ' << ord(p.tapNavn) << ' ' << p.vintre << ' ';
	o << p.kjente.size() << ' '; for (const auto& [id, k] : p.kjente) o << id << ' ' << k.tall << ' ' << int(k.nivaa) << ' ' << ord(k.navn) << ' ' << int(k.aarsak) << ' ' << k.vekt << ' ' << k.sist << ' ' << k.hat << ' ' << k.venn << ' ';
	o << p.historie.size() << ' '; for (const Minne& m : p.historie) o << int(m.slag) << ' ' << m.dag << ' ' << m.tall << ' ' << ord(m.navn) << ' ';
}

bool Les(std::istream& i, Person& ut)
{
	Person p; int n = 0; const auto ord = [&](std::string& s) { i >> s; if (s == "-") s.clear(); std::replace(s.begin(), s.end(), '_', ' '); }; const auto fag = [](int f) { return f >= 0 && f < FAG; };
	i >> n; if (!i || n < 0 || n > AKSER) return false;
	for (int a = 0; a < n; ++a) { i >> p.trekk[a]; if (!i || std::abs(p.trekk[a]) > 1) return false; }
	i >> p.liker[0] >> p.liker[1] >> p.misliker >> n; if (!i || !fag(p.liker[0]) || !fag(p.liker[1]) || !fag(p.misliker) || n < 1 || n > FAG) return false;
	for (int f = 0; f < n; ++f) { i >> p.ferdighet[f] >> p.topp[f] >> p.hvile[f]; if (!i || p.ferdighet[f] < 0 || p.topp[f] > TAK || p.ferdighet[f] > p.topp[f] || p.hvile[f] < 0) return false; }
	i >> n >> p.rytme >> p.talent >> p.talentKjent >> p.takk >> p.overset >> p.sultetBarn >> p.deler >> p.motlosFra; if (!i || n < 0 || n >= int(Saer::Antall) || std::abs(p.rytme) != 1 || !fag(p.talent)) return false;
	p.saertrekk = Saer(n);
	i >> p.saer >> p.helse >> p.tap >> p.tapDag >> p.tapDod; ord(p.tapNavn); i >> p.vintre >> n; if (!i || p.helse < 0 || p.helse > 100 || p.tap < 0 || n < 0 || n > 10000) return false;
	while (n--)
	{
		Bekjent k; int id = 0, v = 0, a = 0; i >> id >> k.tall >> v; ord(k.navn); i >> a >> k.vekt >> k.sist >> k.hat >> k.venn; if (!i || std::abs(k.tall) > 100 || std::abs(v) > 2 || a < 0 || a >= int(Aarsak::Antall) || k.hat < 0) return false;
		k.nivaa = Forhold(v); k.aarsak = Aarsak(a); p.kjente[id] = k;
	}
	i >> n; if (!i || n < 0 || n > MINNER) return false;
	while (n--) { Minne m; int s = 0; i >> s >> m.dag >> m.tall; ord(m.navn); if (!i || s < 0 || s >= Minne::Antall || ((s == Minne::Mester || s == Minne::Talent) && !fag(m.tall))) return false; m.slag = Minne::Slag(s); p.historie.push_back(m); }
	ut = std::move(p); return true;
}
}
