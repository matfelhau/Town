#pragma once
#include <array>
#include <iosfwd>

namespace gard::gjerde
{
constexpr int UTGAVE = 1, FRIST = 3, STRID = 12, RO = 1, TAKK = 4, GRENSE = 100, MAKS_SKRITT = 3;
enum class Grunn { Ingen, Stige, Grense };
struct Naboer
{
	// Ett par hus med én stige hver. Null er hjemme, ellers én pluss dager til påminnelse.
	std::array<int,2> laan{};
	int skritt = 0, krangel = 0, vennskap = 0;
	Grunn grunn = Grunn::Ingen;
	bool operator==(const Naboer&) const = default;
};
int Hos(const Naboer& n, int eier);
bool Laan(Naboer& n, int eier);
bool Lever(Naboer& n, int eier);
bool Flytt(Naboer& n, int retning);
void PassHus(Naboer& n);
void Morgen(Naboer& n);
void Skriv(std::ostream& o, const Naboer& n);
bool Les(std::istream& i, Naboer& n);
}
