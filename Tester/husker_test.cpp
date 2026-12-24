// Prøver at bygda husker, se Husker.cpp: drap som ingen skal røpe før saken er løst, angrep, vintre, naboer, prat, og lagringer med og uten minner.
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include <algorithm>
#include <cstdio>
using namespace gard; using minner::Kilde; using minner::Minne; using MS = minner::Slag;
static int feil = 0; static long long sjekker = 0;
#define KREV(b, s) do { ++sjekker; if (!(b) && feil++ < 20) printf("  FEIL: %s (linje %d)\n", std::string(s).c_str(), __LINE__); } while (0)
static Bygd Tomt() { Bygd g; g.Start(40, 30); g.NyTing(Slag::Baal, 20, 12); return g; }
static int Hendt(const Bygd& g, MS s, int mot = -1) { int nr = 0; for (const auto& [n, h] : g.minnebok.hendt) if (h.slag == s && (mot < 0 || h.mot.id == mot)) nr = n; return nr; }
static int Voksne(const Bygd& g) { int n = 0; for (const Folk& f : g.folk) n += !f.barn; return n; }
static int Vetdet(const Bygd& g, int nr) { int n = 0; for (const Folk& f : g.folk) n += !f.barn && minner::Vet(g.minnebok, f.id, nr); return n; }
static minner::Hvem By(int by) { minner::Hvem h; h.by = by; return h; }
static void Likt(const Bygd& g, const std::string& hvor) { const std::string s = g.Lagre(); Bygd k; KREV(k.Last(s) && k.Lagre() == s && k.minnebok == g.minnebok && k.sultet == g.sultet, hvor + ": lagringen er ikke lik"); }
static std::string Uten(const std::string& s) // en lagring fra før minnene
{
	const size_t a = s.find("DEL MINNER 1 "); KREV(a != std::string::npos, "delen mangler"); const size_t n = a + 13, m = s.find(' ', n); std::string u = s.substr(0, a) + s.substr(m + 1 + size_t(std::stoi(s.substr(n, m - n))) + 1);
	u.resize(u.rfind("SUM ")); uint64_t h = 1469598103934665603ull; for (const char c : u) { h ^= uint8_t(c); h *= 1099511628211ull; } return u + "SUM " + std::to_string(h) + " KNAUS SLUTT"; // kontrollsummen må stemme
}

// a hater b til det går galt. Ingen vet mer enn bygda, og den skyldige ser ut som alle andre til saken er løst
static void Drapet()
{
	int drap = 0, skjulte = 0, loste = 0, ukjente = 0, feiltatt = 0; for (uint32_t fro = 0; fro < 40; ++fro)
	{
		Bygd g; g.NyDal(fro + 1); const int bx = g.folk[0].x, by = g.folk[0].y; for (int i = 0; i < 2; ++i) g.NyFolk("G" + std::to_string(i), bx, by); for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) { g.GiVarer(id, KAAL, 100); g.GiVarer(id, VED, 100); break; }
		const int a = g.folk[0].id, b = g.folk[1].id; const std::string bn = g.folk[1].navn; const int pip = g.NyFolk("Pip", bx, by); { Folk& f = *g.Finn(pip); f.barn = true; f.alder = 0; f.figur = "barn1"; f.mor = b; f.verge = -1; } person::Endre(g.folk[0].person, b, g.folk[1].navn, -95, person::Aarsak::Sjalusi, 1);
		bool talt = false, talt2 = false; for (int d = 0; d < 34; ++d)
		{
			if (Folk *x = g.Finn(a), *y = g.Finn(b); x && y) { x->person.kjente[b].tall = std::min(x->person.kjente[b].tall, -95); x->sult = y->sult = tall::METT; if (d < 25) x->naer[b] = NATT; }
			for (int t = 0; t < DOGN; ++t) { if (t % 100 == 0) for (Folk& f : g.folk) { f.sult = std::max(f.sult, 9000); if (d < 25 && f.id == a) f.naer[b] = NATT; if (d < 25 && fro % 2 && f.id == b) f.saaNoen = -DOGN; } g.Tikk(); }
			for (Folk& f : g.folk) { f.liv = {}; if (f.id == pip) f.alder = 0; }
			const bool borte = std::any_of(g.savnede.begin(), g.savnede.end(), [&](const auto& x) { return x.hvem.id == b; }); const auto grav = std::find_if(g.graver.begin(), g.graver.end(), [&](const auto& x) { return x.hvem.id == b && x.av == person::Dodsfall::Drap; }); const int nr = Hendt(g, MS::Drap, b);
			if (borte) { skjulte += !talt; talt = true; KREV(!nr && !Hendt(g, MS::Lik), "drap: noen husker et drap ingen vet om"); for (const Folk& f : g.folk) for (const auto& s : g.Husker(f, 16)) KREV(s.find(bn + " was killed") == std::string::npos && s.find("I killed") == std::string::npos, "drap: kortet røper det skjulte drapet"); }
			KREV((nr > 0) == (grav != g.graver.end()), "drap: huskes ikke når graven kommer"); KREV(!g.minnebok.folk.count(b) || g.Finn(b), "drap: den døde husker"); if (!nr) continue;
			if (!talt2) { talt2 = true; ++drap; } const feide::Sak* sak = nullptr; for (const auto* l : {&g.uvenner.saker, &g.uvenner.gamle}) for (const feide::Sak& s : *l) if (s.offer == b) sak = &s;
			if (const Minne* m = minner::Vet(g.minnebok, pip, nr); g.Finn(pip)) KREV(m && m->varer == minner::ALLTID, "drap: barnet glemte moren sin");
			if (!sak || sak->avslort) { ++loste; if (sak && sak->domt >= 0) { ++feiltatt; for (const Folk& f : g.folk) if (const Minne* m = minner::Vet(g.minnebok, f.id, nr)) KREV(m->tror.id == sak->domt && m->tiltro < 100, "drap: bygda tror på den den har dømt"); } continue; }
			++ukjente; const Minne* han = minner::Vet(g.minnebok, a, nr); for (const Folk& f : g.folk) if (const Minne* m = minner::Vet(g.minnebok, f.id, nr)) { KREV(m->kilde != Kilde::Gjorde, "drap: minneboken røper hvem det var"); if (han) KREV(m->tror == han->tror, "drap: den skyldige tror noe annet enn de andre"); }
			if (han && !han->tror.Kjent()) for (const Folk& f : g.folk) for (const auto& s : g.Husker(f, 16)) KREV(s.find("killed by") == std::string::npos, "drap: kortet røper hvem det var: " + s);
			if (g.Dag() == grav->dag + 1) KREV(Vetdet(g, nr) == Voksne(g), "drap: noen voksne vet det ikke");
		}
		if (fro % 8 == 3) Likt(g, "drap");
	}
	printf("  40 bygder der én hater en annen: %d drap, %d skjulte først, %d døgn uten svar og %d med, %d med feil person\n", drap, skjulte, ukjente, loste, feiltatt); KREV(drap > 5 && skjulte > 2 && ukjente > 20 && loste > 20, "drap: for lite skjedde");
}

// Hver hendelse i feidene gir riktig minne hos riktig person
static void Feidene()
{
	using FH = feide::Hendelse; Bygd g = Tomt(); std::vector<int> id; for (const char* n : {"Ada", "Bo", "Cid", "Dag"}) id.push_back(g.NyFolk(n, 16 + int(id.size()), 14));
	feide::Morgen m; const auto skjer = [&](FH::Slag s, int a, int b, int c = -1) { FH h; h.slag = s; h.a = a; h.b = b; h.c = c; m.hendelser = {h}; g.Husk(m); };
	skjer(FH::Slagsmaal, id[0], id[1]); skjer(FH::Angrep, id[0], id[1], id[2]); skjer(FH::Megling, id[2], id[0]); KREV(g.minnebok.hendt.size() == 4 && g.minnebok.folk[id[0]].size() == 3 && g.minnebok.folk[id[1]].size() == 3 && !g.minnebok.folk.count(id[3]), "feider: feil antall minner");
	const auto har = [&](int hvem, const std::string& s) { const auto l = g.Husker(*g.Finn(hvem), 16); return std::find(l.begin(), l.end(), s) != l.end(); };
	KREV(har(id[0], "My fight with Bo") && har(id[0], "I attacked Bo") && har(id[0], "Cid talked sense to me") && har(id[1], "The attack on me by Ada") && har(id[1], "Cid saved me") && har(id[2], "I saved Bo") && har(id[2], "I calmed Ada"), "feider: teksten");
	g.tikk += DOGN; g.Minnemorgen(); KREV(har(id[3], "Ada fought Bo") && har(id[3], "Cid saved Bo") && !har(id[3], "Cid calmed Ada"), "feider: det åpne når alle, og samtalen mellom to gjør ikke det");
	KREV(minner::Vet(g.minnebok, id[3], Hendt(g, MS::Slagsmaal))->tiltro == minner::HOERT, "feider: den som bare har hørt det, er mindre sikker");
	// praten: Cid forteller Dag om meglingen, og Dag er mindre sikker enn Cid
	const int nr = Hendt(g, MS::Megling); for (int i = 0; i < 5; ++i) g.Fortell(*g.Finn(id[2]), *g.Finn(id[3])); const Minne* x = minner::Vet(g.minnebok, id[3], nr); KREV(x && x->kilde == Kilde::Hoerte && x->fra == id[2] && x->tiltro == minner::HOERT, "prat: ble ikke fortalt videre");
	const int pip = g.NyFolk("Pip", 18, 15); g.Finn(pip)->barn = true; g.Fortell(*g.Finn(id[2]), *g.Finn(pip)); KREV(!g.minnebok.folk.count(pip), "prat: barn skal ikke høre om dette");
	const int ny = g.NyFolk("Eva", 19, 15); g.tikk += (AARSDAGER + 1) * DOGN; for (int i = 0; i < 9; ++i) g.Fortell(*g.Finn(id[2]), *g.Finn(ny)); KREV(!g.minnebok.folk.count(ny), "prat: gamle nyheter går ikke rundt for alltid");
	// et drap ingen så: først vet ingen hvem, så dømmer bygda feil person, og til slutt kommer sannheten
	feide::Sak sak; sak.offer = id[3]; sak.skyldig = id[0]; sak.skyldigNavn = "Ada"; g.uvenner.saker = {sak}; skjer(FH::Mord, -1, id[3]); const int d = Hendt(g, MS::Drap, id[3]); const auto alle = [&](int hvem, int tiltro) { for (const int i : {id[0], id[1], id[2]}) { const Minne* q = minner::Vet(g.minnebok, i, d); if (!q || q->tror.id != hvem || (tiltro && q->tiltro != tiltro)) return false; } return true; };
	KREV(d && alle(-1, 0) && !minner::Vet(g.minnebok, id[3], d) && har(id[1], "Dag was killed") && har(id[0], "Dag was killed") && minner::Sannhet(g.minnebok, d)->av.id == id[0], "drap: ingen vet hvem"); skjer(FH::Overbevist, id[1], id[3]); KREV(alle(id[1], 80) && har(id[2], "Dag was killed by Bo") && minner::Vet(g.minnebok, id[0], d)->kilde != Kilde::Gjorde, "drap: feil person");
	skjer(FH::Avslort, id[0], id[3]); KREV(alle(id[0], 100) && har(id[2], "Dag was killed by Ada") && har(id[0], "I killed Dag"), "drap: sannheten"); skjer(FH::Tilstod, id[0], id[3]); { FH h; h.slag = FH::Dommen; h.a = id[0]; h.b = id[3]; h.dom = feide::Dom::Forvist; m.hendelser = {h}; g.Husk(m); } KREV(har(id[0], "I confessed") && har(id[0], "The town judged me"), "drap: dommen"); g.uvenner.saker.clear();
	Likt(g, "feider");
}

// I spillet, uten at noen kaller Fortell: et skjult minne sprer seg når folk snakker sammen
static void Praten()
{
	Bygd g; g.NyDal(4); for (auto& [id, t] : g.ting) if (t.slag == Slag::Lager) { g.GiVarer(id, KAAL, 100); break; } const int a = g.folk[0].id; const minner::Hvem en = [&] { minner::Hvem h; h.id = a; return h; }();
	const int nr = g.Husk(MS::Gave, By(0), "Oakrest", en, g.folk[0].navn, {{a, Kilde::Saa}}, true); int foer = 1; for (int d = 0; d < 6; ++d) { for (int t = 0; t < DOGN; ++t) g.Tikk(); foer = std::max(foer, Vetdet(g, nr)); } printf("  %d av %d visste det etter seks dager med prat\n", foer, Voksne(g)); KREV(foer > 1, "prat: ingen fortalte det");
}

static void Naboene()
{
	Bygd g; g.NyVerden(3, 41); Juks::NyVoksen(g, true, false, 0, 0); KREV(g.utland.byer.size() > 1, "naboer: ingen byer"); if (g.utland.byer.size() < 2) return;
	const int id = g.folk[0].id; const auto mener = [&](int by) { return minner::Mener(g.minnebok, id, By(by), g.Dag()).tall; }; const auto morgen = [&] { g.tikk += DOGN; g.Minnemorgen(); };
	{ nabo::Nyhet n; n.slag = nabo::Nyhet::Hjelper; n.by = 0; n.gods[nabo::Mat] = 5; g.Husk(n); KREV(mener(0) == 0, "naboer: ingen vet det før neste morgen"); morgen(); KREV(mener(0) > 0 && Hendt(g, MS::Mat), "naboer: mat i nød huskes"); }
	const int godt = mener(0); { allianse::Nytt n; n.slag = allianse::Nytt::Brutt; n.by = 0; n.slutt = allianse::Slutt::Handel; g.Husk(n); morgen(); KREV(mener(0) >= godt - 2, "naboer: ingen er sint på dem når det var vi som sviktet"); n.slutt = allianse::Slutt::Tillit; g.Husk(n); morgen(); KREV(mener(0) < godt - 5, "naboer: de brøt avtalen"); }
	{ nabo::Nyhet n; n.slag = nabo::Nyhet::Hjem; n.by = 1; n.ranet = true; g.Husk(n); morgen(); KREV(mener(1) < 0, "naboer: tyveri"); }
	krigsfolk::Hendelse h; h.by = 1; h.fremmed = "Ulf"; for (const auto s : {krigsfolk::Hendelse::Hjelper, krigsfolk::Hendelse::Dode, krigsfolk::Hendelse::Hjem}) { h.slag = s; h.a = s == krigsfolk::Hendelse::Hjelper ? id : -1; g.Husk(h); } morgen(); KREV(Hendt(g, MS::FangeIlle) && Hendt(g, MS::FangeGodt), "naboer: fanger");
	// en avtale som holder i ett år
	allianse::Inngaa(g.allianser, g.utland, 0, g.Dag()); KREV(!Hendt(g, MS::AvtaleHoldt), "naboer: for tidlig"); for (int d = 0; d < AARSDAGER; ++d) morgen(); KREV(Hendt(g, MS::AvtaleHoldt), "naboer: et år med avtalen huskes"); Likt(g, "naboer");
}

static void Vintrene()
{
	for (int sultne : {0, 1, 4})
	{
		Bygd g = Tomt(); for (int i = 0; i < 6; ++i) g.NyFolk("F" + std::to_string(i), 14 + i, 14); g.folk[1].barn = true; g.tikk = (4 * AARSDAGER - 2) * DOGN; KREV(g.Tid() == Aarstid::Vinter, "vinter: feil dag"); for (int i = 0; i < sultne; ++i) g.folk[size_t(i)].liv.sult = livslop::VARSLET;
		g.Minnemorgen(); KREV(int(g.sultet.size()) == sultne, "vinter: hvem som sultet"); Likt(g, "vinter"); while (g.Tid() == Aarstid::Vinter) g.tikk += DOGN; g.Minnemorgen(); const int nr = Hendt(g, MS::Sultevinter); KREV((nr > 0) == (sultne == 4) && g.sultet.empty(), "vinter: " + std::to_string(sultne) + " sultne av seks");
		if (nr) { const Minne *a = minner::Vet(g.minnebok, g.folk[0].id, nr), *b = minner::Vet(g.minnebok, g.folk[1].id, nr), *c = minner::Vet(g.minnebok, g.folk[5].id, nr); KREV(a && b && c && a->kilde == Kilde::Rammet && c->kilde == Kilde::Saa && b->varer == 2 * a->varer, "vinter: barnet husker lengst"); g.tikk += DOGN; g.Minnemorgen(); KREV(Hendt(g, MS::Sultevinter) == nr, "vinter: to ganger"); }
	}
}

static void Slagene()
{
	int slag = 0, falt = 0, brent = 0; for (uint32_t fro = 1; fro <= 6; ++fro)
	{
		Bygd g; g.NyVerden(fro, 41); for (int i = 0; i < 6; ++i) Juks::NyVoksen(g, i % 2 != 0, false, 0, 0); const Ting b = g.ting.at(g.Alle(Slag::Baal)[0]); for (int r = 3, n = 0; r < 16 && n < 4; ++r) for (int x = -r; x <= r && n < 4; x += 6) if (Juks::Sett(g, Slag::Hus, b.x + x, b.y + r) >= 0) ++n;
		for (const Vare v : {VED, KAAL, FISK, STEIN}) Juks::Gi(g, v, 90);
		while (g.tikk % DOGN != DOGN - 30) g.Tikk();
		const int by = Juks::Angrep(g, 8, true); if (by < 0) continue;
		const size_t graver = g.graver.size(); for (int t = 0; t < DOGN - 1 && (t < 60 || g.strid.flokk); ++t) g.Tikk(); const int nr = Hendt(g, MS::Angrep); KREV(nr && minner::Sannhet(g.minnebok, nr)->av.by == by, "slag: ingen husker angrepet"); if (!nr) continue;
		++slag; size_t doede = 0; for (const auto& [n, h] : g.minnebok.hendt) doede += h.slag == MS::Drap || h.slag == MS::Forsvarslos; KREV(doede == g.graver.size() - graver, "slag: hver som falt, huskes én gang"); falt += int(doede); brent += Hendt(g, MS::Brann) > 0; KREV((Hendt(g, MS::Brann) > 0) == (g.teller.husbrent > 0), "slag: brannen");
		KREV(minner::Mener(g.minnebok, g.folk[0].id, By(by), g.Dag()).tall < 0, "slag: ingen er sint på byen"); for (int t = 0; t < DOGN; ++t) g.Tikk(); KREV(Vetdet(g, nr) == Voksne(g), "slag: alle vet det dagen etter"); Likt(g, "slag");
		// stemmene om en allianse kommer fra minnene, og en gammel lagring glemmer ikke krigen
		const auto ja = [&](const Bygd& q) { return q.Stemmer(by).stemmer[1]; }; Bygd glemt; KREV(glemt.Last(g.Lagre()), "slag: lagring"); glemt.minnebok = {}; KREV(ja(g) <= ja(glemt), "slag: de som husker angrepet, er blidere");
		Bygd gammel; KREV(gammel.Last(Uten(g.Lagre())), "gammel lagring: skal kunne lastes"); int sinte = 0, foer = 0; for (const Folk& f : gammel.folk) { sinte += minner::Mener(gammel.minnebok, f.id, By(by), gammel.Dag()).tall < 0; foer += hevn::MotBy(g.hevner, f.id, by) > 0; } KREV(sinte == foer && (foer > 0 || !doede), "gammel lagring: sinnet ble borte"); Likt(gammel, "gammel lagring");
	}
	printf("  %d slag, %d falt, %d med brann\n", slag, falt, brent); KREV(slag > 3 && falt && brent, "slag: for lite skjedde");
}

int main()
{
	Feidene(); Praten(); Naboene(); Vintrene(); Slagene(); Drapet();
	printf("%lld sjekker, %d feil\n", sjekker, feil); return feil ? 1 : 0;
}
