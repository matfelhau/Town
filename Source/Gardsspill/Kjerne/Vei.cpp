// Veier og oppslag i en stor verden. Alt her koster etter hvor langt noen må lete, ikke etter hvor mye land som er utforsket.
// - Leten fra en person går ett steg ut om gangen og stopper når svaret er funnet. Svaret er nøyaktig det samme som om hele kartet var gått over.
// - Områdene sier med en gang om et sted kan nås i det hele tatt, så ingen leter over hele verden etter noe som er stengt inne.
// - Tingene ligger også ordnet etter slag. Trær og berg er det titusenvis av, så de finnes fra ruten de står på i stedet.
#include "Bygd.h"
#include "Langs.h"

#include <algorithm>
#include <cstdlib>

namespace gard
{
static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};
static const int UENDELIG = 1 << 29, LANGT = 60, MANGE = 8; // MANGE: spør noen om flere mål enn dette fra samme sted, er det raskere å gå ut i alle retninger én gang. LANGT: ruter. Nærmere enn dette er det like raskt å gå ut i alle retninger, og da deler flere mål den samme leten

// ------------------------------------------------ tingene på kartet
void Bygd::Logg(const Ting& t, int fra, int til) { if (endret.size() >= 4000) { endret.erase(endret.begin(), endret.begin() + 2000); endretNr += 2000; } endret.push_back({t.id, fra, til, t.x, t.y}); }

void Bygd::Oppdater()
{
	// der det ikke er laget land, er alt stengt og tomt fra før
	const size_t n = size_t(B) * H; if (sperret.size() != n) { sperret.assign(n, 1); oppslag.assign(n, 0); dekket.assign(n, 0); avst.assign(n, UENDELIG); rort.clear(); }
	HverRute([&](int r) { sperret[r] = vann[r] || !kjent[r]; oppslag[r] = 0; dekket[r] = 0; });
	for (auto& l : etter) l.clear();
	Veikart();
	for (const int r : rort) avst[r] = UENDELIG;
	rort.clear(); for (auto& k : koe) k.clear(); iKoe = 0; vandretFra = -1; omrFeil = true; rotVed = -1;
	for (auto& [id, t] : ting)
	{
		Merk(t);
		for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x)
		{
			const int r = y * B + x; oppslag[r] = id; if (dekket[r] < 255) ++dekket[r];
			if (Hindrer(t.slag)) sperret[r] = 1;
		}
	}
}

void Bygd::Merk(const Ting& t) { if (t.slag == Slag::Tre || t.slag == Slag::Berg) return; auto& l = etter[int(t.slag)]; if (l.empty() || l.back() < t.id) l.push_back(t.id); else l.insert(std::lower_bound(l.begin(), l.end(), t.id), t.id); }
void Bygd::Glem(int id) { for (auto& l : etter) if (const auto i = std::lower_bound(l.begin(), l.end(), id); i != l.end() && *i == id) l.erase(i); }

// Endrer bare rutene under tingen. Ligger noe annet der også, regnes hele kartet på nytt
int Bygd::SettInn(Ting t)
{
	t.id = nesteId++; ting[t.id] = t; vandretFra = -1; Merk(t); Logg(t, -1, int(t.slag)); bool stengt = false;
	for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) { const int r = y * B + x; oppslag[r] = t.id; if (dekket[r] < 255) ++dekket[r]; if (Hindrer(t.slag)) { stengt |= !sperret[r]; sperret[r] = 1; } }
	if (stengt) Stengt(t);
	Sporvekk(t);
	return t.id;
}

void Bygd::TaBort(int id)
{
	const auto i = ting.find(id); if (i == ting.end()) return;
	const Ting t = i->second; ting.erase(i); hus.erase(id); stelt.erase(id); eiere.erase(id); marked::Mist(marked, id); gruver.erase(id); trinn.erase(id); merket.erase(id); rives.erase(id); vandretFra = -1; Glem(id); Logg(t, int(t.slag), -1);
	for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) { const int r = y * B + x; if (dekket[r] != 1) { Oppdater(); return; } oppslag[r] = dekket[r] = 0; if (sperret[r] && !vann[r] && kjent[r]) { sperret[r] = 0; Aapnet(r); } }
}

// Stien forsvinner under det som bygges eller dyrkes
void Bygd::Sporvekk(const Ting& t)
{
	if ((!stier.Antall() && !harVei) || (!Hindrer(t.slag) && t.slag != Slag::Aaker)) return;
	for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x)
	{
		const veinett::Rute r(x - HjorneX(), y - HjorneY()); stier.Glem(r.first, r.second);
		if (const auto i = veier.lagt.find(r); i != veier.lagt.end() && i->second == veinett::Slag::Grus) { veier.lagt.erase(i); veivekst.trafikk.Glem(r.first, r.second); dekke[size_t(y) * B + x] = 0; }
	}
}

void Bygd::Byttet(const Ting& t, Slag fra)
{
	Sporvekk(t);
	if (t.slag == Slag::Hus && !hus.count(t.id)) hus[t.id] = husbygg::Nytt(Kast());
	if (t.slag != Slag::Tre && t.slag != Slag::Berg) merket.erase(t.id);
	vandretFra = -1; Glem(t.id); Merk(t); Logg(t, int(fra), int(t.slag)); bool stengt = false;
	for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x)
	{
		const int r = y * B + x; if (dekket[r] != 1) { Oppdater(); return; }
		const uint8_t ny = vann[r] || !kjent[r] || Hindrer(t.slag); if (ny == (sperret[r] != 0)) continue;
		sperret[r] = ny; if (ny) stengt = true; else Aapnet(r);
	}
	if (stengt) Stengt(t);
}

std::vector<int> Bygd::Varesteder() const { const auto &a = Alle(Slag::Lager), &b = Alle(Slag::Haug); std::vector<int> u(a.size() + b.size()); std::merge(a.begin(), a.end(), b.begin(), b.end(), u.begin()); return u; }

// ------------------------------------------------ områder: ruter man kan gå mellom har samme tall
int Bygd::Omraade(int r) const
{
	if (sperret[r]) return -1;
	if (omrFeil)
	{
		omrFeil = false; if (omr.size() != size_t(B) * H) omr.assign(size_t(B) * H, -1); else HverRute([&](int r) { omr[r] = -1; }); omrFar.clear(); std::vector<int> ko;
		HverRute([&](int s)
		{
			if (sperret[s] || omr[s] >= 0) return;
			const int nr = int(omrFar.size()); omrFar.push_back(nr); omr[s] = nr; ko.assign(1, s);
			while (!ko.empty())
			{
				const int q = ko.back(), x = q % B, y = q / B; ko.pop_back();
				const auto til = [&](int k) { if (!sperret[k] && omr[k] < 0) { omr[k] = nr; ko.push_back(k); } };
				if (x > 0) til(q - 1);
				if (x + 1 < B) til(q + 1);
				if (y > 0) til(q - B);
				if (y + 1 < H) til(q + B);
			}
		});
	}
	int n = omr[r]; while (omrFar[n] != n) n = omrFar[n] = omrFar[omrFar[n]];
	return n;
}

// En rute er blitt fri, for eksempel der et tre sto: naboene hører nå sammen
void Bygd::Aapnet(int r)
{
	if (rotVed >= 0) nyAapne.push_back(r);
	if (omrFeil) return;
	const int nr = int(omrFar.size()), x = r % B, y = r / B; omrFar.push_back(nr); omr[r] = nr;
	for (int i = 0; i < 4; ++i) { const int a = x + DX[i], b = y + DY[i]; if (a < 0 || b < 0 || a >= B || b >= H) continue; const int n = Omraade(b * B + a); if (n >= 0) omrFar[n] = Omraade(r); }
}

// Noe stenger rutene under seg. Kan man fortsatt gå rundt det, er områdene som før. Ellers må de regnes ut på nytt neste gang noen spør
void Bygd::Stengt(const Ting& t)
{
	if (omrFeil) return;
	std::vector<bool> ring; const auto legg = [&](int x, int y) { ring.push_back(Fri(x, y)); };
	for (int x = t.x - 1; x <= t.x + t.b; ++x) legg(x, t.y - 1);
	for (int y = t.y; y < t.y + t.h; ++y) legg(t.x + t.b, y);
	for (int x = t.x + t.b; x >= t.x - 1; --x) legg(x, t.y + t.h);
	for (int y = t.y + t.h - 1; y >= t.y; --y) legg(t.x - 1, y);
	int biter = 0; for (size_t i = 0; i < ring.size(); ++i) biter += ring[i] && !ring[(i + 1) % ring.size()];
	if (biter > 1) omrFeil = true; else for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) omr[y * B + x] = -1;
}

// ------------------------------------------------ avstander
// Alle skritt koster 5 eller 7, og ett mindre på vei, så rutene kan ligge i åtte bunker etter avstand i stedet for i en sortert kø
void Bygd::Vandre(const Folk& f)
{
	const int s = f.ty * B + f.tx; if (s == vandretFra) return; // ingenting er flyttet siden sist
	for (const int r : rort) avst[r] = UENDELIG;
	rort.clear(); fjern.clear(); iFjern = 0; for (auto& k : koe) k.clear();
	avst[s] = 0; vandretFra = s; rort.push_back(s); koe[0].push_back(s); iKoe = 1; ferdig = -1;
}

// Går én avstand lenger ut. Etterpå er alle avstander til og med ferdig endelige, og siste er rutene som ble det nå
void Bygd::Utover() const
{
	const int d = ++ferdig; auto& na = koe[d & 7]; iKoe -= int(na.size()); siste.clear(); constexpr int KANT = Flis<int>::SIDE - 1; const bool delt = avst.delt(); const int ned = delt ? KANT + 1 : B;
	for (const int r : na) // de nye havner alltid i en annen bunke
	{
		if (avst[r] != d) continue; // kom hit kortere en annen vei
		siste.push_back(r); const int x = r % B, y = r / B; const bool v = x > 0, h = x + 1 < B, o = y > 0, n = y + 1 < H;
		const bool vei = harVei && dekke[size_t(r)]; const auto til = [&](int k, int pris) { if (vei && dekke[size_t(k)]) pris -= veinett::SPARER; if (d + pris < avst[k]) { if (avst[k] == UENDELIG) rort.push_back(k); avst[k] = d + pris; koe[(d + pris) & 7].push_back(k); ++iKoe; } };
		if (v && h && o && n && (!delt || ((x & KANT) && (x & KANT) < KANT && (y & KANT) && (y & KANT) < KANT))) // naboene ligger i den samme siden, så ingen må slås opp for seg. Det gjelder nesten alle
		{
			const uint8_t* const s = &std::as_const(sperret)[r]; int* const a = &avst[r]; const auto naer = [&](int k, int i, int pris) { if (vei && dekke[size_t(k)]) pris -= veinett::SPARER; if (d + pris < a[i]) { if (a[i] == UENDELIG) rort.push_back(k); a[i] = d + pris; koe[(d + pris) & 7].push_back(k); ++iKoe; } };
			const bool fv = !s[-1], fh = !s[1], fo = !s[-ned], fn = !s[ned];
			if (fh) naer(r + 1, 1, 5);
			if (fv) naer(r - 1, -1, 5);
			if (fn) naer(r + B, ned, 5);
			if (fo) naer(r - B, -ned, 5);
			if (fh && fn && !s[ned + 1]) naer(r + B + 1, ned + 1, 7);
			if (fh && fo && !s[1 - ned]) naer(r - B + 1, 1 - ned, 7);
			if (fv && fn && !s[ned - 1]) naer(r + B - 1, ned - 1, 7);
			if (fv && fo && !s[-ned - 1]) naer(r - B - 1, -ned - 1, 7);
			continue;
		}
		const bool fv = v && !sperret[r - 1], fh = h && !sperret[r + 1], fo = o && !sperret[r - B], fn = n && !sperret[r + B];
		if (fh) til(r + 1, 5);
		if (fv) til(r - 1, 5);
		if (fn) til(r + B, 5);
		if (fo) til(r - B, 5);
		// ikke snik gjennom hjørner
		if (fh && fn && !sperret[r + B + 1]) til(r + B + 1, 7);
		if (fh && fo && !sperret[r - B + 1]) til(r - B + 1, 7);
		if (fv && fn && !sperret[r + B - 1]) til(r + B - 1, 7);
		if (fv && fo && !sperret[r - B - 1]) til(r - B - 1, 7);
	}
	na.clear();
}

template <class F> static void Ved(const Ting& t, int B, int H, F prov)
{
	const auto p = [&](int x, int y) { if (x >= 0 && y >= 0 && x < B && y < H) prov(y * B + x); };
	if (t.slag == Slag::Aaker || t.slag == Slag::Haug || t.slag == Slag::Lager) { for (int y = t.y; y < t.y + t.h; ++y) for (int x = t.x; x < t.x + t.b; ++x) p(x, y); return; }
	if (Bygd::ErBrygge(t)) { const auto [x, y] = Bygd::Bryggefot(t); p(x, y); return; }
	if (t.slag == Slag::Sted) { for (int x = t.x; x < t.x + t.b; ++x) p(x, t.y + t.h); return; } // bare foran, så ingen blir borte bak et skip
	for (int x = t.x; x < t.x + t.b; ++x) { p(x, t.y - 1); p(x, t.y + t.h); }
	for (int y = t.y; y < t.y + t.h; ++y) { p(t.x - 1, y); p(t.x + t.b, y); }
}

// ------------------------------------------------ langt borte
// Avstandene fra bålet holdes ved like: der noe åpnes, blir det kortere derfra og utover. Der noe stenges, står de. Da er det lengre i virkeligheten, og de er fortsatt et trygt minstemål
void Bygd::FraRot(std::vector<std::pair<int, int>>& ko) const
{
	const auto senere = [](const std::pair<int, int>& a, const std::pair<int, int>& b) { return a.first > b.first; }; std::make_heap(ko.begin(), ko.end(), senere);
	while (!ko.empty())
	{
		std::pop_heap(ko.begin(), ko.end(), senere); const auto [d, r] = ko.back(); ko.pop_back(); if (d > fraRot[r]) continue;
		const int x = r % B, y = r / B; for (int i = 0; i < 8; ++i)
		{
			const int a = x + DX[i], b = y + DY[i], k = b * B + a; if (!Fri(a, y) || !Fri(x, b) || !Fri(a, b)) continue;
			const int n = d + Skrittpris(r, k, i > 3); if (fraRot[k] <= n) continue; // utenfor kartet finnes ikke k
			if (fraRot[k] == UENDELIG && VedKanten(a, b)) kanter.push_back(k);
			fraRot[k] = n; ko.push_back({n, k}); std::push_heap(ko.begin(), ko.end(), senere);
		}
	}
}

// Holder avstandene fra bålet ved like. Hele verden gås over bare første gang, og det gjøres når bygda åpnes
bool Bygd::Rotfeste() const
{
	if (!ramme || !gaaRett) return false;
	std::vector<std::pair<int, int>> ko; const auto& baal = Alle(Slag::Baal); if (baal.empty()) return false;
	if (rotVed != baal[0])
	{
		rotVed = baal[0]; const Ting& t = ting.at(rotVed); nyAapne.clear(); kanter.clear(); fraRot.assign(size_t(B) * H, UENDELIG);
		Ved(t, B, H, [&](int r) { if (ko.empty() && !sperret[r]) { fraRot[r] = 0; ko.push_back({0, r}); Omraade(r); } });
	}
	else for (const int r : nyAapne)
	{
		const int x = r % B, y = r / B; for (int b = y - 1; b <= y + 1; ++b) for (int a = x - 1; a <= x + 1; ++a) if (Fri(a, b) && fraRot[b * B + a] < UENDELIG) ko.push_back({fraRot[b * B + a], b * B + a});
	}
	nyAapne.clear(); FraRot(ko); return true;
}

// Kan de brukes av den som står på vandretFra?
bool Bygd::Rot() const { return vandretFra >= 0 && Rotfeste() && !sperret[vandretFra] && fraRot[vandretFra] < UENDELIG; }

// Er alt i firkanten så langt unna at det lønner seg å gå rett mot det?
bool Bygd::Langt(int x0, int y0, int x1, int y1) const
{
	if (!ramme || vandretFra < 0) return false;
	const int x = vandretFra % B, y = vandretFra / B; return std::max({x0 - x, x - x1, y0 - y, y - y1}) > LANGT && Rot();
}

// Avstanden til målene legges i fjern: alle, eller bare de som er nærmest
void Bygd::Fjern(const std::vector<int>& maal, bool alle) const
{
	int lav = UENDELIG, hoy = 0, x0 = B, y0 = H, x1 = 0, y1 = 0, igjen = 0; std::unordered_map<int, bool> er;
	for (const int r : maal) if (!sperret[r] && fraRot[r] < UENDELIG && KanNaa(r) && er.emplace(r, true).second) { ++igjen; lav = std::min(lav, fraRot[r]); hoy = std::max(hoy, fraRot[r]); x0 = std::min(x0, r % B); x1 = std::max(x1, r % B); y0 = std::min(y0, r / B); y1 = std::max(y1, r / B); }
	if (!igjen) return;
	++iFjern;
	int stopp = UENDELIG; const auto rest = [&](int r)
	{
		const int x = r % B, y = r / B, u = std::max({x0 - x, x - x1, 0}), v = std::max({y0 - y, y - y1, 0}), h = fraRot[r]; return std::max({Minst(u, v), lav - h, h - hoy});
	};
	Langs(UENDELIG, stopp, rest, [&](int r, int g) { if (const auto i = er.find(r); i != er.end() && i->second) { i->second = false; fjern[r] = g; if (!alle || !--igjen) stopp = g + rest(r); } });
}

// Hvilken av rutene i fra er nærmest vandretFra? Det letes innover fra dem alle på en gang, for de fleste ligger i feil retning og blir aldri rørt. fra er ruter med et tillegg til avstanden.
// verdi er det høyeste som er av interesse, og blir avstanden med tillegget. Er flere like nær, blir det den første på kartet. -1 når ingen er nær nok
int Bygd::Innover(std::vector<std::pair<int, int>> fra, int& verdi) const
{
	if (langs.size() != avst.size()) { langs.assign(avst.size(), UENDELIG); langsRort.clear(); }
	if (langsFra.size() != avst.size()) langsFra.assign(avst.size(), -1);
	for (const int r : langsRort) langs[r] = UENDELIG;
	langsRort.clear(); for (auto& k : langsKoe) k.clear();
	const int s = vandretFra, hs = fraRot[s], sx = s % B, sy = s / B; const auto igjen = [&](int r) { const int u = std::abs(r % B - sx), v = std::abs(r / B - sy); return std::max(Minst(u, v), std::abs(fraRot[r] - hs)); };
	for (auto& [r, d] : fra) { langs[r] = d; langsFra[r] = r; langsRort.push_back(r); d += igjen(r); }
	std::sort(fra.begin(), fra.end(), [](const auto& a, const auto& b) { return a.second != b.second ? a.second < b.second : a.first < b.first; });
	size_t neste = 0; int antall = 0;
	for (int d = fra.empty() ? 0 : fra[0].second; (antall || neste < fra.size()) && d <= verdi; ++d)
	{
		if (!antall && neste < fra.size()) d = std::max(d, fra[neste].second);
		auto& na = langsKoe[d & 15]; for (; neste < fra.size() && fra[neste].second == d; ++neste) { na.push_back(fra[neste].first); ++antall; }
		for (size_t i = 0; i < na.size(); ++i)
		{
			const int r = na[i], g = langs[r], hvem = langsFra[r]; --antall; if (g + igjen(r) != d) continue;
			if (r == s) { verdi = std::min(verdi, g); continue; }
			const int x = r % B, y = r / B; for (int j = 0; j < 8; ++j)
			{
				const int a = x + DX[j], b = y + DY[j], k = b * B + a; if (!Fri(a, y) || !Fri(x, b) || !Fri(a, b)) continue;
				const int ny = g + Skrittpris(r, k, j > 3), foer = langs[k]; if (ny > foer || (ny == foer && hvem >= langsFra[k])) continue;
				if (foer == UENDELIG) langsRort.push_back(k);
				langs[k] = ny; langsFra[k] = hvem; langsKoe[(ny + igjen(k)) & 15].push_back(k); ++antall;
			}
		}
		na.clear();
	}
	return langs[s] < UENDELIG && langs[s] <= verdi ? langsFra[s] : -1;
}

int Bygd::Til(int r) const { if (avst[r] <= ferdig) return avst[r]; const auto i = fjern.find(r); return i == fjern.end() ? avst[r] : i->second; }

bool Bygd::KanNaa(int r) const
{
	if (r == vandretFra) return true;
	if (sperret[r]) return false;
	const int her = Omraade(vandretFra); return her < 0 || her == Omraade(r); // står man på en sperret rute, må det letes
}

int Bygd::Avstand(int r) const { if (!KanNaa(r)) return UENDELIG; if (avst[r] <= ferdig) return avst[r]; if (fjern.count(r)) return Til(r); if (iFjern < MANGE && Langt(r % B, r / B, r % B, r / B)) { Fjern({r}, true); return Til(r); } while (iKoe && avst[r] > ferdig) Utover(); return avst[r]; }

bool Bygd::KanNaa(const Ting& t) const { bool kan = false; Ved(t, B, H, [&](int r) { kan = kan || KanNaa(r); }); return kan; }

int Bygd::Naa(const Ting& t) const
{
	if (!KanNaa(t)) return -1;
	bool vet = false; Ved(t, B, H, [&](int r) { vet |= avst[r] <= ferdig; });
	if (!vet && iFjern < MANGE && Langt(t.x - 1, t.y - 1, t.x + t.b, t.y + t.h))
	{
		std::vector<int> maal; Ved(t, B, H, [&](int r) { maal.push_back(r); vet |= fjern.count(r) > 0; }); if (!vet) Fjern(maal, false);
		int best = -1, d = UENDELIG; for (const int r : maal) if (Til(r) < d) { d = Til(r); best = r; } return best;
	}
	for (;; Utover())
	{
		int best = -1, d = UENDELIG; Ved(t, B, H, [&](int r) { if (avst[r] < d) { d = avst[r]; best = r; } });
		if (d <= ferdig || !iKoe) return best;
	}
}

// Den som spiser, stiller seg helst foran eller ved siden av, der man kan ses, og ikke oppå en annen. r er det Naa svarte
int Bygd::Foran(const Folk& f, const Ting& t, int r) const
{
	constexpr int OMVEI = 60, OPPTATT = 12; if (r < 0) return r;
	while (iKoe && ferdig < avst[r] + OMVEI) Utover();
	int best = r, d = UENDELIG; Ved(t, B, H, [&](int q)
	{
		if (avst[q] >= UENDELIG) return;
		int n = avst[q] + (q / B < t.y ? OMVEI : 0); for (const Folk& a : folk) if (a.id != f.id && (a.plan.gjor == Gjor::Spis || a.plan.gjor == Gjor::Ingenting) && (a.plan.gjor == Gjor::Spis ? a.plan.rute : a.ty * B + a.tx) == q) n += OPPTATT;
		if (n < d) { d = n; best = q; }
	});
	return best;
}

bool Bygd::Bane(Folk& f, int rute)
{
	Vandre(f); f.bane.clear(); if (rute < 0) return false;
	const bool langt = Langt(rute % B, rute / B, rute % B, rute / B); if (langt) { if (!KanNaa(rute)) return false; Fjern({rute}, true); } if ((langt ? Til(rute) : Avstand(rute)) >= UENDELIG) return false;
	const Flis<int>& til = langt ? langs : avst;
	// følg avstandene tilbake til start. Er flere like korte, velges den som er mest slitt, så folk samler seg i smale stier. Så den nærmeste start, og så den første på kartet
	const bool harSti = stier.Antall() > 0;
	for (int r = rute; til[r];)
	{
		f.bane.push_back(r); const int x = r % B, y = r / B; int best = -1, mest = -1;
		for (int i = 0; i < 8; ++i)
		{
			const int a = x + DX[i], b = y + DY[i]; if (a < 0 || b < 0 || a >= B || b >= H) continue;
			const int k = b * B + a; if (til[k] + Skrittpris(k, r, i > 3) != til[r] || (i > 3 && (!Fri(a, y) || !Fri(x, b)))) continue;
			const int slitt = harSti ? stier.Slitt(a - HjorneX(), b - HjorneY()) : 0;
			if (slitt > mest || (slitt == mest && (til[k] < til[best] || (til[k] == til[best] && k < best)))) { best = k; mest = slitt; }
		}
		r = best;
	}
	return true;
}

int Bygd::NaermesteFri(int x, int y, bool utenTing) const { return Naermest(x, y, [&](int r) { return !sperret[r] && (!utenTing || !oppslag[r]); }); }
}
