#pragma once
#include <cstdint>
#include <iosfwd>

namespace gard::garn
{
constexpr int HELT = 4, REVET = 2, LYS = 2; // fisk per kast og tillegg med fakkel
constexpr int VED_FAKKEL = 2, RIFT = 25, SEL_FRA = 8, SEL_TAR = 3; // folk, prosent, fisk og størst mulig tyveri
enum class Fase : int { Inne, Ute, Klar };
struct Bank
{
	int fisk = 0; bool stein = false;
	// Ett garn per bank. Fangsten regnes som mat først når garnet trekkes.
	Fase fase = Fase::Inne;
	bool revet = false, lys = false;
	int iGarnet = 0;
	bool operator==(const Bank&) const = default;
};
struct Fangst
{
	int fanget = 0, tattAvSel = 0; // hele uttaket fra banken, og hvor mye av det selen tok
	bool rift = false; // ny skade
	bool operator==(const Fangst&) const = default;
};

bool Sel(const Bank& b); // synlig på skjæret når banken er rik
bool Sett(Bank& b, int folk, bool natt, bool fakkel);
Fangst Fang(Bank& b, uint32_t slump); // én gang etter at garnet har stått ute
int Trekk(Bank& b); // bare denne mengden føres som laget
bool Bot(Bank& b); // etter fullført reparasjon på land
void Skriv(std::ostream& o, const Bank& b);
bool Les(std::istream& i, Bank& b);
}
