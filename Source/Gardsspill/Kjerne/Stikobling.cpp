#include "Stikobling.h"
#include "Bygd.h"

namespace gard::stikobling
{
Fordeling Tell(const Bygd& g)
{
	Fordeling f;
	const auto aapen = [&](int x, int y) { return g.Kjent(x,y) && g.Fri(x,y); };
	for (int y = 0; y < g.H; ++y) for (int x = 0; x < g.B; ++x) f.aapne += aapen(x,y);
	const int dx = g.HjorneX(), dy = g.HjorneY();
	g.stier.Hver([&](int x, int y, sti::Nivaa n)
	{
		if (!aapen(x + dx,y + dy)) return;
		switch (n)
		{
		case sti::Nivaa::Ingen: ++f.svake; break;
		case sti::Nivaa::Trakk: ++f.trakk; break;
		case sti::Nivaa::Sti: ++f.sti; break;
		case sti::Nivaa::Vei: ++f.vei; break;
		}
	});
	return f;
}
}
