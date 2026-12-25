#include "Skatt.h"
#include "Bygd.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::skatt
{
static int Klem(int n) { return std::clamp(n, 0, 100); }
Avtale Ny(int falt, int tillit, int dag) { Avtale a; a.uro = a.kjentUro = Klem(START + std::min(FALNE_MEST, falt * FALNE)); a.siden = a.kjentDag = dag; a.falt = falt; a.tillit = tillit; return a; }
int Del(const Avtale& a) { return a.sluttet ? 0 : DEL[a.trinn] * (a.uro >= SINTE ? 2 : 1); }
void Sett(Avtale& a, int trinn) { trinn = std::clamp(trinn, 0, TRINN - 1); a.uro = Klem(a.uro + (trinn - a.trinn) * LETTE); a.trinn = trinn; }
void Sesong(Avtale& a, bool sulter, bool syke) { if (!a.sluttet) a.uro = Klem(a.uro + UROEN[a.trinn] + (sulter ? SULT : 0) + (syke ? SYKE : 0)); }
void Hjulpet(Avtale& a, int tillit, int dag) { if (const int n = tillit - a.tillit; n >= GAVE) { a.uro = Klem(a.uro - std::min(HJELP, n)); a.hjulpet = dag; } a.tillit = tillit; }

std::string Tekst(Nytt n, const std::string& by)
{
	switch (n)
	{
	case Nytt::Betaler: return by + " will pay us tribute every season"; case Nytt::Mindre: return "Most of us want to ask less of " + by; case Nytt::Slipper: return "Most of us want to let " + by + " go free. They pay no more tribute"; case Nytt::Fri: return "We let " + by + " go free. They will remember it";
	case Nytt::Slutter: return by + " has stopped paying tribute. If they stay this angry, they will rise against us"; case Nytt::Igjen: return by + " pays tribute again"; case Nytt::Opproer: return by + " has risen against us"; default: return "";
	}
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << b.l.size() << ' '; for (const auto& [by, a] : b.l) { o << by << ' ' << a.trinn << ' ' << a.uro << ' ' << a.siden << ' ' << a.falt << ' ' << a.tillit << ' ' << a.sluttet << ' ' << a.hjulpet << ' ' << a.kjentUro << ' ' << a.kjentDag << ' ' << a.kjentSult << ' ' << a.kjentSyk << ' '; for (const int g : a.sist) o << g << ' '; }
}
bool Les(std::istream& i, Bok& ut, int byer)
{
	Bok b; size_t n = 0; if (!(i >> n) || n > size_t(byer)) return false;
	while (n--)
	{
		int by = -1; Avtale a; i >> by >> a.trinn >> a.uro >> a.siden >> a.falt >> a.tillit >> a.sluttet >> a.hjulpet >> a.kjentUro >> a.kjentDag >> a.kjentSult >> a.kjentSyk; for (int& g : a.sist) i >> g;
		if (!i || by < 0 || by >= byer || a.trinn < 0 || a.trinn >= TRINN || a.falt < 0 || a.uro != Klem(a.uro) || a.kjentUro != Klem(a.kjentUro) || !b.l.emplace(by, a).second) return false;
	}
	ut = std::move(b); return true;
}
}

// ------------------------------------------------ koblet til bygda
namespace gard
{
void Bygd::Fortell(skatt::Nytt n, int by)
{
	byskjerm::Linje l; l.dag = l.hendte = Dag(); l.by = by; l.slag = n == skatt::Nytt::Slutter || n == skatt::Nytt::Opproer ? nabo::Nyhet::Varsler : n == skatt::Nytt::Igjen || n == skatt::Nytt::Betaler ? nabo::Nyhet::Skatt : nabo::Nyhet::Paavei; l.ord = skatt::Tekst(n, utland.byer[size_t(by)].navn); dagbok.Legg(l); bynytt.push_back(l);
}

// Etter en krig om skatt som vi vant
void Bygd::Betalerskatt(int by, int falt) { const nabo::By& b = utland.byer[size_t(by)]; if (b.lever && b.skatt > Dag()) skattbok.l[by] = skatt::Ny(falt, b.tillit, Dag()); }

// Hver morgen, etter at varene er kommet
void Bygd::Skattemorgen(const std::vector<nabo::Nyhet>& nytt)
{
	using skatt::Nytt; const int dag = Dag(); for (int i = 0; i < int(utland.byer.size()); ++i) if (const nabo::By& b = utland.byer[size_t(i)]; b.lever && b.skatt > dag && !skattbok.l.count(i)) skattbok.l[i] = skatt::Ny(0, b.tillit, dag); // fra en eldre lagring
	const bool sesong = dag % tall::AARSDAGER == 0; for (auto it = skattbok.l.begin(); it != skattbok.l.end();)
	{
		const int nr = it->first; skatt::Avtale& a = it->second; nabo::By& b = utland.byer[size_t(nr)]; if (!b.lever || b.skatt <= dag) { it = skattbok.l.erase(it); continue; } // de er borte, eller vi har angrepet dem igjen
		b.skatt = dag + nabo::AAR; b.fred = std::max(b.fred, dag + 2); skatt::Hjulpet(a, b.tillit, dag); // det varer til noen gjør slutt på det
		const nabo::Nyhet* kom = nullptr; for (const nabo::Nyhet& n : nytt) if (n.slag == nabo::Nyhet::Skatt && n.by == nr) kom = &n;
		if (kom) std::copy_n(kom->gods, int(nabo::GODS), a.sist);
		if (sesong)
		{
			if (a.sluttet && a.uro < skatt::NEKTER) { a.sluttet = 0; Fortell(Nytt::Igjen, nr); }
			else if (a.sluttet) { it = skattbok.l.erase(it); Fortell(Nytt::Opproer, nr); std::vector<nabo::Nyhet> ut; nabo::Opproer(utland, Vi(), nr, ut); for (const nabo::Nyhet& n : ut) Fortell(n); continue; }
			else
			{
				skatt::Sesong(a, b.sult > 0, b.syk > 0); if (a.uro >= skatt::NEKTER) { a.sluttet = dag; Fortell(Nytt::Slutter, nr); }
				else if (Stemmer(avgjorelse::Slag::Skatt, nr, true, a.trinn).valg == 0) // de voksne her har siste ordet
				{
					if (!a.trinn) { ++it; Slippfri(nr, Nytt::Slipper); continue; }
					skatt::Sett(a, a.trinn - 1); Fortell(Nytt::Mindre, nr);
				}
			}
		}
		if (kom || (sesong && a.sluttet == dag) || utland.vet[size_t(nr)].dag == dag) { a.kjentUro = a.uro; a.kjentDag = dag; a.kjentSult = b.sult > 0; a.kjentSyk = b.syk > 0; } // de som kommer med varene, forteller hvordan det er
		++it;
	}
}
void Bygd::Slippfri(int by, skatt::Nytt n) { if (!skattbok.l.erase(by)) return; nabo::Frigi(utland, by, skatt::FRI); Fortell(n, by); }

// Spilleren ber om mer eller mindre. Mer går bare når de fleste her er enige
bool Bygd::KanKreve(int by, int trinn) const { const auto a = skattbok.l.find(by); return a != skattbok.l.end() && trinn >= 0 && trinn < skatt::TRINN && (trinn <= a->second.trinn || Stemmer(avgjorelse::Slag::Skatt, by, true, trinn).valg == 1); }
bool Bygd::Krevskatt(int by, int trinn)
{
	if (trinn < 0) { if (!skattbok.l.count(by)) return false; Slippfri(by, skatt::Nytt::Fri); return true; }
	if (!KanKreve(by, trinn)) return false; skatt::Avtale& a = skattbok.l[by]; const int foer = a.uro; skatt::Sett(a, trinn); a.kjentUro = std::clamp(a.kjentUro + a.uro - foer, 0, 100); return true;
}

// Det siden på skjermen viser. Bare det bygda vet
byskjerm::Skatteside Bygd::Skattesiden(int by) const
{
	byskjerm::Skatteside p; const auto i = skattbok.l.find(by); if (i == skattbok.l.end()) return p; const skatt::Avtale& a = i->second; const avgjorelse::Spm om = Om(avgjorelse::Slag::Skatt, by); const std::string& navn = utland.byer[size_t(by)].navn;
	p.betaler = true; p.trinn = a.trinn; p.uro = a.kjentUro; p.alder = std::max(0, Dag() - a.kjentDag); p.sluttet = a.sluttet > 0; p.neste = tall::AARSDAGER - Dag() % tall::AARSDAGER; std::copy_n(a.sist, int(nabo::GODS), p.gods); for (int t = 0; t < skatt::TRINN; ++t) p.kan[t] = KanKreve(by, t);
	if (a.trinn > skatt::VANLIG) p.grunner.push_back({"We ask for a lot", true}); if (a.falt) p.grunner.push_back({std::to_string(a.falt) + " of theirs died in the war", true}); if (a.kjentSult) p.grunner.push_back({"They are hungry", true}); if (a.kjentSyk) p.grunner.push_back({"Many of them are ill", true});
	if (a.trinn < skatt::VANLIG) p.grunner.push_back({"We only ask for a little", false}); if (a.hjulpet && Dag() - a.hjulpet < nabo::AAR) p.grunner.push_back({"We have helped " + navn, false});
	const avgjorelse::Utfall u = Stemmer(om.slag, by, true, a.trinn); p.ja = u.stemmer[1]; p.nei = u.stemmer[0]; for (const avgjorelse::Svar& s : u.svar) for (const Folk& f : folk) if (f.id == s.id) p.stemmer.push_back({f.navn, s.valg == 1, s.poeng, tegn::Hvorfor(tegnbok, s, om)});
	std::stable_sort(p.stemmer.begin(), p.stemmer.end(), [](const auto& x, const auto& y) { return x.ja != y.ja ? !x.ja : x.poeng > y.poeng; }); return p;
}
}
