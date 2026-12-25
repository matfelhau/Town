#include "Aand.h"

#include "Bygd.h"

#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::aand
{
int Pris(Tegn t, innflytelse::Sak s) { return t >= Tegn::Fugl && t < Tegn::Antall ? innflytelse::Pris(s, int(t) + 1) : 0; }
int Nylige(const Aand& a, int dag) { return int(std::count_if(a.sendt.begin(), a.sendt.end(), [&](const Sendt& s) { return dag - s.dag < NYLIG; })); }

std::vector<int> Mulige(const Bygd& g, Tegn t, int hvem)
{
	std::vector<int> l;
	for (const Folk& f : g.folk)
	{
		if (f.barn) continue;
		const bool sover = f.plan.gjor == Gjor::Sov && f.bane.empty() && !f.steg; bool ser = false;
		switch (t)
		{
		case Tegn::Fugl: ser = !sover && !g.Natt(); break;
		case Tegn::Drom: ser = sover && (hvem == ALLE || hvem == f.id); break;
		case Tegn::Baal: if (!sover) for (const int id : g.Alle(Slag::Baal)) { const Ting& b = g.ting.at(id); ser |= std::max(std::abs(f.x - b.x), std::abs(f.y - b.y)) <= ILDLYS; } break;
		default: break;
		}
		if (ser) l.push_back(f.id);
	}
	return l;
}

Nei Hindring(const Bygd& g, Tegn t, innflytelse::Sak s, int hvem)
{
	if (!Pris(t, s)) return Nei::Ugyldig;
	if (g.strid.flokk) return Nei::Angrep;
	if (t == Tegn::Fugl && g.Natt()) return Nei::Natt;
	if (Mulige(g, t, hvem).empty()) return t == Tegn::Fugl ? Nei::IngenUte : t == Tegn::Drom ? Nei::IngenSover : Nei::IngenVedBaalet;
	return innflytelse::Kan(g.aand.konto, s, int(t) + 1) ? Nei::Ingen : Nei::Poeng;
}

const char* Tekst(Nei n)
{
	switch (n)
	{
	case Nei::Poeng: return "Not enough influence";
	case Nei::Angrep: return "Nobody looks for signs during an attack";
	case Nei::Natt: return "Nobody can see a bird in the dark";
	case Nei::IngenUte: return "Nobody is there to see it";
	case Nei::IngenSover: return "Nobody is asleep to dream";
	case Nei::IngenVedBaalet: return "Nobody is by the fire";
	case Nei::Ugyldig: return "That is not possible";
	default: return "";
	}
}

void Skriv(std::ostream& o, const Aand& a)
{
	innflytelse::Skriv(o, a.konto); o << a.graver << ' ' << a.sendt.size() << ' ';
	for (const Sendt& s : a.sendt) o << int(s.tegn) << ' ' << int(s.sak) << ' ' << s.dag << ' ';
}

bool Les(std::istream& i, Aand& a, int dag)
{
	Aand ny; int n = 0; if (!innflytelse::Les(i, ny.konto) || !(i >> ny.graver >> n) || ny.graver < -1 || n < 0 || n > 10000 || ny.konto.dag > dag) return false;
	while (n--) { int t = 0, s = 0, d = 0; if (!(i >> t >> s >> d) || !Pris(Tegn(t), innflytelse::Sak(s)) || d < 1 || d > dag) return false; ny.sendt.push_back({Tegn(t), innflytelse::Sak(s), d}); }
	a = std::move(ny); return true;
}
}

namespace gard
{
// Kalles hver morgen, også når noen døde i natt. natt er døgnet som gikk
void Bygd::Aandsmorgen(const Doegnet& natt)
{
	innflytelse::Dag d; d.dag = Dag(); const int n = int(graver.size()); d.dode = aand.graver >= 0 ? n - aand.graver : tikk < 2 * DOGN ? n : 0; /* den første morgenen er alle gravene fra i går. Mangler tallet senere, er lagringen fra før ånden */ aand.graver = n;
	for (const Folk& f : folk) { if (const auto i = natt.find(f.id); i != natt.end() && i->second.d.sulten > 0) ++d.sultne; if (!f.barn) { ++d.voksne; d.fornoyde += Humor(f) >= aand::FORNOYD; } }
	innflytelse::Morgen(aand.konto, d); std::erase_if(aand.sendt, [&](const aand::Sendt& s) { return d.dag - s.dag >= aand::NYLIG; }); tegn::NyMorgen(tegnbok, d.dag);
}

aand::Svar Bygd::SendTegn(aand::Tegn t, innflytelse::Sak s, int hvem)
{
	aand::Svar svar; svar.nei = aand::Hindring(*this, t, s, hvem); if (svar.nei != aand::Nei::Ingen) return svar;
	const std::vector<int> l = aand::Mulige(*this, t, hvem);
	if (t == aand::Tegn::Baal) svar.saa = l;
	else if (t == aand::Tegn::Fugl) for (const int id : l) if (Slump(100) < aand::SER_OPP) svar.saa.push_back(id);
	if (svar.saa.empty()) svar.saa.push_back(l[size_t(Slump(int(l.size())))]);
	svar.vekt = innflytelse::Gi(aand.konto, s, int(t) + 1, aand::Nylige(aand, Dag())); aand.sendt.push_back({t, s, Dag()}); return svar;
}
}
