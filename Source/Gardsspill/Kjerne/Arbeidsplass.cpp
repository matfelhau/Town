// Bygninger folk har arbeidet sitt i. Arbeiderne fyller hytta, og bare et bud bærer varene til bygda. Er hytta full, står arbeidet.
#include "Bygd.h"
#include <algorithm>

namespace gard
{
static const int UENDELIG = 1 << 29;
static const Arbeidsplass PLASSER[] = {
	{Slag::Sankerhytte, Jobb::Sank, BAER, "Gatherer's hut", tall::HYTTE_FOLK, tall::HYTTE_SIRKEL, tall::HYTTE_ROM, tall::GIR_BAER, 1u << BAER},
	{Slag::Skogvokterhytte, Jobb::Skog, VED, "Forester's hut", tall::HYTTE_FOLK, tall::HYTTE_SIRKEL, tall::HYTTE_ROM, tall::GIR_VED, 1u << VED},
	{Slag::Gruvehus, Jobb::Gruve, STEIN, "Mine", tall::GRUVE_FOLK, tall::GRUVE_SIRKEL, tall::HYTTE_ROM, smie::GIR_HAKK, 1u << STEIN | 1u << JERN | 1u << KULL | 1u << KRYSTALL},
	{Slag::Smie, Jobb::Smi, VARER, "Smithy", tall::SMIE_FOLK, 0, 0, 0, 0},
	{Slag::Vakttaarn, Jobb::Vakt, VARER, "Watchtower", tall::TAARN_FOLK, 0, 0, 0, 0},
	{Slag::Legehytte, Jobb::Lege, VARER, "Healer's hut", tall::LEGE_FOLK, 0, 0, 0, 0},
};
const Arbeidsplass* Bygd::Plassen(Slag s) { for (const Arbeidsplass& a : PLASSER) if (a.slag == s) return &a; return s == Slag::Brygge ? &Bryggeplass() : nullptr; } // brygga står for seg selv, for der er det ingenting å hente eller holde varmt
const Arbeidsplass* Bygd::Plassen(Jobb j) { for (const Arbeidsplass& a : PLASSER) if (a.jobb == j) return &a; return j == Jobb::Fiske ? &Bryggeplass() : nullptr; }

// Avstanden regnes fra midten av hytta til midten av ruten, i halve ruter
bool Bygd::Rekker(Slag s, int x, int y, int a, int b)
{
	const Arbeidsplass* p = Plassen(s); if (!p) return false;
	int w, h; Storrelse(s, w, h); const int dx = 2 * a + 1 - 2 * x - w, dy = 2 * b + 1 - 2 * y - h; return dx * dx + dy * dy <= 4 * p->sirkel * p->sirkel;
}

template <class F> static void Sirkelen(const Bygd& g, Slag s, int x, int y, F f) // hver kjent rute som hytta rekker
{
	const Arbeidsplass* p = Bygd::Plassen(s); if (!p) return;
	for (int b = std::max(0, y - p->sirkel - 1); b <= std::min(g.H - 1, y + p->sirkel + 2); ++b) for (int a = std::max(0, x - p->sirkel - 1); a <= std::min(g.B - 1, x + p->sirkel + 3); ++a) if (g.Kjent(a, b) && Bygd::Rekker(s, x, y, a, b)) f(a, b);
}

Skogtall Bygd::Skogen(Slag s, int x, int y) const
{
	Skogtall n; Sirkelen(*this, s, x, y, [&](int a, int b) { if (const Ting* t = Paa(a, b)) { n.gamle += t->slag == Slag::Tre; n.unge += t->slag == Slag::Plante; } }); return n;
}

std::vector<int> Bygd::Arbeidere(int id) const { std::vector<int> ut; for (const Folk& f : folk) if (f.hytte == id) ut.push_back(f.id); return ut; }
bool Bygd::VenterBud(int id) const { const auto i = ting.find(id); const Arbeidsplass* a = i == ting.end() ? nullptr : Plassen(i->second.slag); return a && Rommer(i->second) - Fylt(i->second) < a->gir; }
int Bygd::Fylt(const Ting& h) const { const Arbeidsplass* a = Plassen(h.slag); int n = 0; for (int v = 0; a && v < VARER; ++v) if (a->Gir(v)) n += h.varer[v]; return n; }

int Bygd::IHytta(const Ting& h, const Folk& f) const
{
	const Arbeidsplass& a = *Plassen(h.slag); int n = Rommer(h) - Fylt(h);
	for (const Folk& q : folk) if (q.hytte == h.id) { if (a.Gir(q.vare) && q.tilTomt < 0) n -= q.antall; if (a.ut && q.id != f.id && q.plan.gjor == Gjor::Arbeid) n -= q.plan.antall; }
	return n;
}

// Den nærmeste hytta med en ledig plass. Avstandene må gjelde fra f
int Bygd::FinnHytte(const Folk& f) const
{
	const Arbeidsplass* a = Plassen(f.jobb); int best = -1, bd = UENDELIG; if (!a) return best;
	for (int id : Alle(a->slag)) if (const int r = Naa(ting.at(id)); r >= 0 && Til(r) < bd && !(gruver.count(id) && smie::Nest(gruver.at(id)).steg == smie::Steg::Tom) && int(Arbeidere(id).size()) < Folkeplass(id)) { bd = Til(r); best = id; }
	return best;
}

bool Bygd::VelgHytte(Folk& f, bool mer)
{
	const Arbeidsplass& a = *Plassen(f.jobb); auto i = ting.find(f.hytte);
	if (i == ting.end() || i->second.slag != a.slag)
	{
		f.hytte = FinnHytte(f); i = ting.find(f.hytte); if (i == ting.end()) { f.hytte = -1; f.grunn = f.jobb == Jobb::Smi ? Grunn::IngenSmie : Grunn::IngenHytte; return false; }
	}
	const Ting& h = i->second; const int r = Naa(h); if (r < 0) { f.grunn = Grunn::IngenHytte; return false; }
	f.ox = r % B; f.oy = r / B; // holder seg ved hytta også når det ikke er noe å gjøre
	if (IHytta(h, f) < a.gir) { f.grunn = Grunn::VenterBud; return false; }
	if (f.antall + a.gir > Baerer(f)) return false;
	switch (f.jobb) { case Jobb::Sank: return VelgSank(f, h); case Jobb::Skog: return VelgSkog(f, h, mer); case Jobb::Gruve: return !mer && VelgGruve(f, h); case Jobb::Smi: return !mer && VelgSmi(f, h); case Jobb::Vakt: return !mer && VelgVakt(f, &h); case Jobb::Lege: return !mer && VelgStell(f, h); case Jobb::Fiske: return VelgBrygge(f, h); default: return false; }
}

// Leter ved et tilfeldig tre i sirkelen. Jo færre trær, desto lenger tar det å fylle kurven
bool Bygd::VelgSank(Folk& f, const Ting& h)
{
	if (Tid() == Aarstid::Vinter) { f.grunn = Grunn::IngenBaer; return false; }
	int n = 0; std::vector<std::pair<int, int>> kan; // tre og ruten ved det
	Sirkelen(*this, h.slag, h.x, h.y, [&](int x, int y) { const Ting* t = Paa(x, y); if (!t || t->slag != Slag::Tre) return; ++n; if (const int r = Naa(*t); r >= 0 && !Tatt(t->id, f) && !Unngaas(f, t->id)) kan.push_back({t->id, r}); });
	if (n < tall::SANK_MINST) { f.grunn = Grunn::FaaTraer; return false; }
	if (kan.empty()) { f.grunn = Grunn::Opptatt; return false; }
	std::pair<int, int> best = kan[size_t(Slump(int(kan.size())))]; for (int i = 0; i < 2; ++i) if (const auto k = kan[size_t(Slump(int(kan.size())))]; Til(k.second) < Til(best.second)) best = k;
	Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Sank; p.maal = best.first; p.rute = best.second; p.vare = BAER; p.antall = tall::GIR_BAER; p.igjen = tall::ARBEID_BAER * tall::SANK_SKOG / std::min(n, tall::SANK_SKOG);
	if (f.kurv) p.igjen = std::min(p.igjen, f.kurv);
	return Sett(f, p);
}

// Samme strender som når landet lages og når sanden tegnes: langs havet, og langs vann med en åpen flate på 9 x 9 ruter i nærheten. I skogen går trærne helt ned til vannet, og oasene i ørkenen skal ha palmer
bool Bygd::PaaStranden(int x, int y) const
{
	const Biom her = BiomPaa(x, y); if (!Vokser() || !startkart || her == Biom::Skog || Enkeltberg(her)) return false;
	const auto vaat = [&](int a, int b) { return a >= 0 && b >= 0 && a < B && b < H && vann[size_t(b) * B + a]; };
	int d = 99; for (int b = -3; b <= 3; ++b) for (int a = -3; a <= 3; ++a) if (a * a + b * b < d && vaat(x + a, y + b)) d = a * a + b * b;
	if (d > 9) return false; const Kart::Punkt h = Starthjorne(); const int n = std::min(3, (Strandbredde(startkart->fro, x - h.x, y - h.y, her) + 99) / 100); if (d > n * n) return false;
	if (her == Biom::Kyst) return true;
	for (int b = -9; b <= 9; b += 3) for (int a = -9; a <= 9; a += 3) if (a * a + b * b < 100) { bool stort = true; for (int q = 0; q < 9 && stort; ++q) stort = vaat(x + a + (q % 3 - 1) * 4, y + b + (q / 3 - 1) * 4); if (stort) return true; }
	return false;
}

// Et tre kan stå på gress og stubber, men ikke inntil det noen har bygget, ikke tett på et berg eller vannet, og ikke på en strand
bool Bygd::KanPlante(int r) const
{
	const int x = r % B, y = r / B; const Ting* t = Paa(x, y); if (!Fri(x, y) || vad[size_t(r)] || Veien(x, y) || (t && t->slag != Slag::Spire) || TreVedVann(x, y) || Gravmark(x, y)) return false;
	for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (const Ting* q = Paa(x + a, y + b); q && q->slag != Slag::Tre && q->slag != Slag::Spire && q->slag != Slag::Plante && q->slag != Slag::Berg && q->slag != Slag::Haug) return false;
	for (int b = -1; b <= 2; ++b) for (int a = -1; a <= 1; ++a) if (const Ting* q = Paa(x - a, y - b); q && q->slag == Slag::Berg && ForNaer(a, b)) return false; // luft rundt bergene, se Kart.h
	const int luft = Treluft(BiomPaa(x, y));
	for (int b = -luft; b <= luft; ++b) for (int a = -luft; a <= luft; ++a) if (const Ting* q = Paa(x + a, y + b); q && q != t && (q->slag == Slag::Tre || q->slag == Slag::Plante || q->slag == Slag::Berg)) return false; // se Kart.h
	if (PaaStranden(x, y)) return false;
	for (const Folk& f : folk) if ((f.x == x && f.y == y) || (f.tx == x && f.ty == y)) return false;
	return true;
}

void Bygd::Plant(int r) { if (oppslag[size_t(r)]) TaBort(oppslag[size_t(r)]); Ting t; t.slag = Slag::Plante; t.x = r % B; t.y = r / B; SettInn(t); }

// Ett tre ned og ett nytt opp der stubben står. Når det ikke er nok store trær å ta av, gjøres skogen tettere. Skogvokteren hogger aldri så mye at skogen i sirkelen tar slutt
bool Bygd::VelgSkog(Folk& f, const Ting& h, bool mer)
{
	int gamle = 0, iAlt = 0, plass = 0, bd = UENDELIG; Plan hogg; std::vector<int> stubber, gress; const bool vinter = Tid() == Aarstid::Vinter;
	Sirkelen(*this, h.slag, h.x, h.y, [&](int x, int y)
	{
		const int rute = y * B + x; const Ting* t = Paa(x, y);
		if (t && t->slag == Slag::Plante) { ++iAlt; ++plass; return; }
		if (t && t->slag == Slag::Tre)
		{
			++iAlt; ++plass; ++gamle; const int r = Naa(*t); if (r < 0 || Tatt(t->id, f) || Unngaas(f, t->id)) return;
			const int d = Til(r) - (t->arbeid ? 100 : 0); if (d < bd) { bd = d; hogg.maal = t->id; hogg.rute = r; hogg.igjen = t->arbeid ? t->arbeid : tall::ARBEID_TRE; }
			return;
		}
		if (!KanPlante(rute)) return;
		++plass; for (const Folk& a : folk) if (a.id != f.id && a.plan.sted == rute) { ++iAlt; return; }
		(t ? stubber : gress).push_back(rute);
	});
	const int maal = plass * tall::SKOG_TETT / 100;
	const auto plant = [&](std::vector<int>& v)
	{
		if (mer || vinter || iAlt >= maal) return false;
		for (int i = 0; i < 4 && !v.empty(); ++i) // noen få forsøk, for Stenger kan koste litt
		{
			const size_t k = size_t(Slump(int(v.size()))); const int s = v[k]; v[k] = v.back(); v.pop_back();
			Ting t; t.slag = Slag::Plante; t.x = s % B; t.y = s / B; const int r = Naa(t); if (r < 0 || Stenger(Slag::Plante, t.x, t.y, 1, 1)) continue;
			Plan p; p.gjor = Gjor::Arbeid; p.jobb = Jobb::Skog; p.sted = s; p.rute = r; p.igjen = tall::ARBEID_PLANTE; return Sett(f, p);
		}
		return false;
	};
	if (plant(stubber)) return true;
	if (hogg.maal >= 0 && gamle * 100 > maal * tall::SKOG_MODEN) { hogg.gjor = Gjor::Arbeid; hogg.jobb = Jobb::Skog; hogg.vare = VED; hogg.antall = tall::GIR_VED; return Sett(f, hogg); }
	if (plant(gress)) return true;
	f.grunn = Grunn::SkogVokser; f.neste = tikk + 50; return false;
}

// Den som har hendene fulle av det hytta tar imot, tar litt til eller leverer der
bool Bygd::TilHytta(Folk& f)
{
	const auto i = ting.find(f.hytte); const Arbeidsplass* a = i == ting.end() ? nullptr : Plassen(i->second.slag); if (!a || a->jobb != f.jobb || !a->Gir(f.vare) || f.tilTomt >= 0) return false;
	if (VelgHytte(f, true)) return true;
	const Ting& h = i->second; const int r = Naa(h); if (r < 0 || Unngaas(f, h.id) || Rommer(h) <= Fylt(h)) return false;
	Plan p; p.gjor = Gjor::Lever; p.jobb = f.jobb; p.maal = h.id; p.rute = r; return Sett(f, p);
}

// Alt det går an å spise av, etter id
std::vector<int> Bygd::Matsteder() const { auto u = Varesteder(); const auto& h = Alle(Slag::Sankerhytte); const auto n = std::ptrdiff_t(u.size()); u.insert(u.end(), h.begin(), h.end()); std::inplace_merge(u.begin(), u.begin() + n, u.end()); return u; }

// Budet tar den fulleste hytta først. noe: det ligger varer der, men lageret har ikke plass
bool Bygd::FraHytter(Folk& f, bool bareFulle, bool& noe)
{
	Plan best; int fullest = -1, bd = UENDELIG;
	for (const Arbeidsplass& p : PLASSER) for (int id : Alle(p.slag))
	{
		const Arbeidsplass* a = &p; const Ting& t = ting.at(id); if (Unngaas(f, id)) continue;
		const int r = Naa(t); if (r < 0) continue;
		const bool bemannet = !Arbeidere(id).empty(); int l[VARER] = {}, alt = 0; for (int v = 0; v < VARER; ++v) if (a->Gir(v) || !bemannet /* er alle borte, blir det de trengte, hentet tilbake */) { l[v] = std::max(0, Ledig(t, v, f)); alt += l[v]; }
		if (!alt || (bareFulle && Rommer(t) - alt >= a->gir)) continue;
		const int full = alt * 100 / std::max(1, Rommer(t)); if (full < fullest || (full == fullest && Til(r) >= bd)) continue;
		for (int v = VARER - 1; v >= 0; --v) // malmen først, for den er det minst av
		{
			if (l[v] <= 0 || (l[v] < std::min(Baerer(f), tall::BUD_MINST) && bemannet && !(a->jobb == Jobb::Sank && Tid() == Aarstid::Vinter))) continue; // vent til turen er verdt det
			const int n = std::min({l[v], Baerer(f), Plass(f, v)}); if (n <= 0) { noe = true; continue; }
			fullest = full; bd = Til(r); best.gjor = Gjor::Hent; best.jobb = Jobb::Baer; best.maal = id; best.rute = r; best.vare = v; best.antall = n; break;
		}
	}
	return fullest >= 0 && Sett(f, best);
}
}
