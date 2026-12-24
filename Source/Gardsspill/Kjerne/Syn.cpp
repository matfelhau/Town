// Hva bygda ser akkurat nå. Kjent er det noen har sett en gang, Synlig er det noen ser nå. Imellom ligger det som er sett før, der spilleren bare husker hvordan det så ut.
// - Folk og bygninger ser SYN ruter, og bålet SYN_BAAL. En grov rute synes når midten av den er nær nok.
// - Alt regnes ut fra hvor folk og bygninger er, så det trenger ikke lagres, og svaret er det samme etter lasting.
#include "Bygd.h"

#include <algorithm>

namespace gard
{
void Bygd::Speid() const
{
	const long long naar[3] = {tikk, endretNr + (long long)(endret.size()), (long long)(folk.size())}; if (std::equal(naar, naar + 3, synNaar)) return;
	std::copy(naar, naar + 3, synNaar); const int b = (B + SYNRUTE - 1) / SYNRUTE, h = (H + SYNRUTE - 1) / SYNRUTE;
	if (syn.size() != size_t(b) * h) syn.assign(size_t(b) * h, 0); else for (const int r : synlige) syn[r] = 0; // bare det som var synlig, trenger å slettes
	synlige.clear();
	const auto se = [&](int x, int y, int langt) // x og y i halve ruter, så midten av en bygning blir riktig
	{
		const int R = SYNRUTE, n = 2 * langt;
		for (int j = std::max(0, (y - n) / (2 * R)); j <= std::min(h - 1, (y + n) / (2 * R)); ++j) for (int i = std::max(0, (x - n) / (2 * R)); i <= std::min(b - 1, (x + n) / (2 * R)); ++i)
		{
			const int dx = (2 * i + 1) * R - x, dy = (2 * j + 1) * R - y, r = j * b + i; if (syn[r] || dx * dx + dy * dy > n * n) continue;
			syn[r] = 1; synlige.push_back(r);
		}
	};
	for (const Folk& f : folk) se(2 * f.x + 1, 2 * f.y + 1, tall::SYN);
	for (Slag s : {Slag::Baal, Slag::Lager, Slag::Hus, Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Skole, Slag::Kro}) for (int id : Alle(s)) { const Ting& t = ting.at(id); se(2 * t.x + t.b, 2 * t.y + t.h, s == Slag::Baal ? tall::SYN_BAAL : tall::SYN); }
}

bool Bygd::Synlig(int x, int y) const
{
	if (!Kjent(x, y)) return false;
	if (!Vokser()) return true;
	Speid(); return syn[size_t(y / SYNRUTE) * ((B + SYNRUTE - 1) / SYNRUTE) + x / SYNRUTE] != 0;
}
}
