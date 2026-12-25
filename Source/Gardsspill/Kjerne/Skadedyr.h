#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::skadedyr
{
// Én katt vokter fire dagers fulle porsjoner for femti voksne.
constexpr int FOLK_PER_KATT = 50, MAT_PER_DAG = 3, DAGER = 4;
constexpr int MAT_PER_KATT = FOLK_PER_KATT * MAT_PER_DAG * DAGER;
constexpr int MINSTE_LAGER = 60, MAT_PER_ROTTE = 20, TAK = 10000, ANDEL = 10;
constexpr int SJANSE = 35, PROSENT = 100, ROTTER_PER_MAT = 3, VERSJON = 1;
struct Tilstand { int rotter = 0; bool operator==(const Tilstand&) const = default; };

// Kall én gang per morgen. Trekk svaret fra matlageret og før samme mengde som brukt.
int Morgen(Tilstand& t, int mat, int katter, uint32_t slump);
void Skriv(std::ostream& ut, const Tilstand& t);
bool Les(std::istream& inn, Tilstand& t);
}
