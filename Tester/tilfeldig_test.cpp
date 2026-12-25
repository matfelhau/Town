#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <random>
#include "provefro.h"
using namespace gard;
using behov::Ordre;

enum Valg { Oppgave, Arbeid, Beskjed, Unna, Bygge, Fjerne, Vent };
struct Trekk { Valg v; int a, b = 0, c = 0; };
using Spill = std::vector<Trekk>;

static std::string Sjekk(Bygd& g)
{
	long long n[VARER] = {};
	for (auto& [id, t] : g.ting) for (int v = 0; v < VARER; ++v)
	{
		if (t.varer[v] < 0) return "negativ beholdning";
		n[v] += t.varer[v];
	}
	for (auto& f : g.folk)
	{
		if (f.antall < 0 || f.antall > f.plass || (f.antall && (f.vare < 0 || f.vare >= VARER))) return "ugyldig last";
		if (f.antall) n[f.vare] += f.antall;
	}
	for (int v = 0; v < VARER; ++v) if (n[v] != g.laget[v] - g.brukt[v]) return "regnskap vare " + std::to_string(v);
	for (auto& f : g.folk)
	{
		auto inne = [&](int x, int y) { return x >= 0 && y >= 0 && x < g.B && y < g.H; };
		if (!inne(f.x, f.y) || !inne(f.tx, f.ty)) return "utenfor kartet";
		for (int id : {f.plan.maal, f.tilTomt, f.hytte}) if (id >= 0 && !g.ting.count(id)) return "borte ting";
		// Foreldre huskes også etter at de har dratt.
		for (int id : {f.partner, f.med, f.ordre == Ordre::Prat ? f.ordreMaal : -1,
			f.plan.gjor == Gjor::Dekk && f.plan.behov == int(behov::Slag::Prat) ? f.plan.hvor : -1})
			if (id >= 0 && !g.Finn(id)) return "borte person";
		for (int id : f.unna) if (!g.Finn(id)) return "borte person i unna";
	}
	return {};
}

static std::string SpillTrekk(Bygd& g, Trekk t)
{
	auto [v, a, b, c] = t;
	switch (v)
	{
	case Oppgave: g.JobbPaa(b, c); g.GiOppgave(a, b, c); break;
	case Arbeid: g.GiJobb(a, Jobb(b)); break;
	case Beskjed: g.GiOrdre(a, Ordre(b), c); break;
	case Unna: g.HoldUnna(a, b, c != 0); break;
	case Bygge:
		if (g.KanBygge(Slag(a), b, c) != (g.Hindring(Slag(a), b, c) == Byggfeil::Ingen)) return "ulik hindring";
		g.Bygg(Slag(a), b, c); break;
	case Fjerne: g.Fjern(a); break;
	case Vent: for (int i = 0; i < a; ++i) g.Tikk(); break;
	}
	return Sjekk(g);
}

static Bygd Start(int fro)
{
	Bygd g;
	if (fro % 2) g.NyDal(fro); else g.NyVerden(fro);
	return g;
}

static std::string Gjenta(int fro, const Spill& spill)
{
	auto g = Start(fro);
	for (auto t : spill) if (auto feil = SpillTrekk(g, t); !feil.empty()) return feil;
	return {};
}

static void Meld(int fro, Spill spill, const std::string& feil)
{
	for (size_t n = spill.size() / 2; n; n /= 2)
		for (size_t i = 0; i + n <= spill.size();)
		{
			Spill kortere = spill;
			kortere.erase(kortere.begin() + i, kortere.begin() + i + n);
			if (Gjenta(fro, kortere) == feil) { spill.swap(kortere); i = 0; }
			else ++i;
		}
	const char* navn[] = {"GiOppgave", "GiJobb", "GiOrdre", "HoldUnna", "Bygg", "Fjern", "Tikk"};
	std::cerr << feil << ", frø " << fro << ", " << spill.size() << " handlinger\n";
	for (auto [v, a, b, c] : spill) std::cerr << navn[v] << " " << a << " " << b << " " << c << "\n";
}

int main(int argc, char** argv)
{
	Provefro valg{1,16};
	if (!valg.Les(argc, argv)) return 2;
	// Bygd::Fjern slettet tomta uten å rydde i planen til den som bygde.
	// Numrene følger hvor mye som vokser på kartet: tomta får det første etter folkene.
	const auto foerst = Start(1);
	const Spill kjent = {{Arbeid,foerst.folk.front().id,int(Jobb::Bygg)}, {Bygge,int(Slag::Hus),28,18}, {Vent,37}, {Fjerne,foerst.folk.back().id + 1}};
	if (auto resultat = Gjenta(1, kjent); !resultat.empty()) { std::cerr << "Fjern etterlater mål hos byggeren: " << resultat << "\n"; return 1; }
	for (int nr = 0; nr < valg.antall; ++nr)
	{
		const int fro = valg.forste + nr;
		auto g = Start(fro);
		std::mt19937 rng(fro);
		auto velg = [&](int n) { return int(rng() % n); };
		auto folk = [&] { return g.folk.empty() || !velg(6) ? 99999999 : g.folk[velg(int(g.folk.size()))].id; };
		Spill spill;
		for (int i = 0; i < 120; ++i)
		{
			const int id = folk();
			if (g.folk.empty()) { std::cerr << "Ingen folk, frø " << fro << "\n"; return 1; }
			const auto& f = g.folk.front();
			int x = f.x + velg(17) - 8, y = f.y + velg(17) - 8;
			if (!velg(6)) x = -1;
			if (!velg(6)) y = g.H;
			const Slag bygg[] = {Slag::Lager, Slag::Aaker, Slag::Hus, Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Tre};
			int fjern = -1;
			for (Slag s : {Slag::Tomt, Slag::Aaker}) if (!g.Alle(s).empty()) fjern = g.Alle(s).back();
			// Fjerning under arbeid prøves særskilt ovenfor.
			for (auto& a : g.folk) if (a.plan.maal == fjern || a.tilTomt == fjern) fjern = -1;
			const int ordre = velg(int(Ordre::Antall) + 2) - 1;
			Trekk valg[] = {{Oppgave,id,x,y}, {Arbeid,id,velg(int(Jobb::Antall)+2)-1},
				{Beskjed,id,ordre,ordre == int(Ordre::Gaa) ? y*g.B+x : folk()}, {Unna,id,folk(),velg(2)},
				{Bygge,int(bygg[velg(6)]),x,y}, {Fjerne,fjern}, {Vent,1+velg(90)}};
			Trekk t = valg[velg(7)];
			if (i && spill.back().v == Bygge && !velg(3)) t = spill.back();
			spill.push_back(t);
			if (auto feil = SpillTrekk(g, t); !feil.empty()) { Meld(fro, spill, feil); return 1; }
		}
	}
	std::cout << valg.antall << (valg.antall == 1 ? " bygd, " : " bygder, ") << 120LL*valg.antall << " handlinger OK\n";
}
