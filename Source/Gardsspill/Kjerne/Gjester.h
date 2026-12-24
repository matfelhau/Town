#pragma once
// Folk fra andre byer, slik spilleren møter dem: navn, klær og bakgrunn for alle i nabo::Verden, og et ferdig menneske når noen av dem flytter inn i bygda.
// Leser bare. Ingenting lagres her, for alt regnes ut av fødebyen, nummeret og alderen, og svarene tas vare på til de endrer seg.
#include "Folkelag.h"
#include "Nabo.h"
#include <map>
#include <memory>
#include <tuple>

namespace gard::gjester
{
using nabo::Innbygger; using folkelag::Hjem; using folkelag::Menneske;

enum class Rolle : int { Hjemme, Reisende, Handler, Flyktning, Fange, Antall }; // de som angriper, er reisende til slaget starter. Da kles de med folkelag::Slagdrakt
constexpr size_t HUSKER = 600;                   // så mange tas vare på. Blir det flere, begynner den på nytt

struct Gjest
{
	std::string navn, bakgrunn; drakt::Drakt drakt; // bakgrunnen er engelsk, som i personkortet
	Rolle rolle = Rolle::Hjemme; int by = -1;        // byen de kommer fra nå. Det er ikke alltid den de er født i
};

class Gjestebok
{
public:
	explicit Gjestebok(std::shared_ptr<const katalog::Katalog> deler) : k(std::move(deler)) {}
	// Kall den hver morgen etter nabo::NyMorgen, og når en flokk drar. vi er bygda til spilleren
	void Oppdater(const nabo::Verden& v, const Hjem& vi);
	const Gjest& Finn(const Innbygger& q, bool vinter) { const Sted s = Hvor(q); return Finn(q, vinter, s.rolle, s.by); } // svaret gjelder til neste Oppdater eller Finn
	const Gjest& Finn(const Innbygger& q, bool vinter, Rolle rolle, int by); // for dem som ikke er med i nabo::Verden lenger: flyktningene i Nyhet::hvem og fangene. by er Nyhet::by
	int Merke(int by) const { return by >= 0 && by < int(merker.size()) ? merker[size_t(by)] : egen; } // Toy. Fargen til en by, eller til bygda når by er nabo::VI. Til skjold, faner og kartet
	// Det samme mennesket, klart for Bygd::NyttMenneske. Har noen i bygda alt navnet, får den som kommer, et annet
	Menneske Innflytter(const Innbygger& q, const folkelag::Navneliste& tatt) const;
private:
	struct Sted { Rolle rolle = Rolle::Hjemme; int by = -1; };
	Sted Hvor(const Innbygger& q) const;
	std::string Bynavn(const Innbygger& q) const { const auto i = navn.find(q.fro); return i == navn.end() ? "" : i->second; }
	std::shared_ptr<const katalog::Katalog> k; int egen = 0; std::vector<int> merker;
	std::map<uint32_t, std::string> navn; std::map<uint32_t, int> nummer; // etter By::fro
	std::map<std::pair<uint32_t, int>, Sted> ute;    // de som er med i en flokk nå, og de som bor i en annen by enn de er født i
	std::map<std::tuple<uint32_t, int, int, int, int, bool>, Gjest> sett;
};
}
