// Tegnene fra byens ånd koblet til bygda: skjermen velger motivet og saken, og alle som ser tegnet, tolker det med en gang. Hva de kan tenke, står i Tegn.cpp.
#include "Bygd.h"

namespace gard
{
static_assert(int(aand::Tegn::Fugl) == int(tegn::Slag::Fugl) && int(aand::Tegn::Drom) == int(tegn::Slag::Drom) && int(aand::Tegn::Baal) == int(tegn::Slag::Baal) && int(aand::Tegn::Antall) == int(tegn::Slag::Antall), "tegnene skal ha samme tall");

static innflytelse::Sak Saken(avgjorelse::Slag s)
{
	switch (s) { case avgjorelse::Slag::Krig: return innflytelse::Sak::Krig; case avgjorelse::Slag::Fred: return innflytelse::Sak::Fred; case avgjorelse::Slag::Flyktninger: return innflytelse::Sak::Flyktninger; default: return innflytelse::Sak::Allianse; }
}

minner::Minnebok Bygd::Husket() const { minner::Minnebok b; minner::FraHevn(b, hevner, Dag()); return b; }

std::vector<tegn::Sjanse> Bygd::Tankene(tegn::Motiv m, const avgjorelse::Spm& s, int id) const
{
	const Folk* f = nullptr; for (const Folk& q : folk) if (q.id == id && !q.barn) f = &q;
	return f ? tegn::Mulige(m, s, {id, &f->person}, Husket()) : std::vector<tegn::Sjanse>{};
}

Bygd::Tolket Bygd::SendTegn(tegn::Motiv m, const avgjorelse::Spm& s, int hvem)
{
	Tolket ut; if (int(m) < 0 || m >= tegn::Motiv::Antall || int(s.slag) < 0 || s.slag >= avgjorelse::Slag::Antall) { ut.svar.nei = aand::Nei::Ugyldig; return ut; }
	ut.svar = SendTegn(aand::Tegn(int(tegn::Slaget(m))), Saken(s.slag), hvem); if (ut.svar.nei != aand::Nei::Ingen) return ut;
	avgjorelse::Spm naa = s; naa.dag = Dag(); std::vector<tegn::Ser> l; for (const int id : ut.svar.saa) if (const Folk* f = Finn(id)) l.push_back({id, &f->person});
	ut.tanker = tegn::Tolk(tegnbok, m, naa, ut.svar.vekt, l, Husket(), Kast()); return ut;
}
}
