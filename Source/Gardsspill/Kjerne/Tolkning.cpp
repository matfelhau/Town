// Tegnene fra byens ånd koblet til bygda: skjermen velger motivet og saken, og alle som ser tegnet, tolker det med en gang. Hva de kan tenke, står i Tegn.cpp.
#include "Bygd.h"

namespace gard
{
static_assert(int(aand::Tegn::Fugl) == int(tegn::Slag::Fugl) && int(aand::Tegn::Drom) == int(tegn::Slag::Drom) && int(aand::Tegn::Baal) == int(tegn::Slag::Baal) && int(aand::Tegn::Antall) == int(tegn::Slag::Antall), "tegnene skal ha samme tall");
static_assert(krigsfolk::RAAD == tegn::MEST, "det sterkeste tegnet er det sterkeste rådet");

innflytelse::Sak Bygd::Saken(avgjorelse::Slag s)
{
	switch (s) { case avgjorelse::Slag::Krig: case avgjorelse::Slag::Angrep: return innflytelse::Sak::Krig; case avgjorelse::Slag::Fred: return innflytelse::Sak::Fred; case avgjorelse::Slag::Flyktninger: return innflytelse::Sak::Flyktninger; default: return innflytelse::Sak::Allianse; }
}

// Bare det som kan bli avgjort snart, og bare det bygda vet: byer som truer den eller er på vei hit, sultne byer folk kan flykte fra, og byer den kan bli alliert med. En alliert som ber om hjelp, kommer rett etter angrepene
std::vector<avgjorelse::Spm> Bygd::Tegnsaker() const
{
	using avgjorelse::Slag; std::vector<avgjorelse::Spm> ut; std::vector<bool> truer(utland.byer.size());
	if (utland.krav.by >= 0) truer[size_t(utland.krav.by)] = true;
	for (const nabo::Flokk& f : utland.flokker) if (f.sett && !f.hjem && f.til == nabo::VI && f.fra >= 0 && f.aerend == nabo::Aerend::Angrep) truer[size_t(f.fra)] = true;
	const bistand::Bonn* ber = bistand::Ventende(bistandsbok); for (const Slag s : {Slag::Krig, Slag::Bistand, Slag::Angrep, Slag::Skatt, Slag::Flyktninger, Slag::Allianse}) for (size_t i = 0; i < utland.vet.size(); ++i)
	{
		const nabo::Vet& v = utland.vet[i]; const bool vist = v.dag >= 0 && v.lever; if (s == Slag::Krig ? truer[i] : s == Slag::Bistand ? ber && ber->by == int(i) : s == Slag::Angrep ? vist && krigstog::Tenkt(krigsbok, int(i), Dag()) : s == Slag::Skatt ? skattbok.l.count(int(i)) > 0 : s == Slag::Flyktninger ? vist && v.kjenner && !v.forraad : vist && (!v.alliert || oppsigelser.by == int(i))) ut.push_back(Om(s, int(i)));
	}
	return ut;
}
int Bygd::Tegnraad(avgjorelse::Slag sak, int by, int id) const { const tegn::Raad r = tegn::Raadet(tegnbok, id, Om(sak, by)); return r.valg < 0 ? 0 : r.valg == 1 ? r.poeng : -r.poeng; }

std::vector<tegn::Sjanse> Bygd::Tankene(tegn::Motiv m, const avgjorelse::Spm& s, int id) const
{
	const Folk* f = nullptr; for (const Folk& q : folk) if (q.id == id && !q.barn) f = &q;
	return f ? tegn::Mulige(m, s, {id, &f->person}, minnebok) : std::vector<tegn::Sjanse>{};
}

Bygd::Tolket Bygd::SendTegn(tegn::Motiv m, const avgjorelse::Spm& s, int hvem)
{
	Tolket ut; if (int(m) < 0 || m >= tegn::Motiv::Antall || int(s.slag) < 0 || int(s.slag) >= avgjorelse::OM_BYER) { ut.svar.nei = aand::Nei::Ugyldig; return ut; }
	ut.svar = SendTegn(aand::Tegn(int(tegn::Slaget(m))), Saken(s.slag), hvem); if (ut.svar.nei != aand::Nei::Ingen) return ut;
	avgjorelse::Spm naa = s; naa.dag = Dag(); std::vector<tegn::Ser> l; for (const int id : ut.svar.saa) if (const Folk* f = Finn(id)) l.push_back({id, &f->person});
	ut.tanker = tegn::Tolk(tegnbok, m, naa, ut.svar.vekt, l, minnebok, Kast()); return ut;
}
}
