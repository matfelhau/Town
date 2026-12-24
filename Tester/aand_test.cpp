// Byens ånd koblet til bygda: hvor mye innflytelse en by gir, hvem som ser tegnene, og at alt følger med i lagringen. Prisen og vekten prøves i innflytelse_test.
//   g++ -std=c++20 -O2 -pthread Tester/aand_test.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/aand && /tmp/aand
#include "../Source/Gardsspill/Kjerne/Juks.h"
#include "../Source/Gardsspill/Kjerne/Provespiller.h"
#include <cstdio>
#include <set>
#include <sstream>
#include <string>
using namespace gard; using aand::Tegn; using aand::Nei; using innflytelse::Sak;
static int feil = 0; static long long sjekker = 0;
static void Krev(bool ok, const std::string& s) { ++sjekker; if (!ok && feil++ < 12) printf("  FEIL: %s\n", s.c_str()); }
static bool Likt(const Bygd& g) { Bygd k; const std::string s = g.Lagre(); return k.Last(s) && k.Lagre() == s && k.aand == g.aand; }
static long long Finnes(const Bygd& g, int v) { long long n = 0; for (const auto& [id, t] : g.ting) n += t.varer[v]; for (const Folk& f : g.folk) if (f.vare == v) n += f.antall; return n; }

/** Går fram til t kan sendes, høyst et døgn. */
static bool Vent(Bygd& g, Tegn t) { for (int i = 0; i < DOGN; ++i) { if (aand::Hindring(g, t, Sak::Fred) == Nei::Ingen) return true; g.Tikk(); } return false; }

static void Opptjening()
{
	int minst = 1 << 30, mest = 0;
	for (int fro = 1; fro <= 6; ++fro)
	{
		Bygd g; g.NyVerden(uint32_t(fro) * 7919u); Provespiller p; const std::string hvor = "verden " + std::to_string(fro); Krev(g.aand == aand::Aand(), hvor + ": en ny bygd har ingen innflytelse"); int inn = 0, fulle = 0, dager = 0, tomme = 0;
		for (int t = 0; t < 4 * AARSDAGER * DOGN; ++t)
		{
			const int for1 = g.aand.konto.poeng, dag = g.Dag(); p.Tikk(g, 100); g.Tikk(); g.hendelser.clear(); const int ny = g.aand.konto.poeng - for1;
			if (g.Dag() == dag) { Krev(ny == 0, hvor + ": poeng midt på dagen"); continue; }
			++dager; inn += ny; tomme += ny == 0; Krev(ny >= 0 && ny <= innflytelse::PER_DAG && g.aand.konto.dag == g.Dag(), hvor + ": morgenen er ikke gjort opp én gang"); fulle += g.aand.konto.poeng == innflytelse::TAK;
			if (dag % 9 == 0) { Krev(Likt(g), hvor + ": lagringen ble endret dag " + std::to_string(dag)); g.aand.konto.poeng = 0; }
		}
		printf("  verden %d: %d folk, %d poeng på %d dager, %d dager uten\n", fro, int(g.folk.size()), inn, dager, tomme); minst = std::min(minst, inn * 100 / dager); mest = std::max(mest, inn * 100 / dager);
	}
	Krev(minst >= 50, "en by som har det bra, gir for lite innflytelse"); Krev(mest <= 300, "for mye innflytelse");
}

static void Tegnene()
{
	for (int fro = 1; fro <= 12; ++fro)
	{
		Bygd g; g.NyDal(uint32_t(fro) * 31u); const std::string hvor = "dal " + std::to_string(fro); for (int i = 0; i < 8; ++i) g.NyFolk("F" + std::to_string(i), g.folk[0].x, g.folk[0].y); const int barn = Juks::NyttBarn(g, g.folk[0].id, g.folk[0].x, g.folk[0].y); for (int i = 0; i < 200; ++i) g.Tikk();
		Krev(g.SendTegn(Tegn::Fugl, Sak::Krig).nei == Nei::Poeng && g.aand.sendt.empty(), hvor + ": et tegn uten poeng"); g.aand.konto.poeng = innflytelse::TAK;
		for (int nr = 0; nr < int(Tegn::Antall); ++nr)
		{
			const Tegn t = Tegn(nr); const std::string her = hvor + ", tegn " + std::to_string(nr); if (!Vent(g, t)) { Krev(false, her + ": kunne aldri sendes"); continue; }
			const auto mulige = aand::Mulige(g, t); const int poeng = g.aand.konto.poeng, nylige = aand::Nylige(g.aand, g.Dag()); long long varer[VARER]; for (int v = 0; v < VARER; ++v) varer[v] = Finnes(g, v);
			Bygd to; Krev(to.Last(g.Lagre()), her + ": kan ikke lastes"); const aand::Svar a = g.SendTegn(t, Sak::Fred), b = to.SendTegn(t, Sak::Fred);
			Krev(a.nei == Nei::Ingen && a.vekt > 0 && poeng - g.aand.konto.poeng == nr + 1, her + ": feil pris"); Krev(a.vekt == std::max(innflytelse::MINSTE_VEKT, innflytelse::VEKT - nylige) * (nr + 1), her + ": feil vekt"); Krev(a.saa == b.saa && a.vekt == b.vekt && g.Lagre() == to.Lagre(), her + ": et annet svar etter lasting");
			Krev(!a.saa.empty() && std::set<int>(a.saa.begin(), a.saa.end()).size() == a.saa.size(), her + ": ingen så det, eller noen så det to ganger"); for (const int id : a.saa) Krev(id != barn && std::find(mulige.begin(), mulige.end(), id) != mulige.end(), her + ": sett av en som ikke kunne se det");
			if (t == Tegn::Drom) Krev(a.saa.size() == 1, her + ": flere drømte"); if (t == Tegn::Baal) Krev(a.saa == mulige, her + ": noen ved bålet så det ikke"); for (int v = 0; v < VARER; ++v) Krev(varer[v] == Finnes(g, v), her + ": varer ble endret"); Krev(Likt(g), her + ": lagringen");
		}
		// én bestemt drømmer
		if (Vent(g, Tegn::Drom)) { const int id = aand::Mulige(g, Tegn::Drom).back(); const auto s = g.SendTegn(Tegn::Drom, Sak::Krig, id); Krev(s.saa == std::vector<int>{id}, hvor + ": drømmen gikk til feil person"); Krev(g.SendTegn(Tegn::Drom, Sak::Krig, barn).nei == Nei::IngenSover && g.SendTegn(Tegn::Drom, Sak::Krig, 99999).nei == Nei::IngenSover, hvor + ": en drøm til et barn eller ingen"); }
		if (g.Natt()) Krev(g.SendTegn(Tegn::Fugl, Sak::Fred).nei == Nei::Natt, hvor + ": en fugl om natten");
		for (int n : {-1, int(Tegn::Antall)}) Krev(g.SendTegn(Tegn(n), Sak::Fred).nei == Nei::Ugyldig, hvor + ": et tegn som ikke finnes"); Krev(g.SendTegn(Tegn::Fugl, Sak::Antall).nei == Nei::Ugyldig, hvor + ": en sak som ikke finnes");
		// mange tegn teller mindre, og etter noen dager teller de som før
		g.aand.konto.poeng = innflytelse::TAK; int sist = 1 << 30; for (int i = 0; i < 6; ++i) if (Vent(g, Tegn::Fugl)) { const int v = g.SendTegn(Tegn::Fugl, Sak::Fred).vekt; Krev(v > 0 && v <= sist, hvor + ": gjentatte tegn teller mer"); sist = v; }
		Krev(sist == innflytelse::MINSTE_VEKT, hvor + ": mange tegn på rad teller fortsatt mye"); for (int i = 0; i < aand::NYLIG * DOGN; ++i) g.Tikk(); Krev(g.aand.sendt.empty() && Vent(g, Tegn::Fugl) && g.SendTegn(Tegn::Fugl, Sak::Fred).vekt == innflytelse::VEKT, hvor + ": gamle tegn glemmes ikke");
	}
}

/** Sult og død gir ingen poeng den morgenen, og det gjør det dagen etter igjen. */
static void Vondt()
{
	Bygd g; g.NyVerden(7919u); Provespiller p; const auto morgen = [&] { const int d = g.Dag(), n = g.aand.konto.poeng; while (g.Dag() == d) { p.Tikk(g, 100); g.Tikk(); g.hendelser.clear(); } return g.aand.konto.poeng - n; };
	for (int i = 0; i < 4; ++i) morgen(); Krev(morgen() > 0, "en vanlig dag gir poeng"); for (int i = 0; i < 100; ++i) g.Tikk(); Krev(Juks::Do(g, g.folk.back().id, person::Dodsfall::Sykdom), "ingen døde"); Krev(morgen() == 0, "poeng samme døgn som noen døde");
	for (Folk& f : g.folk) f.sult = 0; g.Tikk(); Krev(morgen() == 0, "poeng etter et døgn med sult"); int igjen = 0; for (int i = 0; i < 5; ++i) igjen += morgen(); Krev(igjen > 0, "bygda får aldri poeng igjen");
}

// Den som dør det første døgnet, teller like mye som senere
static void Foerstedoegn()
{
	for (int dag = 1; dag <= 2; ++dag) for (const bool dod : {false, true})
	{
		Bygd g; Juks::Lag(g, Juks::Oppsett::Stor, 1, 0); for (int i = 0; i < dag * DOGN - 1; ++i) g.Tikk(); const int foer = g.aand.konto.poeng; const size_t graver = g.graver.size();
		if (dod) Krev(Juks::Do(g, g.folk.front().id, person::Dodsfall::Angrep), "en dør"); g.Tikk(); const int fikk = g.aand.konto.poeng - foer; Krev(g.graver.size() == graver + size_t(dod) && g.aand.graver == int(g.graver.size()), "gravene"); Krev(dod ? fikk == 0 : fikk > 0, "døgn " + std::to_string(dag) + (dod ? " med" : " uten") + " dødsfall ga " + std::to_string(fikk));
	}
}

static void Lagringen()
{
	Bygd g; g.NyDal(3); const std::string uten = g.Lagre(); Krev(uten.find("DEL AAND") == std::string::npos, "en ny bygd lagrer ikke noe den ikke har"); Bygd k; k.aand.konto.poeng = 9; Krev(k.Last(uten) && k.aand == aand::Aand(), "en gammel lagring begynner på null");
	aand::Aand a; a.konto = {7, 4}; a.graver = 2; a.sendt = {{Tegn::Baal, Sak::Allianse, 3}, {Tegn::Fugl, Sak::Krig, 4}}; std::ostringstream o; aand::Skriv(o, a); aand::Aand b; { std::istringstream i(o.str()); Krev(aand::Les(i, b, 4) && a == b, "fram og tilbake"); }
	for (const char* s : {"", "1 7 4 2", "1 7 4 2 1 0 0", "1 7 4 2 1 3 0 3 ", "1 7 4 2 1 0 4 3 ", "1 7 4 2 1 0 0 5 ", "1 7 4 -2 0 ", "1 7 5 0 0 ", "1 31 4 0 0 ", "1 7 4 0 -1 ", "2 7 4 0 0 "}) { b = a; std::istringstream i(s); Krev(!aand::Les(i, b, 4) && a == b, std::string("skadet del ble lest: ") + s); }
	for (int n = 1; n <= int(Nei::IngenVedBaalet); ++n) Krev(*aand::Tekst(Nei(n)), "et nei uten tekst"); Krev(!*aand::Tekst(Nei::Ingen), "tekst når det går");
}

int main()
{
	Opptjening(); Tegnene(); Vondt(); Foerstedoegn(); Lagringen(); printf("AAND: %lld sjekker, %d feil\n", sjekker, feil); return feil != 0;
}
