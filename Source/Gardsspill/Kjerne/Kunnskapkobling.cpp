#include "Kunnskapkobling.h"
#include "Bygd.h"
#include <istream>
#include <ostream>
#include <utility>

namespace gard::kunnskapkobling
{
// Ett eget arkiv per fag og nivå. Bruk samme regel som en oppskrift som kan gå tapt.
// Det måles fagkunnskap, ikke evnen alle har til å sanke mat eller tenne ild.
constexpr auto OPP = kunnskap::Fag::Smi;
static_assert(!kunnskap::FAG[int(OPP)].livsviktig);

void Morgen(Forsok& f, const Bygd& g)
{
	++f.dager;
	for (size_t n = 0; n < std::size(NIVAA); ++n)
		for (int j = 1; j < person::FAG; ++j)
		{
			auto& m = f.fag[n][j];
			kunnskap::Arkiv a;
			auto& k = a[int(OPP)];
			k = std::move(m.kilde);
			std::set<int> lever;
			// Høyeste oppnådde nivå skiller frafall fra en pause i arbeidet.
			const auto tell = [&](const Folk& p) {
				lever.insert(p.id);
				if (p.person.topp[j] >= NIVAA[n])
					kunnskap::Innflytter(a,OPP,p.id);
			};
			for (const auto& p : g.folk) tell(p);
			for (const auto& tur : g.ferder) for (const auto& p : tur.folk) tell(p);
			// Nye kilder er lagt til før vi ser etter tap ved samme morgens avgang.
			for (auto it = k.mestere.begin(); it != k.mestere.end();)
			{
				const int id = *it++;
				if (!lever.contains(id)) m.borte += kunnskap::Borte(a,id);
			}
			m.kjent += !k.mestere.empty();
			m.alene += k.mestere.size() == 1;
			m.kilde = std::move(k);
		}
}

void Skriv(std::ostream& o, const Forsok& f)
{
	o << UTGAVE << ' ' << f.dager << ' ' << f.fag.size() << ' ' << person::FAG << '\n';
	for (const auto& rad : f.fag)
		for (int j = 1; j < person::FAG; ++j)
		{
			const auto& m = rad[j];
			o << m.kjent << ' ' << m.alene << ' ' << m.borte << ' ' << m.kilde.mestere.size();
			for (int id : m.kilde.mestere) o << ' ' << id;
			o << '\n';
		}
}

bool Les(std::istream& i, Forsok& f)
{
	Forsok ny;
	int v, fag, nivaa;
	if (!(i >> v >> ny.dager >> nivaa >> fag) || v != UTGAVE || ny.dager < 0 ||
		nivaa != int(ny.fag.size()) || fag != person::FAG) return false;
	for (auto& rad : ny.fag)
		for (int j = 1; j < person::FAG; ++j)
		{
			auto& m = rad[j];
			int antall, id;
			if (!(i >> m.kjent >> m.alene >> m.borte >> antall) || antall < 0 || m.alene < 0 ||
				m.alene > m.kjent || m.kjent > ny.dager || m.borte < 0 || m.borte > m.kjent ||
				m.borte > ny.dager-m.kjent || (antall > 0 && !m.kjent)) return false;
			for (int p = 0; p < antall; ++p)
				if (!(i >> id) || id <= 0 || !m.kilde.mestere.insert(id).second) return false;
		}
	f = std::move(ny);
	return true;
}
}
