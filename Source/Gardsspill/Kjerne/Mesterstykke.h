#pragma once
#include "Person.h"
#include <utility>

namespace gard::mesterstykke
{
using person::Fag;
constexpr int LAGER = -1, PER_TUSEN = 5, RIVAL_PROSENT = 10, BITTER_PROSENT = 20, OEVING = 25;
inline constexpr const char* NAVN[] = {"Winter Light", "Ember", "River Dawn", "First Snow", "Amber Sky", "Silver Rain"};

struct Utoever { int id; Fag fag; int ferdighet; };
struct Skifte { int dag, eier; bool operator==(const Skifte&) const = default; };
struct Verk
{
	int mester, dag, navn;
	Fag fag;
	std::vector<Skifte> historie; // siste skifte er eneste eier, LAGER når ingen har det
	bool operator==(const Verk&) const = default;
};
struct Rivaler
{
	Fag fag;
	int dag;
	bool bitre;
	bool operator==(const Rivaler&) const = default;
};
struct Bok
{
	std::vector<Verk> verk; // nummer fra 1, behold rekkefølgen
	std::map<std::pair<int, int>, Rivaler> par;
	bool operator==(const Bok&) const = default;
};
struct Dyst { int foerste = 0, andre = 0; bool bitre = false; bool operator==(const Dyst&) const = default; };

int Lag(Bok& b, Utoever u, int dag, std::uint32_t slump); // én gang ved fullført arbeid. Null hvis ikke mesterstykke
int Eier(const Bok& b, int nr); // null ved ukjent nummer
bool Overta(Bok& b, int nr, int fra, int til, int dag); // arving, eller LAGER
Dyst Maal(Bok& b, Utoever a, Utoever c, int dag, std::uint32_t slump); // poeng i samme rekkefølge som deltakerne
void Skriv(std::ostream& o, const Bok& b);
bool Les(std::istream& i, Bok& b);
}
