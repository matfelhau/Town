#include "Bygd.h"

#include <cctype>

// Kobler reglene om samfunnet til bygda: Bytrinn. Reglene kjenner ikke Bygd, så her får de vite hvordan det står til.
namespace gard
{
bytrinn::By Bygd::TilTrinn() const
{
	bytrinn::By b; b.folk = int(folk.size()) + Ute(); b.senger = Sengene(); b.hus = int(Alle(Slag::Hus).size()); // en som er ute og reiser, bor her fortsatt
	b.matdager = Mat() / std::max(1, MatPerDag()); return b;
}

void Bygd::Trinnmorgen()
{
	const auto liten = [](std::string s) { for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c))); return s; }; const bytrinn::Trinn forrige = trinn.trinn;
	if (bytrinn::Morgen(trinn, TilTrinn(), Dag())) Si(Hendelse::Trinn, "Our " + liten(bytrinn::Navn(forrige)) + " has grown into a " + liten(bytrinn::Navn(trinn.trinn)), nullptr);
}
}
