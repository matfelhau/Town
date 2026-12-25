#pragma once
// Det som skal høres når bygda går til krig mot en annen by, se Krigstog.h: folk vil i krig, følget går, de er framme, og de er hjemme. Leser bare.
// Hver ting høres ett sted. Avskjeden, trommen etter den og velkomsten ved bålet spilles av Lytter. Her er det som hender uten at noen samler seg. Selve slaget har Slaglytter.
#include <map>
#include <vector>

namespace gard { class Bygd; namespace byskjerm { struct Linje; } }

namespace klang
{
enum class Krigsnytt : int { Forslag /* innbyggerne vil i krig */, Gikk /* uten avskjed */, Framme /* slaget begynner, langt borte */, Hjem /* uten at noen tar imot dem */ };

class Krigslyd
{
public:
	std::vector<Krigsnytt> Folg(const gard::Bygd& b); // det som er nytt siden sist. Den første gangen er ingenting nytt
	bool Stille(const gard::Bygd& b) const;           // de som er hjemme i dag, tapte eller mistet noen. Da jubler ingen

private:
	struct Sett { bool slaatt = false, vant = false; };
	std::map<int, Sett> ute; int forslag = -1, slag = 0, tap = -1; bool begynt = false; // tap: dagen de kom hjem uten å ha vunnet
};

bool HarLyd(const gard::Bygd& b, const gard::byskjerm::Linje& l); // om beskjeden har sin egen lyd, så feillyden ikke skal spilles
}
