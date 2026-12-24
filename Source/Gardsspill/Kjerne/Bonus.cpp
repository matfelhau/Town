#include "Bygd.h"

// Fordelene folk velger når de blir flinke (Kunnen.h), og hva de gjør i arbeidet. Folk velger selv, etter hvem de er. Spilleren ser dem, men bestemmer dem ikke.
// En ny fordel som skal virke: ta den i bruk her eller der arbeidet blir ferdig, og sett virker i tabellen i Kunnen.cpp. Det som ikke virker, velges aldri
namespace gard
{
using K = kunnen::Slag;
constexpr int FAA = 12;                           // er det flere enn dette i bygda, blir bare fordelene fra den andre grensen beskjeder
constexpr int NYLIG = 300;                        // er ferdigheten mer enn dette over grensen, kunne personen det alt da hen kom, og da er det ingen nyhet

int Bygd::Bonus(const Folk& f, K s) const { if (s == K::Ingen || fordeler.folk.empty()) return 0; const auto i = fordeler.folk.find(f.id); return i == fordeler.folk.end() ? 0 : kunnen::Bonus(i->second, s); }

std::vector<std::string> Bygd::Bonusene(const Folk& f, person::Fag fag) const
{
	std::vector<std::string> l; const auto i = fordeler.folk.find(f.id); if (i == fordeler.folk.end() || fag <= person::Fag::Ingen || fag >= person::Fag::Antall) return l;
	for (const K s : i->second.valgt[size_t(fag)]) if (s != K::Ingen) l.push_back(kunnen::Tekst(i->second, s));
	return l;
}

person::Fag Bygd::Bestefag(const Folk& f) const
{
	size_t best = 0; int fag = 0; for (int j = 1; j < person::FAG; ++j) if (const size_t n = Bonusene(f, person::Fag(j)).size(); n > best || (n && n == best && f.person.ferdighet[j] > f.person.ferdighet[fag])) { best = n; fag = j; }
	return person::Fag(fag);
}

// Hvor mye fortere det går, i prosent, for det personen holder på med nå
int Bygd::Fartsbonus(const Folk& f, const Ting* t) const
{
	switch (f.plan.jobb)
	{
	case Jobb::Hogg: return Bonus(f, K::HoggFort);
	case Jobb::Gruve: return Bonus(f, K::GravFort);
	case Jobb::Fiske: return Bonus(f, K::FiskFort) + (Tid() == Aarstid::Vinter ? Bonus(f, K::Isfiske) : 0);
	case Jobb::Dyrk: return f.plan.antall || !t ? 0 : Bonus(f, t->saadd ? K::VannFort : K::SaaFort);
	case Jobb::Bygg: return Bonus(f, K::ByggFort);
	case Jobb::Sank: return Bonus(f, K::SankFort);
	case Jobb::Skog: return Bonus(f, f.plan.sted >= 0 ? K::PlantFort : K::FellFort);
	case Jobb::Utforsk: return t && t->slag == Slag::Sted ? Bonus(f, K::UndersokFort) : 0;
	case Jobb::Smi: return Bonus(f, K::SmiFort);
	default: return 0;
	}
}

// Prosenten som en sjanse for én til, så det blir riktig i snitt også for små tall. Den som ikke har fordelen, bruker ikke av Slump
int Bygd::Mer(const Folk& f, K s, int n) { const int b = Bonus(f, s); return b ? n + (n * b + Slump(100)) / 100 : n; }
bool Bygd::Sparer(const Folk& f, K s) { const int b = Bonus(f, s); return b && Slump(100) < b; }

// Den som gjør ferdig bygget, får noe av materialene til overs. De legges på bakken og er ikke brukt
void Bygd::Spar(const Folk& f, Ting& t)
{
	for (const auto& [v, s] : {std::pair{VED, K::SparVed}, std::pair{STEIN, K::SparStein}}) if (const int b = Bonus(f, s); b && t.varer[v] > 0) if (const int n = (t.varer[v] * b + Slump(100)) / 100; n > 0) { t.varer[v] -= n; Dropp(f.x, f.y, v, n); }
}

void Bygd::NyeFordeler()
{
	for (const kunnenkobling::Valg& v : kunnenkobling::Tikk(fordeler, *this)) if (const Folk* f = Finn(v.id); f && f->person.ferdighet[int(v.fag)] < v.grense + NYLIG && (int(folk.size()) <= FAA || v.grense > kunnen::GRENSER[0]))
	{
		std::string hva = kunnen::Navn(v.slag); hva[0] = char(hva[0] - 'A' + 'a'); Si(Hendelse::Fordel, f->navn + " got better at work: " + hva, f); hendelser.back().fag = int(v.fag);
	}
}
}
