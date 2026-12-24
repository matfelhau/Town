#include "Nettverk.h"
#include <algorithm>

namespace gard::nett
{
// Hvor mye to hører sammen når rekkefølgen lages. Uvenner skyves fra hverandre
static constexpr int VEKT[] = {3, 6, 5, 3, -2, -4}; static_assert(std::size(VEKT) == size_t(Slags::Antall));

static bool Slekt(const Folk& a, const Folk& b) { return a.mor == b.id || a.far == b.id || b.mor == a.id || b.far == a.id || (a.mor >= 0 && a.mor == b.mor) || (a.far >= 0 && a.far == b.far); }

Nett Nettverket(const Bygd& b, int plass)
{
	using person::Forhold; Nett n; auto alle = slekt::Bosatte(b); std::sort(alle.begin(), alle.end(), [](const Folk* p, const Folk* q) { return p->id < q->id; }); std::map<int, int> sum, gode;
	for (size_t i = 0; i < alle.size(); ++i) for (size_t j = i + 1; j < alle.size(); ++j)
	{
		const Folk &p = *alle[i], &q = *alle[j]; const auto pk = p.person.kjente.find(q.id), qk = q.person.kjente.find(p.id); const person::Bekjent tom, &x = pk == p.person.kjente.end() ? tom : pk->second, &y = qk == q.person.kjente.end() ? tom : qk->second;
		Baand r; r.a = p.id; r.b = q.id; r.slekt = Slekt(p, q); r.par = p.partner == q.id && q.partner == p.id; r.tall = x.tall + y.tall; bool finnes = r.slekt;
		// som i statistikken: begge må kalle det et vennskap, men det holder at én ser på den andre som uvenn. Uvennskap vises foran alt annet
		if (const Forhold lav = std::min(x.nivaa, y.nivaa); lav < Forhold::Bekjent) { finnes = true; r.slag = lav == Forhold::Fiende ? Slags::Fiende : Slags::Uvenn; r.aarsak = x.tall <= y.tall ? x.aarsak : y.aarsak; r.bare = x.nivaa >= Forhold::Bekjent ? q.id : y.nivaa >= Forhold::Bekjent ? p.id : 0; }
		else if (r.par) { finnes = true; r.slag = Slags::Par; }
		else if (lav > Forhold::Bekjent) { finnes = true; r.slag = lav == Forhold::NaerVenn ? Slags::NaerVenn : Slags::Venn; r.aarsak = x.vekt >= y.vekt ? x.aarsak : y.aarsak; }
		if (!finnes) continue;
		n.baand[{r.a, r.b}] = r; for (int id : {r.a, r.b}) { sum[id] += std::abs(VEKT[int(r.slag)]); gode[id] += r.Godt() || r.par; } if (r.Vondt()) n.uvennskap.push_back(r); else if (r.slag != Slags::Par && r.Godt()) n.vennskap.push_back(r);
	}
	std::stable_sort(n.vennskap.begin(), n.vennskap.end(), [](const Baand& p, const Baand& q) { return p.tall > q.tall; }); std::stable_sort(n.uvennskap.begin(), n.uvennskap.end(), [](const Baand& p, const Baand& q) { return p.tall < q.tall; });
	for (const Folk* f : alle) if (!f->barn && !gode[f->id]) n.alene.push_back(f->id);

	// de med flest bånd får plass. Så én om gangen: den som hører mest sammen med de tre siste
	std::vector<int> igjen; for (const Folk* f : alle) igjen.push_back(f->id); std::stable_sort(igjen.begin(), igjen.end(), [&](int p, int q) { return sum[p] > sum[q]; }); if (const int over = int(igjen.size()) - std::max(plass, 0); over > 0) { n.utelatt = over; igjen.resize(igjen.size() - size_t(over)); }
	while (!igjen.empty())
	{
		size_t best = 0; int mest = INT32_MIN; for (size_t i = 0; i < igjen.size(); ++i) { int v = 0; for (size_t k = 0; k < 3 && k < n.folk.size(); ++k) if (const Baand* q = n.Mellom(igjen[i], n.folk[n.folk.size() - 1 - k])) v += VEKT[int(q->slag)] * (3 - int(k)); if (v > mest) { mest = v; best = i; } }
		n.folk.push_back(igjen[best]); igjen.erase(igjen.begin() + std::ptrdiff_t(best));
	}
	return n;
}

const char* Slagnavn(Slags s) { static const char* const N[] = {"Family", "A couple", "Close friends", "Friends", "Rivals", "Enemies"}; static_assert(std::size(N) == size_t(Slags::Antall)); return N[int(s)]; }
std::string Hvorfor(const Baand& q)
{
	if (!q.Vondt() && q.aarsak == person::Aarsak::Ulike) return "They get along well"; // Aarsaktekst er skrevet for uvenner
	if (!q.Vondt() && q.aarsak != person::Aarsak::Hjelp && q.aarsak != person::Aarsak::Arbeid) return "";
	std::string t = person::Aarsaktekst(q.aarsak); if (!t.empty()) t[0] = char(t[0] - 32); return t;
}
}
