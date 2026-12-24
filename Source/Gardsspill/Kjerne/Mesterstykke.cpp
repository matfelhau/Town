#include "Mesterstykke.h"
#include <algorithm>
#include <climits>
#include <istream>
#include <iterator>
#include <ostream>

namespace gard::mesterstykke
{
constexpr int VERSJON = 1;
static bool Finnes(Fag f) { return f > Fag::Ingen && f < Fag::Antall; }
static bool Gyldig(Utoever u) { return u.id > 0 && Finnes(u.fag) && u.ferdighet >= 0 && u.ferdighet <= person::TAK; }

int Lag(Bok& b, Utoever u, int dag, std::uint32_t slump)
{
	if (!Gyldig(u) || u.ferdighet < person::MESTER || dag <= 0 || slump % 1000 >= PER_TUSEN || b.verk.size() >= INT_MAX) return 0;
	const int navn = int((slump / 1000) % std::size(NAVN));
	b.verk.push_back({u.id, dag, navn, u.fag, {{dag, u.id}}});
	return int(b.verk.size());
}

int Eier(const Bok& b, int nr)
{
	if (nr <= 0 || size_t(nr) > b.verk.size()) return 0;
	return b.verk[nr - 1].historie.back().eier;
}

bool Overta(Bok& b, int nr, int fra, int til, int dag)
{
	if (!fra || Eier(b, nr) != fra || fra == til || (til <= 0 && til != LAGER)) return false;
	auto& h = b.verk[nr - 1].historie;
	if (dag < h.back().dag || h.size() >= INT_MAX) return false;
	h.push_back({dag, til});
	return true;
}

Dyst Maal(Bok& b, Utoever a, Utoever c, int dag, std::uint32_t slump)
{
	if (!Gyldig(a) || !Gyldig(c) || a.id == c.id || a.fag != c.fag || dag <= 0) return {};
	const std::pair<int, int> par = std::minmax(a.id, c.id);
	const auto i = b.par.find(par);
	if (i != b.par.end() && dag <= i->second.dag) return {};
	const bool nye = i == b.par.end() || i->second.fag != a.fag;
	if (nye && slump % 100 >= RIVAL_PROSENT) return {};
	const bool bitre = (slump / 100) % 100 < BITTER_PROSENT;
	b.par[par] = {a.fag, dag, bitre};
	if (bitre) return {0, 0, true};
	return {std::min(OEVING, person::TAK - a.ferdighet), std::min(OEVING, person::TAK - c.ferdighet), false};
}

void Skriv(std::ostream& o, const Bok& b)
{
	o << VERSJON << ' ' << b.verk.size() << ' ';
	for (const auto& v : b.verk)
	{
		o << v.mester << ' ' << v.dag << ' ' << v.navn << ' ' << int(v.fag) << ' ' << v.historie.size() << ' ';
		for (auto s : v.historie) o << s.dag << ' ' << s.eier << ' ';
	}
	o << b.par.size() << ' ';
	for (const auto& [par, r] : b.par) o << par.first << ' ' << par.second << ' ' << int(r.fag) << ' ' << r.dag << ' ' << r.bitre << ' ';
}

bool Les(std::istream& i, Bok& b)
{
	Bok ny; int versjon = 0, n = 0;
	if (!(i >> versjon) || versjon != VERSJON || !(i >> n) || n < 0) return false;
	while (n--)
	{
		Verk v{}; int fag = 0, antall = 0;
		if (!(i >> v.mester >> v.dag >> v.navn >> fag >> antall) || v.mester <= 0 || v.dag <= 0 || antall <= 0) return false;
		if (v.navn < 0 || size_t(v.navn) >= std::size(NAVN) || !Finnes(Fag(fag))) return false;
		v.fag = Fag(fag);
		while (antall--)
		{
			Skifte s{};
			if (!(i >> s.dag >> s.eier) || (s.eier <= 0 && s.eier != LAGER)) return false;
			if (v.historie.empty() ? s != Skifte{v.dag, v.mester} : s.dag < v.historie.back().dag || s.eier == v.historie.back().eier) return false;
			v.historie.push_back(s);
		}
		ny.verk.push_back(std::move(v));
	}
	if (!(i >> n) || n < 0) return false;
	while (n--)
	{
		int a = 0, c = 0, fag = 0, dag = 0; bool bitre = false;
		if (!(i >> a >> c >> fag >> dag >> bitre) || a <= 0 || c <= a || !Finnes(Fag(fag)) || dag <= 0) return false;
		if (!ny.par.emplace(std::make_pair(a, c), Rivaler{Fag(fag), dag, bitre}).second) return false;
	}
	b = std::move(ny);
	return true;
}
}
