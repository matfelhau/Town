#pragma once
#include <cstdint>
#include <iosfwd>
#include <vector>

namespace gard::rykte
{
// Alvor fra et kutt i fingeren til en tapt arm. Hvert ledd kan øke med ett.
constexpr int UTGAVE = 1, MAKS_ALVOR = 5, MAKS_FOLK = 512, MISTRO = 3;
enum class Sted { Sti, Bronn, Baal, Antall };
constexpr int SJANSE[] = {30, 80, 80};
static_assert(sizeof(SJANSE)/sizeof(*SJANSE) == int(Sted::Antall));

struct Ord
{
	int person = -1, fra = -1, alvor = 0;
	bool trodd = false;
	bool operator==(const Ord&) const = default;
};
struct Historie
{
	// Første rad er øyenvitnets versjon. Resten står i den rekkefølgen de hørte det.
	std::vector<Ord> hort;
	bool operator==(const Historie&) const = default;
};
struct Mote
{
	int forteller, lytter;
	Sted sted;
	int logner; // avslørte løgner fra fortelleren før møtet
	bool vilDele, overdriver;
};
bool Start(Historie& h, int vitne, int alvor);
const Ord* Finn(const Historie& h, int person);
int Avvik(const Historie& h, int person); // -1 om personen ikke har hørt historien
bool Fortell(Historie& h, Mote m, uint32_t slump);
void Skriv(std::ostream& o, const Historie& h);
bool Les(std::istream& i, Historie& h);
}
