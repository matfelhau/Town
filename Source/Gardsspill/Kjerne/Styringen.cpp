// Den som styrer byen, koblet til bygda: hva reglene i Styre.* får vite om folk og byen, og hva som skjer når noen mister tålmodigheten
#include "Bygd.h"
#include "Styrelyd.h"
#include <algorithm>

namespace gard
{
namespace { constexpr int MINST_IGJEN = 6; } // så mange voksne må være igjen før noen flytter i sinne

std::vector<styre::Borger> Bygd::Borgerne() const
{
	std::vector<styre::Borger> ut; const auto en = [&](const Folk& f, bool borte)
	{
		if (f.barn) return; styre::Borger b; b.id = f.id; b.hvem = &f.person; b.alder = f.alder; b.gammel = f.gammel; b.borte = borte; b.fag = Faget(f.jobb); b.mor = f.mor; b.far = f.far; b.partner = f.partner;
		if (const auto m = meninger.find(f.id); m != meninger.end()) b.mening = m->second.mening;
		if (const auto m = minnebok.folk.find(f.id); m != minnebok.folk.end()) for (const minner::Minne& q : m->second) if (const auto h = minnebok.hendt.find(q.nr); h != minnebok.hendt.end()) b.kamper += h->second.slag == minner::Slag::Angrep && q.kilde != minner::Kilde::Hoerte;
		ut.push_back(b);
	};
	for (const Folk& f : folk) en(f, false);
	for (const Ferd& q : ferder) for (const Folk& f : q.folk) en(f, true);
	return ut;
}

styre::Byen Bygd::Styrebyen() const
{
	styre::Byen b; b.folk = int(folk.size()) + Ute(); b.senger = Sengene(); b.matdager = Mat() / std::max(1, MatPerDag()); b.veddager = Antall(VED) / std::max(1, VedPerNatt()); b.vinterOm = DagerTilVinter();
	int fullest = 0; for (const Vare v : {FISK, KAAL, BAER, VED, STEIN, JERN}) fullest = std::max(fullest, Antall(v));
	b.lager = std::min(100, 100 * fullest / std::max(1, Lagerplass())); for (const Folk& f : folk) b.vakter += f.jobb == Jobb::Vakt;
	for (const nabo::Vet& v : utland.vet) b.uvenner += v.dag >= 0 && v.lever && v.tillit <= nabo::UVENN;
	if (utland.krav.by >= 0) b.trussel = 60;
	for (const nabo::Flokk& f : utland.flokker) if (f.sett && !f.hjem && f.til == nabo::VI && f.aerend == nabo::Aerend::Angrep) b.trussel = 100; // bare dem noen har sett
	for (const auto& [nr, h] : minnebok.hendt) if (h.dag == Dag() - 1 && !h.skjult) { b.angrepet |= h.slag == minner::Slag::Angrep; b.drap |= h.slag == minner::Slag::Drap || h.slag == minner::Slag::Lik; }
	int sultne = 0; for (const Folk& f : folk) sultne += livslop::Trinn(f.liv, person::Dodsfall::Sult) > 0;
	b.sultet = sultne * 4 >= int(folk.size()) && sultne;
	for (int o = 0; o < styre::OMRAADER; ++o) b.folkene[size_t(o)] = Folkene(selvstyre::Omraade(o + int(selvstyre::Omraade::Jobber))); // samme rekkefølge, se Ledervalg i Bystyre.cpp
	return b;
}

void Bygd::Styremorgen()
{
	const uint32_t slump = (landfro ^ uint32_t(Dag()) * 0x9E3779B9u) * 0x85EBCA6Bu; // ikke Slump, så byer der ingenting skjer, går som før
	auto borgere = Borgerne(); for (const lov::Misnoye& q : lov::Misfornoyde(lovbok, vedtatt, Velgerne(), minnebok, Lovsted(), Dag())) for (styre::Borger& b : borgere) if (b.id == q.id) b.urett = q.tall;
	const styre::Dagen d = styre::Morgen(styret, std::move(borgere), Styrebyen(), Dag(), slump ^ (slump >> 15));
	const auto navn = [&](int id) { const Folk* f = Finn(id); if (!f) f = Borte(id); if (f) return f->navn; for (const auto& g : graver) if (g.hvem.id == id) return g.hvem.navn; return std::string(); };
	using H = styre::Hendelse; for (const H& h : d.hendt)
	{
		if (h.slag == H::VilFlytte) { const Folk* f = Finn(h.hvem); const int voksne = int(std::count_if(folk.begin(), folk.end(), [](const Folk& q) { return !q.barn; })); if (!f || voksne <= MINST_IGJEN || Tid() == Aarstid::Vinter || strid.flokk) continue; } // ingen reiser om vinteren, eller mens det slåss
		const bool alvor = h.slag == H::Avsatt || h.slag == H::Oppror || h.slag == H::OpprorSlatt, god = h.slag == H::Gjenvalgt || h.slag == H::NyLeder;
		Si(Hendelse::Nytt, styre::Tekst(h, navn(h.hvem)), Finn(h.hvem), alvor ? 2 : god ? 0 : 1); hendelser.back().lyd = klang::HarLyd(h.slag); if (h.slag == H::VilFlytte) Dra(h.hvem);
	}
}

// Under råd, høvding og krone er det ikke lenger alle som avgjør. Er ingen av dem hjemme, må de andre gjøre det
avgjorelse::Utfall Bygd::Avgjort(avgjorelse::Utfall u) const
{
	if (styret.form == styre::Form::Eldste || styret.form == styre::Form::Ordforer) return u;
	const styre::Myndighet m = styre::Hvem(styret, {}, styre::Emne::Stort); std::vector<avgjorelse::Svar> l; for (const int id : m.hvem) for (const avgjorelse::Svar& s : u.svar) if (s.id == id) l.push_back(s);
	return l.empty() ? u : avgjorelse::Tell(std::move(l), m.hvordan);
}
const char* Bygd::SierNei() const { return styret.ledere.empty() || styret.form == styre::Form::Eldste || styret.form == styre::Form::Ordforer ? "Most of the adults say no" : styret.form == styre::Form::Raad ? "The council does not agree" : "Our leader says no"; }
}
