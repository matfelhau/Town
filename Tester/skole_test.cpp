// Prøver oppveksten: hvem som går på skole, hva de lærer der, i lek og hjemme, og om det lønner seg over et liv. Lar mange barn vokse opp med og uten skole.
#include "../Source/Gardsspill/Kjerne/Skole.h"
#include <algorithm>
#include <cstdio>
#include <memory>
#include <set>
#include <sstream>
using namespace gard; using namespace gard::skole; using person::Person; using person::FAG;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s\n", std::string(s).c_str()); } while (0)
static uint32_t fro = 1; static uint32_t Slump() { fro = fro * 1664525u + 1013904223u; return fro ^ (fro >> 13); }

// En liten bygd som bare har det skolen trenger. id er plassen i listen
struct Bygda
{
	std::vector<std::unique_ptr<Person>> p; std::vector<std::unique_ptr<Skolegang>> s; std::vector<En> alle; std::vector<Hendelse> nytt; std::vector<Fag> lett{Fag::Dyrk, Fag::Baer}, alt{Fag::Hogg, Fag::Gruve, Fag::Fiske, Fag::Dyrk, Fag::Bygg, Fag::Baer}; int dag = 1;
	int Ny(Person q, int alder, int mor = -1, int far = -1)
	{
		p.push_back(std::make_unique<Person>(std::move(q))); s.push_back(std::make_unique<Skolegang>()); En e; e.id = int(alle.size()); e.navn = "Navn" + std::to_string(e.id); e.hvem = p.back().get(); e.skole = s.back().get();
		e.alder = alder; e.barn = alder < familie::VOKSEN_ALDER; e.mor = mor; e.far = far; alle.push_back(e); return e.id;
	}
	std::vector<Plan> Dag(const std::vector<int>& laerere, int mat = 20)
	{
		const std::vector<Plan> l = Morgen(alle, laerere, mat, lett, alt, nytt); Kveld(alle, l, dag++, Slump(), nytt);
		for (En& e : alle) { person::NyDag(*e.hvem, dag); ++e.alder; if (e.barn && e.alder >= familie::VOKSEN_ALDER) e.barn = false; if (e.alder == familie::NESTEN_VOKSEN) { En* t = nullptr; for (En& x : alle) if (x.id == e.skole->laerer) t = &x; nytt.push_back(FerdigPaaSkolen(e, t, dag)); } }
		return l;
	}
	int Antall(Hendelse::Slag g) const { return int(std::count_if(nytt.begin(), nytt.end(), [&](const Hendelse& h) { return h.slag == g; })); }
};
static Person Vanlig(int nr) { return person::FraFigur("", "Navn" + std::to_string(nr)); }
static Person Flink(int nr, int fag, int n) { Person q = Vanlig(nr); q.ferdighet[fag] = q.topp[fag] = n; return q; }
static Person Tom(int nr) { Person q = Vanlig(nr); std::fill(q.ferdighet, q.ferdighet + FAG, 0); std::fill(q.topp, q.topp + FAG, 0); return q; }
static int Sum(const Person& q) { int n = 0; for (int f = 1; f < FAG; ++f) n += q.ferdighet[f]; return n; }

static void Hvem()
{
	Bygda b; const int l = b.Ny(Flink(1, 1, 8000), 40), mor = b.Ny(Flink(2, 4, 5000), 40), far = b.Ny(Vanlig(3), 40); b.alle[size_t(mor)].arbeid = Fag::Dyrk; b.alle[size_t(far)].arbeid = Fag::Hogg;
	for (int i = 0; i < familie::VOKSEN_ALDER; ++i) b.Ny(Tom(10 + i), i, mor, far); for (auto& q : b.p) q->trekk[int(person::Akse::Laere)] = q->trekk[int(person::Akse::Flid)] = q->misliker = q->liker[0] = q->liker[1] = q->talent = 0; // ett barn på hver alder. Ingen av dem er spesielt lærelystne eller flittige
	std::vector<Hendelse> n; auto plan = Morgen(b.alle, {l}, 20, b.lett, b.alt, n); const auto Hos = [&](int alder) { for (const Plan& d : plan) if (d.id == 3 + alder) return d; return Plan(); };
	b.alle[3 + UNG_FRA - 1].kan = b.alle[3 + UNG_FRA - 2].kan = false; plan = Morgen(b.alle, {l}, 20, b.lett, b.alt, n); /* så alle får plass */ for (int a = 0; a < familie::VOKSEN_ALDER; ++a) KREV(Hos(a).gjor == (a < LEKER_FRA || a == UNG_FRA - 1 || a == UNG_FRA - 2 ? Gjor::Ingenting : a < SKOLE_FRA ? Gjor::Leker : a < UNG_FRA ? Gjor::Skole : Gjor::Prover), "alderen avgjør hva et barn gjør, alder " + std::to_string(a));
	n.clear(); plan = Morgen(b.alle, {}, 20, b.lett, b.alt, n); KREV(n.empty(), "ingen beskjeder i en bygd uten skole"); b.alle[3 + UNG_FRA - 1].kan = b.alle[3 + UNG_FRA - 2].kan = true; plan = Morgen(b.alle, {}, 20, b.lett, b.alt, n); for (int a = SKOLE_FRA; a < UNG_FRA; ++a) KREV(Hos(a).gjor == Gjor::Hjelper && Hos(a).fag == Fag::Dyrk && Hos(a).hvorfor == Hvorfor::IkkePlass, "uten skole arbeider de store, helst med det foreldrene gjør"); KREV(Hos(SKOLE_FRA - 1).gjor == Gjor::Leker, "de små arbeider aldri");
	plan = Morgen(b.alle, {}, 0, {}, b.alt, n); KREV(std::none_of(plan.begin(), plan.end(), [](const Plan& d) { return d.gjor == Gjor::Hjelper; }), "uten lett arbeid leker de"); plan = Morgen(b.alle, {}, 20, {Fag::Gruve, Fag::Hogg, Fag::Jakt, Fag::Vakt}, b.alt, n); KREV(std::none_of(plan.begin(), plan.end(), [](const Plan& d) { return d.gjor == Gjor::Hjelper; }), "gruve, hogst, jakt og vakt er bare for voksne");
	n.clear(); plan = Morgen(b.alle, {l}, NOD - 1, b.lett, b.alt, n); KREV(std::none_of(plan.begin(), plan.end(), [](const Plan& d) { return d.gjor == Gjor::Skole; }) && n.size() == 1 && n[0].slag == Hendelse::Hjemme && n[0].tall == UNG_FRA - SKOLE_FRA, "er det lite mat, hjelper barna hjemme");
	b.alle[size_t(l)].kan = false; n.clear(); plan = Morgen(b.alle, {l}, 20, b.lett, b.alt, n); KREV(std::none_of(plan.begin(), plan.end(), [](const Plan& d) { return d.gjor == Gjor::Skole; }), "ingen skole når læreren er syk"); b.alle[size_t(l)].kan = true;
	b.alle[3 + 10].kan = false; plan = Morgen(b.alle, {l}, 20, b.lett, b.alt, n); KREV(Hos(10).gjor == Gjor::Ingenting, "et sykt barn blir hjemme"); b.alle[3 + 10].kan = true;
	// barnet velger selv etter lynne og hvor mye mat det er, og spilleren går foran
	{ b.alle[3 + UNG_FRA - 1].kan = b.alle[3 + UNG_FRA - 2].kan = false; /* så det er plass til alle */ En& e = b.alle[3 + 9]; person::Person& p = *e.hvem; const auto Valg = [&](int laere, int flid, int mat) { p.trekk[int(person::Akse::Laere)] = laere; p.trekk[int(person::Akse::Flid)] = flid; plan = Morgen(b.alle, {l}, mat, b.lett, b.alt, n); return Hos(9); };
	  KREV(Valg(1, 0, 20).hvorfor == Hvorfor::Laerelyst && Valg(0, 0, 20).gjor == Gjor::Skole, "når det er nok mat, går de fleste på skole"); KREV(Valg(-1, 1, 20).gjor == Gjor::Hjelper && Hos(9).hvorfor == Hvorfor::Virketrang, "den som er flittig og lite glad i å lære, vil heller arbeide"); KREV(Valg(-1, 0, 20).gjor == Gjor::Skole && Valg(-1, 0, 3).gjor == Gjor::Hjelper && Hos(9).hvorfor == Hvorfor::Mat && Valg(1, 0, 3).gjor == Gjor::Skole, "er det trangt, arbeider de minst lærelystne først");
	  e.vil = Vil::Arbeid; e.onske = Fag::Sank; KREV(Valg(1, 0, 20).gjor == Gjor::Hjelper && Hos(9).fag == Fag::Sank && Hos(9).hvorfor == Hvorfor::Spilleren, "spilleren kan sende barnet i arbeid"); e.vil = Vil::Skole; e.onske = Fag::Ingen; KREV(Valg(-1, 1, 0).gjor == Gjor::Skole, "og på skole, også når det er lite mat"); e.vil = Vil::Selv; KREV(Valg(0, 0, 20).gjor == Gjor::Skole, "og la det velge selv igjen"); }
	// ikke flere enn det er plass til, og de som har begynt, får gå ferdig
	Bygda c; const int x = c.Ny(Flink(1, 1, 8000), 40), y = c.Ny(Flink(2, 4, 8000), 40); for (int i = 0; i < 20; ++i) c.Ny(Tom(50 + i), SKOLE_FRA + (i < 10 ? 0 : 3));
	for (int i = 0; i < 10; ++i) { c.alle[size_t(2 + i)].skole->dager = 1; c.alle[size_t(2 + i)].skole->laerer = i < 5 ? x : y; }
	n.clear(); plan = Morgen(c.alle, {x, y, y}, 20, c.lett, c.alt, n); int hver[2] = {}, gikk = 0; for (const Plan& d : plan) if (d.gjor == Gjor::Skole) { ++hver[d.hos]; gikk += d.id < 12; if (d.id < 12) KREV(d.hos == c.alle[size_t(d.id)].skole->laerer, "eleven beholder læreren sin"); }
	KREV(hver[0] == PLASSER && hver[1] == PLASSER && gikk == 10, "fulle klasser, og alle som hadde begynt, er med");
	n.clear(); c.alle[2].alder = 40; c.alle[2].barn = false; Morgen(c.alle, {2, 99}, 20, c.lett, c.alt, n); KREV(true, "ukjente lærere tåles");
}

static void Liv()
{
	// samme barn, med og uten skole, med samme jobb etterpå. Regner i dager med vanlig voksent arbeid
	double nytte[2] = {}, topp[2] = {}, ferdig[2] = {}, hjelp = 0; int mester[2] = {}, talenter[2] = {}, avtalent = 0; const int N = 400, AAR = 6; constexpr int OVD = 60; constexpr double LAERER = 1.6; std::vector<double> dagnytte[2]; for (auto& v : dagnytte) v.assign(size_t(AAR * person::AAR), 0); // LAERER er det en øvd voksen ellers hadde gjort på en dag. OVD er øvelser om dagen, omtrent halve dagen
	for (int i = 0; i < N; ++i) for (int skole = 0; skole < 2; ++skole)
	{
		fro = uint32_t(1000 + i); Bygda b; const int l = b.Ny(Flink(5, 1 + i % 6, 7000), 60); for (int f = 1; f < 7; ++f) b.p[0]->ferdighet[f] = b.p[0]->topp[f] = std::max(b.p[0]->ferdighet[f], 3000);
		const int mor = b.Ny(Flink(7000 + i, 1 + i % 5, 6000), 40), k = b.Ny(Tom(i), 0, mor); b.alle[size_t(mor)].arbeid = Fag(1 + i % 5); b.alle[size_t(k)].naer = {Fag::Hogg, Fag::Dyrk}; b.alle[size_t(k)].vil = skole ? Vil::Skole : Vil::Arbeid;
		for (int d = 0; d < UNG_FRA; ++d) { const auto plan = b.Dag(skole ? std::vector<int>{l} : std::vector<int>{}); for (const Plan& q : plan) if (q.id == k && q.gjor == Gjor::Hjelper) hjelp += 0.7 * Hjelp(d) / 100.0; /* de arbeider 70 prosent av dagen */ }
		Person& p = *b.p[size_t(k)]; Skolegang& s = *b.s[size_t(k)]; KREV(s.her && s.dager == (skole ? SKOLETID : 0) && s.hjalp == (skole ? 0 : SKOLETID), "skolegangen telles"); KREV(b.Antall(Hendelse::Ferdig) == skole && b.Antall(Hendelse::Begynte) == skole, "beskjed når de begynner og er ferdige");
		KREV(!skole || person::Til(p, l) >= person::Forhold::Bekjent, "eleven kjenner læreren"); int best = 1; for (int f = 1; f < 7; ++f) if (person::Egnet(p, Fag(f)) > person::Egnet(p, Fag(best))) best = f;
		ferdig[skole] += Sum(p); talenter[skole] += p.talentKjent; avtalent += p.talent != 0 && skole; for (int f = 1; f < FAG; ++f) KREV(p.ferdighet[f] <= ELEV_TAK && p.topp[f] >= p.ferdighet[f], "taket for barn holder");
		double sum = 0; for (int d = 0; d < AAR * person::AAR; ++d) { const double e = person::Egnet(p, Fag(best)) / 100.0; sum += e; dagnytte[skole][size_t(d)] += e / N; for (int o = 0; o < OVD; ++o) mester[skole] += Ov(p, s, Fag(best), 20 + d) == person::Nytt::Mester; person::NyDag(p, 20 + d); }
		nytte[skole] += sum; topp[skole] += p.topp[best]; KREV(p.topp[best] <= Tak(s), "taket for voksne holder");
	}
	hjelp /= N; for (int i = 0; i < 2; ++i) { nytte[i] /= N; topp[i] /= N; ferdig[i] /= N; } const double vinst = nytte[1] - nytte[0], pris = hjelp + LAERER * SKOLETID / PLASSER, alene = hjelp + LAERER * SKOLETID; int igjen = 0; for (double n = 0; igjen < AAR * person::AAR && n < pris; ++igjen) n += dagnytte[1][size_t(igjen)] - dagnytte[0][size_t(igjen)];
	printf("ferdighet som ny voksen: %.0f uten skole, %.0f med. Etter %d år: %.0f og %.0f. Mestere: %d og %d av %d. Talent oppdaget før voksen: %d og %d av %d\n", ferdig[0], ferdig[1], AAR, topp[0], topp[1], mester[0], mester[1], N, talenter[0], talenter[1], avtalent);
	printf("skolen koster %.2f dagsverk per barn i en full klasse (%.2f alene med læreren), og gir %.2f tilbake på %d år. En full klasse er betalt %d dager etter at de er voksne\n", pris, alene, vinst, AAR, igjen);
	KREV(ferdig[1] > ferdig[0] * 1.5, "skolen skal lære bort mer enn å hjelpe hjemme"); KREV(topp[1] > topp[0] + 500, "uten skole blir man aldri like flink"); KREV(vinst > pris * 1.3, "en full klasse skal lønne seg"); KREV(vinst < alene * 1.1, "én elev alene skal ikke lønne seg stort"); KREV(igjen >= 3 && igjen <= 3 * person::AAR, "det skal ta litt tid før skolen har lønnet seg"); KREV(talenter[1] > talenter[0], "skolen finner flere talenter");
}

static void Regler()
{
	// talent, foreldre og det læreren kan
	int tal = 0, uten = 0, arv = 0, ikke = 0;
	for (int i = 0; i < 300; ++i) for (int m = 0; m < 4; ++m)
	{
		fro = uint32_t(i + 1); Bygda b; const int l = b.Ny(Tom(3), 60); for (int f = 1; f < 5; ++f) b.p[0]->ferdighet[f] = b.p[0]->topp[f] = 6000; const int mor = b.Ny(Tom(4), 40); if (m == 2) b.p[1]->ferdighet[2] = b.p[1]->topp[2] = 9000;
		Person q = Tom(5); q.talent = m == 0 ? 2 : 0; q.liker[0] = 1; q.liker[1] = 3; q.misliker = 4; const int k = b.Ny(q, SKOLE_FRA, mor); while (b.alle[size_t(k)].alder < UNG_FRA) b.Dag({l});
		(m == 0 ? tal : m == 1 ? uten : m == 2 ? arv : ikke) += b.p[size_t(k)]->ferdighet[2]; for (int f = 5; f < FAG; ++f) KREV(b.p[size_t(k)]->ferdighet[f] == 0, "ingen lærer noe læreren ikke kan");
	}
	KREV(tal > uten * 3 / 2, "talent skal synes på skolen"); KREV(arv > uten * 11 / 10, "barna lærer lettere det de ser hjemme"); KREV(uten == ikke, "samme frø skal gi samme svar");
	// en god lærer er bedre, og en gammel er et godt valg
	Person god = Tom(1), sur = Tom(1); std::fill(god.trekk, god.trekk + person::AKSER, 0); sur = god; god.trekk[int(person::Akse::Laere)] = god.trekk[int(person::Akse::Selskap)] = 1; sur.trekk[int(person::Akse::Laere)] = sur.trekk[int(person::Akse::Selskap)] = -1;
	KREV(Laererevne(god, {}, false) > Laererevne(sur, {}, false) + 30 && Laererevne(sur, {}, true) > Laererevne(sur, {}, false), "lynnet og alderen teller"); Skolegang erfaren; erfaren.undervist = person::AAR; KREV(Laererevne(sur, erfaren, false) > Laererevne(sur, {}, false), "en lærer blir bedre med årene");
	{ Bygda b; Person a = god; for (int f = 1; f < 7; ++f) a.ferdighet[f] = a.topp[f] = 1000; b.Ny(Flink(2, 1, 9500), 30); const int gml = b.Ny(a, 90); b.Ny(Tom(9), 5); KREV(BesteLaerer(b.alle) == gml, "den gamle foreslås, ikke mesteren eller barnet"); KREV(BesteLaerer({}) == -1, "ingen å foreslå"); }
	// de som kom utenfra og de i gamle lagringer er som før
	{ Person a = Vanlig(8), c = a; Skolegang s; for (int d = 0; d < 400; ++d) { const auto x = person::Ov(a, Fag::Fiske, d), y = Ov(c, s, Fag::Fiske, d); KREV(x == y && a == c, "uten skolegang i lagringen er alt som før"); } KREV(s == Skolegang(), "og ingenting nytt lagres"); }
	{ Bygda b; const int gml = b.Ny(Tom(1), SKOLE_FRA + 2), ung = b.Ny(Tom(2), SKOLE_FRA); std::vector<Hendelse> n; Morgen(b.alle, {}, 20, b.lett, b.alt, n); KREV(!b.s[size_t(gml)]->her && b.s[size_t(ung)]->her, "et barn som var for gammelt da skolen kom, taper ingenting"); }
	{ Person a = Flink(8, 3, 9700); Skolegang s; s.her = true; const int n = a.ferdighet[3]; Ov(a, s, Fag::Fiske, 1); KREV(a.ferdighet[3] == n, "taket tar aldri noe fra noen"); }
	KREV(Hjelp(SKOLE_FRA - 1) == 0 && Hjelp(SKOLE_FRA) == HAND_MIN && Hjelp(UNG_FRA - 1) == HAND_MAKS && Hjelp(UNG_FRA) == UNG_FART, "hjelpen øker med alderen");
	// nesten voksen: prøver ett arbeid om gangen, til et av dem passer, og blir ved det
	{
		int fant = 0, prover = 0; const int N = 400;
		for (int i = 0; i < N; ++i)
		{
			fro = uint32_t(i + 9); Bygda b; const int k = b.Ny(Tom(900 + i), UNG_FRA); std::vector<int> fag; Person& p = *b.p[0]; Skolegang& s = *b.s[0]; while (b.alle[0].barn) { const auto l = b.Dag({}); KREV(l[size_t(k)].gjor == Gjor::Prover && KanProve(l[0].fag), "den nesten voksne arbeider hver dag"); if (s.passer == Fag::Ingen || l[0].fag != s.passer) fag.push_back(int(l[0].fag)); }
			std::set<int> ulike(fag.begin(), fag.end()); prover += int(ulike.size()); fant += s.passer != Fag::Ingen; KREV(b.Antall(Hendelse::Fant) == (s.passer != Fag::Ingen), "det sies fra når noe passer"); if (s.passer != Fag::Ingen) KREV(p.misliker != int(s.passer) && p.ferdighet[int(s.passer)] > 0, "det som passer, er ikke noe hen misliker"); else KREV(ulike.size() == 3, "ellers rekker hen tre ulike"); KREV(Best(b.alle[0]) > 0 && (s.provd >> Best(b.alle[0]) & 1) && Best(b.alle[0]) != p.misliker, "tar med seg noe hen har prøvd");
		}
		printf("%d av %d fant noe som passet, og de prøvde %.1f jobber hver\n", fant, N, double(prover) / N); KREV(fant > N / 2 && fant < N * 95 / 100, "de fleste, men ikke alle, finner noe som passer"); Bygda b; b.Ny(Tom(4), UNG_FRA); b.alle[0].vil = Vil::Arbeid; b.alle[0].onske = Fag::Gruve; KREV(b.Dag({})[0].fag == Fag::Gruve, "spilleren kan velge for den nesten voksne"); b.alt = {}; b.alle[0].vil = Vil::Selv; KREV(b.Dag({})[0].gjor == Gjor::Leker, "uten arbeid er det fri");
	}
	// lek
	{ Bygda b; Person q = Tom(5); q.talent = 0; const int k = b.Ny(q, LEKER_FRA); b.alle[0].naer = {Fag::Vakt}; for (int i = 0; i < 3; ++i) b.Dag({}); KREV(b.p[size_t(k)]->ferdighet[int(Fag::Vakt)] > 0 && b.p[size_t(k)]->ferdighet[int(Fag::Vakt)] <= LEK_TAK && Sum(*b.p[size_t(k)]) == b.p[size_t(k)]->ferdighet[int(Fag::Vakt)], "leken gir litt av det som er i nærheten"); }
	// lagring
	{ Skolegang a; a.her = true; a.dager = 4; a.hjalp = 2; a.undervist = 9; a.laerer = 7; a.rest = 66; a.provd = 12; a.prover = Fag::Bygg; a.provdager = 1; a.passer = Fag::Fiske; std::stringstream o; Skriv(o, a); Skolegang c; KREV(Les(o, c) && c == a, "lagres og leses likt"); for (const char* t : {"", "1 2", "1 -1 0 0 -1 0 0 0 0 0", "1 0 0 0 -2 0 0 0 0 0", "1 0 0 0 -1 100 0 0 0 0", "1 0 0 0 -1 0 0 9 0 0", "1 0 0 0 -1 0 0 0 0 99", "x"}) { std::stringstream i(t); Skolegang d = a; KREV(!Les(i, d) && d == a, "ødelagt tekst avvises"); } }
	// tekst
	for (int h = 1; h < int(Hvorfor::Antall); ++h) KREV(std::string(Tekst(Hvorfor(h))).size() > 10 && std::string(Tekst(Hvorfor(h))).size() < 32, "grunnen mangler tekst"); for (int g = 0; g < Hendelse::Antall; ++g) { const std::string t = Tekst(Hendelse{Hendelse::Slag(g), 0, 1, 2, Fag::Fiske}, "Ida", "Bo"); KREV(t.size() > 10 && t.size() < 90 && t.back() != '.', "teksten er feil: " + t); }
	Skolegang s; KREV(Tekst(s, false).empty() && Tekst(s, true).empty(), "ingen tekst uten noe å si"); s.her = true; s.dager = 1; KREV(Tekst(s, false) == "Went to school for 1 day", "én dag");
}

int main() { Hvem(); Liv(); Regler(); printf("%lld sjekker, %d feil\n", sjekker, feil); return feil != 0; }
