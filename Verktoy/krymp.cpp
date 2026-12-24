// g++ -std=c++20 -O2 Verktoy/krymp.cpp Source/Gardsspill/Kjerne/*.cpp -o /tmp/krymp
// /tmp/krymp tilfeldig 7 > Tester/gjenta.cpp    (eller lik 11)
// Bygg gjenta.cpp med samme kjerne. Den skal feile til feilen er rettet.
#include <algorithm>
#include <stdexcept>
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <iostream>
#include <random>
#include "../Tester/provefro.h"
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

[[maybe_unused]] static std::string Gjenta(int fro, const Spill& spill)
{
	auto g = Start(fro);
	for (auto t : spill) if (auto feil = SpillTrekk(g, t); !feil.empty()) return feil;
	return {};
}

// Prøv først hele blokker. Etter siste vellykkede kutt prøves alle enkelttrekk på nytt.
template<class Liste, class SpillOm>
static void Krymp(Liste& l, const std::string& feil, SpillOm prov)
{
	const size_t forrige = l.size();
	if (prov(l) != feil) throw std::runtime_error("feilen lot seg ikke gjenta");
	for (size_t n = l.size(); n; n /= 2)
		for (size_t i = 0; i + n <= l.size();)
		{
			auto k = l; k.erase(k.begin() + i, k.begin() + i + n);
			if (prov(k) == feil) { l.swap(k); i = 0; }
			else i += std::min(n, l.size() - i);
		}
	if (prov(l) != feil) throw std::runtime_error("ustabil feil");
	std::cerr << feil << ": " << forrige << " -> " << l.size() << "\n";
}

[[maybe_unused]] static bool Tilfeldig(int fro)
{
	// Trekk i samme rekkefølge som i tilfeldig_test. Behold konkrete id-er og ruter ved omspill.
	auto g = Start(fro);
	std::mt19937 rng(fro);
	auto velg = [&](int n) { return int(rng() % n); };
	auto folk = [&] { return g.folk.empty() || !velg(6) ? 99999999 : g.folk[velg(int(g.folk.size()))].id; };
	Spill spill;
	for (int i = 0; i < 120; ++i)
	{
		const int id = folk();
		if (g.folk.empty()) { std::cerr << "Ingen folk, frø " << fro << "\n"; break; }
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
		const auto feil = SpillTrekk(g,t);
		if (feil.empty()) continue;
		Krymp(spill,feil,[&](const Spill& k) { return Gjenta(fro,k); });
		const char* navn[] = {"Oppgave","Arbeid","Beskjed","Unna","Bygge","Fjerne","Vent"};
		std::cout << "#define KRYMP_PROVE\n#include \"../Verktoy/krymp.cpp\"\nint main()\n{\n"
			<< "\tconst auto feil = Gjenta(" << fro << ", {\n";
		for (auto [v,p,q,r] : spill) std::cout << "\t\t{" << navn[v] << "," << p << "," << q << "," << r << "},\n";
		std::cout << "\t});\n\tif (!feil.empty()) std::cerr << feil << '\\n';\n\treturn !feil.empty();\n}\n";
		return true;
	}
	return false;
}

// lik_test bruker faste jobber. Handlingene etter start er å vente til et tikk,
// sammenlikne og eventuelt laste. Absolutte tikk beholder årstid og tid på døgnet.
struct Punkt { int tikk; bool last; };
static Bygd Dal(int fro)
{
	Bygd g; g.NyDal(fro); g.Bygg(Slag::Hus,23,18);
	const Jobb j[] = {Jobb::Bygg, Jobb::Hogg, Jobb::Gruve, Jobb::Baer};
	for (int i = 0; i < 4; ++i) g.GiJobb(g.folk.at(i).id,j[i]);
	return g;
}
static std::string Kontroller(Bygd& a, Bygd& b, Punkt p)
{
	while (a.tikk < p.tikk) { a.Tikk(); b.Tikk(); }
	const auto s = a.Lagre();
	if (s != b.Lagre()) return "ulik utvikling";
	if (p.last)
	{
		Bygd ny; if (!ny.Last(s) || ny.Lagre() != s) return "ulik etter lasting";
		b = std::move(ny);
	}
	return {};
}
[[maybe_unused]] static std::string Omspill(int fro, const std::vector<Punkt>& l)
{
	auto a = Dal(fro), b = Dal(fro);
	for (auto p : l) if (auto feil = Kontroller(a,b,p); !feil.empty()) return feil;
	return {};
}
[[maybe_unused]] static bool Lik(int fro)
{
	auto a = Dal(fro), b = Dal(fro); std::mt19937 r(fro);
	bool arbeid = false, frakt = false, sovn = false;
	std::vector<Punkt> l;
	for (int i = 1; i <= 4 * DOGN; ++i)
	{
		a.Tikk(); b.Tikk(); bool last = r() % 733 == 0;
		for (const auto& f : a.folk)
		{
			auto treff = [&](bool ja, bool& sett) { if (ja && !sett && r() % 7 == 0) last = sett = true; };
			treff(f.plan.gjor == Gjor::Arbeid && f.plan.igjen > 0 && !f.steg, arbeid);
			treff(f.antall > 0 && f.steg > 0, frakt);
			treff(f.plan.gjor == Gjor::Sov && !f.steg && a.Natt(), sovn);
		}
		if (!last && i % DOGN) continue;
		l.push_back({i,last});
		const auto feil = Kontroller(a,b,l.back());
		if (feil.empty()) continue;
		Krymp(l,feil,[&](const auto& k) { return Omspill(fro,k); });
		std::cout << "#define KRYMP_PROVE\n#include \"../Verktoy/krymp.cpp\"\nint main()\n{\n"
			<< "\tconst auto feil = Omspill(" << fro << ", {\n";
		for (auto p : l) std::cout << "\t\t{" << p.tikk << "," << p.last << "},\n";
		std::cout << "\t});\n\tif (!feil.empty()) std::cerr << feil << '\\n';\n\treturn !feil.empty();\n}\n";
		return true;
	}
	if (!arbeid || !frakt || !sovn) throw std::runtime_error("mangler arbeid, frakt eller søvn i selve forløpet");
	return false;
}

#ifndef KRYMP_PROVE
int main(int argc, char** argv)
{
	int fro = 0;
	if (argc != 3) { std::cerr << "Bruk: krymp tilfeldig|lik frø\n"; return 2; }
	const std::string_view metode(argv[1]), tall(argv[2]); const auto slutt = tall.data() + tall.size();
	const auto svar = std::from_chars(tall.data(),slutt,fro);
	if ((metode != "lik" && metode != "tilfeldig") || svar.ec != std::errc{} || svar.ptr != slutt || fro < 0) return 2;
	try
	{
		if (metode == "lik" ? Lik(fro) : Tilfeldig(fro)) return 0;
		std::cerr << "Ingen feil på frø " << fro << "\n"; return 1;
	}
	catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 2; }
}
#endif
