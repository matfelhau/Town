#pragma once
#include "Krigsfolk.h"
#include <set>

namespace gard::nekter
{
struct Svar
{
	int skjultAv = -1;
	std::set<int> mistetTillit; // de som likte personen mindre etterpå
	bool operator==(const Svar&) const = default;
};

struct Innkalling
{
	int dag = 0, by = -1;
	bool hjemme = false;
	std::map<int, Svar> svar; // bare voksne som selv sa nei ved siste innkalling
	bool operator==(const Innkalling&) const = default;
};

// Kalles i stedet for krigsfolk::Kalt før slaget. Samme hendelser og liste over dem som blir igjen, også barna.
std::vector<krigsfolk::Hendelse> Kall(Innkalling& siste, krigsfolk::Krigsfolk& k, std::vector<krigsfolk::En>& alle,
	const hevn::Hevner& h, const std::vector<int>& hvem, int by, bool hjemme, int dag, std::vector<int>& blir,
	const std::function<int(int)>& raad = {});
void Skriv(std::ostream& o, const Innkalling& siste);
bool Les(std::istream& i, Innkalling& siste);
}
