#pragma once
// Avskjed før folk herfra drar i krig: familien og vennene samler seg ved bålet om morgenen, og først etterpå går følget. De som var der, tar imot dem når de kommer hjem.
// Folk kommer av seg selv, og ingen kaller dem inn. Tidene og ordene står i Samling.cpp. Når krigen begynner og hvem som drar, bestemmes et annet sted, og avskjeden endrer ikke hvilken dag de er framme.
// Reglene her kjenner ikke Bygd. Koblingen står nederst i Avskjed.cpp.
#include <iosfwd>
#include <vector>

namespace gard::avskjed
{
struct En // ett følge
{
	int flokk = 0, dag = 0; bool gaatt = false; std::vector<int> drar, kom; // drar: de som skal ut, og som er hjemme til gaatt er sann. kom: de som tok farvel. Begge i nummerorden
	bool operator==(const En&) const = default;
};
struct Tilstand { std::vector<En> liste; bool Tom() const { return liste.empty(); } bool operator==(const Tilstand&) const = default; };

En* Finn(Tilstand& t, int flokk); const En* Finn(const Tilstand& t, int flokk);
bool Venter(const Tilstand& t);                 // noen har ikke gått ennå
bool Skal(const Tilstand& t, int id);           // denne personen er hjemme, men drar i dag
double Dogn(double dogn, double gikk);          // hvor langt på dagen flokken er regnet fra da den gikk, så den begynner ved bålet og er like langt som før når dagen er over

void Skriv(std::ostream& o, const Tilstand& t);
bool Les(std::istream& i, Tilstand& t);
}
