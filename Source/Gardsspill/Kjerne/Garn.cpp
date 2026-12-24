#include "Garn.h"
#include <algorithm>
#include <istream>
#include <ostream>

namespace gard::garn
{
static constexpr int VERSJON = 1, PROSENT = 100;
static int Plass(const Bank& b) { return (b.revet ? REVET : HELT) + (b.lys ? LYS : 0); }

bool Sel(const Bank& b) { return b.fisk >= SEL_FRA; }

bool Sett(Bank& b, int folk, bool natt, bool fakkel)
{
	if (b.fase != Fase::Inne || folk < 1 || (fakkel && (!natt || folk < VED_FAKKEL))) return false;
	b.fase = Fase::Ute; b.lys = fakkel;
	return true;
}

Fangst Fang(Bank& b, uint32_t slump)
{
	if (b.fase != Fase::Ute) return {};
	const bool sel = Sel(b);
	Fangst f;
	f.rift = b.stein && !b.revet && slump % PROSENT < RIFT;
	if (f.rift) b.revet = true;
	f.fanget = std::min(Plass(b), std::max(0, b.fisk));
	if (sel) f.tattAvSel = std::min(f.fanget, 1 + int(slump / PROSENT % SEL_TAR));
	b.fisk -= f.fanget; b.iGarnet = f.fanget - f.tattAvSel; b.fase = Fase::Klar;
	return f;
}

int Trekk(Bank& b)
{
	if (b.fase != Fase::Klar) return 0;
	const int mat = b.iGarnet;
	b.fase = Fase::Inne; b.lys = false; b.iGarnet = 0;
	return mat;
}

bool Bot(Bank& b)
{
	if (b.fase != Fase::Inne || !b.revet) return false;
	b.revet = false; return true;
}

void Skriv(std::ostream& o, const Bank& b)
{
	o << VERSJON << ' ' << b.fisk << ' ' << int(b.stein) << ' ' << int(b.fase) << ' ' << int(b.revet) << ' ' << int(b.lys) << ' ' << b.iGarnet << ' ';
}

bool Les(std::istream& i, Bank& b)
{
	Bank ny; int v, stein, fase, revet, lys;
	if (!(i >> v >> ny.fisk >> stein >> fase >> revet >> lys >> ny.iGarnet) || v != VERSJON || ny.fisk < 0 ||
		stein < 0 || stein > 1 || fase < int(Fase::Inne) || fase > int(Fase::Klar) || revet < 0 || revet > 1 || lys < 0 || lys > 1) return false;
	ny.stein = stein != 0; ny.fase = Fase(fase); ny.revet = revet != 0; ny.lys = lys != 0;
	if ((ny.fase == Fase::Inne && ny.lys) || (ny.fase != Fase::Klar && ny.iGarnet != 0) ||
		ny.iGarnet < 0 || ny.iGarnet > Plass(ny)) return false;
	b = ny; return true;
}
}
